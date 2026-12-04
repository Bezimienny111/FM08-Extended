using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class SourceEraSeedChecks
{
    static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b));
    static byte[] Encode(JsonNode n)=>Encoding.UTF8.GetBytes(n.ToJsonString());
    static int Main(string[] args){try{
        if(args.Length!=4)throw new ArgumentException("seed-dir,input-dir,reviewed-template-profile,output");
        int checks=0,negative=0;
        void Need(bool ok,string reason){if(!ok)throw new Exception(reason);checks++;}
        void Reject(Action action,string reason){try{action();}catch(Exception e) when(e is InvalidDataException or JsonException or InvalidOperationException or KeyNotFoundException){checks++;negative++;return;}throw new Exception("Accepted "+reason);}
        byte[] seed=File.ReadAllBytes(Path.Combine(args[0],"runtime-seed.json")),native=File.ReadAllBytes(Path.Combine(args[0],"runtime-seed.bin"));
        byte[] drawBytes=File.ReadAllBytes(Path.Combine(args[1],"FirstDraw.json")),domBytes=File.ReadAllBytes(Path.Combine(args[1],"InitialDomesticResults.json"));
        var draw=new UefaFirstDrawCoefficients(drawBytes,Hash(drawBytes));var domestic=new UefaInitialDomesticResults(domBytes,Hash(domBytes));
        UefaSourceEraBinding.RequireBootstrap(seed,draw,domestic);Need(true,"source-era bootstrap pair accepted");
        using var profile=JsonDocument.Parse(File.ReadAllBytes(args[2]));var artifacts=profile.RootElement.GetProperty("active_artifacts");
        string Artifact(string role){var row=artifacts.GetProperty(role);string path=row.GetProperty("source_path").GetString()!;Need(Hash(File.ReadAllBytes(path)).Equals(row.GetProperty("sha256").GetString(),StringComparison.OrdinalIgnoreCase),"template artifact pin changed");return path;}
        var cups=new[]{1301394,1301396,99000001}.ToDictionary(u=>u,u=>Artifact("Cup:"+u));
        var baseline=new UefaPrivateSeedState(Path.Combine(args[0],"runtime-seed.json"),cups,native);
        var world=new UefaWorldKey(1,0,2007,0,draw.EraBinding!.SourceDatabaseSha256,new[]{1301394,1301396,99000001});
        var state=baseline.Create(world);
        Need(state.Runs.Stages.Length==3&&state.Draws.PairTables.Length==3&&state.Draws.Fixtures.Length==396,"full graph dimensions");
        Need(state.Draws.Fixtures.All(f=>f.Result is null)&&state.Accounting.AppliedEvents.Length==0,"bootstrap cannot invent results or money");
        var snapshot=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),baseline.Season,1,new string('a',64),new string('b',64));
        var restored=UefaDomainCodec.Decode(snapshot,world);
        Need(JsonSerializer.SerializeToUtf8Bytes(state).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(restored)),"complete managed graph roundtrip differs");
        using(var doc=JsonDocument.Parse(seed)){
            int index=0;
            foreach(var cup in doc.RootElement.GetProperty("Cups").EnumerateArray()){
                int at=12+index++*(12+36*76);Need(BitConverter.ToInt32(native,at)==cup.GetProperty("CompetitionUid").GetInt32(),"native cup identity");
                var rows=cup.GetProperty("RankingRows").EnumerateArray().ToArray();
                for(int i=0;i<36;i++){
                    int start=at+12+i*76;var row=rows[i];
                    Need(BitConverter.ToInt32(native,start)==row.GetProperty("TeamUid").GetInt32()&&BitConverter.ToInt32(native,start+36)==row.GetProperty("CoefficientX1000").GetInt32(),"native uid/coefficient exact");
                    Need(Enumerable.Range(1,7).All(k=>BitConverter.ToInt32(native,start+k*4)==0)&&BitConverter.ToInt32(native,start+32)==-1,"no invented match stats or card totals");
                }
            }
        }
        byte[] legacySeed=File.ReadAllBytes(Artifact("SeedJson"));
        byte[] oldDraw=File.ReadAllBytes(Artifact("Annual:FirstDraw")),oldDom=File.ReadAllBytes(Artifact("Annual:InitialDomesticResults"));
        var legacyDraw=new UefaFirstDrawCoefficients(oldDraw,Hash(oldDraw));var legacyDom=new UefaInitialDomesticResults(oldDom,Hash(oldDom));
        UefaSourceEraBinding.RequireBootstrap(legacySeed,legacyDraw,legacyDom);Need(true,"legacy technical seed retains original semantics");
        Reject(()=>UefaSourceEraBinding.RequireBootstrap(seed,legacyDraw,legacyDom),"new bootstrap on legacy inputs");
        Reject(()=>UefaSourceEraBinding.RequireBootstrap(legacySeed,draw,domestic),"legacy bootstrap on new inputs");
        void RejectSeed(Action<JsonObject> change,string why){var root=JsonNode.Parse(seed)!.AsObject();change(root);Reject(()=>UefaSourceEraBinding.RequireBootstrap(Encode(root),draw,domestic),why);}
        RejectSeed(r=>r.Remove("SourceEra"),"missing source binding");
        RejectSeed(r=>r["SourceEra"]!["SourceDatabaseSha256"]=new string('0',64),"different original database");
        RejectSeed(r=>r["SourceEra"]!["NativeSeasonMappings"]!["2006"]="1900/01","different season mapping");
        RejectSeed(r=>r["TechnicalBootstrap"]!["NativeSeason"]=2008,"undeclared native season");
        RejectSeed(r=>r["TechnicalBootstrap"]!["SourceSeason"]="1900/01","wrong source label");
        RejectSeed(r=>r["TechnicalBootstrap"]!["SportingSelection"]=true,"technical seed mistaken for sporting plan");
        RejectSeed(r=>r["TechnicalBootstrap"]!["Unknown"]=true,"unknown technical selection field");
        RejectSeed(r=>r["Cups"]![0]!["RankingRows"]![0]!["CoefficientX1000"]=1,"coefficient drift");
        RejectSeed(r=>r["Cups"]![0]!["RankingRows"]![0]!["TeamUid"]=2147483000,"different row identity");
        RejectSeed(r=>r["Cups"]![0]!["SlotTeamUids"]![0]=2147483000,"club outside source draw");
        RejectSeed(r=>r["Cups"]![0]!["SlotTeamUids"]![0]=r["Cups"]![0]!["SlotTeamUids"]![1]!.GetValue<int>(),"duplicate club");
        var broken=native.ToArray();broken[^1]=1;
        Reject(()=>new UefaPrivateSeedState(Path.Combine(args[0],"runtime-seed.json"),cups,broken),"native row corruption");
        Reject(()=>new UefaPrivateSeedState(Path.Combine(args[0],"runtime-seed.json"),cups,native[..^4]),"truncated native ABI");
        string result=JsonSerializer.Serialize(new{Status="PASS_SOURCE_ERA_BOOTSTRAP_ACTUAL_108_CLUB_396_FIXTURE_GRAPH_BINDINGS_AND_ROUNDTRIP_NOT_FM",Checks=checks,NegativeCases=negative,NativeBytes=native.Length,Fixtures=396,Clubs=108,SourceFilesWritten=0,GameStarted=false,ProcessMemoryAccess=false});
        using(var file=new FileStream(args[3],FileMode.CreateNew))file.Write(Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception error){Console.Error.WriteLine(error.GetBaseException());return 1;}}
}
