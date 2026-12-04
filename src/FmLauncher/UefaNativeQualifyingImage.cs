using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text.Json;
using System.Diagnostics.CodeAnalysis;

namespace FmLauncher;

// Native qualifier metadata is reconstructed only from the authenticated
// annual book. It is not read from today's live club values after a load.
internal static class UefaNativeQualifyingMetadata
{
    internal const int MaxClubs=1024,ByteLength=16+MaxClubs*16;
    // Shared D.8 order for actual draw metadata and approved early-round BYEs.
    internal static int Compare(UefaQualifyingClubMetadata a,UefaQualifyingClubMetadata b,UefaAssociationAccessInput[] ranking)
    {
        int result=b.CoefficientMilli.CompareTo(a.CoefficientMilli);if(result!=0)return result;
        for(int k=0;k<Math.Min(a.RecentSeasonMilli.Length,b.RecentSeasonMilli.Length);k++){
            result=b.RecentSeasonMilli[k].CompareTo(a.RecentSeasonMilli[k]);if(result!=0)return result;
        }
        result=Array.FindIndex(ranking,r=>r.NationUid==a.NationUid).CompareTo(Array.FindIndex(ranking,r=>r.NationUid==b.NationUid));
        return result!=0?result:a.TeamUid.CompareTo(b.TeamUid);
    }
    internal static UefaAnnualAccessPlan Freeze(UefaAnnualAccessPlan plan,UefaQualifyingClubMetadata[] rows)
    {
        ArgumentNullException.ThrowIfNull(rows);
        if(rows.Any(r=>r is null||r.RecentSeasonMilli is null))throw new InvalidDataException("Missing qualifying source metadata row");
        var candidate=plan with{DrawClubs=rows.Select(r=>r with{RecentSeasonMilli=r.RecentSeasonMilli.ToArray()}).ToArray()};
        byte[] image=Encode(candidate);
        if(plan.DrawClubs is not null){
            if(!Encode(plan).SequenceEqual(image)||plan.DrawClubs.Any(old=>!rows.Single(r=>r.TeamUid==old.TeamUid)
                .RecentSeasonMilli.SequenceEqual(old.RecentSeasonMilli)||old.NativeCoefficientPoints!=
                    rows.Single(r=>r.TeamUid==old.TeamUid).NativeCoefficientPoints||old.Initialization!=
                    rows.Single(r=>r.TeamUid==old.TeamUid).Initialization))
                throw new InvalidDataException("Frozen qualifying metadata cannot change during a season");
            return plan;
        }
        return candidate;
    }
    internal static byte[] Encode(UefaAnnualAccessPlan plan)
    {
        var drawRanking=UefaFirstDrawCoefficients.ValidateFrozen(plan);
        var rows=plan.DrawClubs;
        if(rows is null||rows.Length is <1 or >MaxClubs||rows.Any(r=>r is null||r.TeamUid<=0||r.NationUid<=0
            ||r.CoefficientMilli is <0 or >int.MaxValue||r.RecentSeasonMilli is null||r.RecentSeasonMilli.Length>8
            ||r.RecentSeasonMilli.Any(v=>v is <0 or >int.MaxValue))
            ||rows.Select(r=>r.TeamUid).Distinct().Count()!=rows.Length
            ||!rows.Select(r=>r.TeamUid).Order().SequenceEqual(plan.Entrants.Select(e=>e.TeamUid).Order()))
            throw new InvalidDataException("Missing or invalid frozen qualifying club metadata");
        foreach(var row in rows){
            var nations=plan.Domestic.Where(d=>d.EligibleSeniorUids.Contains(row.TeamUid)).Select(d=>d.NationUid).ToArray();
            var score=plan.Scores.SingleOrDefault(s=>s.TeamUid==row.TeamUid);
            bool units;
            if(row.NativeCoefficientPoints is float points){
                // Source correction19Nov: actual cached blocks158/432/1556/
                //1955 disprove INT+14 == FLOAT+0*1000. qd_cmp reads stored INT;
                // mu_score independently truncates FLOAT*10. Preserve both
                // native observations; trusted snapshot/init decoding checks
                // their source values before this immutable metadata freeze.
                float tenths=points*10.0f;
                bool allocation=score is not null&&(long)tenths==score.CoefficientTenths;
                if(row.Initialization is { } receipt){
                    allocation=score is {CoefficientTenths:0}&&receipt.ConstructorNationUid>0
                        &&receipt.SourceSnapshotSha256 is {Length:64}&&receipt.SourceSnapshotSha256.All(Uri.IsHexDigit)
                        &&plan.Extra is not null&&plan.Extra.TryGetValue("CoefficientInitializationSourceSnapshotSha256",out var source)
                        &&source.ValueKind==System.Text.Json.JsonValueKind.String
                        &&string.Equals(source.GetString(),receipt.SourceSnapshotSha256,StringComparison.OrdinalIgnoreCase);
                }
                units=float.IsFinite(points)&&points>=0&&tenths<long.MaxValue&&allocation;
            }else units=row.Initialization is null&&score is not null&&row.CoefficientMilli/100==score.CoefficientTenths;
            if(nations.Length!=1||nations[0]!=row.NationUid||!units||!plan.Ranking.Any(r=>r.NationUid==row.NationUid))
                throw new InvalidDataException("Qualifying metadata differs from frozen association, eligibility or coefficient units");
        }
        var ordered=rows.ToArray();
        Array.Sort(ordered,(a,b)=>Compare(a,b,drawRanking));
        byte[] bytes=new byte[ByteLength];
        void Put(int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(at,4),value);
        Put(0,1);Put(4,ByteLength);Put(8,plan.Season);Put(12,ordered.Length);
        for(int i=0;i<ordered.Length;i++){
            var c=ordered[i];int at=16+i*16;Put(at,c.TeamUid);Put(at+4,c.NationUid);
            Put(at+8,checked((int)c.CoefficientMilli));Put(at+12,i+1);
        }
        return bytes;
    }
}

// External current UEFA values are DRAW inputs for the first career season,
// never replacement native histories, allocation scores or association access.
// The complete selected source and native-before metadata travel in the paired
// companion so later draws/loads do not consult a mutable website or live cache.
internal sealed class UefaFirstDrawCoefficients
{
    internal const string Key="InitialDrawCoefficientSource";
    internal sealed record Source(string Url,string Sha256);
    internal sealed record Row(int TeamUid,int NationUid,long EffectiveTotalMilli,long[] OwnRecentNewest5Milli,string Status,JsonElement Proof);
    internal sealed record Nation(int NationUid,long TotalMilli,long FloorMilli);
    internal sealed record Dataset(int Schema,string SourceSeason,Source[] Sources,Row[] Rows,Nation[] Nations);
    internal sealed record SeasonDataset(int NativeSeason,Dataset Data);
    internal sealed record Bundle(int Schema,SeasonDataset[] Seasons);
    internal sealed record Evidence(int Schema,int Season,string DatasetSha256,byte[] DatasetBytes,UefaQualifyingClubMetadata[] NativeBefore);
    private readonly Dataset? legacy;
    private readonly Dictionary<int,Dataset> seasons=new();
    private readonly byte[] bytes;
    private readonly string sha;
    private static void Need([DoesNotReturnIf(false)] bool condition,string reason){if(!condition)throw new InvalidDataException("UEFA first-draw source: "+reason);}
    private static string Hash(byte[] value)=>Convert.ToHexString(SHA256.HashData(value)).ToLowerInvariant();
    private static T Clone<T>(T value)=>JsonSerializer.Deserialize<T>(JsonSerializer.SerializeToUtf8Bytes(value))??throw new InvalidDataException("Unreadable first-draw value");
    internal UefaFirstDrawCoefficients(byte[] encoded,string expectedSha256)
    {
        Need(encoded is not null&&encoded.Length is >0 and <=4_000_000,"bounded dataset required");
        bytes=encoded!.ToArray();sha=Hash(bytes);
        Need(expectedSha256 is {Length:64}&&expectedSha256.All(Uri.IsHexDigit)&&sha.Equals(expectedSha256,StringComparison.OrdinalIgnoreCase),"dataset hash differs from verified deployment");
        using var document=JsonDocument.Parse(bytes);
        int schema=document.RootElement.GetProperty("Schema").GetInt32();
        if(schema==1){
            // Existing hash-paired companions retain their original schema1
            // interpretation. New multi-date deployments use explicit schema2.
            legacy=JsonSerializer.Deserialize<Dataset>(bytes)??throw new InvalidDataException("Missing first-draw dataset");
            ValidateDataset(legacy,"2026/27");
        }else{
            Need(schema==2,"unsupported first-draw schema");
            var bundle=JsonSerializer.Deserialize<Bundle>(bytes)??throw new InvalidDataException("Missing first-draw seasons");
            Need(bundle.Seasons is {Length:>=1 and <=2}&&bundle.Seasons.All(s=>s is not null)
                &&bundle.Seasons.Select(s=>s.NativeSeason).Distinct().Count()==bundle.Seasons.Length,
                "unique explicit first-draw native seasons required");
            foreach(var season in bundle.Seasons){
                string expected=season.NativeSeason switch{2006=>"2025/26",2007=>"2026/27",
                    _=>throw new InvalidDataException("No approved modern first-draw season mapping for "+season.NativeSeason)};
                Need(season.Data is not null,"missing first-draw season data");
                ValidateDataset(season.Data,expected);seasons.Add(season.NativeSeason,season.Data);
            }
        }
    }
    private static void ValidateDataset(Dataset dataset,string expectedSeason)
    {
        Need(dataset.Schema==1&&dataset.SourceSeason==expectedSeason&&dataset.Sources is {Length:>=2 and <=32}
            &&dataset.Sources.All(s=>s is not null&&Uri.TryCreate(s.Url,UriKind.Absolute,out var url)&&url.Scheme=="https"
                &&s.Sha256 is {Length:64}&&s.Sha256.All(Uri.IsHexDigit)),"source pages/season missing");
        Need(dataset.Rows is {Length:>0 and <=8192}&&dataset.Rows.All(r=>r is not null&&r.TeamUid>0&&r.NationUid>0
            &&r.EffectiveTotalMilli is >=0 and <=int.MaxValue&&r.OwnRecentNewest5Milli is {Length:5}
            &&r.OwnRecentNewest5Milli.All(v=>v is >=0 and <=int.MaxValue)
            &&r.Status is "RANK_ROW_EXACT_ANNUAL" or "VERIFIED_UNRANKED_COUNTRY_FLOOR"
            &&r.Proof.ValueKind==JsonValueKind.Object)&&dataset.Rows.Select(r=>r.TeamUid).Distinct().Count()==dataset.Rows.Length,
            "unresolved, duplicate or inexact club rows");
        Need(dataset.Nations is {Length:>=53 and <=55}&&dataset.Nations.All(n=>n is not null&&n.NationUid>0
            &&n.TotalMilli is >=0 and <=int.MaxValue&&n.FloorMilli==n.TotalMilli/5)
            &&dataset.Nations.Select(n=>n.NationUid).Distinct().Count()==dataset.Nations.Length,"verified country draw totals/floors missing");
        foreach(var row in dataset.Rows){
            var nation=dataset.Nations.SingleOrDefault(n=>n.NationUid==row.NationUid);
            Need(nation is not null&&row.EffectiveTotalMilli==Math.Max(row.OwnRecentNewest5Milli.Sum(),nation.FloorMilli),"effective coefficient differs from exact seasons/country floor");
            if(row.Status=="VERIFIED_UNRANKED_COUNTRY_FLOOR")Need(row.OwnRecentNewest5Milli.All(v=>v==0),"unranked row contains historical points");
        }
    }
    private Dataset SelectDataset(int season)=>legacy??(seasons.TryGetValue(season,out var found)?found:
        throw new InvalidDataException("No verified first-draw dataset for native UEFA season "+season+"; never reuse future inputs"));
    internal (UefaQualifyingClubMetadata[] Rows,JsonElement Evidence) Apply(int season,UefaQualifyingClubMetadata[] nativeRows)
    {
        Need(season is >=1901 and <=2200&&nativeRows is {Length:>0 and <=1024}
            &&nativeRows.Select(r=>r.TeamUid).Distinct().Count()==nativeRows.Length,"invalid first cohort");
        var dataset=SelectDataset(season);
        var rows=nativeRows.Select(before=>{
            var found=dataset.Rows.SingleOrDefault(r=>r.TeamUid==before.TeamUid);
            Need(found is not null&&found.NationUid==before.NationUid,"no verified current draw identity for TEAM UID "+before.TeamUid);
            return before with{CoefficientMilli=found!.EffectiveTotalMilli,RecentSeasonMilli=found.OwnRecentNewest5Milli.ToArray()};
        }).ToArray();
        return(rows,JsonSerializer.SerializeToElement(new Evidence(1,season,sha,bytes.ToArray(),Clone(nativeRows))));
    }
    internal static UefaAssociationAccessInput[] ValidateFrozen(UefaAnnualAccessPlan plan)
    {
        if(plan.Extra is null||!plan.Extra.TryGetValue(Key,out var json))return plan.Ranking;
        var evidence=json.Deserialize<Evidence>()??throw new InvalidDataException("Missing first-draw evidence");
        Need(evidence.Schema==1&&evidence.Season==plan.Season&&evidence.NativeBefore is {Length:>0},"first-draw evidence belongs to another season");
        // Only an initial, dated native-history EPS plan may carry this override.
        Need(plan.Extra.ContainsKey("InitialAssociationHistoryReceipts"),"external draw values cannot enter later annual seasons");
        var source=new UefaFirstDrawCoefficients(evidence.DatasetBytes,evidence.DatasetSha256);
        var transformed=source.Apply(plan.Season,evidence.NativeBefore).Rows;
        Need(plan.DrawClubs is not null&&JsonSerializer.SerializeToUtf8Bytes(plan.DrawClubs).AsSpan()
            .SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(transformed)),"frozen first-draw metadata changed");
        var nativeExtra=new Dictionary<string,JsonElement>(plan.Extra);nativeExtra.Remove(Key);
        _=UefaNativeQualifyingMetadata.Encode(plan with{DrawClubs=evidence.NativeBefore,Extra=nativeExtra});
        // Ranking here is used solely as D.8 draw tie-break, not plan.Ranking's
        // native access/EPS allocation. Its exact rows are fixed in the dataset.
        var dataset=source.SelectDataset(plan.Season);
        var nations=plan.Ranking.Select(n=>dataset.Nations.SingleOrDefault(d=>d.NationUid==n.NationUid)
            ??throw new InvalidDataException("First-draw country identity missing: "+n.NationUid)).ToArray();
        return nations.OrderByDescending(n=>n.TotalMilli).ThenBy(n=>n.NationUid)
            .Select(n=>new UefaAssociationAccessInput(n.NationUid,n.TotalMilli,0)).ToArray();
    }
}

// Mirrors Fm08UefaQualifying.h's fixed-width, pointer-free state. The annual
// country allocation remains managed/typed; native callbacks own round results.
// This is not a file format or permission to reset/attach to a running game.
internal sealed class UefaNativeQualifyingImage
{
    internal const int ByteLength=25964,HeaderBytes=108,FieldSize=128;
    internal byte[] Bytes {get;}
    internal uint Revision {get;}
    internal UefaQualifyingSeasonState State {get;}
    private UefaNativeQualifyingImage(byte[] bytes,uint revision,UefaQualifyingSeasonState state)
    {Bytes=bytes;Revision=revision;State=state;}

    internal static byte[] Encode(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState state)
    {
        UefaQualifyingSeason.Validate(annual,state);
        var graph=UefaQualificationPlan.Build(annual.Shape);var bytes=new byte[ByteLength];
        if(graph.Nodes.Any(n=>n.Teams>FieldSize))throw new InvalidDataException("Native qualifying field exceeds128 clubs");
        void I(int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(at,4),value);
        I(0,state.Schema);I(4,ByteLength);I(8,annual.Season);
        int[] shape={annual.Shape.ChampionsPathClubs,annual.Shape.LeaguePathClubs,annual.Shape.EuropaEarlyClubs,annual.Shape.ConferenceEarlyClubs};
        for(int i=0;i<4;i++)I(12+i*4,shape[i]);
        I(28,state.ClQ1ExtraDraw?.Length??-1);
        for(int i=0;i<(state.ClQ1ExtraDraw?.Length??0);i++)I(32+i*4,state.ClQ1ExtraDraw![i]);
        uint drawn=0,completed=0,revision=0;
        for(int n=0;n<22;n++) {
            var node=graph.Nodes[n];
            var direct=annual.Entrants.Where(e=>UefaAccessList.Entry(e.CompetitionUid==1301394?UefaQualifyingCup.Champions:
                e.CompetitionUid==1301396?UefaQualifyingCup.Europa:UefaQualifyingCup.Conference,e.Seed)==node.Key)
                .Select(e=>e.TeamUid).ToArray();
            if(direct.Length!=node.NewEntries||direct.Length>FieldSize)throw new InvalidDataException("Invalid native direct qualifying field");
            for(int i=0;i<direct.Length;i++)I(HeaderBytes+(n*FieldSize+i)*4,direct[i]);
            if(n>=19)continue;
            var round=state.Rounds.Single(r=>r.Key==node.Key);
            if(round.Pairs is not null){drawn|=1u<<n;if(node.Teams>0)revision++;
                for(int i=0;i<round.Pairs.Length;i++)I(11372+(n*FieldSize+i)*4,round.Pairs[i]);}
            if(round.Results is not null){completed|=1u<<n;if(node.Teams>0)revision++;
                for(int i=0;i<round.Results.Length;i++)I(21100+(n*64+i)*4,round.Results[i].Winner);}
        }
        if(state.Schema==2){
            if(state.FailedDraw is not null)revision++;
            for(int n=0;n<19;n++)if(state.Rounds.Single(r=>r.Key==graph.Nodes[n].Key).AssociationException)revision|=1u<<(8+n);
            if(state.FailedDraw is not null){int failed=Array.FindIndex(graph.Nodes.ToArray(),n=>n.Key==state.FailedDraw);revision|=(uint)(failed+1)<<27;}
        }
        I(96,unchecked((int)drawn));I(100,unchecked((int)completed));I(104,unchecked((int)revision));
        _=Read(bytes,annual,state);return bytes;
    }

    internal static UefaNativeQualifyingImage Read(byte[] input,UefaAnnualAccessPlan annual,UefaQualifyingSeasonState? previous=null)
    {
        if(input is null||input.Length!=ByteLength)throw new InvalidDataException("Invalid native qualifying packet length");
        byte[] bytes=input.ToArray();int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(bytes.AsSpan(at,4));
        void Need(bool value,string why){if(!value)throw new InvalidDataException("UEFA native qualifying packet: "+why);}
        int abi=I(0);Need((abi==1||abi==2)&&I(4)==ByteLength&&I(8)==annual.Season,"ABI/year mismatch");
        int[] shape={annual.Shape.ChampionsPathClubs,annual.Shape.LeaguePathClubs,annual.Shape.EuropaEarlyClubs,annual.Shape.ConferenceEarlyClubs};
        Need(Enumerable.Range(0,4).All(i=>I(12+4*i)==shape[i]),"different held qualifying shape");
        var graph=UefaQualificationPlan.Build(annual.Shape);
        Need(graph.Nodes.All(n=>n.Teams<=FieldSize),"native field exceeds128 clubs");
        uint drawn=unchecked((uint)I(96)),completed=unchecked((uint)I(100)),rawRevision=unchecked((uint)I(104));
        uint revision=abi==2?rawRevision&255:rawRevision,exceptions=abi==2?(rawRevision>>8)&0x7FFFF:0;
        int failed=abi==2?(int)(rawRevision>>27)-1:-1;
        Need(failed<19&&(exceptions&~drawn)==0&&(exceptions&127)==0,"invalid country exception or failed-attempt bits");
        Need((drawn>>19)==0&&(completed>>19)==0&&(completed&~drawn)==0,"invalid round masks");
        int extraCount=I(28);Need(extraCount is >=-1 and <=16,"invalid extra draw count");
        int[]? extra=extraCount<0?null:Enumerable.Range(0,extraCount).Select(i=>I(32+i*4)).ToArray();
        Need(Enumerable.Range(Math.Max(0,extraCount),16-Math.Max(0,extraCount)).All(i=>I(32+i*4)==0),"nonempty unused extra draw");
        var template=previous??UefaQualifyingSeason.Begin(annual,abi==2);
        Need(template.Schema==abi,"native protocol differs from persisted qualifying semantics");
        UefaQualifyingSeason.Validate(annual,template);
        var rounds=template.Rounds.ToArray();uint events=0;
        for(int n=0;n<22;n++) {
            var node=graph.Nodes[n];
            var direct=annual.Entrants.Where(e=>UefaAccessList.Entry(e.CompetitionUid==1301394?UefaQualifyingCup.Champions:
                e.CompetitionUid==1301396?UefaQualifyingCup.Europa:UefaQualifyingCup.Conference,e.Seed)==node.Key)
                .Select(e=>e.TeamUid).ToArray();
            Need(direct.Length==node.NewEntries&&Enumerable.Range(0,FieldSize).All(i=>I(HeaderBytes+(n*FieldSize+i)*4)
                ==(i<direct.Length?direct[i]:0)),"native country allocation differs from frozen annual plan");
            if(n>=19)continue;
            bool didDraw=(drawn&(1u<<n))!=0,didComplete=(completed&(1u<<n))!=0;
            int[]? pairs=didDraw?Enumerable.Range(0,node.Teams).Select(i=>I(11372+(n*FieldSize+i)*4)).ToArray():null;
            Need(Enumerable.Range(didDraw?node.Teams:0,FieldSize-(didDraw?node.Teams:0)).All(i=>I(11372+(n*FieldSize+i)*4)==0),"nonempty unused pair seats");
            Need(Enumerable.Range(didComplete?node.Teams/2:0,64-(didComplete?node.Teams/2:0)).All(i=>I(21100+(n*64+i)*4)==0),"nonempty unused result seats");
            int[]? actual=didComplete&&pairs is not null?UefaQualifyingSeason.ResolvePairsForDecode(annual,template with{Rounds=rounds},pairs):null;
            Need(!didComplete||actual is not null,"native result precedes actual source participants");
            UefaQualifyingTieOutcome[]? results=didComplete?Enumerable.Range(0,node.Teams/2)
                .Select(i=>new UefaQualifyingTieOutcome(i,actual![i*2],actual[i*2+1],I(21100+(n*64+i)*4))).ToArray():null;
            if(node.Teams>0)events+=(uint)((didDraw?1:0)+(didComplete?1:0));
            int at=Array.FindIndex(rounds,r=>r.Key==node.Key);var old=rounds[at];
            Need(old.Pairs is null||pairs is not null&&old.Pairs.SequenceEqual(pairs),"frozen draw changed or vanished");
            bool exception=(exceptions&(1u<<n))!=0;
            Need(old.Pairs is null||old.AssociationException==exception,"persisted association exception changed");
            Need(old.Results is null||results is not null&&old.Results.Select(t=>(t.Tie,Math.Min(t.TeamA,t.TeamB),Math.Max(t.TeamA,t.TeamB),t.Winner))
                .SequenceEqual(results.Select(t=>(t.Tie,Math.Min(t.TeamA,t.TeamB),Math.Max(t.TeamA,t.TeamB),t.Winner))),"completed winners changed or vanished");
            if(results is not null&&old.Results is not null)
                results=old.Results.ToArray(); // preserve observed orientation and future metadata
            rounds[at]=old with{Pairs=pairs,Results=results,AssociationException=exception};
        }
        if(failed>=0)events++;
        Need(events==revision,"revision differs from completed draw/result events");
        Need(template.ClQ1ExtraDraw is null||extra is not null&&template.ClQ1ExtraDraw.SequenceEqual(extra),"extra draw changed or vanished");
        var failure=failed>=0?graph.Nodes[failed].Key:null;
        Need(template.FailedDraw is null||template.FailedDraw==failure,"failed draw attempt changed or vanished");
        var state=template with{Rounds=rounds,ClQ1ExtraDraw=extra,FailedDraw=failure};
        UefaQualifyingSeason.Validate(annual,state);
        return new(bytes,revision,state);
    }
}
