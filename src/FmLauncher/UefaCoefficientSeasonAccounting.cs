using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;

namespace FmLauncher;

// Pure closed-season accounting/projection PLAN. No native write, callback,
// process, IO or claim that the planned projection has been applied in FM.
internal static class UefaCoefficientSeasonAccounting
{
    internal const string ClosureKey="CoefficientSeasonClosures";
    internal const int ArchiveBytes=50416,MaximumMatches=1800;
    internal sealed record NationBefore(int NationUid,int LastClosedSeason,float[] HistorySix,uint RankingBits,uint PreviousRankingBits);
    internal sealed record ClubBefore(int TeamUid,int NationUid,int[] OldestFirstMilli,uint PointsBits,int StoredMilli);
    internal sealed record Baseline(string SnapshotSha256,int Season,uint PackedDate,NationBefore[] Nations,ClubBefore[] ExistingClubs);
    internal sealed record NationClosed(int NationUid,long PointsMilli,int[] PlayedClubUids,uint SeasonFloatBits,long ApiMilli,
        float[] BeforeHistorySix,float[] TargetHistorySix,uint BeforeRankingBits,uint BeforePreviousRankingBits,uint TargetRankingBits);
    internal sealed record ClubClosed(int TeamUid,int NationUid,int PlayedMatches,long MatchMilli,long BonusMilli,int SeasonStoreMilli,
        int[] BeforeHistory,int[] TargetHistory,uint BeforePointsBits,int BeforeStoredMilli,uint TargetPointsBits,int TargetStoredMilli,bool FloorApplied);
    internal sealed record Closure(int Schema,string Status,int Season,uint PackedDate,string PolicySha256,string SourceFullSha256,
        string ArchiveSha256,byte[] FrozenPolicy,byte[] SourceFull,byte[] Archive,Baseline Before,NationClosed[] Nations,ClubClosed[] Clubs,string LedgerSha256);
    internal sealed record Envelope(string Sha256,Closure Receipt);
    internal sealed record Planned(UefaAccountingBook Accounting,Envelope ClosedSeason);
    internal sealed record Played(UefaMatchKey Key,int Home,int Away,uint Date,int HomeGoals,int AwayGoals,
        UefaCoefficientPolicy.StageAddress PolicyStage);
    private sealed record Expected(UefaMatchKey Key,int Home,int Away,UefaCoefficientPolicy.StageAddress PolicyStage);
    internal const string RescheduledFixtureKey="VerifiedNativeArchiveRescheduleV1";
    internal sealed record RescheduledFixture(int Schema,DateOnly ScheduledDate,DateOnly PlayedDate,string ArchiveSha256);
    internal const string NativeLegOrderKey="VerifiedNativeLegOrderV1";
    internal sealed record NativeLegOrder(int Schema,UefaMatchKey FirstLeg,UefaMatchKey SecondLeg,
        DateOnly FirstPlayed,DateOnly SecondPlayed,string ArchiveSha256);
    private static void Need([DoesNotReturnIf(false)] bool valid,string why){if(!valid)throw new InvalidDataException("UEFA coefficient season: "+why);}
    private static int I(byte[] b,int n)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(n,4));
    private static uint U(byte[] b,int n)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(n,4));
    private static uint Bits(float f)=>unchecked((uint)BitConverter.SingleToInt32Bits(f));
    private static float Float(uint bits)=>BitConverter.Int32BitsToSingle(unchecked((int)bits));
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static string Digest<T>(T x)=>Hash(JsonSerializer.SerializeToUtf8Bytes(x));
    private static T Clone<T>(T x)=>JsonSerializer.Deserialize<T>(JsonSerializer.SerializeToUtf8Bytes(x))??throw new InvalidDataException("Null coefficient value");
    private static bool Pin(string s)=>s is {Length:64}&&s.All(Uri.IsHexDigit);
    private static DateOnly Date(uint packed)
    {int year=(int)(packed>>16),day=(int)(packed&65535);Need(year is >=1900 and <=2200&&day<(DateTime.IsLeapYear(year)?366:365),"invalid native date");return new DateOnly(year,1,1).AddDays(day);}

    // This dated OLD history binding is used only for baseline/floor targets;
    // the new season EPS below ALWAYS comes from actual match/bonus accounting.
    internal static Baseline ReadBaseline(UefaAnnualInputSnapshot source,int season)
    {
        _=source.ReadInitialHistoryEps(season);
        var nations=source.Ranking.Select(n=>new NationBefore(n.NationUid,season-1,n.History.ToArray(),Bits(n.NativePoints),Bits(n.PreviousRankingPoints))).ToArray();
        var nationIds=nations.Select(n=>n.NationUid).ToHashSet();
        var clubs=source.Clubs.Where(c=>c.SeniorEligible&&c.AssociationNationUid is int n&&nationIds.Contains(n)&&c.Coefficient.Existing)
            .Select(c=>new ClubBefore(c.TeamUid,c.AssociationNationUid!.Value,c.Coefficient.OldestFirstMilli.ToArray(),Bits(c.Coefficient.NativePoints!.Value),c.Coefficient.NativeMilli!.Value)).ToArray();
        return new(source.SnapshotSha256,season,source.PackedDate,nations,clubs);
    }

    internal static UefaCoefficientPolicy.StageAddress Bind(UefaCoefficientPolicy policy,UefaQualifyingKey key)
    {
        int uid=UefaQualificationPlan.CompetitionUid(key.Cup);int stage,name;
        if(key.Cup==UefaQualifyingCup.Champions&&key.Path==UefaQualifyingPath.Champions){stage=0;name=key.Round switch{UefaQualifyingRound.Q1=>1002,UefaQualifyingRound.Q2=>1003,UefaQualifyingRound.Q3=>1004,UefaQualifyingRound.Playoff=>1005,_=>0};}
        else if(key.Cup==UefaQualifyingCup.Champions&&key.Path==UefaQualifyingPath.League){stage=1;name=key.Round switch{UefaQualifyingRound.Q2=>1006,UefaQualifyingRound.Q3=>1007,UefaQualifyingRound.Playoff=>1008,_=>0};}
        else if(key.Cup==UefaQualifyingCup.Europa&&key.Path==UefaQualifyingPath.Champions){stage=1;name=key.Round==UefaQualifyingRound.Q3?1004:0;}
        else if(key.Cup==UefaQualifyingCup.Europa&&key.Path==UefaQualifyingPath.Main){stage=key.Round==UefaQualifyingRound.Playoff?2:0;name=key.Round switch{UefaQualifyingRound.Q1=>1009,UefaQualifyingRound.Q2=>1010,UefaQualifyingRound.Q3=>1011,UefaQualifyingRound.Playoff=>21,_=>0};}
        else if(key.Cup==UefaQualifyingCup.Conference&&key.Path==UefaQualifyingPath.Main){stage=0;name=key.Round switch{UefaQualifyingRound.Q1=>1009,UefaQualifyingRound.Q2=>1010,UefaQualifyingRound.Q3=>1011,UefaQualifyingRound.Playoff=>1012,_=>0};}
        else if(key.Cup==UefaQualifyingCup.Conference&&key.Path==UefaQualifyingPath.Champions){stage=1;name=key.Round switch{UefaQualifyingRound.Q2=>1003,UefaQualifyingRound.Q3=>1004,UefaQualifyingRound.Playoff=>1005,_=>0};}
        else throw new InvalidDataException("No explicit coefficient qualifying path binding");
        Need(name>0,"unsupported qualification round");return policy.Stage(uid,stage,name);
    }
    private static UefaCoefficientPolicy.StageAddress MainBinding(UefaCoefficientPolicy p,int cup,int nativeStage)
        =>nativeStage==0?p.LeaguePhase(cup):p.Stage(cup,cup==1301396?4:3,nativeStage switch{1=>2000547676,2=>2000223074,3=>17,4=>18,5=>20,_=>throw new InvalidDataException("Unknown main stage")});

    private static Expected[] ExpectedCoverage(UefaCoefficientPolicy policy,UefaNativeFullImage full,UefaAnnualAccessPlan plan)
    {
        Need(full.AnnualFlags is 3 or 7&&full.Annual is not null&&full.Season==plan.Season&&full.Annual.State.Season==plan.Season
            &&full.Phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23),"requires actual complete19 qualifying rounds and all three finals");
        var run=full.Annual!.State;UefaQualifyingSeason.Validate(plan,run);Need(run.Rounds.Length==19&&run.Rounds.All(r=>r.Results is not null),"incomplete actual qualification coverage");
        var graph=UefaQualificationPlan.Build(plan.Shape);var expected=new List<Expected>();
        void Add(int uid,int stage,int round,int slot,int leg,int home,int away,UefaCoefficientPolicy.StageAddress binding)
            =>expected.Add(new(new(new(uid,plan.Season,stage),round,slot,leg),home,away,binding));
        foreach(var node in graph.Nodes.Take(19)){
            var r=run.Rounds.Single(r=>r.Key==node.Key);int[] pairs=UefaQualifyingSeason.PairUids(plan,run,node.Key)??throw new InvalidDataException("Unresolved qualifier pair");
            var bind=Bind(policy,node.Key);int uid=UefaQualificationPlan.CompetitionUid(node.Key.Cup);
            for(int i=0;i<pairs.Length;i+=2){Add(uid,r.NativeStage,0,i/2,1,pairs[i],pairs[i+1],bind);Add(uid,r.NativeStage,0,i/2,2,pairs[i+1],pairs[i],bind);}
        }
        for(int c=0;c<3;c++){
            var cup=full.Phase.Cups[c];int at=UefaNativeFullImage.PlansOffset+c*1104;
            for(int day=0;day<cup.Games;day++){int slot=0;for(int home=0;home<36;home++){
                int other=(sbyte)full.Bytes[at+20+day*64+home];if(other>0)Add(cup.Uid,0,day,slot++,1,cup.Slots[home],cup.Slots[other-1],MainBinding(policy,cup.Uid,0));
            }Need(slot==18,"incomplete native LP matrix");}
        }
        int[] starts={0,8,16,20,22},sizes={8,8,4,2,1};
        foreach(var cup in full.Phase.Cups)for(int round=0;round<5;round++)for(int tie=0;tie<sizes[round];tie++){
            var sides=UefaNativeRuntimeImage.Sides(cup,starts[round]+tie);var binding=MainBinding(policy,cup.Uid,round+1);
            Add(cup.Uid,round+1,0,tie,1,sides.Home,sides.Away,binding);if(round<4)Add(cup.Uid,round+1,0,tie,2,sides.Away,sides.Home,binding);
        }
        Need(expected.Count<=MaximumMatches&&expected.Select(e=>e.Key).Distinct().Count()==expected.Count,"coverage capacity/key collision");return expected.ToArray();
    }
    internal static Played[] ReadArchive(UefaCoefficientPolicy policy,UefaNativeFullImage full,UefaAnnualAccessPlan annual,byte[] packet,uint closureDate)
    {
        Need(packet is {Length:ArchiveBytes},"exact actual archive byte length required");var expected=ExpectedCoverage(policy,full,annual);DateOnly closed=Date(closureDate);
        Need(closed.Year==annual.Season+1&&closed<new DateOnly(annual.Season+1,7,1),"closure date is outside ending half of actual season");
        Need(U(packet,0)==1&&U(packet,4)==ArchiveBytes&&I(packet,8)==annual.Season&&I(packet,12)==expected.Length,"actual archive header/complete expected count mismatch");
        Need(packet.AsSpan(16+expected.Length*28).IndexOfAnyExcept((byte)0)<0,"nonzero unused archive records");
        var facts=new Played[expected.Length];
        for(int i=0;i<expected.Length;i++){
            int at=16+i*28;var e=expected[i];uint date=U(packet,at+20),goals=U(packet,at+24);var d=Date(date);
            Need(I(packet,at)==e.Key.Stage.CompetitionUid&&I(packet,at+4)==annual.Season&&I(packet,at+8)==e.Key.Stage.Stage
                &&I(packet,at+12)==e.Home&&I(packet,at+16)==e.Away,"foreign/missing/reordered actual archive tuple");
            Need(d>=new DateOnly(annual.Season,7,1)&&d<=closed&&(goals>>16)==0&&(goals&255)<=127&&((goals>>8)&255)<=127,"actual archive date/goals unavailable or unsupported");
            facts[i]=new(e.Key,e.Home,e.Away,date,(int)(goals&255),(int)((goals>>8)&255),e.PolicyStage);
        }
        // Leg is the frozen sporting identity, not chronological play order.
        // The native scheduler can play a postponed logical first leg AFTER
        // the return leg. Keep exact archive tuples, sides, scores and winner
        // checks; BindActualArchive records that ordering explicitly below.
        foreach(var legs in facts.GroupBy(f=>new{f.Key.Stage,f.Key.Round,f.Key.Slot}))if(legs.Count()==2){
            var first=legs.Single(f=>f.Key.Leg==1);var second=legs.Single(f=>f.Key.Leg==2);
            Need(first.Home==second.Away&&first.Away==second.Home,"actual two-leg sides do not reverse");
        }
        void Winner(int cup,int stage,int tie,int winner){
            var games=facts.Where(f=>f.Key.Stage.CompetitionUid==cup&&f.Key.Stage.Stage==stage&&f.Key.Slot==tie).ToArray();
            int scored=games.Sum(g=>g.Home==winner?g.HomeGoals:g.AwayGoals),against=games.Sum(g=>g.Home==winner?g.AwayGoals:g.HomeGoals);
            Need(games.Length>0&&games.All(g=>g.Home==winner||g.Away==winner)&&scored>=against,"actual decisive score disagrees with native completed tie winner");
            // A level aggregate is a real draw for match awards. Native winner
            // remains authoritative for penalties/level-tie advancement.
        }
        foreach(var round in full.Annual!.State.Rounds)foreach(var tie in round.Results!)Winner(UefaQualificationPlan.CompetitionUid(round.Key.Cup),round.NativeStage,tie.Tie,tie.Winner);
        int[] starts={0,8,16,20,22},sizes={8,8,4,2,1};
        foreach(var cup in full.Phase.Cups){
            uint previous=facts.Where(f=>f.Key.Stage.CompetitionUid==cup.Uid&&f.Key.Stage.Stage==0).Max(f=>f.Date);
            for(int r=0;r<5;r++){
                var games=facts.Where(f=>f.Key.Stage.CompetitionUid==cup.Uid&&f.Key.Stage.Stage==r+1).ToArray();
                Need(games.Min(f=>f.Date)>=previous,"actual KO round/final predates completed preceding phase");previous=games.Max(f=>f.Date);
                for(int tie=0;tie<sizes[r];tie++)Winner(cup.Uid,r+1,tie,cup.Winners[starts[r]+tie]);
            }
        }
        Need(facts.Where(f=>f.Key.Stage.Stage>=6).Max(f=>f.Date)<=facts.Where(f=>f.Key.Stage.Stage==0).Min(f=>f.Date),"actual LP predates completed qualifying campaign");
        return facts;
    }

    internal static Planned Close(UefaCoefficientPolicy policy,UefaDomainState actual,UefaNativeFullImage full,byte[] archive,Baseline baseline)
    {
        Need(policy.SourceSha256==UefaCoefficientPolicy.PinnedDataSha256,"reviewed coefficient policy required");
        var plan=(actual.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).SingleOrDefault(p=>p.Season==full.Season)??throw new InvalidDataException("Missing actual annual plan");
        var before=Clone(baseline);var played=ReadArchive(policy,full,plan,archive,before.PackedDate);
        ValidateActualFixtures(actual,played,Hash(archive));var built=Calculate(policy,plan,full,played,archive,before);
        var previous=ReadEnvelopes(actual.Accounting);var old=previous.SingleOrDefault(c=>c.Receipt.Season==full.Season);
        if(old is not null){Need(old.Sha256==built.ClosedSeason.Sha256,"conflicting repeated season closure");ValidateClosure(actual,policy,full.Season);return new(Clone(actual.Accounting),Clone(old));}
        var existingEvents=actual.Accounting.AppliedEvents.ToDictionary(e=>e.Key);
        foreach(var entry in built.Accounting.AppliedEvents){
            if(existingEvents.TryGetValue(entry.Key,out var prior))Need(prior.CoefficientMilli==entry.CoefficientMilli&&prior.MoneyMinor==0&&prior.Currency=="","conflicting once-keyed coefficient award");
            else existingEvents.Add(entry.Key,entry);
        }
        var wanted=built.Accounting.AppliedEvents.Select(e=>e.Key).ToHashSet();
        Need(actual.Accounting.AppliedEvents.Where(e=>e.Key.Stage.Season==full.Season&&IsOurs(e)).All(e=>wanted.Contains(e.Key)),"unexpected/conflicting previously applied coefficient event");
        void CheckRows<T>(T[] existing,T[] calculated,Func<T,int> year) {
            var current=existing.Where(r=>year(r)==full.Season).ToArray();if(current.Length>0)Need(Digest(current)==Digest(calculated),"existing season counters disagree with complete actual ledger");
        }
        CheckRows(actual.Accounting.Clubs,built.Accounting.Clubs,r=>r.Season);CheckRows(actual.Accounting.Nations,built.Accounting.Nations,r=>r.Season);
        var book=actual.Accounting with{Clubs=actual.Accounting.Clubs.Where(r=>r.Season!=full.Season).Concat(built.Accounting.Clubs).ToArray(),
            Nations=actual.Accounting.Nations.Where(r=>r.Season!=full.Season).Concat(built.Accounting.Nations).ToArray(),AppliedEvents=existingEvents.Values.ToArray(),
            Extra=actual.Accounting.Extra is null?new():new(actual.Accounting.Extra)};
        book.Extra![ClosureKey]=JsonSerializer.SerializeToElement(previous.Append(built.ClosedSeason).ToArray());
        var candidate=actual with{Accounting=book};ValidateClosure(candidate,policy,full.Season);return new(Clone(book),Clone(built.ClosedSeason));
    }
    // Bind only observations proved by the complete native packet and the same
    // frozen native Full. The held-world/source handshake remains the owner job.
    // Existing identities, annotations and unrelated seasons remain intact.
    internal static UefaDomainState BindActualArchive(UefaDomainState source,UefaCoefficientPolicy policy,UefaNativeFullImage full,byte[] archive,uint closureDate)
    {
        full=UefaNativeFullImage.Read(full.Bytes,source.Seeding,true);
        var plan=source.Seeding.AnnualAccessPlans?.SingleOrDefault(p=>p.Season==full.Season)??throw new InvalidDataException("Actual archive annual plan missing");
        var facts=ReadArchive(policy,full,plan,archive,closureDate);
        var fixtures=source.Draws.Fixtures.ToDictionary(f=>f.Key);var stages=source.Runs.Stages.ToDictionary(s=>s.Key);
        string archiveHash=Hash(archive);
        foreach(var group in facts.GroupBy(f=>f.Key.Stage)){
            int[] teams=group.Key.Stage==0?full.Phase.Cups.Single(c=>c.Uid==group.Key.CompetitionUid).Slots.ToArray():group.SelectMany(f=>new[]{f.Home,f.Away}).Distinct().ToArray();var kind=group.Key.Stage==0?UefaStageKind.LeaguePhase:UefaStageKind.Knockout;
            if(stages.TryGetValue(group.Key,out var old)){
                Need(old.Kind==kind&&(old.EntrantUids.Length==0||old.EntrantUids.ToHashSet().SetEquals(teams)),"actual archive conflicts with frozen stage membership/kind");
                stages[group.Key]=old with{Progress=UefaStageProgress.Completed,EntrantUids=old.EntrantUids.Length==0?teams:old.EntrantUids};
            }else stages.Add(group.Key,new(group.Key,kind,UefaStageProgress.Completed,teams,Array.Empty<int>()));
            foreach(var f in group){
                if(fixtures.TryGetValue(f.Key,out var prior)){
                    Need(prior.HomeUid==f.Home&&prior.AwayUid==f.Away
                        &&(prior.Result is null||prior.Result.Home==f.HomeGoals&&prior.Result.Away==f.AwayGoals),"actual archive conflicts with frozen fixture sides/date/result");
                    DateOnly playedDate=Date(f.Date);
                    if(prior.Extra?.TryGetValue(RescheduledFixtureKey,out var observed)==true){
                        var receipt=observed.Deserialize<RescheduledFixture>();
                        Need(receipt is {Schema:1}&&receipt.ScheduledDate!=receipt.PlayedDate&&receipt.PlayedDate==prior.Date
                            &&receipt.ArchiveSha256==archiveHash,"invalid or conflicting archived reschedule receipt");
                    }
                    if(prior.Date!=playedDate){
                        // A completed callback froze identity/card coverage, not the
                        // originally scheduled date. Only the complete, validated
                        // native season archive can resolve that missing result.
                        // Never rewrite a result-bearing or already observed date.
                        Need(f.Key.Stage.Stage==0&&prior.NativeCompleted&&prior.Result is null
                            &&prior.Extra?.ContainsKey(RescheduledFixtureKey)!=true,
                            "actual archive conflicts with an already frozen played date");
                        var extra=prior.Extra is null?new Dictionary<string,JsonElement>():new(prior.Extra);
                        extra.Add(RescheduledFixtureKey,JsonSerializer.SerializeToElement(new RescheduledFixture(1,prior.Date,playedDate,archiveHash)));
                        prior=prior with{Date=playedDate,Extra=extra};
                    }
                    fixtures[f.Key]=prior with{Result=prior.Result??new(f.HomeGoals,f.AwayGoals)};
                }else fixtures.Add(f.Key,new(f.Key,f.Home,f.Away,Date(f.Date),new(f.HomeGoals,f.AwayGoals)));
            }
        }
        foreach(var order in NativeLegOrders(facts,archiveHash)){
            var fixture=fixtures[order.FirstLeg];
            var extra=fixture.Extra is null?new Dictionary<string,JsonElement>():new(fixture.Extra);
            if(extra.TryGetValue(NativeLegOrderKey,out var previous))
                Need(previous.Deserialize<NativeLegOrder>()==order,"conflicting native played leg-order receipt");
            else extra.Add(NativeLegOrderKey,JsonSerializer.SerializeToElement(order));
            fixtures[order.FirstLeg]=fixture with{Extra=extra};
        }
        var tables=source.Draws.PairTables.ToDictionary(t=>t.Stage);
        for(int c=0;c<3;c++){
            var cup=full.Phase.Cups[c];var stage=new UefaStageKey(cup.Uid,full.Season,0);
            int[] opponents=Enumerable.Range(0,cup.Games).SelectMany(d=>Enumerable.Range(0,36).Select(s=>(int)(sbyte)full.Bytes[UefaNativeFullImage.PlansOffset+c*1104+20+d*64+s])).ToArray();
            if(tables.TryGetValue(stage,out var old))Need(old.Matchdays==cup.Games&&old.SlotTeamUids.SequenceEqual(cup.Slots)&&old.Opponents.SequenceEqual(opponents),"actual archive conflicts with frozen LP matrix/slots");
            else tables.Add(stage,new(stage,cup.Slots.ToArray(),cup.Games,opponents));
        }
        var bindings=source.Draws.Bindings.ToDictionary(b=>(b.Target,b.TargetRound,b.TargetSeat));int[] starts={0,8,16,20,22},sizes={8,8,4,2,1};
        foreach(var cup in full.Phase.Cups)for(int round=0;round<5;round++)for(int tie=0;tie<sizes[round];tie++)for(int side=0;side<2;side++){
            int at=39+(starts[round]+tie)*8,kind=cup.Bracket[at+3+side*2],value=cup.Bracket[at+4+side*2];
            int sourceStage=kind==1?0:cup.Bracket[39+value*8]+1;
            int sourceTie=kind==1?Array.IndexOf(cup.Bracket,value,2,36)-2:cup.Bracket[39+value*8+1];
            var sides=UefaNativeRuntimeImage.Sides(cup,starts[round]+tie);int team=side==0?sides.Home:sides.Away;
            var row=new UefaQualifierBinding(new(cup.Uid,full.Season,round+1),0,tie*2+side,new(cup.Uid,full.Season,sourceStage),0,sourceTie,false,team);
            var key=(row.Target,row.TargetRound,row.TargetSeat);
            if(bindings.TryGetValue(key,out var old)){
                Need(old.Source==row.Source&&old.SourceRound==row.SourceRound&&old.SourceTie==row.SourceTie&&!old.TakeLoser&&(old.ResolvedTeamUid is null||old.ResolvedTeamUid==team),"actual native KO source binding conflicts");
                bindings[key]=old with{ResolvedTeamUid=team};
            }else bindings.Add(key,row);
        }
        var seasons=(source.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>()).Where(s=>s.Season!=full.Season).Append(Clone(full.Annual!.State)).OrderBy(s=>s.Season).ToArray();
        var candidate=source with{
            Runs=source.Runs with{Stages=stages.Values.OrderBy(s=>s.Key.CompetitionUid).ThenBy(s=>s.Key.Season).ThenBy(s=>s.Key.Stage).ToArray()},
            Draws=source.Draws with{Fixtures=fixtures.Values.OrderBy(f=>f.Key.Stage.CompetitionUid).ThenBy(f=>f.Key.Stage.Season).ThenBy(f=>f.Key.Stage.Stage).ThenBy(f=>f.Key.Round).ThenBy(f=>f.Key.Slot).ThenBy(f=>f.Key.Leg).ToArray(),PairTables=tables.Values.ToArray(),Bindings=bindings.Values.ToArray()},
            Seeding=source.Seeding with{QualifyingSeasons=seasons}};
        ValidateActualFixtures(candidate,facts,archiveHash);return candidate;
    }
    private static IEnumerable<NativeLegOrder> NativeLegOrders(Played[] facts,string archiveHash)
    {
        Need(Pin(archiveHash),"native played leg-order archive hash missing");
        foreach(var legs in facts.GroupBy(f=>new{f.Key.Stage,f.Key.Round,f.Key.Slot}))if(legs.Count()==2){
            var first=legs.Single(f=>f.Key.Leg==1);var second=legs.Single(f=>f.Key.Leg==2);
            if(first.Date>second.Date)yield return new(1,first.Key,second.Key,Date(first.Date),Date(second.Date),archiveHash);
        }
    }
    // The owner merges actual scores first; this class never fabricates them.
    private static void ValidateActualFixtures(UefaDomainState state,Played[] facts,string archiveHash)
    {
        var expected=facts.Select(f=>f.Key).ToHashSet();int season=facts[0].Key.Stage.Season;
        Need(state.Draws.Fixtures.Where(f=>f.Key.Stage.Season==season&&f.Key.Stage.CompetitionUid is 1301394 or 1301396 or 99000001).All(f=>expected.Contains(f.Key)),"foreign/uncovered season fixture");
        var fixtures=state.Draws.Fixtures.ToDictionary(f=>f.Key);var stages=state.Runs.Stages.ToDictionary(s=>s.Key);
        foreach(var fact in facts)Need(fixtures.TryGetValue(fact.Key,out var f)&&f.Result is not null&&f.HomeUid==fact.Home&&f.AwayUid==fact.Away
            &&f.Date==Date(fact.Date)&&f.Result.Home==fact.HomeGoals&&f.Result.Away==fact.AwayGoals&&stages.TryGetValue(fact.Key.Stage,out var stage)
            &&stage.Progress==UefaStageProgress.Completed&&stage.EntrantUids.Contains(fact.Home)&&stage.EntrantUids.Contains(fact.Away),"actual completed fixture/result/stage membership coverage missing");
        var orders=NativeLegOrders(facts,archiveHash).ToDictionary(o=>o.FirstLeg);
        foreach(var fact in facts){
            var fixture=fixtures[fact.Key];
            bool has=fixture.Extra?.ContainsKey(NativeLegOrderKey)==true;
            bool needed=orders.TryGetValue(fact.Key,out var order);
            Need(has==needed,"native played leg-order receipt missing or unexpected");
            if(has)Need(fixture.Extra![NativeLegOrderKey].Deserialize<NativeLegOrder>()==order,
                "native played leg-order receipt differs from complete archived facts");
        }
    }
    private static bool IsOurs(UefaLedgerEntry e)=>e.Key.RuleCode.StartsWith("coef-v1/",StringComparison.Ordinal)||e.Key.RuleCode.StartsWith("coef-play/",StringComparison.Ordinal)||e.Key.RuleCode.StartsWith("coef-store/",StringComparison.Ordinal);
    private static Envelope[] ReadEnvelopes(UefaAccountingBook book)
    {
        if(book.Extra is null||!book.Extra.TryGetValue(ClosureKey,out var value))return Array.Empty<Envelope>();
        var rows=value.Deserialize<Envelope[]>()??throw new InvalidDataException("Null coefficient closures");
        Need(rows.Length<=300&&rows.All(r=>r is not null&&r.Receipt is not null)&&rows.Select(r=>r.Receipt.Season).Distinct().Count()==rows.Length,"invalid/duplicate bounded closure list");return rows;
    }
    private static Planned Calculate(UefaCoefficientPolicy policy,UefaAnnualAccessPlan plan,UefaNativeFullImage full,Played[] played,byte[] archive,Baseline baseline)
    {
        Need(baseline.Season==plan.Season&&Pin(baseline.SnapshotSha256)&&baseline.Nations is {Length:53}&&baseline.ExistingClubs is {Length:<=100000},"missing bounded native baseline");
        var nationIds=plan.Ranking.Select(r=>r.NationUid).ToHashSet();
        Need(nationIds.Count==53&&baseline.Nations.Select(n=>n.NationUid).ToHashSet().SetEquals(nationIds)&&baseline.Nations.Select(n=>n.NationUid).Distinct().Count()==53
            &&baseline.Nations.All(n=>n is not null&&n.LastClosedSeason==plan.Season-1&&n.HistorySix is {Length:6}&&n.HistorySix.All(v=>float.IsFinite(v)&&v>=0)
                &&float.IsFinite(Float(n.RankingBits))&&Float(n.RankingBits)>=0&&float.IsFinite(Float(n.PreviousRankingBits))&&Float(n.PreviousRankingBits)>=0),"unverified53-country six-slot baseline/year");
        Need(baseline.ExistingClubs.All(c=>c is not null&&c.TeamUid>0&&nationIds.Contains(c.NationUid)&&c.OldestFirstMilli is {Length:5}&&c.OldestFirstMilli.All(v=>v>=0)
            &&float.IsFinite(Float(c.PointsBits))&&Float(c.PointsBits)>=0&&c.StoredMilli>=0)&&baseline.ExistingClubs.Select(c=>c.TeamUid).Distinct().Count()==baseline.ExistingClubs.Length,"existing European block/history baseline unavailable");
        var associations=plan.Domestic.SelectMany(d=>d.EligibleSeniorUids.Select(u=>(Uid:u,d.NationUid))).GroupBy(p=>p.Uid).ToDictionary(g=>g.Key,g=>g.Select(p=>p.NationUid).Distinct().Single());
        var existing=baseline.ExistingClubs.ToDictionary(c=>c.TeamUid);var matches=new Dictionary<int,int>();var clubMatch=new Dictionary<int,long>();var clubBonus=new Dictionary<int,long>();var nationPoints=nationIds.ToDictionary(n=>n,_=>0L);
        var participants=nationIds.ToDictionary(n=>n,_=>new HashSet<int>());var entries=new Dictionary<UefaLedgerKey,UefaLedgerEntry>();
        void Entry(UefaLedgerKey key,long value){Need(key.RuleCode.Length<=128&&value>=0,"coefficient ledger bounds");var row=new UefaLedgerEntry(key,value,0,"");if(entries.TryGetValue(key,out var old))Need(old==row,"conflicting once-rule value");else entries.Add(key,row);}
        void Award(UefaCoefficientPolicy.Answer answer,int uid,UefaStageKey stage,UefaMatchKey? match)
        {
            Need(answer.Status!=UefaCoefficientPolicy.Availability.Unavailable,"actual event has no proven coefficient source binding: "+answer.Reason);
            foreach(var op in answer.Operations){bool matchAward=op.Once==UefaCoefficientPolicy.OnceScope.Match;
                var key=new UefaLedgerKey(matchAward?UefaLedgerKind.MatchCoefficient:UefaLedgerKind.StageBonus,stage,matchAward?match:null,uid,op.RuleKey);
                if(entries.ContainsKey(key))continue;Entry(key,op.PointsMilli);
                if(op.Recipient==UefaCoefficientPolicy.Target.Nation)nationPoints[associations[uid]]=checked(nationPoints[associations[uid]]+op.PointsMilli);
                else{var target=matchAward?clubMatch:clubBonus;target[uid]=checked(target.GetValueOrDefault(uid)+op.PointsMilli);}
            }
        }
        foreach(var game in played)foreach(var side in new[]{(Uid:game.Home,Goals:game.HomeGoals,Against:game.AwayGoals),(Uid:game.Away,Goals:game.AwayGoals,Against:game.HomeGoals)}){
            Need(associations.TryGetValue(side.Uid,out int nation)&&existing.TryGetValue(side.Uid,out var source)&&source.NationUid==nation,"actual participant lacks original association/existing initialized native block");
            participants[nation].Add(side.Uid);matches[side.Uid]=matches.GetValueOrDefault(side.Uid)+1;
            Entry(new(UefaLedgerKind.MatchCoefficient,game.Key.Stage,game.Key,side.Uid,"coef-play/"+Digest(new{policy.SourceSha256,game.Key,game.Home,game.Away,game.Date,game.HomeGoals,game.AwayGoals})),0);
            Award(policy.MatchScore(game.PolicyStage,side.Goals,side.Against),side.Uid,game.Key.Stage,game.Key);
            Award(policy.RoundBonus(game.PolicyStage),side.Uid,game.Key.Stage,null);
        }
        foreach(var round in full.Annual!.State.Rounds){var binding=Bind(policy,round.Key);int uid=UefaQualificationPlan.CompetitionUid(round.Key.Cup);
            foreach(var result in round.Results!){int loser=result.Winner==result.TeamA?result.TeamB:result.TeamA;Award(policy.QualifyingExit(binding),loser,new(uid,plan.Season,round.NativeStage),null);}}
        foreach(var cup in full.Phase.Cups)for(int rank=0;rank<36;rank++)Award(policy.Position(policy.LeaguePhase(cup.Uid),rank),cup.Bracket[2+rank],new(cup.Uid,plan.Season,0),null);
        var countries=new List<NationClosed>();
        foreach(var n in baseline.Nations){int[] clubs=participants[n.NationUid].Order().ToArray();long points=nationPoints[n.NationUid];
            float season=(float)policy.NationSeasonValue(points/1000.0,clubs.Length);float[] after=n.HistorySix.Take(5).Skip(1).Concat(new[]{season,0f}).ToArray();
            float sum=policy.SumNationHistory(after.Take(5),policy.RankingSumYears);
            countries.Add(new(n.NationUid,points,clubs,Bits(season),checked((long)((double)season*1000)),n.HistorySix.ToArray(),after,n.RankingBits,n.PreviousRankingBits,Bits(sum)));}
        var countryMap=countries.ToDictionary(n=>n.NationUid);var clubTargets=new List<ClubClosed>();var clubRows=new List<UefaClubPoints>();
        foreach(var c in baseline.ExistingClubs.OrderBy(c=>c.TeamUid)){
            int count=matches.GetValueOrDefault(c.TeamUid);long earned=clubMatch.GetValueOrDefault(c.TeamUid),bonus=clubBonus.GetValueOrDefault(c.TeamUid);
            int stored=policy.StoreClubSeason(checked(earned+bonus)/1000.0);int[] after=c.OldestFirstMilli.Skip(1).Append(stored).ToArray();
            float sum=0;foreach(int milli in after)sum=(float)((double)sum+milli*0.001);
            var target=policy.ApplyClubFloor(sum,Float(countryMap[c.NationUid].TargetRankingBits));
            clubRows.Add(new(plan.Season,c.TeamUid,c.NationUid,earned,bonus,count));
            clubTargets.Add(new(c.TeamUid,c.NationUid,count,earned,bonus,stored,c.OldestFirstMilli.ToArray(),after,c.PointsBits,c.StoredMilli,Bits(target.Points),target.StoredMilli,target.FloorApplied));
            if(count>0){var first=played.Where(p=>p.Home==c.TeamUid||p.Away==c.TeamUid).OrderBy(p=>p.Date).ThenBy(p=>p.Key.Stage.CompetitionUid).ThenBy(p=>p.Key.Stage.Stage).First();
                Entry(new(UefaLedgerKind.SeasonCoefficientStore,first.Key.Stage,null,c.TeamUid,"coef-store/"+policy.SourceSha256+"/club-season"),stored);}
        }
        var ledger=Order(entries.Values);var account=new UefaAccountingBook(clubRows.ToArray(),countries.Where(n=>n.PlayedClubUids.Length>0).Select(n=>new UefaNationPoints(plan.Season,n.NationUid,n.PointsMilli,n.PlayedClubUids.Length)).ToArray(),ledger);
        var receipt=new Closure(1,"SOURCE_ONLY_NATIVE_PROJECTION_PENDING",plan.Season,baseline.PackedDate,policy.SourceSha256,Hash(full.Bytes),Hash(archive),policy.ExportFrozen(),full.Bytes.ToArray(),archive.ToArray(),Clone(baseline),countries.ToArray(),clubTargets.ToArray(),Digest(ledger));
        return new(account,new(Digest(receipt),receipt));
    }
    private static UefaLedgerEntry[] Order(IEnumerable<UefaLedgerEntry> rows)=>rows.OrderBy(e=>e.Key.Stage.CompetitionUid).ThenBy(e=>e.Key.Stage.Season).ThenBy(e=>e.Key.Stage.Stage)
        .ThenBy(e=>e.Key.Match?.Round??-1).ThenBy(e=>e.Key.Match?.Slot??-1).ThenBy(e=>e.Key.Match?.Leg??0).ThenBy(e=>e.Key.TeamUid).ThenBy(e=>e.Key.Kind).ThenBy(e=>e.Key.RuleCode,StringComparer.Ordinal).ToArray();

    // Mandatory before adoption/use of receipts. Caller supplies the reviewed
    // already-loaded pure policy; validation never silently loads a file.
    internal static Envelope ValidateClosure(UefaDomainState state,UefaCoefficientPolicy policy,int season,string? expectedFullSha256=null,string? expectedArchiveSha256=null)
    {
        var all=ReadEnvelopes(state.Accounting);var envelope=all.SingleOrDefault(e=>e.Receipt.Season==season)??throw new InvalidDataException("Required coefficient closure missing");
        var r=envelope.Receipt;
        Need(r.SourceFull is {Length:UefaNativeFullImage.ByteLength}&&r.Archive is {Length:ArchiveBytes}&&r.FrozenPolicy is {Length:>0 and <=65536}
            &&r.Before is not null&&r.Nations is {Length:53}&&r.Clubs is {Length:<=100000},"missing/oversized typed closure payload");
        _=UefaCoefficientPolicy.FromFrozen(r.FrozenPolicy);
        Need(r.Schema==1&&r.Status=="SOURCE_ONLY_NATIVE_PROJECTION_PENDING"&&r.PolicySha256==policy.SourceSha256&&policy.SourceSha256==UefaCoefficientPolicy.PinnedDataSha256
            &&Pin(r.SourceFullSha256)&&Pin(r.ArchiveSha256)&&Hash(r.SourceFull)==r.SourceFullSha256&&Hash(r.Archive)==r.ArchiveSha256&&Digest(r)==envelope.Sha256
            &&(expectedFullSha256 is null||r.SourceFullSha256==expectedFullSha256)&&(expectedArchiveSha256 is null||r.ArchiveSha256==expectedArchiveSha256),"closure source/policy/content hash mismatch");
        var plan=state.Seeding.AnnualAccessPlans?.SingleOrDefault(p=>p.Season==season)??throw new InvalidDataException("Closure annual plan missing");
        var full=UefaNativeFullImage.Read(r.SourceFull,state.Seeding,true);Need(full.Season==season,"closure source season mismatch");
        var facts=ReadArchive(policy,full,plan,r.Archive,r.PackedDate);ValidateActualFixtures(state,facts,r.ArchiveSha256);
        var replay=Calculate(policy,plan,full,facts,r.Archive,r.Before);
        Need(replay.ClosedSeason.Sha256==envelope.Sha256&&Digest(state.Accounting.Clubs.Where(c=>c.Season==season).ToArray())==Digest(replay.Accounting.Clubs)
            &&Digest(state.Accounting.Nations.Where(n=>n.Season==season).ToArray())==Digest(replay.Accounting.Nations)
            &&Digest(Order(state.Accounting.AppliedEvents.Where(e=>e.Key.Stage.Season==season&&IsOurs(e))))==r.LedgerSha256,"accounting/precision/history targets differ from actual coverage replay");
        return Clone(envelope);
    }
    internal static void ValidateClosuresFromReceipt(UefaDomainState state)
        =>_ = ValidateAllClosureReceipts(state);
    // Returned only after every closure and mandatory ledger reference passed.
    // Callers use this within the same synchronous state-validation operation;
    // it is never a cache across publications, mutable graphs or game sessions.
    internal static Dictionary<int,Envelope> ValidateAllClosureReceipts(UefaDomainState state)
    {
        var receipts=ReadEnvelopes(state.Accounting);var seasons=receipts.Select(r=>r.Receipt.Season).ToHashSet();
        Need(state.Accounting.AppliedEvents.Where(IsOurs).All(e=>seasons.Contains(e.Key.Stage.Season)),"coefficient ledger has no mandatory closure receipt");
        var verified=new Dictionary<int,Envelope>();
        foreach(var row in receipts)verified.Add(row.Receipt.Season,ValidateClosure(state,UefaCoefficientPolicy.FromFrozen(row.Receipt.FrozenPolicy),row.Receipt.Season));
        return verified;
    }
    internal static void ValidateClosures(UefaDomainState state,UefaCoefficientPolicy policy)
    {foreach(var row in ReadEnvelopes(state.Accounting))_=ValidateClosure(state,policy,row.Receipt.Season);}
    internal static UefaDomainState Update(UefaDomainState actual,Planned planned,UefaCoefficientPolicy policy)
    {var candidate=actual with{Accounting=Clone(planned.Accounting)};_=ValidateClosure(candidate,policy,planned.ClosedSeason.Receipt.Season);return candidate;}
    internal static UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints[] ReadEps(UefaDomainState state,UefaCoefficientPolicy policy,int allocationSeason)
    {var closed=ValidateClosure(state,policy,allocationSeason-1);return closed.Receipt.Nations.Select(n=>new UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints(n.NationUid,allocationSeason-1,n.ApiMilli,closed.Sha256)).ToArray();}
}
