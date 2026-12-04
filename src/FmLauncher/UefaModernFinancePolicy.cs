using System;
using System.Collections.Generic;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Serialization;
using System.Buffers.Binary;

namespace FmLauncher;

// Approved policy2 EUR quotes. No FX, credit, RNG or native process IO here.
// Owner must capture these exact inputs under the same sporting/world barrier,
// retain facts BEFORE native freeze/payment, and replay after authenticated load.
// XML already owns W/D and knockout awards: these are NOT duplicated here.
internal sealed class UefaModernFinancePolicy
{
    internal const string Algorithm="MODERN_FINANCE2_NATIVE_RANK50_V1_REV2";
    internal sealed record EuroQuote(int TeamUid,int CompetitionUid,int Stage,int Kind,int Reason,int Euro);
    internal sealed record TvClub(int TeamUid,int NationUid,int AssociationRank,uint NativeCoefficientBits,int NativeMilli)
    {
        internal float Points=>BitConverter.UInt32BitsToSingle(NativeCoefficientBits);
    }
    internal sealed record TvRank(int TeamUid,int ClubRank,int ProxyRank,int ValueRank,int Shares,int Euro);
    [JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
    internal sealed record TvAssociationRank(int NationUid,int Rank,uint NativePointsBits);
    [JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
    internal sealed record TvRankingReceipt(int Schema,uint PackedDate,string NativeSnapshotSha256,TvAssociationRank[] Rows);
    internal sealed record QualificationStep(UefaQualifyingKey Key,int NativeStage,bool Won);
    internal sealed record QualificationAmount(int TeamUid,int RoundFees,int ExitFee,int ChampionExtra,
        int ChampionsPlayoffLoser,int Euro,QualificationStep[] Played);
    internal sealed class Group
    {
        private readonly byte[] facts;private readonly EuroQuote[] quotes;
        internal int Season {get;}
        internal int Cup {get;}
        internal int Kind {get;}
        internal string FactsSha256 {get;}
        internal string PolicySha256 {get;}
        internal byte[] Facts=>facts.ToArray();
        internal EuroQuote[] Quotes=>quotes.ToArray();
        internal Group(UefaModernFinancePolicy policy,int season,int cup,int kind,object inputs,EuroQuote[] rows)
        {
            Season=season;Cup=cup;Kind=kind;PolicySha256=policy.Sha256;quotes=rows.ToArray();
            Need(quotes.Length is >=1 and <=512&&quotes.Select(r=>r.TeamUid).Distinct().Count()==quotes.Length,"distinct bounded quote field");
            Need(quotes.All(r=>r.TeamUid>0&&r.Kind==kind&&r.CompetitionUid is 1301394 or 1301396 or 99000001
                &&(r.Reason==1&&r.Euro is >0 and <=1000000000||kind==4&&r.Reason==2&&r.Euro==0)),"positive quote or explicit no-due qualification");
            facts=JsonSerializer.SerializeToUtf8Bytes(new{Algorithm,PolicySha256,Season=season,Cup=cup,Kind=kind,Inputs=inputs,Quotes=quotes});
            FactsSha256=Hash(facts);
        }
    }
    private sealed record Rates(int Participation,int Win,int Draw,int RankShare,int Top8,int Next8,int TvPool);
    private readonly Rates[] rates;
    private readonly int roundFee,championExtra,clPlayoffLoser;
    private readonly int[] conferenceExit;
    internal string Sha256 {get;}
    internal string SourceFactsSha256 {get;}
    internal string ApprovalSha256 {get;}
    private UefaModernFinancePolicy(Rates[] r,int fee,int extra,int cl,int[] exit,string facts,string approval)
    {
        rates=r;roundFee=fee;championExtra=extra;clPlayoffLoser=cl;conferenceExit=exit;
        SourceFactsSha256=facts;ApprovalSha256=approval;
        Sha256=Hash(Encoding.ASCII.GetBytes(Algorithm+":"+facts+":"+approval));
    }
    private static void Need([DoesNotReturnIf(false)] bool yes,string why)
    {if(!yes)throw new InvalidDataException("UEFA modern finance policy: "+why);}
    private static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    private static string HashObject<T>(T value)=>Hash(JsonSerializer.SerializeToUtf8Bytes(value));
    private static void Season(int year)=>Need(year is >=1900 and <=2200,"season");
    private static int CupUid(int cup)=>cup switch{0=>1301394,1=>1301396,2=>99000001,_=>throw new InvalidDataException("Unknown money cup")};
    private static void Field(int[] ids)
    {Need(ids is {Length:36}&&ids.All(uid=>uid>0)&&ids.Distinct().Count()==36,"exact canonical36");}
    private static JsonDocument Json(byte[] body)
    {
        Need(body is {Length:>0 and <=1048576},"bounded policy JSON");
        try{
            var document=JsonDocument.Parse(body,new JsonDocumentOptions{MaxDepth=32});
            void Walk(JsonElement e){
                if(e.ValueKind==JsonValueKind.Object){var keys=new HashSet<string>();foreach(var p in e.EnumerateObject()){
                    Need(keys.Add(p.Name),"duplicate policy property");Walk(p.Value);}}
                else if(e.ValueKind==JsonValueKind.Array)foreach(var item in e.EnumerateArray())Walk(item);
            }
            try{Walk(document.RootElement);return document;}catch{document.Dispose();throw;}
        }catch(JsonException error){throw new InvalidDataException("Unreadable modern financial policy",error);}
    }
    private static string RateSemanticHash(JsonElement rates,JsonElement qualification)
    {
        using var stream=new MemoryStream();using(var writer=new Utf8JsonWriter(stream)){
            void Write(JsonElement e){
                if(e.ValueKind==JsonValueKind.Object){writer.WriteStartObject();foreach(var p in e.EnumerateObject().OrderBy(p=>p.Name,StringComparer.Ordinal)){
                    writer.WritePropertyName(p.Name);Write(p.Value);}writer.WriteEndObject();}
                else if(e.ValueKind==JsonValueKind.Array){writer.WriteStartArray();foreach(var item in e.EnumerateArray())Write(item);writer.WriteEndArray();}
                else e.WriteTo(writer);
            }
            writer.WriteStartObject();writer.WritePropertyName("Qualification");Write(qualification);
            writer.WritePropertyName("Rates");Write(rates);writer.WriteEndObject();
        }
        return Hash(stream.ToArray());
    }
    // Both hashes come from the pinned resource/deployment manifest. A JSON
    // property saying 'approved' is not proof of the user's selected source.
    internal static UefaModernFinancePolicy Read(byte[] facts,byte[] approval,string expectedFacts,string expectedApproval)
    {
        Need(facts is {Length:>0 and <=1048576}&&approval is {Length:>0 and <=1048576},"bounded approved inputs");
        Need(expectedFacts is {Length:64}&&expectedApproval is {Length:64}
            &&Hash(facts).Equals(expectedFacts,StringComparison.OrdinalIgnoreCase)
            &&Hash(approval).Equals(expectedApproval,StringComparison.OrdinalIgnoreCase),"source/approval manifest hashes");
        using var f=Json(facts);using var a=Json(approval);var fr=f.RootElement;var ar=a.RootElement;
        try{
            Need(fr.GetProperty("Schema").GetInt32()==1&&ar.GetProperty("Schema").GetInt32()==1
                &&fr.GetProperty("Currency").GetString()=="EUR"
                &&ar.GetProperty("Premiums").GetString()=="FULL_OFFICIAL_2026_27_ALL_THREE_CUPS_INCLUDING_KNOCKOUT_PLAYOFF"
                &&ar.GetProperty("TVModel").GetString()=="NATIVE_RANK50_V1"
                &&ar.GetProperty("MarketProxyWeight").GetInt32()==50&&ar.GetProperty("NativeClubCoefficientWeight").GetInt32()==50
                &&ar.GetProperty("Shares").GetInt32()==666&&fr.GetProperty("RankShares").GetProperty("Sum").GetInt32()==666,
                "approved exact EUR/50-50/666 policy");
            Need(fr.GetProperty("Source").GetProperty("Sha256").GetString()==ar.GetProperty("OfficialPdfSha256").GetString(),"official source identity");
            Need(RateSemanticHash(fr.GetProperty("Rates"),fr.GetProperty("Qualification"))==ar.GetProperty("OfficialRateSemanticSha256").GetString(),"approved rate semantics");
            int Amount(JsonElement e,string name){int n=e.GetProperty(name).GetInt32();Need(n is >0 and <=1000000000,"rate "+name);return n;}
            var names=new[]{"CL","EL","CONF"};var r=names.Select(name=>{
                var row=fr.GetProperty("Rates").GetProperty(name);
                var value=new Rates(Amount(row,"Participation"),Amount(row,"LeagueWin"),Amount(row,"LeagueDraw"),
                    Amount(row,"RankShareBase"),Amount(row,"Top8Extra"),Amount(row,"Places9To16Extra"),Amount(row,"ValuePillarPool"));
                Need(value.TvPool==ar.GetProperty("PoolEUR").GetProperty(name).GetInt32(),"approved TV pool");return value;
            }).ToArray();
            var q=fr.GetProperty("Qualification");int[] exit=q.GetProperty("ConferenceEliminatedByRound").EnumerateArray().Select(x=>x.GetInt32()).ToArray();
            Need(exit.Length==4&&exit.All(v=>v is >0 and <=1000000000),"four explicit Conference exit rates");
            return new(r,Amount(q,"RoundFee"),Amount(q,"EliminatedDomesticChampionExtra"),Amount(q,"ChampionsPlayoffLoser"),exit,
                expectedFacts.ToLowerInvariant(),expectedApproval.ToLowerInvariant());
        }catch(Exception error)when(error is KeyNotFoundException or InvalidOperationException or FormatException or OverflowException){
            throw new InvalidDataException("Incomplete modern finance source",error);
        }
    }
    internal Group Entry(int season,int cup,int[] canonical)
    {
        Season(season);Field(canonical);int uid=CupUid(cup),cash=rates[cup].Participation;
        return new(this,season,cup,1,new{Canonical=canonical.ToArray(),Currency="EUR",CurrencyId=7,Amount=cash},
            canonical.Select(id=>new EuroQuote(id,uid,0,1,1,cash)).ToArray());
    }
    // Divide an exact pool using 36..1 shares. Fractional EUR remainders go
    // to largest fractions, then stronger rank, conserving the entire pool.
    private static int[] Shares(long pool)
    {
        Need(pool is >=0 and <=1000000000,"bounded distribution pool");
        var amounts=Enumerable.Range(1,36).Select(rank=>checked((int)(pool*(37-rank)/666))).ToArray();
        int remainder=checked((int)(pool-amounts.Sum(x=>(long)x)));
        Need(remainder is >=0 and <36,"integer residual bound");
        foreach(int index in Enumerable.Range(0,36).OrderByDescending(i=>pool*(36-i)%666).ThenBy(i=>i).Take(remainder))amounts[index]++;
        Need(amounts.Sum(x=>(long)x)==pool,"exact pool conservation");return amounts;
    }
    internal Group Television(int season,int cup,int[] canonical,TvClub[] input,string? nativeSnapshotSha256=null,
        TvRankingReceipt? nativeRanking=null)
    {
        Season(season);Field(canonical);int uid=CupUid(cup);
        Need(nativeSnapshotSha256 is null||Pin(nativeSnapshotSha256),"native TV snapshot identity");
        Need(input is {Length:36}&&input.All(c=>c is not null&&c.TeamUid>0&&c.NationUid>0&&c.AssociationRank is >=1 and <=53
            &&float.IsFinite(c.Points)&&c.Points is >=0 and <=1000000&&c.NativeMilli is >=0 and <=1000000000)
            &&input.Select(c=>c.TeamUid).Distinct().Count()==36&&input.Select(c=>c.TeamUid).ToHashSet().SetEquals(canonical),"exact observed native TV cohort");
        Need(input.GroupBy(c=>c.NationUid).All(g=>g.Select(c=>c.AssociationRank).Distinct().Count()==1)
            &&input.GroupBy(c=>c.AssociationRank).All(g=>g.Select(c=>c.NationUid).Distinct().Count()==1),"one association rank per federation");
        if(nativeRanking is not null)ValidateTvRanking(season,input,nativeSnapshotSha256,nativeRanking);
        var rows=input.ToDictionary(c=>c.TeamUid);
        int[] club=input.OrderByDescending(c=>c.Points).ThenBy(c=>c.AssociationRank).ThenBy(c=>c.TeamUid).Select(c=>c.TeamUid).ToArray();
        var clubRank=club.Select((id,i)=>(id,rank:i+1)).ToDictionary(x=>x.id,x=>x.rank);
        int[] proxy=input.OrderBy(c=>c.AssociationRank).ThenBy(c=>clubRank[c.TeamUid]).ThenBy(c=>c.TeamUid).Select(c=>c.TeamUid).ToArray();
        var proxyRank=proxy.Select((id,i)=>(id,rank:i+1)).ToDictionary(x=>x.id,x=>x.rank);
        int[] order=canonical.OrderBy(id=>clubRank[id]+proxyRank[id]).ThenBy(id=>clubRank[id]).ThenBy(id=>id).ToArray();
        int[] amounts=Shares(rates[cup].TvPool);
        var ranking=order.Select((id,i)=>new TvRank(id,clubRank[id],proxyRank[id],i+1,36-i,amounts[i])).ToDictionary(x=>x.TeamUid);
        object retained=new{Canonical=canonical.ToArray(),Observed=canonical.Select(id=>rows[id]).ToArray(),
            Ranks=order.Select(id=>ranking[id]).ToArray(),PoolEUR=rates[cup].TvPool,Model="NATIVE_RANK50_V1",NativeSnapshotSha256=nativeSnapshotSha256};
        // Preserve the byte representation of older paid facts. New native
        // quotes retain their OWN observed rank order at phase entry: an annual
        // access plan is a different, earlier freeze and must not overwrite it.
        if(nativeRanking is not null)retained=new{Canonical=canonical.ToArray(),Observed=canonical.Select(id=>rows[id]).ToArray(),
            Ranks=order.Select(id=>ranking[id]).ToArray(),PoolEUR=rates[cup].TvPool,Model="NATIVE_RANK50_V1",NativeSnapshotSha256=nativeSnapshotSha256,
            NativeAssociationRanking=nativeRanking};
        return new(this,season,cup,2,retained,canonical.Select(id=>new EuroQuote(id,uid,0,2,1,ranking[id].Euro)).ToArray());
    }
    private static void ValidateTvRanking(int season,TvClub[] clubs,string? snapshot,TvRankingReceipt receipt)
    {
        Need(receipt.Schema==1&&Pin(snapshot)&&receipt.NativeSnapshotSha256==snapshot,"TV ranking receipt source/schema");
        int year=(int)(receipt.PackedDate>>16),day=(int)(receipt.PackedDate&65535);
        Need(year is >=1900 and <=2200&&day<(DateTime.IsLeapYear(year)?366:365),"TV ranking receipt date");
        var date=new DateOnly(year,1,1).AddDays(day);
        Need(date>=new DateOnly(season,7,1)&&date<new DateOnly(season+1,7,1),"TV ranking receipt season");
        Need(receipt.Rows is {Length:53}&&receipt.Rows.All(r=>r is not null&&r.NationUid>0
            &&float.IsFinite(BitConverter.UInt32BitsToSingle(r.NativePointsBits))
            &&BitConverter.UInt32BitsToSingle(r.NativePointsBits) is >=0 and <=1000000)
            &&receipt.Rows.Select(r=>r.NationUid).Distinct().Count()==53
            &&receipt.Rows.Select(r=>r.Rank).SequenceEqual(Enumerable.Range(1,53)),"exact53 ordered native TV federations");
        Need(!receipt.Rows.Zip(receipt.Rows.Skip(1)).Any(p=>BitConverter.UInt32BitsToSingle(p.First.NativePointsBits)
            <BitConverter.UInt32BitsToSingle(p.Second.NativePointsBits)),"native TV ranking coefficient order");
        var byNation=receipt.Rows.ToDictionary(r=>r.NationUid);
        Need(clubs.All(c=>byNation.TryGetValue(c.NationUid,out var rank)&&rank.Rank==c.AssociationRank),"TV clubs differ from own frozen rank receipt");
    }
    // Snapshot's typed decoder already compared these exact native FLOAT/INT
    // fields with their observed raw block. Caller STILL authenticates the
    // held world/date/epoch before and after capture; this is not that barrier.
    internal Group TelevisionFromNative(int season,int cup,int[] canonical,UefaAnnualInputSnapshot snapshot)
    {
        Need(snapshot is not null&&Pin(snapshot.SnapshotSha256)
            &&snapshot.ObservedDate>=new DateOnly(season,7,1)&&snapshot.ObservedDate<new DateOnly(season+1,7,1),"native TV capture season");
        var clubs=snapshot.Clubs.ToDictionary(c=>c.TeamUid);var ranks=snapshot.Ranking.ToDictionary(r=>r.NationUid,r=>r.Rank);
        var input=canonical.Select(id=>{
            Need(clubs.TryGetValue(id,out var club)&&club.SeniorEligible&&club.AssociationNationUid is int,
                "missing native TV club/association: "+id);
            var coefficient=club.Coefficient;int nation=club.AssociationNationUid!.Value;
            Need(coefficient.Existing&&coefficient.NativePoints is float&&coefficient.NativeMilli is int&&ranks.ContainsKey(nation),
                "missing observed native financial coefficient: "+id);
            return new TvClub(id,nation,ranks[nation],BitConverter.SingleToUInt32Bits(coefficient.NativePoints!.Value),coefficient.NativeMilli!.Value);
        }).ToArray();
        var receipt=new TvRankingReceipt(1,snapshot.PackedDate,snapshot.SnapshotSha256,
            snapshot.Ranking.Select(r=>new TvAssociationRank(r.NationUid,r.Rank,BitConverter.SingleToUInt32Bits(r.NativePoints))).ToArray());
        return Television(season,cup,canonical,input,snapshot.SnapshotSha256,receipt);
    }
    private static bool Pin(string? text)=>text is {Length:64}&&text.All(Uri.IsHexDigit);
    internal Group LeagueRanking(int season,int cup,int[] canonical,int[] ranked,UefaPairTable table,UefaNativeScoreArchiveImage archive)
    {
        Need(archive.Season==season,"native score archive season");
        return RankingFromScores(season,cup,canonical,ranked,table,
            archive.Rows.Where(r=>r.CompetitionUid==CupUid(cup)&&r.Stage==0).ToArray(),archive.Sha256);
    }
    private Group RankingFromScores(int season,int cup,int[] canonical,int[] ranked,UefaPairTable table,
        UefaNativeScoreArchiveImage.Row[] scores,string archiveSha256)
    {
        Season(season);Field(canonical);Field(ranked);int uid=CupUid(cup),games=cup==2?6:8;
        Need(ranked.ToHashSet().SetEquals(canonical)&&table.Stage==new UefaStageKey(uid,season,0)
            &&table.SlotTeamUids.SequenceEqual(canonical)&&table.Matchdays==games&&table.Opponents.Length==36*games
            &&Pin(archiveSha256),"ranking/native archive/frozen draw identities");
        var expected=new HashSet<(int,int)>();
        for(int d=0;d<games;d++)for(int t=0;t<36;t++){
            int cell=table.Opponents[d*36+t];Need(cell!=0&&cell!=int.MinValue&&Math.Abs(cell)<=36,"pair matrix range");
            int other=Math.Abs(cell)-1;Need(other!=t&&table.Opponents[d*36+other]==(cell>0?-(t+1):t+1),"reciprocal pair matrix");
            if(cell>0)Need(expected.Add((canonical[t],canonical[other])),"duplicate oriented league fixture");
        }
        Need(scores.Length==18*games&&scores.Select(r=>(r.HomeUid,r.AwayUid)).ToHashSet().SetEquals(expected),"all actual league scores, no incomplete draw saving default");
        // Reuse the exact native score decoder for every retained phase score,
        // including dates/goals/duplicate guards. Only needed144/108rows are
        // saved, avoiding three duplicate whole-world score archives per year.
        byte[] packet=new byte[UefaNativeScoreArchiveImage.ByteLength];
        void Put(int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(packet.AsSpan(at,4),value);
        Put(0,1);Put(4,packet.Length);Put(8,season);Put(12,scores.Length);
        for(int i=0;i<scores.Length;i++){
            var row=scores[i];int at=16+i*28;
            Need(row.CompetitionUid==uid&&row.Season==season&&row.Stage==0&&row.HomeGoals is >=0 and <=127&&row.AwayGoals is >=0 and <=127,"native phase score identity/goals");
            Put(at,row.CompetitionUid);Put(at+4,row.Season);Put(at+8,row.Stage);Put(at+12,row.HomeUid);Put(at+16,row.AwayUid);
            Put(at+20,unchecked((int)row.NativeDate));Put(at+24,row.HomeGoals|(row.AwayGoals<<8));
        }
        _=UefaNativeScoreArchiveImage.Read(packet,season);
        int draws=scores.Count(r=>r.HomeGoals==r.AwayGoals);var rate=rates[cup];
        long pool=(long)rate.RankShare*666+(long)rate.Draw*draws;int[] payouts=Shares(pool);
        var amounts=ranked.Select((id,i)=>(id,amount:checked(payouts[i]+(i<8?rate.Top8:i<16?rate.Next8:0)))).ToDictionary(x=>x.id,x=>x.amount);
        return new(this,season,cup,3,new{Canonical=canonical.ToArray(),Ranked=ranked.ToArray(),FrozenDrawSha256=HashObject(table),
            ScoreArchiveSha256=archiveSha256,PhaseScores=scores.OrderBy(r=>r.HomeUid).ThenBy(r=>r.AwayUid).ToArray(),
            ActualDrawMatches=draws,DrawSavingsEUR=rate.Draw,RankingPoolEUR=pool},
            canonical.Select(id=>new EuroQuote(id,uid,0,3,1,amounts[id])).ToArray());
    }
    // Recompute saved EUR from retained sporting inputs, NEVER today's native
    // coefficients, exchange rate or mutable UI currency. The caller compares
    // once-converted prices separately against exact native archive receipts.
    internal Group Replay(byte[] facts,UefaDomainState state,UefaNativeFullImage? currentFull=null)
    {
        using var doc=Json(facts);var root=doc.RootElement;
        try{
            Need(root.GetProperty("Algorithm").GetString()==Algorithm&&root.GetProperty("PolicySha256").GetString()==Sha256,"saved policy algorithm/identity");
            int season=root.GetProperty("Season").GetInt32(),cup=root.GetProperty("Cup").GetInt32(),kind=root.GetProperty("Kind").GetInt32();Season(season);
            var inputs=root.GetProperty("Inputs");Group replay;
            if(kind==4){
                Need(cup==-1,"qualification group scope");
                var annual=(state.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).SingleOrDefault(p=>p.Season==season);
                var run=(state.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>()).SingleOrDefault(r=>r.Season==season);
                Need(annual is not null&&run is not null,"retained actual qualifying source");
                replay=Qualification(annual,run,inputs.GetProperty("Canonical108").Deserialize<int[]>()!);
            }else{
                int[] canonical=inputs.GetProperty("Canonical").Deserialize<int[]>()!;Field(canonical);
                var tables=state.Draws.PairTables.Where(t=>t.Stage==new UefaStageKey(CupUid(cup),season,0)).ToArray();
                Need(tables.Length==1&&tables[0].SlotTeamUids.SequenceEqual(canonical),"saved money field differs from retained earned phase");
                if(kind==1)replay=Entry(season,cup,canonical);
                else if(kind==2){
                    var observed=inputs.GetProperty("Observed").Deserialize<TvClub[]>()!;
                    Need(Pin(inputs.GetProperty("NativeSnapshotSha256").GetString()),"financial TV needs an explicit native capture, not external DRAW data");
                    var plan=(state.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).SingleOrDefault(p=>p.Season==season);
                    Need(plan?.DrawClubs is not null,"retained association/club identities for TV");
                    TvRankingReceipt? rankingReceipt=null;
                    if(inputs.TryGetProperty("NativeAssociationRanking",out var retainedRanking)){
                        rankingReceipt=retainedRanking.Deserialize<TvRankingReceipt>();
                        Need(rankingReceipt is not null,"missing native TV rank receipt");
                        ValidateTvRanking(season,observed,inputs.GetProperty("NativeSnapshotSha256").GetString(),rankingReceipt);
                        Need(rankingReceipt.Rows.Select(r=>r.NationUid).ToHashSet().SetEquals(plan.Ranking.Select(r=>r.NationUid)),
                            "TV federation registry differs from retained allocation");
                    }
                    foreach(var c in observed){
                        var native=plan.DrawClubs.SingleOrDefault(v=>v.TeamUid==c.TeamUid);
                        Need(native is not null&&native.NationUid==c.NationUid
                            &&(rankingReceipt is not null||Array.FindIndex(plan.Ranking,r=>r.NationUid==c.NationUid)+1==c.AssociationRank),
                            "TV federation differs from frozen native allocation");
                    }
                    replay=Television(season,cup,canonical,observed,inputs.GetProperty("NativeSnapshotSha256").GetString(),rankingReceipt);
                }else{
                    Need(kind==3,"supported saved quote kind");int[] ranked=inputs.GetProperty("Ranked").Deserialize<int[]>()!;
                    if(currentFull is not null&&currentFull.Season==season){
                        var native=currentFull.Phase.Cups[cup];Need((native.Stages&1)!=0&&ranked.SequenceEqual(native.Bracket.Skip(2).Take(36)),"money rank differs from actual native completed table");
                    }else Need(state.Runs.Stages.Any(s=>s.Key==new UefaStageKey(CupUid(cup),season,0)&&s.Progress==UefaStageProgress.Completed),"historical rank lacks completed native phase");
                    replay=RankingFromScores(season,cup,canonical,ranked,tables[0],
                        inputs.GetProperty("PhaseScores").Deserialize<UefaNativeScoreArchiveImage.Row[]>()!,inputs.GetProperty("ScoreArchiveSha256").GetString()!);
                }
            }
            Need(replay.Facts.AsSpan().SequenceEqual(facts),"saved inputs/quotes are not canonical approved replay");return replay;
        }catch(Exception error)when(error is JsonException or KeyNotFoundException or InvalidOperationException or OverflowException or ArgumentException){
            throw new InvalidDataException("Malformed saved modern money facts",error);
        }
    }
    internal Group Qualification(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,int[] canonical108)
    {
        Season(annual.Season);UefaQualifyingSeason.Validate(annual,run);
        Need(canonical108 is {Length:108}&&canonical108.All(id=>id>0)&&canonical108.Distinct().Count()==108
            &&run.Rounds.All(r=>r.Results is not null),"complete actual qualifying results and earned108");
        var graph=UefaQualificationPlan.Build(annual.Shape);
        for(int cup=0;cup<3;cup++){
            var key=graph.Nodes.Single(n=>(int)n.Key.Cup==cup&&n.Key.Round==UefaQualifyingRound.LeaguePhase).Key;
            int[]? earned=UefaQualifyingSeason.Field(annual,run,key);
            Need(earned is {Length:36}&&earned.ToHashSet().SetEquals(canonical108.Skip(cup*36).Take(36)),"phase field differs from completed qualifying routes");
        }
        var qualified=canonical108.ToHashSet();
        var initial=annual.Entrants.OrderBy(e=>e.TeamUid).ToArray();
        Need(initial.Length is >=108 and <=512&&initial.Select(e=>e.TeamUid).Distinct().Count()==initial.Length,"unique actual initial field");
        var champions=annual.Domestic.Where(d=>d.LeagueUid>0&&d.LeagueTable.Length>0).Select(d=>d.LeagueTable[0]).ToHashSet();
        var breakdown=new List<QualificationAmount>();var quotes=new List<EuroQuote>();
        foreach(var entry in initial){
            int id=entry.TeamUid;var played=new List<QualificationStep>();
            foreach(var node in graph.Nodes.Where(n=>n.Key.Round!=UefaQualifyingRound.LeaguePhase)){
                var round=run.Rounds.Single(r=>r.Key==node.Key);var tie=round.Results!.SingleOrDefault(t=>t.TeamA==id||t.TeamB==id);
                if(tie is not null)played.Add(new(node.Key,round.NativeStage,tie.Winner==id));
            }
            bool clPlayoff=played.Any(s=>s.Key.Cup==UefaQualifyingCup.Champions&&s.Key.Round==UefaQualifyingRound.Playoff);
            int fees=clPlayoff?0:checked(roundFee*played.Count(s=>!(s.Key.Cup==UefaQualifyingCup.Champions
                &&s.Key.Path==UefaQualifyingPath.League&&s.Key.Round==UefaQualifyingRound.Q3&&!s.Won)
                &&!(s.Key.Cup==UefaQualifyingCup.Europa&&s.Key.Round==UefaQualifyingRound.Playoff&&s.Won)));
            int playoff=played.Any(s=>s.Key.Cup==UefaQualifyingCup.Champions&&s.Key.Round==UefaQualifyingRound.Playoff&&!s.Won)?clPlayoffLoser:0;
            int exit=0,extra=0;
            if(!qualified.Contains(id)){
                Need(played.Count>0&&!played[^1].Won&&played[^1].Key.Cup==UefaQualifyingCup.Conference,"terminal elimination must have actual Conference losing route");
                int r=(int)played[^1].Key.Round;Need(r is >=0 and <=3,"Conference elimination round");exit=conferenceExit[r];
                if(champions.Contains(id))extra=championExtra;
            }
            int total=checked(fees+playoff+exit+extra);
            breakdown.Add(new(id,fees,exit,extra,playoff,total,played.ToArray()));
            var last=played.LastOrDefault();
            quotes.Add(new(id,last is null?entry.CompetitionUid:CupUid((int)last.Key.Cup),last?.NativeStage??0,4,total==0?2:1,total));
        }
        return new(this,annual.Season,-1,4,new{AnnualPlanSha256=HashObject(annual),QualifyingResultsSha256=HashObject(run),
            Canonical108=canonical108.ToArray(),DomesticChampions=champions.Order().ToArray(),Breakdown=breakdown.ToArray()},quotes.ToArray());
    }
}
