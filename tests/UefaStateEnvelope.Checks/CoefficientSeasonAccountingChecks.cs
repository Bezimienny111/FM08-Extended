using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class CoefficientSeasonAccountingChecks
{
    public static int Main(string[] args)
    {
        string folder=args[0];Directory.CreateDirectory(folder);byte[] fullBytes=File.ReadAllBytes(args[1]),archive=File.ReadAllBytes(args[2]);var policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(args[3]));
        var passed=new List<string>();void Check(bool good,string label){if(!good)throw new Exception(label);passed.Add(label);}
        void Refuse(Action action,string label){try{action();}catch(InvalidDataException){Check(true,label);return;}throw new Exception("Accepted "+label);}
        var frozen=policy.ExportFrozen();var restored=UefaCoefficientPolicy.FromFrozen(frozen);
        Check(frozen.Length<=65536&&restored.RuleCount==177&&restored.SourceSha256==UefaCoefficientPolicy.PinnedDataSha256,"bounded frozen177rules and6settings retain exact original policy identity");
        Check(frozen.SequenceEqual(File.ReadAllBytes(Path.Combine(folder,"FROZEN_POLICY_RECORDS.txt"))),"export matches independently retained compact source bytes");
        var changedPolicy=frozen.ToArray();changedPolicy[30]^=1;Refuse(()=>UefaCoefficientPolicy.FromFrozen(changedPolicy),"self-declared altered compact rules cannot replace known content pin");
        int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(fullBytes.AsSpan(at,4));int season=I(8),annualAt=UefaNativeFullImage.AnnualOffset;
        var shape=new UefaQualifyingShape(I(annualAt+12),I(annualAt+16),I(annualAt+20),I(annualAt+24));var graph=UefaQualificationPlan.Build(shape);
        var entrants=new List<UefaSeatedEntrant>();
        for(int n=0;n<22;n++){var node=graph.Nodes[n];for(int i=0;i<node.NewEntries;i++){int uid=I(annualAt+108+(n*128+i)*4);int cup=UefaQualificationPlan.CompetitionUid(node.Key.Cup);
                int seed=Enumerable.Range(0,cup==1301394?8:cup==1301396?5:4).Single(s=>UefaAccessList.Entry(node.Key.Cup,s)==node.Key);entrants.Add(new(cup,season,seed,uid));}}
        int Nation(int uid)=>10001+entrants.FindIndex(e=>e.TeamUid==uid)%52;
        var ranking=Enumerable.Range(0,53).Select(i=>new UefaAssociationAccessInput(10001+i,1000000-i*1000,100-i)).ToArray();
        var domestic=ranking.Select(r=>new UefaDomesticSeasonInput(r.NationUid,20000+r.NationUid,season-1,UefaDomesticResultSource.CompletedCareer,
            entrants.Where(e=>Nation(e.TeamUid)==r.NationUid).Select(e=>e.TeamUid).ToArray(),null,null,entrants.Where(e=>Nation(e.TeamUid)==r.NationUid).Select(e=>e.TeamUid).ToArray())).ToArray();
        var holders=entrants.Take(3).Select((e,i)=>new UefaRebalanceHolder((UefaQualifyingCup)i,e.TeamUid,Nation(e.TeamUid),false)).ToArray();
        var plan=new UefaAnnualAccessPlan(1,season,true,ranking,domestic,holders,shape,entrants.ToArray(),entrants.Select(e=>new UefaAnnualClubScore(e.TeamUid,0)).ToArray(),Array.Empty<UefaAccessMove>());
        var book=new UefaSeedingBook(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),entrants.ToArray(),holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),season-1,h.TeamUid)).ToArray()){AnnualAccessPlans=new[]{plan}};
        var full=UefaNativeFullImage.Read(fullBytes,book,true);uint closed=((uint)(season+1)<<16)|156;
        // The native archive collector's retained input is deliberately OWNED
        // synthetic scores. Preserve it; create a separate score-consistent
        // controlled fixture using the native Full's actual test tie winners.
        int[] winnerStarts={0,8,16,20,22};var seen=new Dictionary<(int Cup,int Stage),int>();
        for(int i=0;i<BinaryPrimitives.ReadInt32LittleEndian(archive.AsSpan(12,4));i++){
            int at=16+i*28,cup=BinaryPrimitives.ReadInt32LittleEndian(archive.AsSpan(at,4)),stage=BinaryPrimitives.ReadInt32LittleEndian(archive.AsSpan(at+8,4));if(stage==0)continue;
            var key=(cup,stage);int row=seen.GetValueOrDefault(key);seen[key]=row+1;int tie=row/(stage==5?1:2),winner;
            if(stage>=6)winner=full.Annual!.State.Rounds.Single(r=>r.NativeStage==stage&&UefaQualificationPlan.CompetitionUid(r.Key.Cup)==cup).Results!.Single(t=>t.Tie==tie).Winner;
            else winner=full.Phase.Cups.Single(c=>c.Uid==cup).Winners[winnerStarts[stage-1]+tie];
            int home=BinaryPrimitives.ReadInt32LittleEndian(archive.AsSpan(at+12,4));BinaryPrimitives.WriteUInt32LittleEndian(archive.AsSpan(at+24,4),home==winner?2u:512u);
        }
        File.WriteAllBytes(Path.Combine(folder,"OWNED_SCORE_CONSISTENT_ARCHIVE.bin"),archive);
        var facts=UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,archive,closed);Check(facts.Length==959,"native x86 complete archive exact959 qualifying LP and KO fixtures decodes");
        foreach(var node in graph.Nodes.Take(19))Check(UefaCoefficientSeasonAccounting.Bind(policy,node.Key).CompetitionUid==UefaQualificationPlan.CompetitionUid(node.Key.Cup),"explicit named coefficient binding node"+node.Key);
        Check(graph.Nodes.Take(19).All(n=>new[]{UefaCoefficientPolicy.Outcome.Win,UefaCoefficientPolicy.Outcome.Draw,UefaCoefficientPolicy.Outcome.Loss}.All(o=>
            JsonSerializer.Serialize(policy.Match(UefaCoefficientSeasonAccounting.Bind(policy,n.Key),o))==JsonSerializer.Serialize(restored.Match(UefaCoefficientSeasonAccounting.Bind(restored,n.Key),o))))
            &&new[]{1301394,1301396,99000001}.All(c=>Enumerable.Range(0,36).All(rank=>JsonSerializer.Serialize(policy.Position(policy.LeaguePhase(c),rank))==JsonSerializer.Serialize(restored.Position(restored.LeaguePhase(c),rank)))),"frozen policy has identical actual semantic awards and original full-source RuleKeys");
        var stages=facts.GroupBy(f=>f.Key.Stage).Select(g=>new UefaStageState(g.Key,g.Key.Stage==0?UefaStageKind.LeaguePhase:UefaStageKind.Knockout,UefaStageProgress.Completed,g.SelectMany(f=>new[]{f.Home,f.Away}).Distinct().ToArray(),Array.Empty<int>())).ToArray();
        var pairTables=full.Phase.Cups.Select((c,i)=>new UefaPairTable(new(c.Uid,season,0),c.Slots,c.Games,Enumerable.Range(0,c.Games).SelectMany(d=>Enumerable.Range(0,36).Select(s=>(int)(sbyte)full.Bytes[UefaNativeFullImage.PlansOffset+i*1104+20+d*64+s])).ToArray())).ToArray();
        var world=new UefaWorldKey(338370,0,2007,1,new string('A',64),new[]{1301394,1301396,99000001});
        var actual=new UefaDomainState(new(world,stages),new(pairTables,facts.Select(f=>new UefaFixtureState(f.Key,f.Home,f.Away,new DateOnly((int)(f.Date>>16),1,1).AddDays((int)(f.Date&65535)),new(f.HomeGoals,f.AwayGoals))).ToArray(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),book,new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()));
        var sparse=actual with{Runs=actual.Runs with{Stages=actual.Runs.Stages.Where(s=>s.Key.Stage==0).Select(s=>s with{Progress=UefaStageProgress.Playing}).ToArray()},
            Draws=actual.Draws with{Fixtures=actual.Draws.Fixtures.Where(f=>f.Key.Stage.Stage==0).Select(f=>f with{Result=null}).ToArray()}};
        var bound=UefaCoefficientSeasonAccounting.BindActualArchive(sparse,policy,full,archive,closed);
        Check(sparse.Draws.Fixtures.Length==396&&bound.Draws.Fixtures.Length==959&&bound.Runs.Stages.Length==37&&bound.Draws.Fixtures.All(f=>f.Result is not null),"sparse396LP state gains exactly actual959archive fixtures and37completed native stages");
        Check(ReferenceEquals(bound.Runs.World,sparse.Runs.World)&&ReferenceEquals(bound.Runs.NativeCheckpoint,sparse.Runs.NativeCheckpoint)&&bound.Draws.PairTables.Select(t=>t.Stage).SequenceEqual(sparse.Draws.PairTables.Select(t=>t.Stage)),"archive binding preserves actual world checkpoint and original frozen LP identities");
        Check(bound.Draws.Bindings.Length==138&&bound.Draws.Bindings.All(b=>b.ResolvedTeamUid is >0)&&bound.Seeding.QualifyingSeasons!.Single().Rounds.All(r=>r.Results is not null),"only actual native KO sources and completed19qualification result keys are bound");
        Check(JsonSerializer.Serialize(bound)==JsonSerializer.Serialize(UefaCoefficientSeasonAccounting.BindActualArchive(bound,policy,full,archive,closed)),"actual archive binding is byte-semantic idempotent");
        var conflicting=actual with{Draws=actual.Draws with{Fixtures=actual.Draws.Fixtures.Select((f,i)=>i==0?f with{Result=new(f.Result!.Home+1,f.Result.Away)}:f).ToArray()}};
        Refuse(()=>UefaCoefficientSeasonAccounting.BindActualArchive(conflicting,policy,full,archive,closed),"actual archive never overwrites a conflicting frozen score");
        var wrongPair=pairTables[0].Opponents.ToArray();wrongPair[0]=-wrongPair[0];
        Refuse(()=>UefaCoefficientSeasonAccounting.BindActualArchive(sparse with{Draws=sparse.Draws with{PairTables=pairTables.Select((t,i)=>i==0?t with{Opponents=wrongPair}:t).ToArray()}},policy,full,archive,closed),"archive cannot silently replace frozen draw matrix");
        uint Bits(float f)=>unchecked((uint)BitConverter.SingleToInt32Bits(f));
        var baseline=new UefaCoefficientSeasonAccounting.Baseline(new string('D',64),season,closed,ranking.Select(n=>new UefaCoefficientSeasonAccounting.NationBefore(n.NationUid,season-1,new float[]{1,2,3,4,5,0},Bits(15),Bits(14))).ToArray(),
            entrants.Select(e=>new UefaCoefficientSeasonAccounting.ClubBefore(e.TeamUid,Nation(e.TeamUid),new[]{1000,1000,1000,1000,1000},Bits(38.55799865722656f),14473))
                .Append(new UefaCoefficientSeasonAccounting.ClubBefore(9999999,10053,new[]{0,0,0,0,0},Bits(1),55)).ToArray());
        var calculated=UefaCoefficientSeasonAccounting.Close(policy,actual,full,archive,baseline);var next=UefaCoefficientSeasonAccounting.Update(actual,calculated,policy);
        Check(UefaCoefficientSeasonAccounting.Close(policy,bound,full,archive,baseline).ClosedSeason.Sha256==calculated.ClosedSeason.Sha256,"actual sparse-state merge produces exact same closure as independently complete fixture book");
        Check(next.Accounting.Clubs.Length==entrants.Count+1&&next.Accounting.Nations.Length==52,"known nonplayers have club0 rows and zero-played nation uses explicit receipt instead of invalid denominator1");
        var zero=calculated.ClosedSeason.Receipt.Nations.Single(n=>n.NationUid==10053);Check(zero.PointsMilli==0&&zero.PlayedClubUids.Length==0&&zero.SeasonFloatBits==0,"complete full-season coverage proves zero-participant EPS explicitly");
        Check(calculated.ClosedSeason.Receipt.Clubs.Single(c=>c.TeamUid==9999999).TargetStoredMilli==2799,"nonplaying club decays old history and applies exact20percent FLOAT floor with2799milli precision");
        Check(calculated.ClosedSeason.Receipt.Clubs.All(c=>c.BeforeStoredMilli==14473||c.TeamUid==9999999),"independent cached FLOAT and INT beforeimages are preserved without reconciliation");
        foreach(var n in calculated.ClosedSeason.Receipt.Nations.Where(n=>n.PlayedClubUids.Length>0))Check(n.PlayedClubUids.Length==facts.SelectMany(f=>new[]{f.Home,f.Away}).Distinct().Count(u=>Nation(u)==n.NationUid),"denominator counts unique actually played clubs across all cups nation"+n.NationUid);
        int[] allPlayed=facts.SelectMany(f=>new[]{f.Home,f.Away}).Distinct().ToArray();
        Check(next.Accounting.AppliedEvents.Count(e=>e.Key.Kind==UefaLedgerKind.SeasonCoefficientStore)==allPlayed.Length,"cross-cup club season store exactly once per club");
        Check(next.Accounting.AppliedEvents.Count(e=>e.Key.RuleCode.StartsWith("coef-play/"))==2*facts.Length,"every actual side has a once-keyed full-score-bound participation event including losses");
        Check(!next.Accounting.AppliedEvents.Any(e=>e.Key.TeamUid==9999999),"nonplayer history decay never invents a stage membership or fixture ledger key");
        var qkeys=full.Annual!.State.Rounds.Select(r=>new UefaStageKey(UefaQualificationPlan.CompetitionUid(r.Key.Cup),season,r.NativeStage)).ToHashSet();
        Check(next.Accounting.AppliedEvents.Where(e=>e.Key.Kind==UefaLedgerKind.MatchCoefficient&&qkeys.Contains(e.Key.Stage)&&!e.Key.RuleCode.StartsWith("coef-play/")).All(e=>e.Key.RuleCode.EndsWith("/nation")),"qualifier score awards are federation-only");
        Check(next.Accounting.AppliedEvents.Where(e=>e.Key.Kind==UefaLedgerKind.MatchCoefficient&&e.Key.Stage.Stage==1&&!e.Key.RuleCode.StartsWith("coef-play/")).All(e=>e.Key.RuleCode.EndsWith("/nation")),"league-phase knockout play-off scores remain federation-only");
        var eps=UefaCoefficientSeasonAccounting.ReadEps(next,policy,season+1);Check(eps.Length==53&&eps.All(e=>e.Season==season&&e.SourceProofSha256==calculated.ClosedSeason.Sha256),"next annual EPS uses closed actual season and hash proof for all53 including explicit0");
        var repeated=UefaCoefficientSeasonAccounting.Close(policy,next,full,archive,baseline);Check(JsonSerializer.Serialize(repeated.Accounting)==JsonSerializer.Serialize(next.Accounting),"idempotent whole closure reuses exact ledger/history targets without double accrual");
        var wrongArchive=archive.ToArray();wrongArchive[16+24]^=1;Refuse(()=>UefaCoefficientSeasonAccounting.Close(policy,next,full,wrongArchive,baseline),"conflicting repeated actual score refuses even if outcome still wins");
        var partial=actual with{Draws=actual.Draws with{Fixtures=actual.Draws.Fixtures.Skip(1).ToArray()}};Refuse(()=>UefaCoefficientSeasonAccounting.Close(policy,partial,full,archive,baseline),"missing actual fixture coverage refuses before accounting");
        var unavailable=actual with{Draws=actual.Draws with{Fixtures=actual.Draws.Fixtures.Select((f,i)=>i==0?f with{Result=null}:f).ToArray()}};Refuse(()=>UefaCoefficientSeasonAccounting.Close(policy,unavailable,full,archive,baseline),"unknown actual score is not substituted with0draw");
        var bad=archive.ToArray();BinaryPrimitives.WriteInt32LittleEndian(bad.AsSpan(12,4),facts.Length-1);Refuse(()=>UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,bad,closed),"partial archive count refuses");
        bad=archive.ToArray();bad[^1]=1;Refuse(()=>UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,bad,closed),"unused archive tail must remain zero");
        bad=archive.ToArray();BinaryPrimitives.WriteUInt32LittleEndian(bad.AsSpan(16+24,4),archive[16+24]==2?0x007f00u:127u);Refuse(()=>UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,bad,closed),"decisive aggregate opposing native tie winner refuses");
        bad=archive.ToArray();int finalIndex=Enumerable.Range(0,facts.Length).First(i=>facts[i].Key.Stage.Stage==5);BinaryPrimitives.WriteUInt32LittleEndian(bad.AsSpan(16+finalIndex*28+20,4),((uint)season<<16)|300);Refuse(()=>UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,bad,closed),"final preceding actual semifinal refuses");
        Refuse(()=>UefaCoefficientSeasonAccounting.Close(policy,actual,full,archive,baseline with{ExistingClubs=baseline.ExistingClubs.Skip(1).ToArray()}),"played club without initialized native baseline refuses");
        Refuse(()=>UefaCoefficientSeasonAccounting.Close(policy,actual,full,archive,baseline with{Nations=baseline.Nations.Skip(1).ToArray()}),"missing federation native history refuses instead of default0");
        var tampered=next with{Accounting=next.Accounting with{Nations=next.Accounting.Nations.Select((n,i)=>i==0?n with{EntrantDenominator=n.EntrantDenominator+1}:n).ToArray()}};Refuse(()=>UefaCoefficientSeasonAccounting.ValidateClosure(tampered,policy,season),"mutated denominator refuses actual coverage replay");
        var detached=JsonSerializer.Deserialize<UefaDomainState>(JsonSerializer.SerializeToUtf8Bytes(next))!;UefaCoefficientSeasonAccounting.ValidateClosures(detached,policy);Check(detached.Accounting.Extra!.ContainsKey(UefaCoefficientSeasonAccounting.ClosureKey),"typed closure/float history targets survive detached JSON and full rules replay");
        UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(detached);Check(true,"Codec-style detached validation authenticates/replays frozen policy without external policy or IO");
        Refuse(()=>UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(detached with{Accounting=detached.Accounting with{Extra=null}}),"once-keyed coefficient ledger cannot lose required self-contained closure");
        // A native scheduler may play the logical first leg after the return.
        // Preserve sporting keys and require an archive-bound explicit receipt.
        var reordered=archive.ToArray();var secondKey=facts[0].Key with{Leg=2};int secondIndex=Array.FindIndex(facts,f=>f.Key==secondKey);
        Check(secondIndex>=0&&facts[0].Key.Leg==1,"controlled complete archive has logical qualifying leg pair");
        uint moved=facts[secondIndex].Date+1;BinaryPrimitives.WriteUInt32LittleEndian(reordered.AsSpan(16+20,4),moved);
        var reorderedFacts=UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,reordered,closed);
        Check(reorderedFacts[0].Key==facts[0].Key&&reorderedFacts[0].Date>reorderedFacts[secondIndex].Date
            &&reorderedFacts[0].Home==facts[0].Home&&reorderedFacts[0].HomeGoals==facts[0].HomeGoals,"native played order never swaps frozen leg identity or result");
        var reorderedActual=UefaCoefficientSeasonAccounting.BindActualArchive(sparse,policy,full,reordered,closed);
        var order=reorderedActual.Draws.Fixtures.Single(f=>f.Key==facts[0].Key).Extra![UefaCoefficientSeasonAccounting.NativeLegOrderKey]
            .Deserialize<UefaCoefficientSeasonAccounting.NativeLegOrder>()!;
        Check(order.Schema==1&&order.FirstLeg==facts[0].Key&&order.SecondLeg==facts[secondIndex].Key
            &&order.FirstPlayed>order.SecondPlayed&&order.ArchiveSha256.Length==64,"reordered native pair gains explicit complete-archive-bound receipt");
        Check(JsonSerializer.Serialize(reorderedActual)==JsonSerializer.Serialize(UefaCoefficientSeasonAccounting.BindActualArchive(reorderedActual,policy,full,reordered,closed)),"native leg-order receipt replay is idempotent");
        var reorderedPlanned=UefaCoefficientSeasonAccounting.Close(policy,reorderedActual,full,reordered,baseline);
        var reorderedNext=UefaCoefficientSeasonAccounting.Update(reorderedActual,reorderedPlanned,policy);
        Check(JsonSerializer.Serialize(reorderedNext.Accounting.Clubs)==JsonSerializer.Serialize(next.Accounting.Clubs)
            &&JsonSerializer.Serialize(reorderedNext.Accounting.Nations)==JsonSerializer.Serialize(next.Accounting.Nations),"played leg order does not change club or association coefficient awards");
        var reorderedDetached=JsonSerializer.Deserialize<UefaDomainState>(JsonSerializer.SerializeToUtf8Bytes(reorderedNext))!;
        UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(reorderedDetached);Check(true,"reordered native dates and receipt survive detached closure validation");
        UefaDomainState ReceiptVersion(UefaDomainState source,UefaCoefficientSeasonAccounting.NativeLegOrder? value)
            =>source with{Draws=source.Draws with{Fixtures=source.Draws.Fixtures.Select(f=>{
                if(f.Key!=facts[0].Key)return f;var extra=f.Extra is null?new Dictionary<string,JsonElement>():new(f.Extra);
                if(value is null)extra.Remove(UefaCoefficientSeasonAccounting.NativeLegOrderKey);
                else extra[UefaCoefficientSeasonAccounting.NativeLegOrderKey]=JsonSerializer.SerializeToElement(value);
                return f with{Extra=extra};}).ToArray()}};
        Refuse(()=>UefaCoefficientSeasonAccounting.ValidateClosure(ReceiptVersion(reorderedNext,null),policy,season),"missing reordered leg receipt refuses closed state");
        Refuse(()=>UefaCoefficientSeasonAccounting.ValidateClosure(ReceiptVersion(reorderedNext,order with{FirstPlayed=order.FirstPlayed.AddDays(1)}),policy,season),"changed reordered leg date refuses closure replay");
        Refuse(()=>UefaCoefficientSeasonAccounting.ValidateClosure(ReceiptVersion(reorderedNext,order with{ArchiveSha256=new string('0',64)}),policy,season),"foreign archive leg-order receipt refuses");
        Refuse(()=>UefaCoefficientSeasonAccounting.ValidateClosure(ReceiptVersion(next,order),policy,season),"unexpected leg-order receipt on chronological archive refuses");
        Refuse(()=>UefaCoefficientSeasonAccounting.BindActualArchive(actual,policy,full,reordered,closed),"archive cannot rewrite an already result-bearing frozen played date");
        File.WriteAllText(Path.Combine(folder,"OWNED_CLOSURE_RECEIPT.json"),JsonSerializer.Serialize(calculated.ClosedSeason,new JsonSerializerOptions{WriteIndented=true}));
        File.WriteAllText(Path.Combine(folder,"SEMANTIC_STAGE_BINDINGS.json"),JsonSerializer.Serialize(graph.Nodes.Take(19).Select(n=>new{NativeNode=n.Key,Source=UefaCoefficientSeasonAccounting.Bind(policy,n.Key)}),new JsonSerializerOptions{WriteIndented=true}));
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="PASS_PURE_OWNED_COEFFICIENT_SEASON_NOT_NATIVE_PROJECTION",Checks=passed.Count,Passed=passed,Matches=facts.Length,Clubs=next.Accounting.Clubs.Length,Nations=next.Accounting.Nations.Length,LedgerEvents=next.Accounting.AppliedEvents.Length,ZeroParticipantNations=1,ClosureSha256=calculated.ClosedSeason.Sha256},new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS",Checks=passed.Count,Matches=facts.Length,Ledger=next.Accounting.AppliedEvents.Length}));return 0;
    }
}
