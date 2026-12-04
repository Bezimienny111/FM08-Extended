using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class RuntimeBundleChecks
{
    static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    static int Main(string[] args){try{
        if(args.Length!=2)throw new ArgumentException("payload-root,new-result");
        string root=Path.GetFullPath(args[0]);int checks=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        using var doc=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(root,"uefa-deployment.candidate.json")));var d=doc.RootElement;
        Need(d.GetProperty("Schema").GetInt32()==3&&d.GetProperty("Status").GetString()=="SOURCE_ERA_INPUT_BUNDLE_NOT_SI_OR_LAUNCHER_ADMITTED"&&d.GetProperty("DatabaseSourceSha256").ValueKind==JsonValueKind.Null,"candidate must remain unadmitted and world identity unfinalized");
        string Resolve(JsonElement pin){
            string rel=pin.GetProperty("Path").GetString()!;
            Need(!Path.IsPathRooted(rel),"runtime input must be relative");
            string path=Path.GetFullPath(Path.Combine(root,rel));
            Need(path.StartsWith(Path.TrimEndingDirectorySeparator(root)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase),"runtime input escapes relocated payload");
            Need(Hash(File.ReadAllBytes(path)).Equals(pin.GetProperty("Sha256").GetString(),StringComparison.OrdinalIgnoreCase),"payload input hash differs");return path;
        }
        var paths=new Dictionary<string,string>();
        foreach(string name in new[]{"Game","Module","Seed","SeedJson","Helper","Resources"})paths.Add(name,Resolve(d.GetProperty(name)));
        foreach(var row in d.GetProperty("Cups").EnumerateObject())paths.Add("Cup:"+row.Name,Resolve(row.Value));
        var annual=d.GetProperty("Annual");
        foreach(string name in new[]{"ReferenceData","CountryRegistry","FirstDraw","InitialDomesticResults"})paths.Add("Annual:"+name,Resolve(annual.GetProperty(name)));
        foreach(string name in new[]{"Rates","Approval","RuntimeProof"})paths.Add("ModernMoney:"+name,Resolve(d.GetProperty("ModernMoney").GetProperty(name)));
        Need(paths.Count==16,"exact runtime closure");
        Need(Hash(File.ReadAllBytes(paths["Helper"]))==Hash(File.ReadAllBytes(typeof(UefaPrivateProgram).Assembly.Location)),"checker loaded another controller");
        Need(Hash(File.ReadAllBytes(paths["Game"])).Equals(UefaPrivateProcessOwner.GameSha256,StringComparison.OrdinalIgnoreCase),"wrong game image");
        var game=new UefaPrivatePeImage(File.ReadAllBytes(paths["Game"]),false);var native=new UefaPrivatePeImage(File.ReadAllBytes(paths["Module"]),true);
        Need(game.PreferredBase==0x400000&&game.ImageSize==0x1804000,"supported game PE layout");
        foreach(string name in new[]{"fm08_uefa_private_install","fm08_uefa_private_capture","fm08_uefa_private_transport","fm08_uefa_runtime_restore","fm08_uefa_private_load_begin","fm08_uefa_private_load_open","fm08_uefa_private_load_end","fm08_uefa_private_load_control"}){_=native.ExportRva(name);checks++;}
        byte[] reference=File.ReadAllBytes(paths["Annual:ReferenceData"]);var access=UefaAccessList.Parse(Encoding.UTF8.GetString(reference));_=UefaCoefficientPolicy.LoadPinned(reference);
        Need(access.SourceRecordSha256==UefaSeasonAccessPlanner.ReviewedByeAccessRecordSha256,"access policy differs");
        Need(Hash(File.ReadAllBytes(paths["Annual:CountryRegistry"])).Equals(UefaAnnualInputSnapshot.ReviewedRegistrySha256,StringComparison.OrdinalIgnoreCase),"reviewed53-association registry");
        byte[] drawBytes=File.ReadAllBytes(paths["Annual:FirstDraw"]),domBytes=File.ReadAllBytes(paths["Annual:InitialDomesticResults"]);
        var draw=new UefaFirstDrawCoefficients(drawBytes,Hash(drawBytes));var domestic=new UefaInitialDomesticResults(domBytes,Hash(domBytes));
        UefaSourceEraBinding.RequirePair(draw.EraBinding,domestic.EraBinding,annual.GetProperty("SourceEraDatabaseSha256").GetString());checks++;
        UefaSourceEraBinding.RequireBootstrap(File.ReadAllBytes(paths["SeedJson"]),draw,domestic);checks++;
        Need(draw.EraBinding is not null&&domestic.SuperCupInitialInput().Length==72,"source-era reader and SuperCup ABI");
        var bundle=d.GetProperty("InitialSeasonBundle");
        var mappings=bundle.GetProperty("NativeSeasonMappings").EnumerateObject().ToArray();
        Need(bundle.GetProperty("Schema").GetInt32()==2&&mappings.Length==2
            &&mappings.Select(p=>new KeyValuePair<string,string>(p.Name,p.Value.GetString()!)).OrderBy(p=>p.Key).SequenceEqual(draw.EraBinding!.NativeSeasonMappings.OrderBy(p=>p.Key)),"deployment initial season declarations differ from actual source-era inputs");
        Need(bundle.GetProperty("EarlierMatches").GetString()=="ENGINE_SIMULATION_REQUIRED_NOT_PROVED_BY_INPUT_CHECKS","input verification cannot claim earlier games simulated");
        var holders=annual.GetProperty("InitialHolderTeams").EnumerateObject().ToDictionary(p=>int.Parse(p.Name),p=>p.Value.GetInt32());
        var actual=domestic.ReadInitialTitleholders(2007,new Dictionary<int,int>());
        Need(holders.Count==3&&actual.All(h=>holders[h.CompetitionUid]==h.TeamUid),"source-era initial holders differ from package");
        var cups=new[]{1301394,1301396,99000001}.ToDictionary(u=>u,u=>paths["Cup:"+u]);
        var seed=new UefaPrivateSeedState(paths["SeedJson"],cups,File.ReadAllBytes(paths["Seed"]));
        var world=new UefaWorldKey(1,0,2007,0,draw.EraBinding!.SourceDatabaseSha256,new[]{1301394,1301396,99000001});var state=seed.Create(world);
        Need(state.Draws.Fixtures.Length==396&&state.Seeding.Seated.Length==108,"technical graph dimensions");
        var money=d.GetProperty("ModernMoney");
        var policy=UefaModernFinancePolicy.Read(File.ReadAllBytes(paths["ModernMoney:Rates"]),File.ReadAllBytes(paths["ModernMoney:Approval"]),money.GetProperty("Rates").GetProperty("Sha256").GetString()!,money.GetProperty("Approval").GetProperty("Sha256").GetString()!);checks++;
        using var proof=JsonDocument.Parse(File.ReadAllBytes(paths["ModernMoney:RuntimeProof"]));var p=proof.RootElement;
        Need(p.GetProperty("Status").GetString()=="PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM"&&p.GetProperty("NativeDispatch").GetString()=="PASS"&&p.GetProperty("ManagedMoneySaveLoad").GetString()=="PASS","owned runtime proof status");
        foreach(var item in new[]{("ControllerSha256","Helper"),("NativeDllSha256","Module"),("RatesSha256","ModernMoney:Rates"),("ApprovalSha256","ModernMoney:Approval")})Need(p.GetProperty(item.Item1).GetString()==Hash(File.ReadAllBytes(paths[item.Item2])),"owned proof/payload pair differs");
        Need(!File.Exists(Path.Combine(root,"FmLauncher.exe"))&&!File.Exists(Path.Combine(root,"UefaLauncherPackage.json")),"input bundle must not expose active launcher entry");
        string result=JsonSerializer.Serialize(new{Status="PASS_RELOCATABLE_SOURCE_ERA_RUNTIME_INPUTS_WITH_REAL_CONTROLLER_NOT_SI_OR_FM",Checks=checks,RuntimeInputs=paths.Count,Fixtures=396,TechnicalClubs=108,ControllerSha256=Hash(File.ReadAllBytes(paths["Helper"])),NativeSha256=Hash(File.ReadAllBytes(paths["Module"])),PolicySha256=policy.Sha256,SourceEra=draw.EraBinding,SourcePathsUsed=false,NativeDllLoaded=false,GameStarted=false,ProcessMemoryAccess=false,FinalDatabaseIdentity=false,FullGameAssets=false});
        using(var stream=new FileStream(args[1],FileMode.CreateNew))stream.Write(Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception error){Console.Error.WriteLine(error.GetBaseException());return 1;}}
}
