using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class SourceEraReaderChecks
{
    static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    static UefaFirstDrawCoefficients Draw(byte[] b)=>new(b,Hash(b));
    static UefaInitialDomesticResults Domestic(byte[] b)=>new(b,Hash(b));
    static byte[] Encode(JsonNode value)=>Encoding.UTF8.GetBytes(value.ToJsonString());
    static int Main(string[] args){try{
        if(args.Length!=5)throw new ArgumentException("candidate-dir,legacy-domestic,legacy-draw,synthetic-dir,output");
        int checks=0,actualRows=0,negative=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        void Reject(Action action,string why){try{action();}catch(Exception error) when(error is InvalidDataException or JsonException){checks++;negative++;return;}throw new Exception("Accepted "+why);}
        byte[] dom=File.ReadAllBytes(Path.Combine(args[0],"InitialDomesticResults.json")),draw=File.ReadAllBytes(Path.Combine(args[0],"FirstDraw.json"));
        var d=Domestic(dom);var f=Draw(draw);string source=f.EraBinding!.SourceDatabaseSha256;
        UefaSourceEraBinding.RequirePair(f.EraBinding,d.EraBinding,source);Need(true,"source-paired real candidate accepted");
        byte[] legacyDom=File.ReadAllBytes(args[1]),legacyDraw=File.ReadAllBytes(args[2]);var ld=Domestic(legacyDom);var lf=Draw(legacyDraw);
        UefaSourceEraBinding.RequirePair(lf.EraBinding,ld.EraBinding,null);Need(true,"legacy pair without source-era declaration unchanged");
        byte[] wire=d.SuperCupInitialInput(),oldWire=ld.SuperCupInitialInput();
        Need(wire.Length==72&&BitConverter.ToUInt32(wire)==1&&BitConverter.ToUInt32(wire,4)==72&&BitConverter.ToUInt32(wire,8)==2,"native ABI stays1/72/two rows");
        Need(wire.AsSpan(48).SequenceEqual(oldWire.AsSpan(48)),"actual holders and native years unchanged");
        Need(wire.AsSpan(16,32).SequenceEqual(SHA256.HashData(dom)),"new source hash carried to SuperCup wire");
        using(var actual=JsonDocument.Parse(draw))foreach(var season in actual.RootElement.GetProperty("Seasons").EnumerateArray()){
            int year=season.GetProperty("NativeSeason").GetInt32();
            foreach(var rows in season.GetProperty("Data").GetProperty("Rows").EnumerateArray().ToArray().Chunk(512)){
                var native=rows.Select(r=>new UefaQualifyingClubMetadata(r.GetProperty("TeamUid").GetInt32(),r.GetProperty("NationUid").GetInt32(),777,new long[]{333,222,111}){NativeCoefficientPoints=7.25f}).ToArray();
                byte[] before=JsonSerializer.SerializeToUtf8Bytes(native);var applied=f.Apply(year,native);
                for(int i=0;i<rows.Length;i++)Need(applied.Rows[i].CoefficientMilli==rows[i].GetProperty("EffectiveTotalMilli").GetInt64()
                    &&applied.Rows[i].RecentSeasonMilli.SequenceEqual(rows[i].GetProperty("OwnRecentNewest5Milli").EnumerateArray().Select(v=>v.GetInt64()))
                    &&applied.Rows[i].NativeCoefficientPoints==7.25f,"exact actual source rows and native FLOAT provenance");
                Need(before.AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(native)),"before metadata mutated");actualRows+=rows.Length;
                var evidence=applied.Evidence.Deserialize<UefaFirstDrawCoefficients.Evidence>()!;
                var restored=Draw(evidence.DatasetBytes).Apply(year,evidence.NativeBefore).Rows;
                Need(JsonSerializer.SerializeToUtf8Bytes(restored).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(applied.Rows)),"frozen new-format source replay changed metadata");
                var extra=new Dictionary<string,JsonElement>{{UefaFirstDrawCoefficients.Key,applied.Evidence},{UefaInitialDomesticResults.Key,JsonSerializer.SerializeToElement(d.FrozenEvidence(year))}};
                UefaSourceEraBinding.ValidateFrozenPair(extra);Need(true,"both frozen source-era records agree");
            }
        }
        Need(actualRows==2509,"all305+2204actual rows tested");
        var synthetic=Draw(File.ReadAllBytes(Path.Combine(args[3],"FirstDraw.json")));
        var syntheticD=Domestic(File.ReadAllBytes(Path.Combine(args[3],"InitialDomesticResults.json")));
        var sample=new[]{new UefaQualifyingClubMetadata(1001,1,10,new long[]{1,2,3})};
        Need(synthetic.EraBinding!.Expected(2006)=="2006/07"&&synthetic.EraBinding.Expected(2007)=="2007/08","synthetic historic era remains explicit");
        Need(synthetic.Apply(2006,sample).Rows.Single().CoefficientMilli==21001&&synthetic.Apply(2007,sample).Rows.Single().CoefficientMilli==21001,"historic two-season application works");
        Need(syntheticD.ReadInitialTitleholders(2006,new Dictionary<int,int>()).All(h=>h.Season==2005),"holder native year follows calendar,not source label year");
        Need(syntheticD.SuperCupInitialInput().Length==72,"historic binding produces same native wire ABI");
        var detached=synthetic.EraBinding!;detached.NativeSeasonMappings["2006"]="1900/01";
        Need(synthetic.EraBinding!.Expected(2006)=="2006/07","caller cannot mutate held binding");
        var currentLegacy=JsonNode.Parse(legacyDraw)!["Seasons"]!.AsArray().Single(s=>s!["NativeSeason"]!.GetValue<int>()==2007)!["Data"]!;
        var legacyOne=Draw(Encode(currentLegacy));Need(legacyOne.EraBinding is null,"legacy schema1 preserved");
        var firstLegacyUid=currentLegacy["Rows"]![0]!["TeamUid"]!.GetValue<int>();var firstLegacyNation=currentLegacy["Rows"]![0]!["NationUid"]!.GetValue<int>();
        Need(legacyOne.Apply(2008,new[]{new UefaQualifyingClubMetadata(firstLegacyUid,firstLegacyNation,0,new long[5])}).Rows.Length==1,"legacy schema1 dated companion meaning unchanged");
        Reject(()=>UefaSourceEraBinding.RequirePair(f.EraBinding,d.EraBinding,null),"missing deployment source binding");
        Reject(()=>UefaSourceEraBinding.RequirePair(f.EraBinding,d.EraBinding,new string('0',64)),"wrong deployment source hash");
        Reject(()=>UefaSourceEraBinding.RequirePair(f.EraBinding,ld.EraBinding,source),"mixed legacy/domestic source era");
        Reject(()=>UefaSourceEraBinding.RequirePair(lf.EraBinding,ld.EraBinding,source),"legacy pair with source-era declaration");
        Reject(()=>UefaSourceEraBinding.RequirePair(f.EraBinding,syntheticD.EraBinding,source),"mixed source hash/season map");
        Reject(()=>f.Apply(2008,sample),"future initial-source reuse");
        Reject(()=>Draw(draw).Apply(2006,new[]{sample[0] with{TeamUid=2147483000}}),"unmapped source team");
        Reject(()=>new UefaFirstDrawCoefficients(draw,new string('0',64)),"incorrect first-draw file hash");
        Reject(()=>new UefaInitialDomesticResults(dom,new string('0',64)),"incorrect domestic file hash");
        Reject(()=>Draw(new byte[4000001]),"larger source limit");
        void RejectDraw(Action<JsonObject> change,string why){var root=JsonNode.Parse(draw)!.AsObject();change(root);Reject(()=>Draw(Encode(root)),why);}
        void RejectDomestic(Action<JsonObject> change,string why){var root=JsonNode.Parse(dom)!.AsObject();change(root);Reject(()=>Domestic(Encode(root)).SuperCupInitialInput(),why);}
        RejectDraw(r=>r.Remove("SourceEra"),"unbound schema3");
        RejectDraw(r=>r["SourceEra"]!["Policy"]="UNKNOWN","unknown policy");
        RejectDraw(r=>r["SourceEra"]!["Schema"]=2,"unknown policy schema");
        RejectDraw(r=>r["SourceEra"]!["SourceDatabaseSha256"]="bad","bad database hash");
        RejectDraw(r=>r["SourceEra"]!["extra"]="guess","unknown binding field");
        RejectDraw(r=>r["SourceEra"]!["NativeSeasonMappings"]!.AsObject().Remove("2006"),"missing native season");
        RejectDraw(r=>r["SourceEra"]!["NativeSeasonMappings"]!["2008"]="2027/28","extra native year");
        RejectDraw(r=>r["SourceEra"]!["NativeSeasonMappings"]!["2006"]="2027/28","swapped source season");
        RejectDraw(r=>r["SourceEra"]!["NativeSeasonMappings"]!["2006"]="2025/27","noncanonical label");
        RejectDraw(r=>r["SourceEra"]!["NativeSeasonMappings"]!["2006"]=2006,"nonstring label");
        RejectDraw(r=>r["Seasons"]!.AsArray().RemoveAt(0),"missing draw season");
        RejectDraw(r=>r["Seasons"]![0]!["Data"]!["SourceSeason"]="1901/02","draw label mismatch");
        RejectDraw(r=>r["Seasons"]![0]!["Data"]!["Rows"]![0]!["EffectiveTotalMilli"]=1,"changed coefficient equation");
        RejectDraw(r=>r["Schema"]=2,"legacy draw cannot opt in implicitly");
        RejectDomestic(r=>r.Remove("SourceEra"),"unbound domestic schema2");
        RejectDomestic(r=>r["Schema"]=1,"legacy domestic cannot opt in implicitly");
        RejectDomestic(r=>r["Seasons"]!.AsArray().RemoveAt(0),"missing domestic season");
        RejectDomestic(r=>r["Seasons"]![0]!["CompetitionSeason"]="1901/02","domestic label mismatch");
        RejectDomestic(r=>r["Seasons"]![0]!["Titleholders"]=null,"new source cannot inherit legacy holders");
        RejectDomestic(r=>r["Seasons"]![0]!["Countries"]!.AsArray().RemoveAt(0),"new source missing country");
        // Duplicate map fields must not be hidden by dictionary deserialization.
        string duplicated=Encoding.UTF8.GetString(draw).Replace("\"2006\":\"2025/26\"","\"2006\":\"2025/26\",\"2006\":\"2025/26\"");
        Need(duplicated!=Encoding.UTF8.GetString(draw),"duplicate-key test mutation applied");Reject(()=>Draw(Encoding.UTF8.GetBytes(duplicated)),"duplicate season key");
        var appliedSynthetic=synthetic.Apply(2006,sample);
        var frozenSynthetic=new Dictionary<string,JsonElement>{{UefaFirstDrawCoefficients.Key,appliedSynthetic.Evidence},{UefaInitialDomesticResults.Key,JsonSerializer.SerializeToElement(syntheticD.FrozenEvidence(2006))}};
        UefaSourceEraBinding.ValidateFrozenPair(frozenSynthetic);Need(true,"synthetic historical frozen pair validates");
        var missing=new Dictionary<string,JsonElement>(frozenSynthetic);missing.Remove(UefaInitialDomesticResults.Key);Reject(()=>UefaSourceEraBinding.ValidateFrozenPair(missing),"frozen half-pair");
        var mixed=new Dictionary<string,JsonElement>(frozenSynthetic);mixed[UefaInitialDomesticResults.Key]=JsonSerializer.SerializeToElement(d.FrozenEvidence(2006));Reject(()=>UefaSourceEraBinding.ValidateFrozenPair(mixed),"frozen mismatched sources");
        var corrupt=JsonNode.Parse(appliedSynthetic.Evidence.GetRawText())!.AsObject();corrupt["DatasetSha256"]=new string('0',64);
        mixed=new(frozenSynthetic);mixed[UefaFirstDrawCoefficients.Key]=JsonSerializer.SerializeToElement(corrupt);Reject(()=>UefaSourceEraBinding.ValidateFrozenPair(mixed),"frozen changed bytes/hash");
        UefaSourceEraBinding.ValidateFrozenPair(null);Need(true,"no external source evidence retains old semantics");
        string output=JsonSerializer.Serialize(new{Status="PASS_PRIVATE_SOURCE_ERA_READERS_LEGACY_FORMATS_FROZEN_PAIR_AND_ACTUAL_INPUTS_NOT_FM",Checks=checks,NegativeCases=negative,ActualDrawRows=actualRows,
            ActualCountrySeasons=106,SyntheticHistoricMappings="2006->2006/07;2007->2007/08",SuperCupAbiUnchanged=true,LegacySchema1And2=true,ExistingSourcesUnchanged=true,GameStarted=false,ProcessMemoryAccess=false});
        using(var file=new FileStream(args[4],FileMode.CreateNew))file.Write(Encoding.UTF8.GetBytes(output));Console.WriteLine(output);return 0;
    }catch(Exception error){Console.Error.WriteLine(error.GetBaseException());return 1;}}
}
