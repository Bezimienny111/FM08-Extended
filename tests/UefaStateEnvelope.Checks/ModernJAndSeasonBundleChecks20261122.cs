using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Security.Cryptography;
using FmLauncher;
internal static class ModernJAndSeasonBundleChecks20261122
{
    static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    static void Need(bool value,string label){if(!value)throw new Exception(label);}
    public static int Main(string[] args)
    {
        using var md=JsonDocument.Parse(File.ReadAllBytes(args[1]));var m=md.RootElement;
        var stored=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,m.GetProperty("RulesSha256").GetString()!);
        var world=UefaDomainCodec.ReadStoredWorld(stored);var state=UefaDomainCodec.Decode(stored,world);
        var native=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        var annual=native.Full.Annual??throw new InvalidDataException("J qualifying book missing");
        Need(native.Season==2007&&native.Full.Annual!.State.Season==2008&&native.Epoch==2&&native.Watermark==973,"authenticated J identity");
        Need(native.Finance.Bytes.SequenceEqual(File.ReadAllBytes(Path.Combine(args[3],"finance.bin")))
            &&annual.Bytes.SequenceEqual(File.ReadAllBytes(Path.Combine(args[3],"qualifying.bin"))),"J entire finance and qualifiers unchanged");
        Need(native.Finance.Years.Single().Credits==502&&native.Finance.Years.Single().Events==513,"all old financial receipts preserved");
        byte[] bundle=File.ReadAllBytes(args[2]);var source=new UefaFirstDrawCoefficients(bundle,Hash(bundle));
        using var bd=JsonDocument.Parse(bundle);int rows=0;
        foreach(var season in bd.RootElement.GetProperty("Seasons").EnumerateArray()){
            int year=season.GetProperty("NativeSeason").GetInt32();var data=season.GetProperty("Data");
            Need(data.GetProperty("SourceSeason").GetString()==(year==2006?"2025/26":"2026/27"),"explicit season binding");
            var expected=data.GetProperty("Rows").EnumerateArray().ToArray();
            foreach(var chunk in expected.Chunk(512)){
                var ownedBefore=chunk.Select(r=>new UefaQualifyingClubMetadata(r.GetProperty("TeamUid").GetInt32(),r.GetProperty("NationUid").GetInt32(),0,new long[5])).ToArray();
                var actual=source.Apply(year,ownedBefore).Rows;
                for(int i=0;i<chunk.Length;i++)Need(actual[i].CoefficientMilli==chunk[i].GetProperty("EffectiveTotalMilli").GetInt64()
                    &&actual[i].RecentSeasonMilli.SequenceEqual(chunk[i].GetProperty("OwnRecentNewest5Milli").EnumerateArray().Select(n=>n.GetInt64())),"exact row/date source application");
                Need(ownedBefore.All(r=>r.CoefficientMilli==0&&r.RecentSeasonMilli.All(v=>v==0)),"owned before-input unchanged");rows+=chunk.Length;
            }
        }
        bool refused=false;try{source.Apply(2008,new[]{new UefaQualifyingClubMetadata(679,765,0,new long[5])});}catch(InvalidDataException){refused=true;}
        Need(refused,"future annual year cannot reuse either initial external source");
        int domesticCountries=0;string? domesticHash=null;
        if(args.Length==6){
            byte[] domesticBytes=File.ReadAllBytes(args[5]);domesticHash=Hash(domesticBytes);
            var domestic=new UefaInitialDomesticResults(domesticBytes,domesticHash);
            var ds=JsonSerializer.Deserialize<UefaInitialDomesticResults.Dataset>(domesticBytes)!;
            Need(ds.Seasons.Select(s=>s.NativeSeason).SequenceEqual(new[]{2006,2007}),"explicit ordered domestic seasons");
            foreach(var s in ds.Seasons){
                Need(s.CompetitionSeason==(s.NativeSeason==2006?"2025/26":"2026/27")&&s.Countries.Length==53
                    &&s.ExplicitFallbacks.Length==0,"complete date-bound53 domestic source");
                Need(domestic.FrozenEvidence(s.NativeSeason).DatasetBytes.SequenceEqual(domesticBytes),"exact frozen domestic bytes");
                domesticCountries+=s.Countries.Length;
            }
            var legacy=new System.Collections.Generic.Dictionary<int,int>{{1301394,868},{1301396,603},{99000001,642}};
            var earlier=domestic.ReadInitialTitleholders(2006,legacy);
            Need(earlier.Select(h=>h.TeamUid).SequenceEqual(new[]{868,728,630})&&earlier.All(h=>h.Season==2005),"earlier holders use own sourced season, not future legacy triple");
            var later=domestic.ReadInitialTitleholders(2007,new System.Collections.Generic.Dictionary<int,int>());
            Need(later.Select(h=>h.TeamUid).SequenceEqual(new[]{868,603,642})&&later.All(h=>h.Season==2006),"later holders have their own explicit source without any legacy fallback");
            bool noReuse=false;try{_=domestic.FrozenEvidence(2008);}catch(InvalidDataException){noReuse=true;}
            Need(noReuse,"future annual source refuses initial domestic reuse");
        }
        var result=new{Status="PASS_CURRENT_CONTROLLER_AUTHENTICATED_J_AND_ACTUAL_SCHEMA2_BUNDLE_NOT_FM",SaveSha256=Hash(File.ReadAllBytes(args[0])),BundleSha256=Hash(bundle),BundleBytes=bundle.Length,ExactRows=rows,Native2006="2025/26",Native2007="2026/27",JFinanceQualifiersExact=true,OldCredits=502,FutureAnnualSourceRefused=true,NativeHistoryWrites=false,DomesticCountryRows=domesticCountries,DomesticSha256=domesticHash,EarlierSimulationRuntimeProved=false};
        Directory.CreateDirectory(args[4]);string json=JsonSerializer.Serialize(result);File.WriteAllText(Path.Combine(args[4],"RESULT.json"),json);Console.WriteLine(json);return 0;
    }
}
