using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class NativeAnnualProviderChecks
{
    private sealed class Memory
    {
        internal readonly Dictionary<uint,byte> Data=new();internal int Reads;
        internal Memory(JsonElement fixture){foreach(var s in fixture.GetProperty("Segments").EnumerateArray()){uint at=s.GetProperty("Address").GetUInt32();Put(at,Convert.FromBase64String(s.GetProperty("Base64").GetString()!));}}
        internal void Put(uint at,byte[] b){for(int i=0;i<b.Length;i++)Data[at+(uint)i]=b[i];}
        internal void U(uint at,uint value){byte[] b=new byte[4];BinaryPrimitives.WriteUInt32LittleEndian(b,value);Put(at,b);}
        internal byte[] Read(uint at,int count){Reads++;var b=new byte[count];for(int i=0;i<count;i++)if(!Data.TryGetValue(at+(uint)i,out b[i]))throw new InvalidDataException("Unmapped owned provider memory");return b;}
    }
    public static int Main(string[] args)
    {
        string folder=args[0];Directory.CreateDirectory(folder);
        using var fixtureDoc=JsonDocument.Parse(File.ReadAllBytes(args[1]));using var sourceDoc=JsonDocument.Parse(File.ReadAllBytes(args[2]));
        var fixture=fixtureDoc.RootElement;var source=sourceDoc.RootElement;byte[] registry=File.ReadAllBytes(args[3]);
        string accessText=File.ReadAllText(args[4]);var canonicalAccess=UefaAccessList.Parse(accessText);byte[] sourceFull=File.ReadAllBytes(args[5]);byte[] initialPhase=File.ReadAllBytes(args[6]);
        var passed=new List<string>();void Check(bool yes,string label){if(!yes)throw new Exception(label);passed.Add(label);}
        void Refuse(Action action,string label){try{action();}catch(InvalidDataException){Check(true,label);return;}throw new Exception("Accepted "+label);}
        int pid=source.GetProperty("Pid").GetInt32();uint date=source.GetProperty("PackedDate").GetUInt32();
        Memory NewMemory(bool includeConference=true){var m=new Memory(fixture);if(includeConference){
                // Actual ordinary142757 has no Conference COMP. This one
                // explicitly OWNED EXT-shaped fixture record closes that gap.
                const uint comp=0x79000000,data=0x79001000;uint template=source.GetProperty("Competitions").EnumerateArray().Single(c=>c.GetProperty("Uid").GetInt32()==1301396).GetProperty("Address").GetUInt32();
                m.Put(comp,m.Read(template,0x140));m.U(comp+0x14,99000001);m.U(comp+0x2C,0);m.U(comp+0xE0,0);
                uint head=fixture.GetProperty("CompHeader").GetUInt32();int count=BinaryPrimitives.ReadInt32LittleEndian(m.Read(head+8,4));uint old=BinaryPrimitives.ReadUInt32LittleEndian(m.Read(head+4,4));
                var entries=new byte[(count+1)*4];m.Read(old,count*4).CopyTo(entries,0);BinaryPrimitives.WriteUInt32LittleEndian(entries.AsSpan(count*4,4),comp);m.Put(data,entries);m.U(head+4,data);m.U(head+8,(uint)count+1);m.U(head+12,(uint)count+1);
            }return m;}
        UefaAnnualInputSnapshot Snapshot(Memory m,uint observed)=>UefaAnnualNativeInputReader.ReadSnapshot(m.Read,registry,pid,observed,UefaAnnualInputSnapshot.ExecutableSha256);
        var baselineSnapshot=Snapshot(NewMemory(),date);
        var oldPhase=UefaNativeRuntimeImage.Read(sourceFull.AsSpan(24,UefaNativeRuntimeImage.ByteLength).ToArray());
        int[] oldUids=oldPhase.Cups.SelectMany(c=>c.Slots).ToArray();int[] preferred={600,1736,868};
        var pool=baselineSnapshot.Clubs.Where(c=>c.SeniorEligible&&baselineSnapshot.Ranking.Any(r=>r.NationUid==c.AssociationNationUid)).Select(c=>c.TeamUid).Except(preferred).Take(105).Concat(preferred).ToArray();
        var map=oldUids.Select((u,i)=>(Old:u,New:pool[i])).ToDictionary(x=>x.Old,x=>x.New);
        for(int c=0;c<3;c++){int prior=map.Single(p=>p.Value==preferred[c]).Key;int winner=oldPhase.Cups[c].Winners[22];(map[prior],map[winner])=(map[winner],map[prior]);}
        byte[] Remap(byte[] original){var b=original.ToArray();for(int i=0;i+4<=b.Length;i+=4){int value=BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(i,4));if(map.TryGetValue(value,out int uid))BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(i,4),uid);}
            int phaseOffset=b.Length==UefaNativeRuntimeImage.ByteLength?0:24;
            for(int c=0;c<3;c++){int ledger=phaseOffset+11700+c*7208,count=BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(ledger,4));
                for(int e=0;e<count;e++){int at=ledger+296+e*48;int a=BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4)),z=BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at+4,4));
                    if(a>z)for(int k=0;k<12;k+=2){int left=BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at+k*4,4)),right=BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at+(k+1)*4,4));BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at+k*4,4),right);BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at+(k+1)*4,4),left);}}}return b;}
        sourceFull=Remap(sourceFull);BinaryPrimitives.WriteInt32LittleEndian(sourceFull.AsSpan(8,4),2008);
        var emptyBook=new UefaSeedingBook(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>());
        var full=UefaNativeFullImage.Read(sourceFull,emptyBook);Check(full.Phase.Cups.Select(c=>c.Winners[22]).SequenceEqual(preferred),"owned completed source frame has three actual-frame winners mapped to eligible UIDs");
        var world=new UefaWorldKey(338370,0,2007,1,new string('A',64),new[]{1301394,1301396,99000001});
        UefaDomainState State(UefaSeedingBook book)=>new(new(world,Array.Empty<UefaStageState>()),new(Array.Empty<UefaPairTable>(),Array.Empty<UefaFixtureState>(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),book,new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()));
        UefaAnnualOwnerContext Context(byte[] frame,UefaSeedingBook? book=null,bool initial=false,uint? observed=null,int sourceYear=2008){var state=State(book??emptyBook);uint packed=observed??date;
            var envelope=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),sourceYear,1,UefaAnnualInputSnapshot.ExecutableSha256,new string('B',64));
            var publisher=new UefaStatePublisher(Guid.NewGuid(),envelope,world);var checkpoint=publisher.ReadPublished(publisher.RuntimeEpoch);
            byte[] h=new byte[64];void Put(int n,uint v)=>BinaryPrimitives.WriteUInt32LittleEndian(h.AsSpan(n,4),v);
            Put(0,initial?2u:1u);Put(4,UefaPrivateAnnualTransport.Size);Put(8,1);Put(12,1);Put(16,1);Put(20,1);Put(24,UefaNativeFullImage.Header(frame).Epoch);Put(28,UefaNativeFullImage.Header(frame).Watermark);Put(32,(uint)sourceYear);Put(36,(uint)(initial?sourceYear:sourceYear+1));Put(40,world.Token);Put(44,packed);Put(48,1301394);
            return new(new(h,frame),checkpoint,state);}
        var context=Context(sourceFull);int guards=0,initCalls=0,epsCalls=0,holderCalls=0;bool stale=false,pending=true;int[] selected=Array.Empty<int>();
        var oracleBook=emptyBook;int oracleFactors=0;var oraclePreparation=baselineSnapshot.PrepareSeason(2009,2008);
        foreach(var country in oraclePreparation.Countries){var candidates=country.FallbackCandidates.Select(c=>(c.TeamUid,c.Reputation)).ToArray();int Random(int n)=>oracleFactors++%31;
            oracleBook=country.CountryPool?UefaDomesticQualification.GetOrCreateCountryFallback(oracleBook,country.NationUid,2009,candidates,Random).Book:UefaDomesticQualification.GetOrCreateFallback(oracleBook,country.NationUid,2009,country.LeagueUid,candidates,Random).Book;}
        var oracleRanking=baselineSnapshot.ReadRankingInputs(true,2009,baselineSnapshot.Ranking.Select(r=>new UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints(r.NationUid,2008,100000-r.Rank,new string('C',64))));
        var oracle=UefaSeasonAccessPlanner.Plan(canonicalAccess,2009,oracleRanking,baselineSnapshot.PrepareSeason(2009,2008,frozenFallbacks:oracleBook.DomesticFallbacks).ReadPlannerInputs(),preferred.Select((u,i)=>new UefaTitleholder(new[]{1301394,1301396,99000001}[i],2008,u)).ToArray(),baselineSnapshot.ReadAllocationMuScores(),true);
        var nominal=canonicalAccess.Nominal(oracleRanking,false);
        File.WriteAllText(Path.Combine(folder,"ACTUAL_POOL_ALLOCATION_DIAGNOSTIC.json"),JsonSerializer.Serialize(new{oracle.Vacancies,oracle.Overflow,oracle.Rebalance.UnfilledWindows,
            LastAssignedRank=nominal.Associations.Max(a=>a.Rank),Associations=nominal.Associations.Select(a=>new{a.NationUid,a.Rank}),ReferenceNoRankLines=accessText.Split('\n').Where(l=>l.TrimStart().StartsWith("special ")&&l.Contains("no_rank")).ToArray()},new JsonSerializerOptions{WriteIndented=true}));
        Check(oracle.Vacancies.Sum(v=>v.Count)==3&&nominal.Associations.Max(a=>a.Rank)==52,"actual53-country pool leaves CLQ1one and Conference two unassigned units rather than inventing a54th nation");
        var access=canonicalAccess;
        Check(access.SourceRecordSha256==UefaSeasonAccessPlanner.ReviewedByeAccessRecordSha256&&System.Text.Encoding.UTF8.GetByteCount(access.SourceRecord)==6386,"exact bounded canonical access record is preserved and globally pinned");
        void Guard(UefaAnnualOwnerContext c){guards++;if(stale||c.Request.WorldToken!=c.State.Runs.World.Token||c.Checkpoint.RuntimeEpoch==Guid.Empty)throw new InvalidDataException("Owned held-source mismatch");}
        UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints[] Eps(UefaAnnualOwnerContext c,UefaAnnualInputSnapshot s){epsCalls++;return s.Ranking.Select(r=>new UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints(r.NationUid,c.Request.TargetYear-1,100000-r.Rank,new string('C',64))).ToArray();}
        UefaTitleholder[] Holders(UefaAnnualOwnerContext c){holderCalls++;return preferred.Select((u,i)=>new UefaTitleholder(new[]{1301394,1301396,99000001}[i],c.Request.TargetYear-1,u)).ToArray();}
        UefaNativeCoefficientInitImage Receipt(UefaAnnualInputSnapshot s,int year,int[] ids){byte[] b=new byte[UefaNativeCoefficientInitImage.ByteLength];void Put(int at,int v)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),v);
            Put(0,1);Put(4,b.Length);Put(8,year);Put(12,ids.Length);var clubs=s.Clubs.ToDictionary(c=>c.TeamUid);
            for(int i=0;i<ids.Length;i++){var c=clubs[ids[i]];int at=16+i*48;bool known=c.Coefficient.Existing;float points=known?c.Coefficient.NativePoints!.Value:0.75f;
                Put(at,c.TeamUid);Put(at+4,c.AssociationNationUid!.Value);Put(at+8,c.AssociationNationUid.Value);Put(at+12,BitConverter.SingleToInt32Bits(points));Put(at+16,known?c.Coefficient.NativeMilli!.Value:750);
                int[] history=known?c.Coefficient.RecentFirstMilli.ToArray():new[]{750,0,0,0,0};Put(at+20,history.Length);for(int j=0;j<history.Length;j++)Put(at+24+j*4,history[j]);Put(at+44,known?0:7);}
            return UefaNativeCoefficientInitImage.Read(b,s,year,ids);}
        UefaNativeCoefficientInitImage? Initialize(UefaAnnualOwnerContext c,UefaAnnualInputSnapshot s,int year,int[] ids){initCalls++;selected=ids.ToArray();if(pending)return null;return Receipt(s,year,ids);}
        UefaAnnualNativeProvider Provider(Memory m,Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot,UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints[]>? epsOverride=null,
            Func<UefaAnnualOwnerContext,UefaTitleholder[]>? holdersOverride=null,Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot,int,int[],UefaNativeCoefficientInitImage?>? initOverride=null,
            Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot.CompletedTable[]>? retained=null,UefaFirstDrawCoefficients? firstDraw=null,
            UefaInitialDomesticResults? initialDomestic=null)=>new(m.Read,registry,access,pid,UefaAnnualInputSnapshot.ExecutableSha256,Guard,c=>c.Request.TargetYear-1,epsOverride??Eps,holdersOverride??Holders,initOverride??Initialize,retained,firstDraw,initialDomestic);
        Refuse(()=>Provider(NewMemory(false)).Prepare(context),"unmodified retained ordinary source honestly refuses missing Conference COMP");
        Refuse(()=>UefaSeasonAccessPlanner.Freeze(oracleBook,access,2009,oracleRanking,baselineSnapshot.PrepareSeason(2009,2008,frozenFallbacks:oracleBook.DomesticFallbacks).ReadPlannerInputs(),preferred.Select((u,i)=>new UefaTitleholder(new[]{1301394,1301396,99000001}[i],2008,u)).ToArray(),baselineSnapshot.ReadAllocationMuScores(),true),"legacy Freeze still refuses missing units without approved policy and actual draw metadata");
        var draft=Provider(NewMemory()).Prepare(context);Check(draft.FactorCount==647&&epsCalls==1&&holderCalls==0,"canonical access plus owned Conference record budgets647 factors and ordinary holders come only from source finals");
        byte[] factors=Enumerable.Range(0,draft.FactorCount).Select(i=>(byte)(i%31)).ToArray();Check(draft.Complete(factors) is null&&initCalls==1,"provider retains plan while selected native initialization awaits command4");
        int[] firstSelected=selected.ToArray();int beforeGuards=guards;Check(draft.Complete(factors) is null&&initCalls==2&&selected.SequenceEqual(firstSelected)&&epsCalls==1,"waiting tick retains exact cohort plan and verified EPS without reallocation");
        Refuse(()=>draft.Complete(factors.Select((v,i)=>(byte)(i==0?30:v)).ToArray()),"changed factor bytes cannot reroll while native initialization is pending");
        pending=false;var result=draft.Complete(factors)!;var plan=result.AnnualAccessPlans!.Single();Check(plan.DrawClubs is not null&&plan.IncludeEps&&plan.Ranking.Length==53,"complete selected receipt freezes metadata and required EPS in the annual plan");
        Check(firstSelected.Length==234&&plan.Entrants.Select(e=>e.TeamUid).ToHashSet().SetEquals(firstSelected)&&plan.Byes is {Length:3},"three real early BYEs retain exactly234 existing entrants and add no club or federation");
        Check(plan.Shape.ChampionsPathClubs==oracle.Rebalance.Shape.ChampionsPathClubs-1&&plan.Shape.ConferenceEarlyClubs==oracle.Rebalance.Shape.ConferenceEarlyClubs-2,"remove missing association units and recompute exact Nminus1 Jminus2 shape");
        var d8=Comparer<UefaQualifyingClubMetadata>.Create((a,b)=>UefaNativeQualifyingMetadata.Compare(a,b,plan.Ranking));
        foreach(var group in plan.Byes!.GroupBy(b=>b.Cup)){
            int from=group.Key==UefaQualifyingCup.Champions?7:3;int[] best=oracle.Entrants.Where(e=>e.CompetitionUid==UefaQualificationPlan.CompetitionUid(group.Key)&&e.Seed==from).Select(e=>plan.DrawClubs!.Single(d=>d.TeamUid==e.TeamUid)).OrderBy(d=>d,d8).Take(group.Count()).Select(d=>d.TeamUid).ToArray();
            Check(group.Select(b=>b.TeamUid).SequenceEqual(best),"approved BYEs choose highest actual stored draw coefficient with identical D8 tie order cup"+group.Key);
        }
        Refuse(()=>UefaSeasonAccessPlanner.ValidateFrozen(plan with{Byes=plan.Byes!.Select((b,i)=>i==0?b with{CoefficientMilli=b.CoefficientMilli+1}:b).ToArray()},result),"altered BYE native coefficient receipt refuses reference replay");
        Refuse(()=>UefaSeasonAccessPlanner.ValidateFrozen(plan with{Byes=plan.Byes!.Select((b,i)=>i==0?b with{TeamUid=999999}:b).ToArray()},result),"invented BYE UID refuses reference replay");
        var badExtra=new Dictionary<string,JsonElement>(plan.Extra!){["ByeReferenceAccessRecordSha256"]=JsonSerializer.SerializeToElement(new string('0',64))};Refuse(()=>UefaSeasonAccessPlanner.ValidateFrozen(plan with{Extra=badExtra},result),"altered BYE source policy hash refuses");
        Refuse(()=>UefaSeasonAccessPlanner.ValidateFrozen(plan with{Byes=null},result),"removing typed BYEs while retaining source proof refuses");
        Refuse(()=>UefaSeasonAccessPlanner.ValidateFrozen(plan with{Byes=Array.Empty<UefaAnnualBye>()},result),"empty BYE trace cannot bypass original allocation replay");
        var unknown=plan.DrawClubs!.Select((m,i)=>i==0?m with{NativeCoefficientPoints=null}:m).ToArray();Refuse(()=>UefaSeasonAccessPlanner.ResolveByes(oracle,unknown,plan.Ranking),"unknown nullable native draw coefficient cannot become a BYE score0");
        var top=plan.DrawClubs![0] with{CoefficientMilli=10000,RecentSeasonMilli=new long[]{50,40}};var lower=plan.DrawClubs![0] with{CoefficientMilli=9999,RecentSeasonMilli=new long[]{999,999}};
        Check(UefaNativeQualifyingMetadata.Compare(top,lower,plan.Ranking)<0,"BYE D8 comparison starts with stored native INT rather than FLOAT or allocationmu");
        Check(UefaNativeQualifyingMetadata.Compare(top,top with{RecentSeasonMilli=new long[]{50,39}},plan.Ranking)<0,"BYE D8 ties use latest-first native season history");
        var qualification=UefaQualifyingSeason.Begin(plan);var graph=UefaQualificationPlan.Build(plan.Shape);
        foreach(var node in graph.Nodes.Where(n=>n.Key.Round!=UefaQualifyingRound.LeaguePhase)){
            int[] field=UefaQualifyingSeason.Field(plan,qualification,node.Key)!;int[]? extraDraw=node.Key==graph.Nodes[0].Key?Enumerable.Range(0,graph.ExtraConferenceQ3Losers).ToArray():null;
            qualification=UefaQualifyingSeason.Draw(plan,qualification,node.Key,field,extraDraw);
            qualification=UefaQualifyingSeason.Complete(plan,qualification,node.Key,plan.Season,qualification.Rounds.Single(r=>r.Key==node.Key).NativeStage,field.Where((_,i)=>i%2==0).ToArray());
        }
        Check(qualification.Rounds.All(r=>r.Results is not null)&&graph.Nodes.Where(n=>n.Key.Round==UefaQualifyingRound.LeaguePhase).All(n=>UefaQualifyingSeason.Field(plan,qualification,n.Key) is {Length:36}),"approved BYE shape runs all19 managed qualifying rounds and produces all three36-club phases without dummy results for BYEs");
        byte[] frozenBytes=JsonSerializer.SerializeToUtf8Bytes(result);var restored=JsonSerializer.Deserialize<UefaSeedingBook>(frozenBytes)!;UefaSeasonAccessPlanner.ValidateFrozen(restored.AnnualAccessPlans!.Single(),restored);
        Check(restored.AnnualAccessPlans![0].Byes!.Select(b=>b.TeamUid).SequenceEqual(plan.Byes!.Select(b=>b.TeamUid)),"typed BYE receipts and bounded reference record survive detached JSON and original-input replay");
        Check(plan.Holders.Select(h=>h.TeamUid).Order().SequenceEqual(preferred.Order()),"ordinary allocation uses all three source-frame final winners");
        Check(plan.Domestic.Length==53&&result.DomesticFallbacks!.Length==53&&plan.Domestic.All(d=>d.Source==UefaDomesticResultSource.FrozenReputationFallback),"all53 exact country fallback orders are retained as fallback not sporting tables");
        var missing=baselineSnapshot.Clubs.Where(c=>!c.Coefficient.Existing).Select(c=>c.TeamUid).ToHashSet();Check(plan.DrawClubs!.Where(c=>missing.Contains(c.TeamUid)).All(c=>c.NativeCoefficientPoints==0.75f&&c.Initialization is not null&&plan.Scores.Single(s=>s.TeamUid==c.TeamUid).CoefficientTenths==0),"positive initialized DRAW metadata never rewrites original missing allocationmu0");
        int completedCalls=initCalls;var again=draft.Complete(factors)!;Check(initCalls==completedCalls&&guards>beforeGuards,"completed draft reuses frozen result while reasserting held source");
        again.AnnualAccessPlans![0].Entrants[0]=again.AnnualAccessPlans[0].Entrants[0] with{TeamUid=999999};Check(draft.Complete(factors)!.AnnualAccessPlans![0].Entrants[0].TeamUid!=999999,"returned nested arrays cannot mutate provider's frozen result");
        stale=true;Refuse(()=>draft.Complete(factors),"stale held source refuses even an already completed result");stale=false;
        int capturedReads=0;var reuseMemory=NewMemory();var reuse=Provider(reuseMemory,(_,_)=>throw new Exception("EPS rerun"),_=>throw new Exception("holder rerun"),(_,_,_,_)=>throw new Exception("initializer rerun")).Prepare(Context(sourceFull,result));
        capturedReads=reuseMemory.Reads;Check(reuse.FactorCount==0&&reuse.Complete(Array.Empty<byte>())!.AnnualAccessPlans!.Single().Entrants.SequenceEqual(plan.Entrants)&&capturedReads>0,"frozen complete plan reuse still captures actual native identity but consumes no factors or callbacks");
        Refuse(()=>Provider(NewMemory(),(_,s)=>s.Ranking.Take(52).Select(r=>new UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints(r.NationUid,2008,1,new string('C',64))).ToArray()).Prepare(context),"missing one verified EPS federation refuses before factors");
        Refuse(()=>Provider(NewMemory(),(_,s)=>s.Ranking.Select(r=>new UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints(r.NationUid,2007,1,new string('C',64))).ToArray()).Prepare(context),"wrong verified EPS year refuses");
        Refuse(()=>draft.Complete(factors[..^1]),"short native factor batch refuses");
        var initialFull=new byte[64372];void Set(byte[] b,int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),value);Set(initialFull,0,2);Set(initialFull,4,64372);Set(initialFull,8,2008);Set(initialFull,16,4);Remap(initialPhase).CopyTo(initialFull,24);
        int epsBeforeInitial=epsCalls;
        var initialContext=Context(initialFull,initial:true);var first=Provider(NewMemory()).Prepare(initialContext);var firstResult=first.Complete(Enumerable.Range(0,first.FactorCount).Select(i=>(byte)(i%31)).ToArray());Check(firstResult is not null&&holderCalls==1,"source4 initial allocation requires explicit configured three holders and full qualifiers");
        Check(epsCalls==epsBeforeInitial&&firstResult!.AnnualAccessPlans![0].Extra!.ContainsKey("InitialAssociationHistoryReceipts")
            &&firstResult.AnnualAccessPlans[0].Ranking.Single(r=>r.NationUid==765).PreviousSeasonMilli==21437,
            "initial source4 uses exact dated native historical EPS rather than an arbitrary current-season callback");
        var nativeInitial=firstResult!.AnnualAccessPlans![0];
        // Explicitly OWNED dataset, not a source claim about any real club.
        var currentRows=nativeInitial.DrawClubs!.Select((r,i)=>new UefaFirstDrawCoefficients.Row(r.TeamUid,r.NationUid,
            1000000L+i*1000,new long[]{1000000L+i*1000,0,0,0,0},"RANK_ROW_EXACT_ANNUAL",JsonSerializer.SerializeToElement(new{Owned=true}))).ToArray();
        var currentNations=nativeInitial.Ranking.Select((r,i)=>new UefaFirstDrawCoefficients.Nation(r.NationUid,100000+i*1000,(100000+i*1000)/5)).ToArray();
        var currentDataset=new UefaFirstDrawCoefficients.Dataset(1,"2026/27",new[]{new UefaFirstDrawCoefficients.Source("https://example.invalid/owned-club",new string('a',64)),new UefaFirstDrawCoefficients.Source("https://example.invalid/owned-country",new string('b',64))},currentRows,currentNations);
        byte[] currentBytes=JsonSerializer.SerializeToUtf8Bytes(currentDataset);string currentSha=Convert.ToHexString(SHA256.HashData(currentBytes)).ToLowerInvariant();
        var currentDraw=new UefaFirstDrawCoefficients(currentBytes,currentSha);
        var currentDraft=Provider(NewMemory(),firstDraw:currentDraw).Prepare(initialContext);
        var currentBook=currentDraft.Complete(Enumerable.Range(0,currentDraft.FactorCount).Select(i=>(byte)(i%31)).ToArray())!;
        var currentPlan=currentBook.AnnualAccessPlans!.Single();
        Check(JsonSerializer.Serialize(nativeInitial.Ranking)==JsonSerializer.Serialize(currentPlan.Ranking)
            &&JsonSerializer.Serialize(nativeInitial.Scores)==JsonSerializer.Serialize(currentPlan.Scores),"current first-draw coefficients preserve native association access/EPS and allocationmu histories");
        Check(currentPlan.DrawClubs!.All(r=>r.CoefficientMilli==currentRows.Single(c=>c.TeamUid==r.TeamUid).EffectiveTotalMilli
            &&r.NativeCoefficientPoints==nativeInitial.DrawClubs!.Single(n=>n.TeamUid==r.TeamUid).NativeCoefficientPoints
            &&r.Initialization==nativeInitial.DrawClubs!.Single(n=>n.TeamUid==r.TeamUid).Initialization),"first current draw overrides only effective seed/recent5 while keeping native FLOAT/constructor provenance");
        var currentRanking=UefaFirstDrawCoefficients.ValidateFrozen(currentPlan);
        Check(currentRanking.Select(r=>r.NationUid).SequenceEqual(currentNations.OrderByDescending(n=>n.TotalMilli).Select(n=>n.NationUid))
            &&!currentRanking.Select(r=>r.NationUid).SequenceEqual(currentPlan.Ranking.Select(r=>r.NationUid)),"D8 country tie ranking is explicitly separate from native access ranking");
        var persistedCurrent=JsonSerializer.Deserialize<UefaSeedingBook>(JsonSerializer.SerializeToUtf8Bytes(currentBook))!;
        UefaSeasonAccessPlanner.ValidateFrozen(persistedCurrent.AnnualAccessPlans!.Single(),persistedCurrent);
        Check(UefaNativeQualifyingMetadata.Encode(persistedCurrent.AnnualAccessPlans!.Single()).SequenceEqual(UefaNativeQualifyingMetadata.Encode(currentPlan)),"first draw source/ranking/BYEs remain identical after detached companion serialization");
        Refuse(()=>new UefaFirstDrawCoefficients(currentBytes,new string('0',64)),"first-draw dataset hash mismatch refuses before native writes");
        var incompleteDataset=currentDataset with{Rows=currentRows.Skip(1).ToArray()};byte[] incompleteBytes=JsonSerializer.SerializeToUtf8Bytes(incompleteDataset);
        Refuse(()=>new UefaFirstDrawCoefficients(incompleteBytes,Convert.ToHexString(SHA256.HashData(incompleteBytes))).Apply(2008,nativeInitial.DrawClubs!),"unmapped current coefficient never silently uses native or zero");
        var tamperedCurrent=currentPlan with{DrawClubs=currentPlan.DrawClubs!.Select((r,i)=>i==0?r with{CoefficientMilli=r.CoefficientMilli+1}:r).ToArray()};
        Refuse(()=>UefaNativeQualifyingMetadata.Encode(tamperedCurrent),"changed first-draw total refuses frozen dataset replay");
        var noInitialExtra=new Dictionary<string,JsonElement>(currentPlan.Extra!);noInitialExtra.Remove("InitialAssociationHistoryReceipts");
        Refuse(()=>UefaNativeQualifyingMetadata.Encode(currentPlan with{Extra=noInitialExtra}),"external current coefficients cannot masquerade as later-season native history");
        var ordinaryWithCurrent=Provider(NewMemory(),firstDraw:currentDraw).Prepare(context);
        var ordinaryWithCurrentBook=ordinaryWithCurrent.Complete(factors)!;
        Check(!ordinaryWithCurrentBook.AnnualAccessPlans!.Single().Extra!.ContainsKey(UefaFirstDrawCoefficients.Key),"ordinary annual seasons use career coefficients even when deployment retains first-draw dataset");
        Refuse(()=>Provider(NewMemory(),holdersOverride:_=>Array.Empty<UefaTitleholder>()).Prepare(initialContext),"initial mode never guesses absent Conference holder");
        var febMemory=NewMemory();uint feb=(2009u<<16)|31;febMemory.U(0x01B1EE14,feb);var febDraft=Provider(febMemory).Prepare(Context(initialFull,initial:true,observed:feb));Check(febDraft.FactorCount==647,"February start uses independently supplied actualCOMP2008 instead of deriving2009 from calendar date");
        var wrongYear=NewMemory();foreach(var c in source.GetProperty("Competitions").EnumerateArray().Where(c=>new[]{1301394,1301396,99000001}.Contains(c.GetProperty("Uid").GetInt32())))wrongYear.Put(c.GetProperty("Address").GetUInt32()+0xD8,new byte[]{0xD7,7});Refuse(()=>Provider(wrongYear).Prepare(context),"actual UEFA COMP year disagreement refuses before EPS/factors");
        var badFrame=sourceFull.ToArray();Set(badFrame,16,4);Refuse(()=>Provider(NewMemory()).Prepare(Context(badFrame)),"ordinary mode refuses source4 rather than inventing finals");
        bool afterEps=false;Refuse(()=>Provider(NewMemory(),(c,s)=>{var rows=Eps(c,s);stale=true;afterEps=true;return rows;}).Prepare(context),"held-source guard runs immediately after EPS callback");stale=false;Check(afterEps,"EPS callback reached only inside source guards");
        Refuse(()=>Provider(NewMemory(),retained:_=>{stale=true;return Array.Empty<UefaAnnualInputSnapshot.CompletedTable>();}).Prepare(context),"held-source guard runs immediately after retained-table callback");stale=false;
        Refuse(()=>Provider(NewMemory(),holdersOverride:c=>{var rows=Holders(c);stale=true;return rows;}).Prepare(initialContext),"held-source guard runs immediately after initial-holder callback");stale=false;
        var staleInit=Provider(NewMemory(),initOverride:(_,_,_,_)=>{stale=true;return null;}).Prepare(context);Refuse(()=>staleInit.Complete(Enumerable.Range(0,staleInit.FactorCount).Select(i=>(byte)(i%31)).ToArray()),"held-source guard runs after pending constructor callback before returning null");stale=false;
        var captureMemory=NewMemory();bool firstRead=true;var captureProvider=new UefaAnnualNativeProvider((at,n)=>{var b=captureMemory.Read(at,n);if(firstRead){firstRead=false;stale=true;}return b;},registry,access,pid,UefaAnnualInputSnapshot.ExecutableSha256,Guard,c=>c.Request.TargetYear-1,Eps,Holders,Initialize);
        Refuse(()=>captureProvider.Prepare(context),"held-source guard runs immediately after actual memory capture");stale=false;
        {
            var bootstrapMemory=NewMemory();uint bootstrapDate=(2006u<<16)|212;
            bootstrapMemory.U(0x01B1EE14,bootstrapDate);
            uint seedAddress=source.GetProperty("Seeding").GetProperty("Address").GetUInt32();
            bootstrapMemory.U(seedAddress+0x1C,(2007u<<16)|165);
            foreach(var row in source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray()){
                uint ptr=row.GetProperty("RowPointer").GetUInt32();
                bootstrapMemory.Put(ptr+0x1C,bootstrapMemory.Read(ptr+0x10,4));
            }
            var bootstrapSnapshot=Snapshot(bootstrapMemory,bootstrapDate);
            foreach(var comp in bootstrapSnapshot.Competitions.Where(c=>new[]{1301394,1301396,99000001}.Contains(c.Uid)))
                bootstrapMemory.Put(comp.Pointer+0xD8,new byte[]{0xD7,7});
            bootstrapSnapshot=Snapshot(bootstrapMemory,bootstrapDate);
            var bootstrapProjection=UefaNativeCoefficientProjectionImage.EncodeInitial(bootstrapSnapshot,
                UefaCoefficientPolicy.LoadPinned(System.Text.Encoding.UTF8.GetBytes(accessText)),new(2007,123,456,1,1,1));
            Check(bootstrapProjection.Nations.Length==53&&bootstrapProjection.Nations.All(n=>n.Before.HistoryBits.SequenceEqual(n.After.HistoryBits)),
                "first2007 cache projection accepts explicit preloaded source and preserves all53 six-slot histories");
            var bootstrapFull=initialFull.ToArray();Set(bootstrapFull,8,2007);
            var bootstrapContext=Context(bootstrapFull,initial:true,observed:bootstrapDate,sourceYear:2007);
            var bootstrapDraft=Provider(bootstrapMemory,initOverride:(_,s,y,ids)=>Receipt(s,y,ids)).Prepare(bootstrapContext);
            var bootstrapBook=bootstrapDraft.Complete(Enumerable.Range(0,bootstrapDraft.FactorCount).Select(i=>(byte)(i%31)).ToArray())!;
            var bootstrapPlan=bootstrapBook.AnnualAccessPlans!.Single();
            var bootstrapHistory=bootstrapPlan.Extra!["InitialAssociationHistoryReceipts"].Deserialize<UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt[]>()!;
            Check(bootstrapPlan.Season==2007&&bootstrapHistory.Length==53&&bootstrapHistory.All(h=>h.HistoryIndex==5
                &&h.SourceKind==UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt.Preloaded&&h.Season==2006),
                "full first2007 allocation freezes explicit slot5 EPS provenance for every federation");
            Check(bootstrapPlan.Ranking.All(n=>n.PreviousSeasonMilli==bootstrapSnapshot.ReadInitialAllocationHistoryEps(2007).Single(h=>h.NationUid==n.NationUid).PointsMilli),
                "full first2007 plan EPS agrees with exact preloaded source rather than prior slot4");
            var persistedBootstrap=JsonSerializer.Deserialize<UefaSeedingBook>(JsonSerializer.SerializeToUtf8Bytes(bootstrapBook))!;
            var replayBootstrap=Provider(bootstrapMemory,epsOverride:(_,_)=>throw new Exception("Unexpected bootstrap EPS callback"),
                holdersOverride:_=>throw new Exception("Unexpected bootstrap holders rerun"),initOverride:(_,_,_,_)=>throw new Exception("Unexpected bootstrap initializer rerun"))
                .Prepare(Context(bootstrapFull,persistedBootstrap,initial:true,observed:bootstrapDate,sourceYear:2007));
            Check(replayBootstrap.FactorCount==0&&replayBootstrap.Complete(Array.Empty<byte>())!.AnnualAccessPlans!.Single().Season==2007,
                "saved first2007 plan revalidates exact EPS receipts without source callbacks or new factors");
            uint rotatedDate=(2007u<<16)|180;bootstrapMemory.U(0x01B1EE14,rotatedDate);
            bootstrapMemory.U(seedAddress+0x1C,(2008u<<16)|166);
            foreach(var n in bootstrapSnapshot.Ranking){
                uint history=BinaryPrimitives.ReadUInt32LittleEndian(bootstrapMemory.Read(n.NationPointer+0x1C0,4));
                var rotated=n.History.Skip(1).Append(0f).ToArray();
                for(int k=0;k<6;k++)bootstrapMemory.Put(history+(uint)(k*4),BitConverter.GetBytes(rotated[k]));
                uint row=source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray()
                    .Single(x=>x.GetProperty("NationUid").GetInt32()==n.NationUid).GetProperty("RowPointer").GetUInt32();
                bootstrapMemory.Put(row+0x1C,bootstrapMemory.Read(row+0x10,4));
                bootstrapMemory.Put(row+0x10,BitConverter.GetBytes(rotated.Take(5).Aggregate(0f,(sum,value)=>(float)(sum+value))));
            }
            // Native caller qsorts row pointers AFTER E20E20 and BEFORE the
            // new first-plan boundary at E1C4F0. Preserve source-order ties.
            uint rowArray=BinaryPrimitives.ReadUInt32LittleEndian(bootstrapMemory.Read(seedAddress+0x58,4));
            var rotatedRows=source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray()
                .Select(x=>x.GetProperty("RowPointer").GetUInt32()).OrderByDescending(p=>BitConverter.ToSingle(bootstrapMemory.Read(p+0x10,4))).ToArray();
            for(int k=0;k<rotatedRows.Length;k++)bootstrapMemory.U(rowArray+(uint)(k*4),rotatedRows[k]);
            var rotatedSnapshot=Snapshot(bootstrapMemory,rotatedDate);var rotatedHistory=rotatedSnapshot.ReadInitialAllocationHistoryEps(2007);
            Check(rotatedHistory.Length==53&&rotatedHistory.All(h=>h.HistoryIndex==4&&h.Season==2006
                &&h.SourceKind==UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt.Closed),
                "native first rotation binds last closed2006 atslot4, not an invented modern closure");
            var rotatedProjection=UefaNativeCoefficientProjectionImage.EncodeInitial(rotatedSnapshot,
                UefaCoefficientPolicy.LoadPinned(System.Text.Encoding.UTF8.GetBytes(accessText)),new(2007,123,456,1,1,1));
            Check(rotatedProjection.Nations.All(n=>n.Before.HistoryBits.SequenceEqual(n.After.HistoryBits)),
                "initial cache projection preserves naturally rotated native histories");
            var rotatedDraft=Provider(bootstrapMemory,initOverride:(_,s,y,ids)=>Receipt(s,y,ids)).Prepare(
                Context(bootstrapFull,initial:true,observed:rotatedDate,sourceYear:2007));
            var rotatedBook=rotatedDraft.Complete(Enumerable.Range(0,rotatedDraft.FactorCount).Select(i=>(byte)(i%31)).ToArray())!;
            var rotatedReload=JsonSerializer.Deserialize<UefaSeedingBook>(JsonSerializer.SerializeToUtf8Bytes(rotatedBook))!;
            var resumedRotated=Provider(bootstrapMemory,epsOverride:(_,_)=>throw new Exception("Unexpected rotated EPS callback"),
                holdersOverride:_=>throw new Exception("Unexpected rotated holder rerun"),initOverride:(_,_,_,_)=>throw new Exception("Unexpected rotated initializer"))
                .Prepare(Context(bootstrapFull,rotatedReload,initial:true,observed:rotatedDate,sourceYear:2007));
            Check(resumedRotated.FactorCount==0&&resumedRotated.Complete(Array.Empty<byte>())!.AnnualAccessPlans!.Single().Season==2007,
                "post-rotation initial plan and exact EPS receipts survive JSON with no reroll");
        }
        // Owned synthetic rows test provenance and lifecycle, not real football standings.
        var initialCountries=nativeInitial.Domestic.Select(d=>new UefaInitialDomesticResults.Country(d.NationUid,d.LeagueUid,
            d.LeagueTable.ToArray(),d.MainCupWinner,d.LeagueCupWinner,"2026/27",new[]{0},true)).ToArray();
        var initialDataset=new UefaInitialDomesticResults.Dataset(1,new[]{new UefaInitialDomesticResults.Source("https://example.invalid/owned-initial-results",new string('a',64))},
            new[]{new UefaInitialDomesticResults.Season(nativeInitial.Season,"2027/28",initialCountries,Array.Empty<UefaInitialDomesticResults.Fallback>())});
        UefaInitialDomesticResults InitialData(UefaInitialDomesticResults.Dataset value){var bytes=JsonSerializer.SerializeToUtf8Bytes(value);return new(bytes,Convert.ToHexString(SHA256.HashData(bytes)));}
        var sourcedInitial=Provider(NewMemory(),initialDomestic:InitialData(initialDataset)).Prepare(Context(initialFull,initial:true));
        Check(sourcedInitial.FactorCount==0,"complete explicit initial results consume no reputation factors");
        var sourcedBook=sourcedInitial.Complete(Array.Empty<byte>())!;var sourcedPlan=sourcedBook.AnnualAccessPlans!.Single();
        Check(sourcedPlan.Domestic.All(d=>d.Source==UefaDomesticResultSource.FrozenInitialSource)
            &&(sourcedBook.DomesticFallbacks?.Length??0)==0,"external initial results are distinct from career tables and reputation draws");
        Check(sourcedPlan.Domestic.All(d=>initialCountries.Single(c=>c.NationUid==d.NationUid).LeagueTable.SequenceEqual(d.LeagueTable)),
            "initial league ordering retained exactly despite club reputations");
        var sourcedReload=JsonSerializer.Deserialize<UefaSeedingBook>(JsonSerializer.SerializeToUtf8Bytes(sourcedBook))!;
        UefaSeasonAccessPlanner.ValidateFrozen(sourcedReload.AnnualAccessPlans!.Single(),sourcedReload);
        Check(sourcedReload.AnnualAccessPlans![0].Extra!.ContainsKey(UefaInitialDomesticResults.Key),"initial source hash and embedded dataset survive companion JSON");
        var badDomestic=sourcedPlan.Domestic.ToArray();var change=Array.FindIndex(badDomestic,d=>d.LeagueTable.Length>1);
        badDomestic[change]=badDomestic[change] with{LeagueTable=badDomestic[change].LeagueTable.Reverse().ToArray()};
        Refuse(()=>UefaSeasonAccessPlanner.ValidateFrozen(sourcedPlan with{Domestic=badDomestic},sourcedBook),"changed initial ordering rejected against frozen source");
        var missingCountry=initialDataset with{Seasons=new[]{initialDataset.Seasons[0] with{Countries=initialCountries[..^1]}}};
        Refuse(()=>Provider(NewMemory(),initialDomestic:InitialData(missingCountry)).Prepare(Context(initialFull,initial:true)),"missing country cannot silently use initial reputation fallback");
        var wrongInitialYear=initialDataset with{Seasons=new[]{initialDataset.Seasons[0] with{NativeSeason=nativeInitial.Season+1}}};
        Refuse(()=>Provider(NewMemory(),initialDomestic:InitialData(wrongInitialYear)).Prepare(Context(initialFull,initial:true)),"different start season cannot borrow future initial results");
        var noCup=initialCountries.ToArray();noCup[0]=noCup[0] with{CupFactsVerified=false};
        Refuse(()=>InitialData(initialDataset with{Seasons=new[]{initialDataset.Seasons[0] with{Countries=noCup}}}),"unverified cup winner cannot be published as known absence");
        var partial=initialDataset with{Seasons=new[]{initialDataset.Seasons[0] with{Countries=initialCountries[..1],
            ExplicitFallbacks=initialCountries.Skip(1).Select(c=>new UefaInitialDomesticResults.Fallback(c.NationUid,"Owned explicit unavailable-source fixture")).ToArray()}}};
        var partialDraft=Provider(NewMemory(),initialDomestic:InitialData(partial)).Prepare(Context(initialFull,initial:true));
        Check(partialDraft.FactorCount>0&&partialDraft.FactorCount<first.FactorCount,"only explicitly listed initial gaps consume fallback RNG");
        var partialBook=partialDraft.Complete(Enumerable.Range(0,partialDraft.FactorCount).Select(i=>(byte)(i%31)).ToArray())!;
        Check(partialBook.AnnualAccessPlans![0].Domestic.Count(d=>d.Source==UefaDomesticResultSource.FrozenInitialSource)==1,
            "partial source keeps sourced country separate from explicitly frozen gaps");
        var laterDraft=Provider(NewMemory(),initialDomestic:InitialData(initialDataset)).Prepare(context);
        var laterBook=laterDraft.Complete(Enumerable.Range(0,laterDraft.FactorCount).Select(i=>(byte)(i%31)).ToArray())!;
        Check(!laterBook.AnnualAccessPlans!.Single().Extra!.ContainsKey(UefaInitialDomesticResults.Key),"subsequent season never reapplies external initial results");
        int[] originalInconsistent=source.GetProperty("ClubFirstTeams").EnumerateArray().Where(c=>c.GetProperty("Coefficient").GetProperty("Status").GetString()=="EXISTING_NATIVE_SOURCE_READ"&&!c.GetProperty("Coefficient").GetProperty("ScaledMatchesStored").GetBoolean()).Select(c=>c.GetProperty("TeamUid").GetInt32()).ToArray();
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="PASS_OWNED_PROVIDER_CANONICAL_ACCESS_APPROVED_BYES_NOT_FM",Checks=passed.Count,Passed=passed,Selected=firstSelected.Length,plan.Byes,plan.Shape,ActualRetainedIndependentCoefficientUids=originalInconsistent,SelectedIndependentCoefficientUids=firstSelected.Intersect(originalInconsistent).ToArray(),ControlledCoefficientOverlay=false,OwnedConferenceRecordAdded=true,ControlledAccessFixtureOnly=false,NoGameProcessAccess=true},new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS",Checks=passed.Count,Selected=firstSelected.Length,Guards=guards}));return 0;
    }
}
