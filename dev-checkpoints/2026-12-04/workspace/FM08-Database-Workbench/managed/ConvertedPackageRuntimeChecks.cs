using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class ConvertedPackageRuntimeChecks
{
    static string Hash(string path)=>Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path))).ToLowerInvariant();
    static int Main(string[] args){try{
        string root=Path.GetFullPath(args[0]);int checks=0,negative=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        void Refuse(Action action){try{action();}catch(InvalidDataException){negative++;return;}throw new InvalidDataException("Invalid deployment accepted");}
        var original=JsonNode.Parse(File.ReadAllBytes(Path.Combine(root,"uefa-deployment.json")))!;
        var binding=JsonNode.Parse(File.ReadAllBytes(Path.Combine(root,"binding","BINDING.json")))!;
        void Validate(JsonNode d){
            Need(d["Schema"]!.GetValue<int>()==3&&d["Status"]!.GetValue<string>()=="PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE","schema3 prepared test only");
            Need(d["DatabaseSourceSha256"]!.GetValue<string>()==binding["DatabaseSourceSha256"]!.GetValue<string>(),"final world identity");
            string Resolve(JsonNode p){
                string rel=p["Path"]!.GetValue<string>(),path=Path.GetFullPath(Path.Combine(root,rel));
                Need(!Path.IsPathFullyQualified(rel)&&path.StartsWith(root+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase),"contained relative input");
                Need(Hash(path).Equals(p["Sha256"]!.GetValue<string>(),StringComparison.OrdinalIgnoreCase),"exact input hash");return path;
            }
            foreach(string role in new[]{"Game","Helper","Module","Resources","Seed","SeedJson"})_=Resolve(d[role]!);
            foreach(var cup in d["Cups"]!.AsObject())_=Resolve(cup.Value!);
            var annual=d["Annual"]!;
            foreach(string role in new[]{"ReferenceData","CountryRegistry","FirstDraw","InitialDomesticResults"})_=Resolve(annual[role]!);
            foreach(string role in new[]{"Rates","Approval","RuntimeProof"})_=Resolve(d["ModernMoney"]![role]!);
            var draw=new UefaFirstDrawCoefficients(File.ReadAllBytes(Resolve(annual["FirstDraw"]!)),annual["FirstDraw"]!["Sha256"]!.GetValue<string>());
            var domestic=new UefaInitialDomesticResults(File.ReadAllBytes(Resolve(annual["InitialDomesticResults"]!)),annual["InitialDomesticResults"]!["Sha256"]!.GetValue<string>());
            UefaSourceEraBinding.RequirePair(draw.EraBinding,domestic.EraBinding,annual["SourceEraDatabaseSha256"]!.GetValue<string>());checks++;
            UefaSourceEraBinding.RequireBootstrap(File.ReadAllBytes(Resolve(d["SeedJson"]!)),draw,domestic);checks++;
            var money=d["ModernMoney"]!;
            _=UefaModernFinancePolicy.Read(File.ReadAllBytes(Resolve(money["Rates"]!)),File.ReadAllBytes(Resolve(money["Approval"]!)),money["Rates"]!["Sha256"]!.GetValue<string>(),money["Approval"]!["Sha256"]!.GetValue<string>());checks++;
            var proof=JsonNode.Parse(File.ReadAllBytes(Resolve(money["RuntimeProof"]!)))!;
            Need(proof["Status"]!.GetValue<string>()=="PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM"&&proof["NativeDispatch"]!.GetValue<string>()=="PASS"&&proof["ManagedMoneySaveLoad"]!.GetValue<string>()=="PASS","actual owned pair proof");
            foreach(var pair in new[]{("ControllerSha256",d["Helper"]!),("NativeDllSha256",d["Module"]!),("RatesSha256",money["Rates"]!),("ApprovalSha256",money["Approval"]!)})
                Need(proof[pair.Item1]!.GetValue<string>()==Hash(Resolve(pair.Item2)),"compiled runtime/policy pair");
            Need(Hash(typeof(LauncherConfiguration).Assembly.Location)==Hash(Resolve(d["Helper"]!)),"actual assembly self hash");
        }
        Validate(original);int positive=checks;
        var wrongWorld=original.DeepClone();wrongWorld["DatabaseSourceSha256"]=binding["AnnualSourceEraDatabaseSha256"]!.GetValue<string>();Refuse(()=>Validate(wrongWorld));
        var wrongEra=original.DeepClone();wrongEra["Annual"]!["SourceEraDatabaseSha256"]=binding["DatabaseSourceSha256"]!.GetValue<string>();Refuse(()=>Validate(wrongEra));
        var wrongModule=original.DeepClone();wrongModule["Module"]!["Sha256"]=new string('0',64);Refuse(()=>Validate(wrongModule));
        var escaping=original.DeepClone();escaping["Helper"]!["Path"]="../FmLauncher.dll";Refuse(()=>Validate(escaping));
        var candidate=original.DeepClone();candidate["Status"]="SOURCE_ERA_INPUT_BUNDLE_NOT_SI_OR_LAUNCHER_ADMITTED";Refuse(()=>Validate(candidate));
        string result=JsonSerializer.Serialize(new{Status="PASS_PREPARED_PACKAGE_RUNTIME_SELF_PAIR_SOURCE_WORLD_AND_FIVE_REFUSALS_NOT_FM",PositiveChecks=positive,NegativeCases=negative,GameStarted=false,NativeDllLoaded=false,ProcessMemoryAccess=false});
        using(var stream=new FileStream(args[1],FileMode.CreateNew))stream.Write(System.Text.Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
