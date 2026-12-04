using System;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;

namespace FmLauncher;

// External, reviewed initial-season inputs. Never a native history/table cache.
// Actual future career results continue through the existing annual provider.
internal sealed class UefaInitialDomesticResults
{
    internal const string Key="InitialDomesticResultsSource";
    internal sealed record Source(string Url,string Sha256);
    internal sealed record Country(int NationUid,int LeagueUid,int[] LeagueTable,int? MainCupWinner,
        int? LeagueCupWinner,string SourceSeason,int[] SourceIndexes,bool CupFactsVerified);
    internal sealed record Fallback(int NationUid,string Reason);
    internal sealed record Titleholder(int CompetitionUid,int TeamUid,int[] SourceIndexes);
    internal sealed record Season(int NativeSeason,string CompetitionSeason,Country[] Countries,Fallback[] ExplicitFallbacks,
        [property:System.Text.Json.Serialization.JsonIgnore(Condition=System.Text.Json.Serialization.JsonIgnoreCondition.WhenWritingNull)]
        Titleholder[]? Titleholders=null);
    internal sealed record Dataset(int Schema,Source[] Sources,Season[] Seasons);
    internal sealed record Evidence(int Schema,int Season,string DatasetSha256,byte[] DatasetBytes);
    private readonly Dataset dataset;
    private readonly byte[] bytes;
    private readonly string sha;
    private static void Need([DoesNotReturnIf(false)] bool ok,string why)
    {if(!ok)throw new InvalidDataException("UEFA initial domestic source: "+why);}
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();

    internal UefaInitialDomesticResults(byte[] encoded,string expectedSha256)
    {
        Need(encoded is {Length:>0 and <=4_000_000},"bounded source required");
        bytes=encoded.ToArray();sha=Hash(bytes);
        Need(expectedSha256 is {Length:64}&&expectedSha256.All(Uri.IsHexDigit)
            &&sha.Equals(expectedSha256,StringComparison.OrdinalIgnoreCase),"source hash changed");
        dataset=JsonSerializer.Deserialize<Dataset>(bytes)??throw new InvalidDataException("Missing initial domestic dataset");
        Need(dataset.Schema==1&&dataset.Sources is {Length:>0 and <=256}
            &&dataset.Sources.All(s=>s is not null&&Uri.TryCreate(s.Url,UriKind.Absolute,out var url)
                &&url.Scheme=="https"&&s.Sha256 is {Length:64}&&s.Sha256.All(Uri.IsHexDigit)),"source URLs/hashes required");
        Need(dataset.Seasons is {Length:>0 and <=16}&&dataset.Seasons.All(s=>s is not null)
            &&dataset.Seasons.Select(s=>s.NativeSeason).Distinct().Count()==dataset.Seasons.Length,
            "unique explicit native-season mapping required");
        foreach(var season in dataset.Seasons){
            Need(season is not null&&season.NativeSeason is >=1901 and <=2200
                &&!string.IsNullOrWhiteSpace(season.CompetitionSeason)&&season.Countries is {Length:>0 and <=64}
                &&season.ExplicitFallbacks is {Length:<=64},"invalid initial season");
            Need(season.Countries.All(c=>c is not null&&c.NationUid>0&&c.LeagueUid>=0
                &&c.LeagueTable is {Length:<=128}&&c.LeagueTable.All(t=>t>0)
                &&c.LeagueTable.Distinct().Count()==c.LeagueTable.Length&&c.MainCupWinner is not <=0&&c.LeagueCupWinner is not <=0
                &&c.CupFactsVerified&&!string.IsNullOrWhiteSpace(c.SourceSeason)&&c.SourceIndexes is {Length:>0}
                &&c.SourceIndexes.All(i=>i>=0&&i<dataset.Sources.Length)),"invalid sourced domestic country");
            Need(season.ExplicitFallbacks.All(f=>f is not null&&f.NationUid>0&&!string.IsNullOrWhiteSpace(f.Reason)),
                "every fallback needs a visible reason");
            if(season.Titleholders is not null)
                Need(season.Titleholders.Length==3&&season.Titleholders.All(h=>h is not null&&h.TeamUid>0
                    &&h.SourceIndexes is {Length:>0}&&h.SourceIndexes.All(i=>i>=0&&i<dataset.Sources.Length))
                    &&season.Titleholders.Select(h=>h.CompetitionUid).Order().SequenceEqual(new[]{1301394,1301396,99000001})
                    &&season.Titleholders.Select(h=>h.TeamUid).Distinct().Count()==3,
                    "three distinct season-bound initial titleholders with source references required");
            int[] nations=season.Countries.Select(c=>c.NationUid).Concat(season.ExplicitFallbacks.Select(f=>f.NationUid)).ToArray();
            Need(nations.Distinct().Count()==nations.Length,"country is duplicated or both sourced and fallback");
        }
    }

    internal Evidence FrozenEvidence(int season)
    {
        _=GetSeason(season);
        return new(1,season,sha,bytes.ToArray());
    }
    internal byte[] SuperCupInitialInput()
    {
        // Dedicated native ABI1, configured before FM entry is released. This
        // uses the same authenticated source as initial annual access, never a
        // modern total masquerading as native competition history.
        byte[] result=new byte[72];
        BitConverter.GetBytes(1u).CopyTo(result,0);BitConverter.GetBytes(72u).CopyTo(result,4);
        BitConverter.GetBytes(2u).CopyTo(result,8);Convert.FromHexString(sha).CopyTo(result,16);
        var expected=new[]{(Native:2006,Modern:"2025/26"),(Native:2007,Modern:"2026/27")};
        for(int i=0;i<expected.Length;i++){
            var season=GetSeason(expected[i].Native);
            Need(season.CompetitionSeason==expected[i].Modern&&season.Titleholders is {Length:3},
                "Super Cup requires explicit correctly mapped initial titleholders for both seasons");
            int champions=season.Titleholders!.Single(h=>h.CompetitionUid==1301394).TeamUid;
            int europe=season.Titleholders.Single(h=>h.CompetitionUid==1301396).TeamUid;
            int at=48+i*12;
            BitConverter.GetBytes(season.NativeSeason).CopyTo(result,at);
            BitConverter.GetBytes(champions).CopyTo(result,at+4);BitConverter.GetBytes(europe).CopyTo(result,at+8);
        }
        return result;
    }
    private Season GetSeason(int season)=>dataset.Seasons.SingleOrDefault(s=>s.NativeSeason==season)
        ??throw new InvalidDataException("No verified initial domestic source for native UEFA season "+season+"; never reuse a future season");

    internal UefaTitleholder[] ReadInitialTitleholders(int season,IReadOnlyDictionary<int,int> legacy)
    {
        var source=GetSeason(season);
        if(source.Titleholders is not null)
            return source.Titleholders.OrderBy(h=>h.CompetitionUid).Select(h=>new UefaTitleholder(h.CompetitionUid,season-1,h.TeamUid)).ToArray();
        // Existing July-start packages retain their approved three legacy UIDs.
        // An earlier season must never inherit those future titleholders.
        Need(season==2007,"earlier initial season requires its own sourced titleholders");
        Need(legacy.Keys.Order().SequenceEqual(new[]{1301394,1301396,99000001})
            &&legacy.Values.All(uid=>uid>0)&&legacy.Values.Distinct().Count()==3,"legacy initial titleholders invalid");
        return legacy.OrderBy(h=>h.Key).Select(h=>new UefaTitleholder(h.Key,season-1,h.Value)).ToArray();
    }

    internal UefaAnnualInputSnapshot.Preparation Apply(UefaAnnualInputSnapshot snapshot,
        UefaAnnualInputSnapshot.Preparation preparation)
    {
        var source=GetSeason(preparation.Season);
        int[] countries=preparation.Countries.Select(c=>c.NationUid).Order().ToArray();
        Need(source.Countries.Select(c=>c.NationUid).Concat(source.ExplicitFallbacks.Select(c=>c.NationUid)).Order().SequenceEqual(countries),
            "initial source must explicitly account for every native association");
        var clubs=snapshot.Clubs.ToDictionary(c=>c.TeamUid);
        var result=preparation.Countries.Select(current=>{
            var country=source.Countries.SingleOrDefault(c=>c.NationUid==current.NationUid);
            if(country is null){
                Need(source.ExplicitFallbacks.Any(f=>f.NationUid==current.NationUid),"unapproved silent initial fallback");
                return current;
            }
            Need(country.LeagueUid==current.LeagueUid,"native league identity differs from reviewed initial source");
            int[] all=country.LeagueTable.Concat(new[]{country.MainCupWinner,country.LeagueCupWinner}.Where(t=>t.HasValue).Select(t=>t!.Value)).ToArray();
            Need(all.All(uid=>current.EligibleSeniorUids.Contains(uid)&&clubs.TryGetValue(uid,out var club)
                &&club.SeniorEligible&&club.AssociationNationUid==country.NationUid),"source includes missing/wrong-country/ineligible senior club");
            return current with{Source=UefaAnnualInputSnapshot.DomesticSource.FrozenInitialSource,
                CompletedSeason=preparation.Season-1,LeagueTable=country.LeagueTable.ToImmutableArray(),
                MainCupWinner=country.MainCupWinner,LeagueCupWinner=country.LeagueCupWinner,
                FallbackCandidates=System.Collections.Immutable.ImmutableArray<UefaAnnualInputSnapshot.FallbackCandidate>.Empty,
                MainCupStatus="EXTERNAL_INITIAL_SOURCE:"+country.SourceSeason+":"+sha,
                LeagueCupStatus="EXTERNAL_INITIAL_SOURCE:"+country.SourceSeason+":"+sha};
        }).ToImmutableArray();
        return new(preparation.Season,result);
    }

    internal static void ValidateFrozen(UefaAnnualAccessPlan plan)
    {
        var external=plan.Domestic.Where(d=>d.Source==UefaDomesticResultSource.FrozenInitialSource).ToArray();
        bool has=plan.Extra is not null&&plan.Extra.TryGetValue(Key,out _);
        Need(external.Length==0||has,"external initial domestic rows lack immutable source evidence");
        if(!has)return; // old saved careers keep their original provenance.
        var evidence=plan.Extra![Key].Deserialize<Evidence>();
        Need(evidence is not null&&evidence.Schema==1&&evidence.Season==plan.Season,"wrong initial evidence season");
        var source=new UefaInitialDomesticResults(evidence.DatasetBytes,evidence.DatasetSha256).GetSeason(plan.Season);
        Need(source.Countries.Length==external.Length&&source.Countries.Select(c=>c.NationUid)
            .Concat(source.ExplicitFallbacks.Select(f=>f.NationUid)).Order().SequenceEqual(plan.Domestic.Select(d=>d.NationUid).Order()),
            "frozen initial country coverage changed");
        foreach(var country in source.Countries){
            var row=external.SingleOrDefault(d=>d.NationUid==country.NationUid);
            Need(row is not null&&row.LeagueUid==country.LeagueUid&&row.CompletedSeason==plan.Season-1
                &&row.LeagueTable.SequenceEqual(country.LeagueTable)&&row.MainCupWinner==country.MainCupWinner
                &&row.LeagueCupWinner==country.LeagueCupWinner,"frozen external results differ from pinned source");
        }
    }
}
