using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text.Json;

// Calls ONLY read-only parsers in the exact copied GUI assembly. No launcher
// Start/Main/Launch, native DLL loading, process operations or settings writes.
internal static class RelocatedPackageReadback20261125
{
    private const BindingFlags All=BindingFlags.Public|BindingFlags.NonPublic|BindingFlags.Static|BindingFlags.Instance;
    private static Assembly gui=null!;
    private static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes));
    private static Type T(string name)=>gui.GetType("FmLauncher."+name,true)!;
    private static object New(string name,params object?[] args)=>Activator.CreateInstance(T(name),All,null,args,null)!;
    public static int Main(string[] args)
    {
        if(args.Length!=2)throw new ArgumentException("package-directory NEW-result-file");
        string root=Path.GetFullPath(args[0]),result=Path.GetFullPath(args[1]);
        if(File.Exists(result))throw new IOException("Result must be new");
        string assembly=Path.Combine(root,"FmLauncher.dll");
        if(!Hash(File.ReadAllBytes(assembly)).Equals("7226a7f7d99b8cc29ea7c0f818b67998e356f4946ad069386de4e306758a47a1",StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Not the accepted copied GUI assembly");
        gui=Assembly.LoadFrom(assembly);
        object? package=T("UefaLauncherPackage").GetMethod("ReadOptional",All)!.Invoke(null,new object[]{root});
        if(package is null)throw new InvalidDataException("Missing package");
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(root,"uefa-deployment.json")));
        var d=manifest.RootElement;
        var pins=new List<object>();
        byte[] Resolve(JsonElement pin,string role)
        {
            string relative=pin.GetProperty("Path").GetString()!;
            string file=Path.GetFullPath(Path.Combine(root,relative));
            if(Path.IsPathFullyQualified(relative)||!file.StartsWith(root+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Runtime input is external: "+role);
            byte[] bytes=File.ReadAllBytes(file);
            if(!Hash(bytes).Equals(pin.GetProperty("Sha256").GetString(),StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Wrong relocated input: "+role);
            pins.Add(new{Role=role,RelativePath=relative,Bytes=bytes.Length});return bytes;
        }
        var values=new Dictionary<string,byte[]>();
        foreach(string key in new[]{"Game","Module","Seed","SeedJson","Helper","Resources"})
            values[key]=Resolve(d.GetProperty(key),key);
        var cups=new Dictionary<int,string>();
        foreach(var p in d.GetProperty("Cups").EnumerateObject()){
            _=Resolve(p.Value,"Cups."+p.Name);
            cups.Add(int.Parse(p.Name),Path.Combine(root,p.Value.GetProperty("Path").GetString()!));
        }
        foreach(string section in new[]{"Annual","ModernMoney"})
            foreach(var p in d.GetProperty(section).EnumerateObject())
                if(p.Value.ValueKind==JsonValueKind.Object&&p.Value.TryGetProperty("Path",out _))
                    values[section+"."+p.Name]=Resolve(p.Value,section+"."+p.Name);
        _=New("UefaPrivateSeedState",Path.Combine(root,d.GetProperty("SeedJson").GetProperty("Path").GetString()!),cups,values["Seed"]);
        foreach(var pair in new[]{("UefaFirstDrawCoefficients","FirstDraw"),("UefaInitialDomesticResults","InitialDomesticResults")})
            _=New(pair.Item1,values["Annual."+pair.Item2],d.GetProperty("Annual").GetProperty(pair.Item2).GetProperty("Sha256").GetString());
        var money=d.GetProperty("ModernMoney");
        _=T("UefaModernFinancePolicy").GetMethod("Read",All)!.Invoke(null,new object[]{values["ModernMoney.Rates"],values["ModernMoney.Approval"],
            money.GetProperty("Rates").GetProperty("Sha256").GetString()!,money.GetProperty("Approval").GetProperty("Sha256").GetString()!});
        using var proof=JsonDocument.Parse(values["ModernMoney.RuntimeProof"]);
        if(!proof.RootElement.GetProperty("ControllerSha256").GetString()!.Equals(Hash(values["Helper"]),StringComparison.OrdinalIgnoreCase)
            ||!proof.RootElement.GetProperty("NativeDllSha256").GetString()!.Equals(Hash(values["Module"]),StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Relocated actual binary/proof pins differ");
        var report=new{Status="PASS_ACTUAL_COPIED_GUI_READONLY_PACKAGE_SEED_TWO_SEASONS_AND_FINANCE_PARSERS",Package=root,
            RuntimeInputs=pins,SeedNativeJsonPairValid=true,FirstDrawAndInitialDomesticConstructorsValid=true,
            FinancePolicyValid=true,ActualGuiPackageParserValid=true,LiveProcessesStarted=0,GameWrites=0,
            Limit="No fresh FM launch or relocated companion restore is claimed"};
        string json=JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true});
        File.WriteAllText(result,json);Console.WriteLine(json);return 0;
    }
}
