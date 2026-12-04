using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class FinalDatabaseBindingChecks
{
    static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    static int Main(string[] args){try{
        string root=Path.GetFullPath(args[0]);int checks=0,negative=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        void Refuse(Action action){try{action();}catch(InvalidDataException){negative++;return;}throw new InvalidDataException("crossed identity was accepted");}
        using var doc=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(root,"BINDING.json")));var b=doc.RootElement;
        Need(b.GetProperty("Schema").GetInt32()==1&&b.GetProperty("Status").GetString()=="SOURCE_ERA_DATABASE_RUNTIME_BINDING_CANDIDATE_NOT_GAME_OR_LAUNCHER_ADMITTED","unadmitted binding schema");
        Need(!b.GetProperty("RuntimeAdmitted").GetBoolean()&&!b.GetProperty("CatalogAdmitted").GetBoolean()&&!b.GetProperty("ConversionReady").GetBoolean(),"no hidden admission");
        string Resolve(string rel){Need(!Path.IsPathRooted(rel),"relative path required");string p=Path.GetFullPath(Path.Combine(root,rel));Need(p.StartsWith(Path.TrimEndingDirectorySeparator(root)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase),"contained path required");return p;}
        var db=b.GetProperty("Database");string folder=Resolve(db.GetProperty("Path").GetString()!);
        byte[] inventory=File.ReadAllBytes(Resolve(db.GetProperty("Inventory").GetString()!));string world=Hash(inventory),origin=b.GetProperty("AnnualSourceEraDatabaseSha256").GetString()!;
        Need(world==db.GetProperty("Sha256").GetString()&&world==b.GetProperty("DatabaseSourceSha256").GetString(),"final world hash must be inventory");
        using var rows=JsonDocument.Parse(inventory);var names=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var row in rows.RootElement.EnumerateArray()){
            string rel=row.GetProperty("Path").GetString()!,path=Path.GetFullPath(Path.Combine(folder,rel));
            Need(!Path.IsPathRooted(rel)&&path.StartsWith(folder+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase)&&names.Add(rel),"unique contained database file");
            Need(Hash(File.ReadAllBytes(path))==row.GetProperty("Sha256").GetString(),"database file digest");
        }
        Need(Directory.EnumerateFiles(folder,"*",SearchOption.AllDirectories).Count()==names.Count,"complete database inventory");
        using var metadata=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(folder,"manifest.json")));var m=metadata.RootElement;
        Need(m.GetProperty("SiVerified").GetBoolean()&&!m.GetProperty("RuntimeVerified").GetBoolean(),"actual SI copy only");
        Need(m.GetProperty("SourceEraDatabaseSha256").GetString()==origin&&origin==b.GetProperty("SourceEra").GetProperty("SourceDatabaseSha256").GetString(),"original SERVER binding");
        var paths=new Dictionary<string,string>();
        foreach(var row in b.GetProperty("Runtime").GetProperty("ActiveInputs").EnumerateObject()){
            string path=Resolve(row.Value.GetProperty("Path").GetString()!);Need(Hash(File.ReadAllBytes(path))==row.Value.GetProperty("Sha256").GetString(),"runtime digest");paths.Add(row.Name,path);
        }
        Need(paths.Count==16&&Hash(File.ReadAllBytes(paths["Helper"]))==Hash(File.ReadAllBytes(typeof(UefaPrivateProgram).Assembly.Location)),"actual complete controller");
        byte[] draw=File.ReadAllBytes(paths["Annual:FirstDraw"]),dom=File.ReadAllBytes(paths["Annual:InitialDomesticResults"]);
        var first=new UefaFirstDrawCoefficients(draw,Hash(draw));var domestic=new UefaInitialDomesticResults(dom,Hash(dom));
        UefaSourceEraBinding.RequirePair(first.EraBinding,domestic.EraBinding,origin);checks++;
        UefaSourceEraBinding.RequireBootstrap(File.ReadAllBytes(paths["SeedJson"]),first,domestic);checks++;
        var cups=new[]{1301394,1301396,99000001};var seed=new UefaPrivateSeedState(paths["SeedJson"],cups.ToDictionary(x=>x,x=>paths["Cup:"+x]),File.ReadAllBytes(paths["Seed"]));
        var key=new UefaWorldKey(1,0,2007,0,world,cups);var state=seed.Create(key);
        Need(state.Runs.World.DatabaseSha256==world&&state.Draws.Fixtures.Length==396,"seed uses finalized world with exact graph");
        var encoded=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),2007,1,Hash(File.ReadAllBytes(paths["Game"])),b.GetProperty("RulesSha256").GetString()!);
        var decoded=UefaDomainCodec.Decode(encoded,key);
        Need(decoded.Runs.World.DatabaseSha256==world&&decoded.Seeding.Seated.Length==108,"actual controller codec roundtrip");
        Need(world!=origin&&world!=Hash(File.ReadAllBytes(Path.Combine(folder,"server_db.dat"))),"distinct actual inventory/source/SERVER test inputs");
        Refuse(()=>UefaDomainCodec.Decode(encoded,key with{DatabaseSha256=origin}));
        Refuse(()=>UefaSourceEraBinding.RequirePair(first.EraBinding,domestic.EraBinding,world));
        string result=JsonSerializer.Serialize(new{Status="PASS_FINAL_DATABASE_SOURCE_WORLD_RUNTIME_BINDING_WITH_ACTUAL_CONTROLLER_NOT_FM",Checks=checks,NegativeCases=negative,DatabaseFiles=names.Count,DatabaseWorldSha256=world,OriginalSourceServerSha256=origin,Fixtures=396,TechnicalClubs=108,SourcePathsUsed=false,GameStarted=false,ProcessMemoryAccess=false,NativeDllLoaded=false,RuntimeAdmitted=false});
        using(var stream=new FileStream(args[1],FileMode.CreateNew))stream.Write(System.Text.Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
