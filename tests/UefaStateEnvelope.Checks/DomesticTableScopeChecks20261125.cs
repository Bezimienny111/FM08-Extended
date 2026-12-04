using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Runtime.Loader;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;

// Passive regression against the user's held world. No remote calls or writes.
// Owned JSON mutations below are detached validation fixtures, never FM edits.
internal static class DomesticTableScopeChecks20261125
{
    [DllImport("kernel32",SetLastError=true)] static extern IntPtr OpenProcess(uint access,bool inherit,int pid);
    [DllImport("kernel32",SetLastError=true)] static extern bool ReadProcessMemory(IntPtr process,IntPtr address,byte[] buffer,nuint length,out nuint count);
    [DllImport("kernel32")] static extern bool CloseHandle(IntPtr handle);
    private const string ExeSha="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
    private const string RegistrySha="5b9a8db52186f1f63c0077622c7313448e97ee83b4ed6526ffbbb053be86ee2e";
    private static readonly BindingFlags Flags=BindingFlags.Static|BindingFlags.Public|BindingFlags.NonPublic;
    private static object Call(Assembly a,string type,string method,params object[] args)
    {
        try{return a.GetType("FmLauncher."+type,true)!.GetMethod(method,Flags)!.Invoke(null,args)!;}
        catch(TargetInvocationException ex) when(ex.InnerException is not null){throw ex.InnerException;}
    }
    public static int Main(string[] args)
    {
        int pid=int.Parse(args[0]);string oldPath=args[1],fixedPath=args[2],registryPath=args[3],exe=args[4],output=args[5];
        Directory.CreateDirectory(output);
        var checks=new List<string>();void Check(bool ok,string name){if(!ok)throw new InvalidDataException(name);checks.Add(name);}
        string Hash(string p)=>Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(p))).ToLowerInvariant();
        Check(Hash(exe)==ExeSha,"pinned original FM executable");
        Check(Hash(oldPath)=="935b0cc1706f6d0f3c6fb3af3b947918d085feca8a5baa5bc99085917c7b7b97","exact old compiled baseline");
        byte[] registry=File.ReadAllBytes(registryPath);Check(Hash(registryPath)==RegistrySha,"reviewed role registry unchanged");
        var old=new AssemblyLoadContext("scope-old",true).LoadFromAssemblyPath(Path.GetFullPath(oldPath));
        var fix=new AssemblyLoadContext("scope-fixed",true).LoadFromAssemblyPath(Path.GetFullPath(fixedPath));
        IntPtr process=OpenProcess(0x1010,false,pid);Check(process!=IntPtr.Zero,"query/read-only process handle");
        int reads=0;long bytes=0;uint blockedStats=0;
        byte[] Read(uint address,int count){
            if(address<0x10000||count<1||count>4_000_000)throw new InvalidDataException("Unbounded read");
            if(blockedStats!=0&&address>=blockedStats&&address<blockedStats+0x80)throw new InvalidDataException("Non-UEFA table must not be read");
            byte[] b=new byte[count];if(!ReadProcessMemory(process,(IntPtr)(long)address,b,(nuint)count,out var n)||n!=(nuint)count)throw new IOException("Incomplete passive read");
            reads++;bytes+=count;return b;
        }
        try{
            uint date=BitConverter.ToUInt32(Read(0x01B1EE14,4));
            byte[] ReadJson(Assembly a)=>(byte[])Call(a,"UefaAnnualNativeInputReader","ReadJson",(Func<uint,int,byte[]>)Read,pid,date,ExeSha);
            object Decode(Assembly a,byte[] b)=>Call(a,"UefaAnnualInputSnapshot","Read",b,registry,pid,date,RegistrySha);
            void Reject(Action action,string name){try{action();}catch(InvalidDataException){Check(true,name);return;}throw new Exception("Unexpected acceptance: "+name);}
            byte[] oldJson=ReadJson(old);File.WriteAllBytes(Path.Combine(output,"OLD_NATIVE.json"),oldJson);
            Reject(()=>Decode(old,oldJson),"actual old collector/decoder reproduces load rejection");
            var before=JsonNode.Parse(oldJson)!.AsObject();var ranks=before["Seeding"]!["Ranking"]!.AsArray();
            var nations=ranks.Select(x=>x!["NationPointer"]!.GetValue<uint>()).ToHashSet();
            var foreign=before["CompletedDomesticTables"]!.AsArray().Where(x=>!nations.Contains(x!["NationPointer"]!.GetValue<uint>())).ToArray();
            Check(foreign.Length==1&&foreign[0]!["Uid"]!.GetValue<int>()==102421,"actual rejected table is non-UEFA COMP102421");
            blockedStats=foreign[0]!["StatsPointer"]!.GetValue<uint>();
            byte[] fixedJson=ReadJson(fix);File.WriteAllBytes(Path.Combine(output,"FIXED_NATIVE.json"),fixedJson);
            _=Decode(fix,fixedJson);Check(true,"corrected collector decodes actual held world without reading foreign table");
            var after=JsonNode.Parse(fixedJson)!.AsObject();
            Check(after["CompletedDomesticTableScope"]!.GetValue<string>()=="CANONICAL_53_UEFA_ASSOCIATIONS"
                &&after["NonUefaCompletedTableUids"]!.AsArray().Single()!.GetValue<int>()==102421,"explicit scope and excluded UID evidence");
            // Skipping the foreign table also omits its old READ_ONLY_COMPLETE
            // table marker; its actual COMP inventory fields must remain exact.
            var oldComp=before["Competitions"]!.AsArray().Single(x=>x!["Uid"]!.GetValue<int>()==102421)!.AsObject();
            var newComp=after["Competitions"]!.AsArray().Single(x=>x!["Uid"]!.GetValue<int>()==102421)!.AsObject();
            Check(oldComp["TableStatus"]!.GetValue<string>()=="READ_ONLY_COMPLETE"&&!newComp.ContainsKey("TableStatus"),"foreign table no longer receives European complete-table evidence");
            oldComp.Remove("TableStatus");
            foreach(string key in new[]{"Competitions","ClubFirstTeams","Seeding","DomesticRoles","RetainedCompetitionResults"})
                Check(JsonNode.DeepEquals(before[key],after[key]),"unchanged "+key+" inventory/history");
            Check(after["CompletedDomesticTables"]!.AsArray().Count==before["CompletedDomesticTables"]!.AsArray().Count-foreign.Length,"only out-of-scope tables excluded");
            // An owned copy rebinds this structurally valid table to a ranked
            // nation; the unchanged strict decoder must retain it and reject
            // damaged European evidence. This never changes the native world.
            var owned=after.DeepClone().AsObject();var table=foreign[0]!.DeepClone().AsObject();
            uint eu=ranks.First()!["NationPointer"]!.GetValue<uint>();
            owned["Competitions"]!.AsArray().Single(x=>x!["Uid"]!.GetValue<int>()==102421)!["NationPointer"]=eu;
            table["NationPointer"]=eu;owned["CompletedDomesticTables"]!.AsArray().Add(table);
            byte[] Json(JsonObject value)=>Encoding.UTF8.GetBytes(value.ToJsonString());
            _=Decode(fix,Json(owned));Check(true,"owned valid European completed table remains accepted");
            var damaged=owned.DeepClone().AsObject();damaged["CompletedDomesticTables"]![0]!["Address"]=65536;
            Reject(()=>Decode(fix,Json(damaged)),"European table wrong canonical pointer still refused");
            damaged=owned.DeepClone().AsObject();damaged["CompletedDomesticTables"]![0]!["CompletedFlag"]=0;
            Reject(()=>Decode(fix,Json(damaged)),"European table without completion proof still refused");
            damaged=owned.DeepClone().AsObject();damaged["CompletedDomesticTables"]![0]!["Rows"]![1]!["TeamUid"]=damaged["CompletedDomesticTables"]![0]!["Rows"]![0]!["TeamUid"]!.DeepClone();
            Reject(()=>Decode(fix,Json(damaged)),"European duplicate team rows still refused");
            Check(date==BitConverter.ToUInt32(Read(0x01B1EE14,4)),"native date stable throughout passive comparison");
            File.WriteAllText(Path.Combine(output,"RESULT.json"),JsonSerializer.Serialize(new{
                Status="PASS_ACTUAL_OLD_RED_FIXED_GREEN_AND_STRICT_EUROPEAN_GUARDS",Pid=pid,PackedDate=date,
                FixedSha256=Hash(fixedPath),Checks=checks,Reads=reads,ReadBytes=bytes,RemoteWrites=0,RemoteCalls=0,
                Limit="Passive collector and decoder proof; complete FM reload with rebuilt launcher remains pending."
            },new JsonSerializerOptions{WriteIndented=true}));
            Console.WriteLine("PASS "+checks.Count+" checks: actual old rejection, fixed actual read, unchanged inventory, strict European guards.");
        }finally{CloseHandle(process);}
        return 0;
    }
}
