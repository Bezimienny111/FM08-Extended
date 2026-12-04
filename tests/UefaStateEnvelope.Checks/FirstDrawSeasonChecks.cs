using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Security.Cryptography;
using FmLauncher;

internal static class FirstDrawSeasonChecks
{
    static int Main(string[] args)
    {
        int checks=0;
        void Check(bool ok,string message){if(!ok)throw new Exception(message);checks++;}
        void Reject(Action action){try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Invalid first-draw season accepted");}
        var sources=new[]{new UefaFirstDrawCoefficients.Source("https://example.invalid/owned-clubs",new string('a',64)),new UefaFirstDrawCoefficients.Source("https://example.invalid/owned-nations",new string('b',64))};
        var nations=Enumerable.Range(1,53).Select(n=>new UefaFirstDrawCoefficients.Nation(n,100000,20000)).ToArray();
        UefaFirstDrawCoefficients.Dataset Data(string season,long value)=>new(1,season,sources,
            new[]{new UefaFirstDrawCoefficients.Row(1000,1,value,new[]{value,0L,0L,0L,0L},"RANK_ROW_EXACT_ANNUAL",JsonSerializer.SerializeToElement(new{OwnedSynthetic=true}))},nations);
        var previous=Data("2025/26",100000);var current=Data("2026/27",200000);
        var bundle=new UefaFirstDrawCoefficients.Bundle(2,new[]{new UefaFirstDrawCoefficients.SeasonDataset(2006,previous),new UefaFirstDrawCoefficients.SeasonDataset(2007,current)});
        UefaFirstDrawCoefficients Read(object input){var bytes=JsonSerializer.SerializeToUtf8Bytes(input);return new(bytes,Convert.ToHexString(SHA256.HashData(bytes)));}
        var native=new[]{new UefaQualifyingClubMetadata(1000,1,777,new long[]{333,222,111}){NativeCoefficientPoints=7.25f}};
        string before=JsonSerializer.Serialize(native);var reader=Read(bundle);
        Check(reader.Apply(2006,native).Rows.Single().CoefficientMilli==100000,"2006 must select2025/26");
        Check(reader.Apply(2007,native).Rows.Single().CoefficientMilli==200000,"2007 must select2026/27");
        Check(reader.Apply(2006,native).Rows.Single().RecentSeasonMilli.SequenceEqual(previous.Rows[0].OwnRecentNewest5Milli),"earlier exact recent values");
        Check(reader.Apply(2007,native).Rows.Single().NativeCoefficientPoints==7.25f,"native FLOAT provenance preserved");
        Check(JsonSerializer.Serialize(native)==before,"native before inputs mutated");
        var frozen=reader.Apply(2006,native).Evidence.Deserialize<UefaFirstDrawCoefficients.Evidence>()!;
        Check(new UefaFirstDrawCoefficients(frozen.DatasetBytes,frozen.DatasetSha256).Apply(2006,frozen.NativeBefore).Rows[0].CoefficientMilli==100000,"frozen bundle replay lost selection");
        Reject(()=>reader.Apply(2008,native));
        Reject(()=>Read(bundle with{Seasons=new[]{new UefaFirstDrawCoefficients.SeasonDataset(2006,current)}}));
        Reject(()=>Read(bundle with{Seasons=new[]{new UefaFirstDrawCoefficients.SeasonDataset(2007,previous)}}));
        Reject(()=>Read(bundle with{Seasons=new[]{bundle.Seasons[0],bundle.Seasons[0]}}));
        Reject(()=>Read(bundle with{Seasons=new[]{new UefaFirstDrawCoefficients.SeasonDataset(2008,current)}}));
        Reject(()=>Read(bundle with{Seasons=Array.Empty<UefaFirstDrawCoefficients.SeasonDataset>()}));
        Reject(()=>Read(bundle with{Schema=3}));
        Reject(()=>Read(bundle with{Seasons=new[]{new UefaFirstDrawCoefficients.SeasonDataset(2006,previous with{Nations=nations.Take(52).ToArray()})}}));
        Reject(()=>Read(bundle with{Seasons=new[]{bundle.Seasons[1]}}).Apply(2006,native));
        Reject(()=>reader.Apply(2006,new[]{native[0] with{TeamUid=999}}));
        Reject(()=>reader.Apply(2006,new[]{native[0] with{NationUid=2}}));
        var bytes=JsonSerializer.SerializeToUtf8Bytes(bundle);Reject(()=>new UefaFirstDrawCoefficients(bytes,new string('0',64)));
        Check(Read(current).Apply(2007,native).Rows[0].CoefficientMilli==200000,"existing schema1 no longer reads");
        Check(Read(current).Apply(2008,native).Rows[0].CoefficientMilli==200000,"legacy dated frozen test/career interpretation changed");
        Reject(()=>Read(previous));
        var countries=new[]{new UefaInitialDomesticResults.Country(1,0,new[]{1000},null,null,"owned",new[]{0},true)};
        var holders=new[]{new UefaInitialDomesticResults.Titleholder(1301394,868,new[]{0}),
            new UefaInitialDomesticResults.Titleholder(1301396,728,new[]{0}),new UefaInitialDomesticResults.Titleholder(99000001,630,new[]{1})};
        var domestic=new UefaInitialDomesticResults.Dataset(1,sources.Select(s=>new UefaInitialDomesticResults.Source(s.Url,s.Sha256)).ToArray(),
            new[]{new UefaInitialDomesticResults.Season(2006,"2025/26",countries,Array.Empty<UefaInitialDomesticResults.Fallback>(),holders),
                  new UefaInitialDomesticResults.Season(2007,"2026/27",countries,Array.Empty<UefaInitialDomesticResults.Fallback>())});
        UefaInitialDomesticResults Domestic(UefaInitialDomesticResults.Dataset value){var data=JsonSerializer.SerializeToUtf8Bytes(value);return new(data,Convert.ToHexString(SHA256.HashData(data)));}
        var oldHolders=new System.Collections.Generic.Dictionary<int,int>{{1301394,868},{1301396,603},{99000001,642}};
        var dom=Domestic(domestic);var first=dom.ReadInitialTitleholders(2006,oldHolders);
        Check(first.Single(h=>h.CompetitionUid==1301396).TeamUid==728&&first.Single(h=>h.CompetitionUid==99000001).TeamUid==630,"earlier holders inherited future legacy clubs");
        Check(first.All(h=>h.Season==2005),"native title year did not follow actual competition season");
        Check(dom.ReadInitialTitleholders(2007,oldHolders).Single(h=>h.CompetitionUid==1301396).TeamUid==603,"legacy current holders changed");
        first[0]=first[0] with{TeamUid=999};Check(dom.ReadInitialTitleholders(2006,oldHolders).All(h=>h.TeamUid!=999),"caller mutated frozen holder source");
        var missing=domestic with{Seasons=new[]{domestic.Seasons[0] with{Titleholders=null}}};Reject(()=>Domestic(missing).ReadInitialTitleholders(2006,oldHolders));
        Reject(()=>dom.ReadInitialTitleholders(2005,oldHolders));
        Reject(()=>Domestic(domestic with{Seasons=new[]{domestic.Seasons[0] with{Titleholders=new[]{holders[0],holders[0],holders[2]}}}}));
        Reject(()=>Domestic(domestic with{Seasons=new[]{domestic.Seasons[0] with{Titleholders=holders.Select((h,i)=>i==0?h with{SourceIndexes=new[]{99}}:h).ToArray()}}}));
        Reject(()=>Domestic(domestic with{Seasons=new[]{domestic.Seasons[0] with{Titleholders=holders.Select((h,i)=>i==0?h with{TeamUid=holders[1].TeamUid}:h).ToArray()}}}));
        File.WriteAllText(args[0],JsonSerializer.Serialize(new{Status="PASS_OWNED_EXPLICIT_FIRST_DRAW_SEASON_SELECTION_NOT_FM_OR_REAL_INPUT_COMPLETENESS",Checks=checks,Schema1Compatible=true,ApprovedMapping="native2006=2025/26; native2007=2026/27",NativeWrites=false}));
        Console.WriteLine("First-draw explicit season checks PASS: "+checks);return 0;
    }
}
