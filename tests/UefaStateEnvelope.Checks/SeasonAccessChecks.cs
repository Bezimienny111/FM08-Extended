using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Buffers.Binary;
using System.Diagnostics;
using FmLauncher;

internal static class UefaSeasonAccessChecks
{
    private static void FirstAnnualPublicationChecks(Action<bool,string> check,string nativeBuild,string folder,UefaAnnualAccessPlan plan)
    {
        Directory.CreateDirectory(folder);
        byte[] source=File.ReadAllBytes(Path.Combine(nativeBuild,"annual-seeded","full-final-2007.bin"));
        byte[] prepared=File.ReadAllBytes(Path.Combine(nativeBuild,"annual-seeded","full-prepared-2008.bin"));
        var phase=UefaNativeRuntimeImage.Read(source.AsSpan(UefaNativeFullImage.PhaseOffset,UefaNativeRuntimeImage.ByteLength).ToArray());
        var baseline=NativeCheckpointBridgeChecks.Baseline(phase);
        var firstOwnerBook=baseline.Seeding with{AnnualAccessPlans=new[]{plan},Seated=baseline.Seeding.Seated.Concat(plan.Entrants).ToArray(),
            Titleholders=plan.Holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid)).ToArray()};
        AnnualOwnerMonitorChecks.Run(check,source,prepared,baseline,firstOwnerBook,Path.Combine(folder,"owner-first-no-save"),false,7);
        const string exe="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";string rules=new('B',64);
        foreach(int schema in new[]{1,2}){
            var epoch=Guid.NewGuid();uint nativeEpoch=UefaNativeFullImage.Header(source).Epoch;
            var initial=UefaDomainCodec.Encode(baseline,Guid.NewGuid(),Guid.NewGuid(),2007,1,exe,rules);
            var publisher=new UefaStatePublisher(epoch,initial,baseline.Runs.World);
            if(schema==1)UefaNativeCheckpointBridge.Publish(publisher,epoch,nativeEpoch,2007,phase.Bytes);
            else UefaNativeCheckpointBridge.PublishFull(publisher,epoch,nativeEpoch,source);
            var before=publisher.FreezeAtCheckpoint(epoch,414);
            var old=UefaDomainCodec.Decode(before.Frozen.Read(),baseline.Runs.World);
            check(old.Runs.NativeCheckpoint!.Schema==schema,"first annual preserves the actual original checkpoint schema"+schema);
            if(schema==1){
                UefaNativeCheckpointBridge.PublishFull(publisher,epoch,nativeEpoch,source);
                check(publisher.FreezeAtCheckpoint(epoch,414).Revision==before.Revision
                    &&UefaDomainCodec.Decode(publisher.FreezeAtCheckpoint(epoch,414).Frozen.Read(),baseline.Runs.World)
                        .Runs.NativeCheckpoint!.Schema==1,"equal first-season full capture does not rewrite the old legacy companion");
            }
            var pending=old.Seeding with{AnnualAccessPlans=new[]{plan},Seated=old.Seeding.Seated.Concat(plan.Entrants).ToArray(),
                Titleholders=old.Seeding.Titleholders.Concat(plan.Holders.Select(h=>new UefaTitleholder(
                    UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid))).ToArray()};
            const uint address=0x30000000;var memory=new byte[UefaPrivateAnnualTransport.Size];
            void Put(int at,uint v)=>BinaryPrimitives.WriteUInt32LittleEndian(memory.AsSpan(at,4),v);
            byte[] Read(uint at,int count)=>memory.AsSpan(checked((int)(at-address)),count).ToArray();
            void Write(uint at,byte[] bytes)=>bytes.CopyTo(memory,checked((int)(at-address)));
            Put(0,1);Put(4,UefaPrivateAnnualTransport.Size);Put(8,1);Put(12,1);Put(16,1);Put(20,1);Put(24,nativeEpoch);
            Put(28,414);Put(32,2007);Put(36,2008);Put(40,baseline.Runs.World.Token);Put(44,0x07D80080);Put(48,1301396);
            source.CopyTo(memory,UefaPrivateAnnualTransport.CapturedOffset);
            var request=UefaPrivateAnnualTransport.ReadRequest(Read,address,old.Seeding);
            UefaPrivateAnnualTransport.Submit(Read,Write,address,request,plan,null);
            check(BinaryPrimitives.ReadUInt32LittleEndian(memory.AsSpan(52,4))==1
                &&memory.AsSpan(UefaPrivateAnnualTransport.HistoryOffset,UefaNativeQualifyingImage.ByteLength)
                    .IndexOfAnyExcept((byte)0)<0,"first annual accepts an exact empty history and fresh2008 plan from schema"+schema);
            try{
                var invalid=prepared.ToArray();BinaryPrimitives.WriteUInt32LittleEndian(invalid.AsSpan(12,4),1);
                BinaryPrimitives.WriteUInt32LittleEndian(invalid.AsSpan(20,4),416);
                UefaNativeCheckpointBridge.PublishNextAnnual(publisher,epoch,nativeEpoch,invalid,pending);
                throw new Exception("First annual accepted invented retired events");
            }catch(InvalidDataException){check(publisher.FreezeAtCheckpoint(epoch,414).Revision==before.Revision,
                "first annual refuses invented history retirement without changing source schema"+schema);}
            UefaNativeCheckpointBridge.PublishNextAnnual(publisher,epoch,nativeEpoch,prepared,pending);
            var after=publisher.FreezeAtCheckpoint(epoch,415);var state=UefaDomainCodec.Decode(after.Frozen.Read(),baseline.Runs.World);
            check(state.Runs.NativeCheckpoint!.Schema==2&&state.Seeding.AnnualAccessPlans!.Single().Season==2008
                &&state.Seeding.QualifyingSeasons!.Single().Season==2008
                &&state.Seeding.Seated.Count(e=>e.Season==2007)==108
                &&state.Runs.Stages.Count(s=>s.Key.Season==2007&&s.Progress==UefaStageProgress.Completed)==18,
                "first real annual event upgrades schema"+schema+" to full415 retaining fixed108 first-season finals and new qualifiers");
            UefaNativeCheckpointBridge.PublishNextAnnual(publisher,epoch,nativeEpoch,prepared,pending);
            check(publisher.FreezeAtCheckpoint(epoch,415).Revision==after.Revision,"first annual preparation is idempotent from schema"+schema);
            string save=Path.Combine(folder,"first-annual-schema"+schema+"-owned-nonplayable.fm");
            using(var f=new FileStream(save,FileMode.CreateNew))f.Write(System.Text.Encoding.ASCII.GetBytes("OWNED_FIRST_ANNUAL_SCHEMA"+schema+"_NOT_FM_SAVE"));
            UefaCompanionStore.CommitCompletedSave(save,after.Frozen.Read());
            var pair=UefaCompanionStore.Load(save,after.Frozen.Read().CareerId,exe,rules);
            check(UefaNativeCheckpointBridge.RestoreFullImage(pair,baseline.Runs.World).SequenceEqual(prepared),
                "hash-bound companion restores exact native415 first annual bytes after schema"+schema+" migration");
        }
    }
    private static void NextPhasePublicationChecks(Action<bool,string> check,string nativeBuild,string folder,UefaAnnualAccessPlan plan,string tracePath)
    {
        Directory.CreateDirectory(folder);
        bool Same<T>(T a,T b)=>JsonSerializer.SerializeToUtf8Bytes(a).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(b));
        byte[] Read(string name)=>File.ReadAllBytes(Path.Combine(nativeBuild,"annual-seeded",name));
        byte[] prepared=Read("full-prepared-2008.bin"),active=Read("full-new-phases-2008.bin"),late=Read("full-next-finals-2008.bin");
        var oldPhase=UefaNativeRuntimeImage.Read(prepared.AsSpan(UefaNativeFullImage.PhaseOffset,UefaNativeRuntimeImage.ByteLength).ToArray());
        var baseline=NativeCheckpointBridgeChecks.Baseline(oldPhase);
        baseline=baseline with{Seeding=baseline.Seeding with{AnnualAccessPlans=new[]{plan},QualifyingSeasons=new[]{UefaQualifyingSeason.Begin(plan,true)},
            Seated=baseline.Seeding.Seated.Concat(plan.Entrants).ToArray(),
            Titleholders=plan.Holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid)).ToArray()},
            Draws=baseline.Draws with{Extra=new(){["FutureDrawNote"]=JsonSerializer.SerializeToElement("retained")}}};
        const string exe="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";string rules=new('B',64);
        var epoch=Guid.NewGuid();uint nativeEpoch=UefaNativeFullImage.Header(active).Epoch;
        var initial=UefaDomainCodec.Encode(baseline,Guid.NewGuid(),Guid.NewGuid(),2007,1,exe,rules);
        var publisher=new UefaStatePublisher(epoch,initial,baseline.Runs.World);
        UefaNativeCheckpointBridge.PublishFull(publisher,epoch,nativeEpoch,prepared);
        var old=publisher.FreezeAtCheckpoint(epoch,UefaNativeFullImage.Header(prepared).Watermark);
        var before=UefaDomainCodec.Decode(old.Frozen.Read(),baseline.Runs.World);
        var image=UefaNativeFullImage.Read(active,before.Seeding);
        byte[] nativeCalendar=File.ReadAllBytes(Path.Combine(Path.GetDirectoryName(nativeBuild)!,"calendar-reader-20261119-144422928",
            "owned-20261119-145719677","owned-native-calendar.bin"));
        NativeCalendarImageChecks.Run(check,Path.Combine(folder,"native-calendar"),image,nativeCalendar);
        byte[] actualTransport=File.ReadAllBytes(Path.Combine(Path.GetDirectoryName(nativeBuild)!,"private-calendar-20261119-151012815",
            "owned-20261119-151251770","transport-abi3.bin"));
        PrivateSaveMonitorChecks.RunPhaseCapture(prepared,active,before,nativeCalendar,tracePath,
            Path.Combine(folder,"calendar-monitor"),rules,check,actualTransport);
        // These dates are explicit OWNED fixture inputs, never an FM calendar
        // observation. One postponed fixture deliberately differs within a day.
        var calendar=image.Phase.Cups.SelectMany((c,cup)=>Enumerable.Range(0,c.Games).SelectMany(day=>Enumerable.Range(0,36)
            .Where(slot=>(sbyte)active[UefaNativeFullImage.PlansOffset+cup*1104+20+day*64+slot]>0)
            .Select(slot=>new UefaNativePhaseCalendarRecord(c.Uid,2008,c.Slots[slot],c.Slots[(sbyte)active[
                UefaNativeFullImage.PlansOffset+cup*1104+20+day*64+slot]-1],new DateOnly(2008,9,12).AddDays(day*21))))).ToArray();
        calendar[0]=calendar[0] with{Date=calendar[0].Date.AddDays(2)};
        void Reject(Action action,string label){
            try{action();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){
                check(publisher.FreezeAtCheckpoint(epoch,old.ProcessedEvent).Revision==old.Revision,label+" leaves the complete old revision unchanged");return;
            }throw new Exception("Accepted "+label);
        }
        UefaNativePhaseCalendarRecord[] Change(Func<UefaNativePhaseCalendarRecord,UefaNativePhaseCalendarRecord> change){var rows=calendar.ToArray();rows[0]=change(rows[0]);return rows;}
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,calendar[..^1]),"missing native calendar fixture");
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,Change(r=>r with{CompetitionUid=1301395})),"foreign calendar competition");
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,Change(r=>r with{HomeUid=r.AwayUid,AwayUid=r.HomeUid})),"reversed native home/away pair");
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,Change(r=>r with{Date=new DateOnly(2008,6,30)})),"date before actual phase season");
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,Change(r=>r with{Date=new DateOnly(2009,7,1)})),"date after actual phase season");
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,Change(r=>r with{Season=2009})),"wrong calendar season");
        var duplicate=calendar.ToArray();duplicate[1]=duplicate[0];
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,duplicate),"duplicated native calendar pair");
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,Guid.NewGuid(),nativeEpoch,active,calendar),"wrong managed activation epoch");
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch+1,active,calendar),"wrong native activation epoch");
        byte[] wrongRetired=active.ToArray();
        BinaryPrimitives.WriteUInt32LittleEndian(wrongRetired.AsSpan(12,4),image.RetiredEvents+1);
        BinaryPrimitives.WriteUInt32LittleEndian(wrongRetired.AsSpan(20,4),checked((uint)image.Watermark+1));
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,wrongRetired,calendar),"incorrect retired preceding phase watermark");
        byte[] wrongCoefficients=active.ToArray();
        BinaryPrimitives.WriteInt32LittleEndian(wrongCoefficients.AsSpan(UefaNativeFullImage.PhaseOffset+516+9*4,4),999999);
        Reject(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,wrongCoefficients,calendar),"coefficient differs from frozen qualifying metadata");
        // A closed first-year phase alone is insufficient: the publisher must
        // already retain the actual target-year access and qualifying book in
        // its complete native checkpoint, before accepting its activation.
        var noAnnualEpoch=Guid.NewGuid();var noAnnualPublisher=new UefaStatePublisher(noAnnualEpoch,initial,baseline.Runs.World);
        byte[] oldFinal=Read("full-final-2007.bin");
        UefaNativeCheckpointBridge.PublishFull(noAnnualPublisher,noAnnualEpoch,nativeEpoch,oldFinal);
        var noAnnualBefore=noAnnualPublisher.FreezeAtCheckpoint(noAnnualEpoch,UefaNativeFullImage.Header(oldFinal).Watermark);
        try{UefaNativeCheckpointBridge.PublishNextPhases(noAnnualPublisher,noAnnualEpoch,nativeEpoch,active,calendar);throw new Exception("Accepted missing preceding native annual book");}
        catch(Exception e)when(e is InvalidDataException or InvalidOperationException){check(noAnnualPublisher.FreezeAtCheckpoint(noAnnualEpoch,noAnnualBefore.ProcessedEvent).Revision==noAnnualBefore.Revision,
            "missing preceding native annual book cannot replace the retained closed first-year revision");}
        UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,calendar,0x07D80100);
        var published=publisher.FreezeAtCheckpoint(epoch,image.Watermark);var current=UefaDomainCodec.Decode(published.Frozen.Read(),baseline.Runs.World);
        check(published.Frozen.Read().Season==2008&&current.Draws.PairTables.Count(p=>p.Stage.Season==2008)==3
            &&current.Draws.Fixtures.Count(f=>f.Key.Stage.Season==2008)==396,"atomic next-phase publication adds all three actual native matrices and396 passed-date fixtures");
        check(current.Draws.Fixtures.Where(f=>f.Key.Stage.Season==2008).All(f=>f.Result is null&&!f.NativeCompleted)
            &&calendar.All(r=>current.Draws.Fixtures.Count(f=>f.Key.Stage.Season==2008&&f.Key.Stage.CompetitionUid==r.CompetitionUid
                &&f.HomeUid==r.HomeUid&&f.AwayUid==r.AwayUid&&f.Date==r.Date)==1),"actual passed individual dates including a postponed fixture persist without invented results");
        check(Same(before.Seeding.Seated,current.Seeding.Seated)&&Same(before.Seeding.AnnualAccessPlans,current.Seeding.AnnualAccessPlans)
            &&Same(before.Seeding.Tables,current.Seeding.Tables.Where(t=>t.CalculationSeason!=2008).ToArray()),"activation preserves initial annual seats, country allocation and older frozen coefficients");
        check(Same(before.Runs.Stages,current.Runs.Stages.Where(s=>s.Key.Season==2007).ToArray())
            &&Same(before.Draws.Fixtures,current.Draws.Fixtures.Where(f=>f.Key.Stage.Season==2007).ToArray())
            &&Same(before.Discipline,current.Discipline with{Totals=current.Discipline.Totals.Where(t=>t.Stage.Season==2007).ToArray(),
                AppliedFixtures=current.Discipline.AppliedFixtures.Where(k=>k.Stage.Season==2007).ToArray()})
            &&Same(before.Draws.Extra,current.Draws.Extra)&&Same(before.UnknownSections,current.UnknownSections),"previous finals/cards/fixtures and unknown fields survive the new-year handoff");
        foreach(var c in image.Phase.Cups){
            var pair=current.Draws.PairTables.Single(p=>p.Stage==new UefaStageKey(c.Uid,2008,0));
            check(pair.SlotTeamUids.SequenceEqual(c.Slots)&&current.Draws.Fixtures.Where(f=>f.Key.Stage==pair.Stage)
                .GroupBy(f=>f.Key.Round).All(g=>g.Select(f=>f.Key.Slot).Order().SequenceEqual(Enumerable.Range(0,18))),"new phase match keys preserve canonical round and ascending home-slot identity");
        }
        UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,calendar.Reverse().ToArray(),0x07D80100);
        check(publisher.FreezeAtCheckpoint(epoch,image.Watermark).Revision==published.Revision,"same native phases and calendar reordered by caller are idempotent");
        void RejectRepeated(Action action,string label){try{action();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){
            check(publisher.FreezeAtCheckpoint(epoch,image.Watermark).Revision==published.Revision,label);return;}throw new Exception("Accepted "+label);}
        RejectRepeated(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,Change(r=>r with{Date=r.Date.AddDays(1)})),"repeated activation cannot rewrite an individual frozen date");
        RejectRepeated(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,wrongCoefficients,calendar),"repeated activation cannot rewrite frozen coefficients");
        RejectRepeated(()=>UefaNativeCheckpointBridge.PublishNextPhases(publisher,epoch,nativeEpoch,active,Change(r=>r with{AwayUid=999999})),"repeated activation cannot rewrite fixture opponents");
        string save=Path.Combine(folder,"new-phase-owned-nonplayable.fm");
        using(var f=new FileStream(save,FileMode.CreateNew))f.Write(System.Text.Encoding.ASCII.GetBytes("OWNED_PHASE_PUBLICATION_NOT_FM_SAVE"));
        UefaCompanionStore.CommitCompletedSave(save,published.Frozen.Read());
        var loaded=UefaCompanionStore.Load(save,published.Frozen.Read().CareerId,exe,rules);
        check(Same(current.Draws,UefaDomainCodec.Decode(loaded,baseline.Runs.World).Draws)
            &&UefaNativeCheckpointBridge.RestoreFullImage(loaded,baseline.Runs.World).SequenceEqual(active),"stored typed companion reload preserves all new dated matrices and exact native full frame");
        // A save can arrive after qualifier completion and actual new phase
        // events. Publish all native events instead of requiring watermark0.
        var lateEpoch=Guid.NewGuid();var latePublisher=new UefaStatePublisher(lateEpoch,old.Frozen.Read(),baseline.Runs.World,old.ProcessedEvent);
        byte[] partial=Read("full-mid-qualifying-2008.bin");
        UefaNativeCheckpointBridge.PublishFull(latePublisher,lateEpoch,nativeEpoch,partial);
        UefaNativeCheckpointBridge.PublishNextPhases(latePublisher,lateEpoch,nativeEpoch,late,calendar);
        var lateImage=UefaNativeFullImage.Read(late,before.Seeding);var lateState=UefaDomainCodec.Decode(latePublisher.FreezeAtCheckpoint(lateEpoch,lateImage.Watermark).Frozen.Read(),baseline.Runs.World);
        check(lateImage.Phase.Watermark>0&&lateState.Draws.Fixtures.Count(f=>f.Key.Stage.Season==2008&&f.NativeCompleted)==396
            &&lateState.Draws.Fixtures.All(f=>f.Result is null)&&lateState.Runs.Stages.Count(s=>s.Key.Season==2007&&s.Progress==UefaStageProgress.Completed)==18,
            "delayed new-phase capture after partial qualifying publication projects all actual phase events while retaining prior finals and no invented scores");
    }
    // Derive OWNED test allocations from the actual C32 fixture packets.
    // These synthetic country tables/calendar dates are never game inputs.
    private static void AnnualHistoryChecks(Action<bool,string> check,string nativeBuild,string folder,string tracePath)
    {
        Directory.CreateDirectory(folder);
        void Reject(Action action,string label){try{action();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){check(true,label);return;}throw new Exception("Accepted "+label);}
        byte[] closed=File.ReadAllBytes(Path.Combine(nativeBuild,"annual-seeded","full-next-finals-2008.bin"));
        byte[] preparedFrame=File.ReadAllBytes(Path.Combine(nativeBuild,"annual-seeded","full-next-prepared-2009.bin"));
        byte[] drawnFrame=File.ReadAllBytes(Path.Combine(nativeBuild,"annual-seeded","full-next-drawn-2009.bin"));
        byte[] oldFinal=File.ReadAllBytes(Path.Combine(nativeBuild,"full-final-2007.bin"));
        byte[] metadata=File.ReadAllBytes(Path.Combine(nativeBuild,"annual-seeded","qualifier-metadata.bin"));
        int M(int at)=>BinaryPrimitives.ReadInt32LittleEndian(metadata.AsSpan(at,4));
        var originalRows=Enumerable.Range(0,M(12)).Select(i=>new UefaQualifyingClubMetadata(M(16+i*16),M(20+i*16),
            M(24+i*16),Array.Empty<long>())).ToArray();
        UefaAnnualAccessPlan Plan(byte[] frame,byte[] previous){
            byte[] packet=frame.AsSpan(UefaNativeFullImage.AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray();
            int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(packet.AsSpan(at,4));int year=I(8);
            var shape=new UefaQualifyingShape(I(12),I(16),I(20),I(24));var graph=UefaQualificationPlan.Build(shape);
            var entrants=new List<UefaSeatedEntrant>();
            for(int n=0;n<graph.Nodes.Count;n++){
                var node=graph.Nodes[n];if(node.NewEntries==0)continue;
                int limit=node.Key.Cup==UefaQualifyingCup.Champions?8:node.Key.Cup==UefaQualifyingCup.Europa?5:4;
                int seed=Enumerable.Range(0,limit).Single(s=>UefaAccessList.Entry(node.Key.Cup,s)==node.Key);
                for(int i=0;i<node.NewEntries;i++)entrants.Add(new(UefaQualificationPlan.CompetitionUid(node.Key.Cup),year,seed,I(108+(n*128+i)*4)));
            }
            var ids=entrants.Select(e=>e.TeamUid).ToHashSet();var missing=originalRows.Where(r=>!ids.Contains(r.TeamUid)).ToArray();
            var added=ids.Except(originalRows.Select(r=>r.TeamUid)).ToArray();
            if(missing.Length!=added.Length||missing.Length>1)throw new InvalidDataException("Unexpected owned fixture cohort difference");
            var rows=originalRows.Select(r=>missing.Length==1&&r.TeamUid==missing[0].TeamUid?r with{TeamUid=added[0]}:r).ToArray();
            var nations=rows.Select(r=>r.NationUid).Distinct().Order().ToArray();
            var ranking=nations.Select((n,i)=>new UefaAssociationAccessInput(n,1000000-i*1000,100-i)).ToArray();
            var domestic=nations.Select(n=>new UefaDomesticSeasonInput(n,20000+n,year-1,UefaDomesticResultSource.CompletedCareer,
                rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).Take(128).ToArray(),null,null,
                rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).ToArray())).ToArray();
            var prior=UefaNativeRuntimeImage.Read(previous.AsSpan(UefaNativeFullImage.PhaseOffset,UefaNativeRuntimeImage.ByteLength).ToArray());
            var holders=prior.Cups.Select((c,i)=>new UefaRebalanceHolder((UefaQualifyingCup)i,c.Winners[22],
                rows.Single(r=>r.TeamUid==c.Winners[22]).NationUid,false)).ToArray();
            return new UefaAnnualAccessPlan(1,year,false,ranking,domestic,holders,shape,entrants.ToArray(),
                rows.Select(r=>new UefaAnnualClubScore(r.TeamUid,r.CoefficientMilli/100)).ToArray(),Array.Empty<UefaAccessMove>()){
                DrawClubs=rows,Extra=new(){["OWNED_SYNTHETIC_COUNTRIES_NOT_REAL_RESULTS"]=JsonSerializer.SerializeToElement(true)}};
        }
        var firstPlan=Plan(closed,oldFinal);var nextPlan=Plan(preparedFrame,closed);
        FirstAnnualPublicationChecks(check,nativeBuild,Path.Combine(folder,"first-annual-publication"),firstPlan);
        NextPhasePublicationChecks(check,nativeBuild,Path.Combine(folder,"phase-publication"),firstPlan,tracePath);
        var phase=UefaNativeRuntimeImage.Read(closed.AsSpan(UefaNativeFullImage.PhaseOffset,UefaNativeRuntimeImage.ByteLength).ToArray());
        var baseline=NativeCheckpointBridgeChecks.Baseline(phase,2008);
        var run=UefaNativeQualifyingImage.Read(closed.AsSpan(UefaNativeFullImage.AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray(),firstPlan).State;
        var firstBook=baseline.Seeding with{AnnualAccessPlans=new[]{firstPlan},QualifyingSeasons=new[]{run},Seated=firstPlan.Entrants,
            Titleholders=firstPlan.Holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid)).ToArray()};
        baseline=baseline with{Seeding=firstBook};
        const string exe="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";string rules=new('B',64);
        var epoch=Guid.NewGuid();var initial=UefaDomainCodec.Encode(baseline,Guid.NewGuid(),Guid.NewGuid(),2008,1,exe,rules);
        var publisher=new UefaStatePublisher(epoch,initial,baseline.Runs.World);uint nativeEpoch=UefaNativeFullImage.Header(closed).Epoch;
        UefaNativeCheckpointBridge.PublishFull(publisher,epoch,nativeEpoch,closed);
        var checkpoint=publisher.FreezeAtCheckpoint(epoch,869);
        var receipt=UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(checkpoint,baseline.Runs.World,epoch,nativeEpoch,closed);
        check(receipt.Season==2008&&receipt.Watermark==869&&receipt.NativeEpoch==nativeEpoch
            &&receipt.ReadImage().SequenceEqual(closed.AsSpan(UefaNativeFullImage.AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray()),
            "closed native2008 year yields a receipt only after its exact qualifying book is retained by the immutable publisher");
        byte[] alias=receipt.ReadImage();alias[0]=99;
        check(receipt.ReadImage()[0]==2,"history receipt cannot expose its retained byte buffer through a caller alias");
        byte[] nativeScores=File.ReadAllBytes(Path.Combine(Path.GetDirectoryName(nativeBuild)!,"score-archive-20261119-175502296",
            "owned-20261119-175807645","owned-score-archive.bin"));
        AnnualTransportChecks.Run(check,closed,firstBook,nextPlan,receipt,nativeScores);
        Reject(()=>UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(checkpoint,baseline.Runs.World,Guid.NewGuid(),nativeEpoch,closed),"wrong publisher lifecycle cannot acknowledge closed history");
        Reject(()=>UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(checkpoint,baseline.Runs.World,epoch,nativeEpoch+1,closed),"wrong native lifecycle cannot acknowledge closed history");
        byte[] reloaded=closed.ToArray();BinaryPrimitives.WriteUInt32LittleEndian(reloaded.AsSpan(UefaNativeFullImage.PhaseOffset+80,4),17);
        check(UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(checkpoint,baseline.Runs.World,epoch,17,reloaded).NativeEpoch==17,
            "receipt uses the actual current native epoch while preserving identical old checkpoint bytes after reload");
        string closedFile=Path.Combine(folder,"closed-2008-native.bin"),metadataFile=Path.Combine(folder,"metadata-2008.bin"),
            nextFile=Path.Combine(folder,"prepared-2009-allocation.bin"),nextMetadataFile=Path.Combine(folder,"metadata-2009.bin");
        using(var f=new FileStream(closedFile,FileMode.CreateNew))f.Write(closed);
        using(var f=new FileStream(metadataFile,FileMode.CreateNew))f.Write(UefaNativeQualifyingMetadata.Encode(firstPlan));
        using(var f=new FileStream(nextFile,FileMode.CreateNew))f.Write(preparedFrame);
        using(var f=new FileStream(nextMetadataFile,FileMode.CreateNew))f.Write(UefaNativeQualifyingMetadata.Encode(nextPlan));
        string NativeRestore(string name,string mode,params string[] tail){
            string output=Path.Combine(folder,name);Directory.CreateDirectory(output);
            var start=new ProcessStartInfo(Path.Combine(nativeBuild,"NativeHostChecks.exe")){
                UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true};
            foreach(string arg in new[]{mode,closedFile,output,metadataFile}.Concat(tail))start.ArgumentList.Add(arg);
            using var process=Process.Start(start)??throw new InvalidDataException("Native history fixture did not start");
            string log=process.StandardOutput.ReadToEnd();process.WaitForExit();File.WriteAllText(Path.Combine(output,"checks.log"),log);
            if(process.ExitCode!=0)throw new InvalidDataException("Actual native receipt fixture failed: "+log);
            return output;
        }
        string nativeReload=NativeRestore("native-reload","restore-seeded");
        byte[] actualReload=File.ReadAllBytes(Path.Combine(nativeReload,"full-after-native-load.bin"));
        string historySave=Path.Combine(folder,"before-handoff-owned-nonplayable.fm");
        using(var file=new FileStream(historySave,FileMode.CreateNew))file.Write(System.Text.Encoding.ASCII.GetBytes("OWNED_CLOSED_HISTORY_NOT_FM_SAVE"));
        UefaCompanionStore.CommitCompletedSave(historySave,checkpoint.Frozen.Read());
        var oldLoaded=UefaCompanionStore.Load(historySave,checkpoint.Frozen.Read().CareerId,exe,rules);
        epoch=Guid.NewGuid();nativeEpoch=UefaNativeFullImage.Header(actualReload).Epoch;
        publisher=new UefaStatePublisher(epoch,oldLoaded,baseline.Runs.World,869);checkpoint=publisher.FreezeAtCheckpoint(epoch,869);
        receipt=UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(checkpoint,baseline.Runs.World,epoch,nativeEpoch,actualReload);
        byte[] receiptPacket=new byte[12+UefaNativeQualifyingImage.ByteLength];
        BinaryPrimitives.WriteInt32LittleEndian(receiptPacket,receipt.Season);
        BinaryPrimitives.WriteUInt32LittleEndian(receiptPacket.AsSpan(4,4),receipt.NativeEpoch);
        BinaryPrimitives.WriteUInt32LittleEndian(receiptPacket.AsSpan(8,4),receipt.Watermark);receipt.ReadImage().CopyTo(receiptPacket,12);
        string receiptFile=Path.Combine(folder,"publisher-history-receipt.bin");
        using(var f=new FileStream(receiptFile,FileMode.CreateNew))f.Write(receiptPacket);
        string nativeAcknowledged=NativeRestore("native-acknowledged","restore-receipt",receiptFile,nextFile,nextMetadataFile);
        preparedFrame=File.ReadAllBytes(Path.Combine(nativeAcknowledged,"full-publisher-prepared-2009.bin"));
        drawnFrame=File.ReadAllBytes(Path.Combine(nativeAcknowledged,"full-publisher-drawn-2009.bin"));
        check(UefaNativeFullImage.Header(preparedFrame).Epoch==nativeEpoch&&UefaNativeFullImage.Header(preparedFrame).Watermark==870
            &&UefaNativeFullImage.Header(drawnFrame).Watermark==871,
            "actual loaded companion receipt is accepted by C32 and produces new native2009 prepare/draw exports in the fresh lifecycle");
        var current=UefaDomainCodec.Decode(checkpoint.Frozen.Read(),baseline.Runs.World);
        var pending=current.Seeding with{AnnualAccessPlans=current.Seeding.AnnualAccessPlans!.Append(nextPlan).ToArray(),
            Seated=current.Seeding.Seated.Concat(nextPlan.Entrants).ToArray(),Titleholders=current.Seeding.Titleholders.Concat(
                nextPlan.Holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2008,h.TeamUid))).ToArray()};
        var lost=pending with{QualifyingSeasons=Array.Empty<UefaQualifyingSeasonState>()};
        AnnualOwnerMonitorChecks.Run(check,actualReload,preparedFrame,current,pending,Path.Combine(folder,"owner-loaded-next-year"),true,0);
        Reject(()=>UefaNativeCheckpointBridge.PublishNextAnnual(publisher,epoch,nativeEpoch,preparedFrame,lost),"new annual frame cannot publish after discarding the previous qualifying history");
        check(publisher.FreezeAtCheckpoint(epoch,869).Revision==checkpoint.Revision,"rejected annual publication leaves the old complete revision and watermark untouched");
        UefaNativeCheckpointBridge.PublishNextAnnual(publisher,epoch,nativeEpoch,preparedFrame,pending);
        var transitioned=publisher.FreezeAtCheckpoint(epoch,870);var nextState=UefaDomainCodec.Decode(transitioned.Frozen.Read(),baseline.Runs.World);
        var retainedRuns=nextState.Seeding.QualifyingSeasons??throw new InvalidDataException("Missing transitioned annual history");
        check(retainedRuns.Select(s=>s.Season).SequenceEqual(new[]{2008,2009})
            &&UefaNativeQualifyingImage.Encode(firstPlan,retainedRuns[0]).SequenceEqual(receipt.ReadImage()),
            "atomic2009 publication keeps byte-identical2008 pairs and results alongside the fresh qualifying book");
        UefaNativeCheckpointBridge.PublishNextAnnual(publisher,epoch,nativeEpoch,preparedFrame,pending);
        check(publisher.FreezeAtCheckpoint(epoch,870).Revision==transitioned.Revision,"repeated native annual handoff neither redraws nor publishes an extra revision");
        UefaNativeCheckpointBridge.PublishFull(publisher,epoch,nativeEpoch,drawnFrame);
        var drawn=publisher.FreezeAtCheckpoint(epoch,871);string save=Path.Combine(folder,"two-year-owned-nonplayable.fm");
        using(var file=new FileStream(save,FileMode.CreateNew))file.Write(System.Text.Encoding.ASCII.GetBytes("OWNED_TWO_ANNUAL_HISTORY_NOT_FM_SAVE"));
        UefaCompanionStore.CommitCompletedSave(save,drawn.Frozen.Read());
        var loaded=UefaCompanionStore.Load(save,drawn.Frozen.Read().CareerId,exe,rules);
        var loadedState=UefaDomainCodec.Decode(loaded,baseline.Runs.World);
        check(loadedState.Seeding.QualifyingSeasons!.Length==2&&loadedState.Seeding.AnnualAccessPlans!.Length==2
            &&UefaNativeCheckpointBridge.RestoreFullImage(loaded,baseline.Runs.World).SequenceEqual(drawnFrame),
            "hash-bound companion persists two allocations and both qualifying histories with the exact current871-event native image");
    }

    internal static void Run(Action<bool,string> check,string text,Func<UefaSeedingBook,UefaSeedingBook> roundtrip,
        string? nativeBuild=null,string? proofDirectory=null,string? tracePath=null)
    {
        var access=UefaAccessList.Parse(text);
        var ranking=Enumerable.Range(1,53).Select(i=>new UefaAssociationAccessInput(10000+i,1000000-i*1000,100-i))
            .Append(new UefaAssociationAccessInput(778,0,0)).ToArray();
        var countries=Enumerable.Range(1,53).Select(i=> {
            int n=10000+i;var table=Enumerable.Range(1,30).Select(t=>n*1000+t).ToArray();int cup=n*1000+990;
            return new UefaDomesticSeasonInput(n,20000+i,2007,UefaDomesticResultSource.CompletedCareer,
                table,cup,null,table.Append(cup).ToArray());
        }).Append(new UefaDomesticSeasonInput(778,0,2007,UefaDomesticResultSource.CompletedCareer,
            Array.Empty<int>(),778001,null,new[]{778001})).ToArray();
        var scores=countries.SelectMany(d=>d.EligibleSeniorUids).ToDictionary(uid=>uid,_=>1000L);
        UefaTitleholder[] Winners(int a,int b,int c)=>new[]{new UefaTitleholder(1301394,2007,a),new(1301396,2007,b),new(99000001,2007,c)};
        var winners=Winners(countries[0].LeagueTable[0],countries[0].LeagueTable[1],countries[1].LeagueTable[5]);
        string before=JsonSerializer.Serialize(countries);
        var result=UefaSeasonAccessPlanner.Plan(access,2008,ranking,countries,winners,scores,true);
        check(result.Vacancies.Length==0&&result.Overflow.Length==0&&result.Rebalance.UnfilledWindows.Length==0,
            "full completed-country pipeline has no pool vacancy overflow or unbalanced entry window");
        check(result.Entrants.Length==result.Entrants.Select(e=>e.TeamUid).Distinct().Count(),
            "final reseating across all countries gives every club exactly one European cup");
        check(result.Holders.All(h=>h.ViaDomestic),"holder via-domestic state comes from actual initial table picks");
        check(winners.Take(2).All(w=>result.Entrants.Any(e=>e.TeamUid==w.TeamUid&&e.CompetitionUid==1301394&&e.Seed==0))
            &&result.Entrants.Any(e=>e.TeamUid==winners[2].TeamUid&&e.CompetitionUid==1301396&&e.Seed==0),
            "three titleholders retain their correctly earned direct phase places in the final cohort");
        check(result.Entrants.Any(e=>e.TeamUid==778001&&e.CompetitionUid==99000001),
            "cup-only association qualifies its cup winner without an invented domestic league or table");
        check(before==JsonSerializer.Serialize(countries),"annual selection does not rewrite original completed sporting results");
        int promotedNonCup=countries[7].LeagueTable[2];
        var targetedScores=new Dictionary<int,long>(scores){[promotedNonCup]=500000};
        var targeted=UefaSeasonAccessPlanner.Plan(access,2008,ranking,countries,winners,targetedScores,true);
        check(targeted.Rebalance.Moves.Any(m=>m.Rule==5&&m.TeamUid==promotedNonCup&&m.ToSeed==0),
            "Conference-holder vacancy can promote a highest-coefficient league entrant ahead of its domestic cup winner");
        check(targeted.Entrants.Any(e=>e.TeamUid==promotedNonCup&&e.CompetitionUid==1301396&&e.Seed==0),
            "final country reseating must preserve the actual coefficient-promoted club, not swap its phase place to another cup winner");
        var weakWinners=Winners(countries[10].LeagueTable[0],countries[24].MainCupWinner!.Value,countries[7].LeagueTable[3]);
        var weak=UefaSeasonAccessPlanner.Plan(access,2008,ranking,countries,weakWinners,scores,true);
        check(weak.Holders.All(h=>!h.ViaDomestic)&&weak.Rebalance.Moves.Any(m=>m.Rule==3)
            &&weak.Rebalance.Moves.Any(m=>m.Rule==4),"actual domestic picks drive holder qualifier and weaker-cup vacancy rules");
        check(weakWinners.Take(2).All(w=>weak.Entrants.Any(e=>e.TeamUid==w.TeamUid&&e.CompetitionUid==1301394&&e.Seed==0))
            &&weak.Entrants.Any(e=>e.TeamUid==weakWinners[2].TeamUid&&e.CompetitionUid==1301396&&e.Seed==0)
            &&weak.Vacancies.Length==0&&weak.Rebalance.UnfilledWindows.Length==0,
            "non-via holders get guaranteed direct places and leave a complete final qualifying cohort");
        var plan=UefaQualificationPlan.Build(weak.Rebalance.Shape);
        check(plan.Nodes.All(n=>weak.Entrants.Count(e=>UefaAccessList.Entry(
            e.CompetitionUid==1301394?UefaQualifyingCup.Champions:e.CompetitionUid==1301396?
                UefaQualifyingCup.Europa:UefaQualifyingCup.Conference,e.Seed)==n.Key)==n.NewEntries),
            "every final club is counted in exactly its held direct-entry window before inter-cup transfers");
        var reversed=countries.Select(d=>d with{LeagueTable=d.LeagueTable.Reverse().ToArray()}).ToArray();
        var newResults=UefaSeasonAccessPlanner.Plan(access,2008,ranking,reversed,winners,scores,true);
        check(!newResults.Entrants.Where(e=>e.CompetitionUid==1301394&&e.Seed==0).Select(e=>e.TeamUid).ToHashSet()
            .SetEquals(result.Entrants.Where(e=>e.CompetitionUid==1301394&&e.Seed==0).Select(e=>e.TeamUid)),
            "changed domestic table changes next-season European cohort rather than reusing fixed108");
        void Reject(Action action,string name) {bool failed=false;try{action();}catch(InvalidDataException){failed=true;}check(failed,name);}
        Reject(()=>UefaSeasonAccessPlanner.Plan(access,2008,ranking,countries[..^1],winners,scores,true),
            "participating cup-only association cannot vanish without results or a declared fallback");
        var current=countries.ToArray();current[0]=current[0] with{CompletedSeason=2008};
        Reject(()=>UefaSeasonAccessPlanner.Plan(access,2008,ranking,current,winners,scores,true),
            "running target-season league cannot masquerade as last completed sporting result");
        current=countries.ToArray();current[0]=current[0] with{Source=UefaDomesticResultSource.FrozenReputationFallback};
        Reject(()=>UefaSeasonAccessPlanner.Plan(access,2008,ranking,current,winners,scores,true),
            "reputation fallback cannot claim an actual completed-season date");
        var emptyBook=new UefaSeedingBook(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),
            Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>());
        var frozen=UefaSeasonAccessPlanner.Freeze(emptyBook,access,2008,ranking,countries,winners,scores,true);
        // An unavailable country division is not permission to invent a COMP
        // UID or treat the sampled ranking as a completed native league table.
        var noLeague=countries[3];int countryRng=0;
        var countryFallback=UefaDomesticQualification.GetOrCreateCountryFallback(emptyBook,noLeague.NationUid,2008,
            noLeague.EligibleSeniorUids.Select((uid,i)=>(uid,8000-i)).ToArray(),bound=>{check(bound==31,"country fallback uses approved31-way native factors");countryRng++;return 15;});
        check(countryFallback.Table.CountryPool&&countryFallback.Table.LeagueUid==0&&countryFallback.Table.Rows.Length==20
            &&countryFallback.Table.Rows.Select(r=>r.TeamUid).SequenceEqual(noLeague.EligibleSeniorUids.Take(20))&&countryRng==20,
            "country-only fallback keeps top20 native-order senior candidates without fabricating a league");
        var countryAgain=UefaDomesticQualification.GetOrCreateCountryFallback(countryFallback.Book,noLeague.NationUid,2008,
            new[]{(1,10000)},_=>throw new Exception("Country fallback rerolled"));
        check(ReferenceEquals(countryAgain.Table,countryFallback.Table),"country-only fallback reuses frozen same-year facts after reputation/pool changes");
        var tieCountry=UefaDomesticQualification.GetOrCreateCountryFallback(emptyBook,noLeague.NationUid,2008,
            noLeague.EligibleSeniorUids.Select(uid=>(uid,1000)).ToArray(),_=>15);
        check(tieCountry.Table.Rows.Select(r=>r.TeamUid).SequenceEqual(noLeague.EligibleSeniorUids.Take(20)),
            "top20 cut preserves earlier native candidate order at equal reputations");
        var mixedCountries=countries.ToArray();mixedCountries[3]=noLeague with{LeagueUid=0,CompletedSeason=null,
            Source=UefaDomesticResultSource.FrozenReputationFallback,LeagueTable=countryFallback.Table.Rows.Select(r=>r.TeamUid).ToArray()};
        var countryFrozen=UefaSeasonAccessPlanner.Freeze(countryFallback.Book,access,2008,ranking,mixedCountries,winners,scores,true);
        var countryLoaded=roundtrip(countryFrozen.Book);
        check(countryLoaded.DomesticFallbacks!.Single().CountryPool&&countryLoaded.AnnualAccessPlans!.Single().Domestic.Single(
            d=>d.NationUid==noLeague.NationUid) is {LeagueUid:0,CompletedSeason:null,Source:UefaDomesticResultSource.FrozenReputationFallback},
            "country-only sampled qualification survives typed companion codec with explicit provenance and no fake completed league");
        Reject(()=>roundtrip(countryFallback.Book with{DomesticFallbacks=new[]{countryFallback.Table with{CountryPool=false}}}),
            "zero league UID requires explicit country-pool mode");
        Reject(()=>roundtrip(countryFallback.Book with{DomesticFallbacks=new[]{countryFallback.Table with{LeagueUid=100}}}),
            "country-pool mode cannot masquerade as an identified domestic league");
        Reject(()=>roundtrip(countryFallback.Book with{DomesticFallbacks=new[]{countryFallback.Table with{
            Rows=countryFallback.Table.Rows.Append(new UefaDomesticFallbackRow(999999,1,85)).ToArray()}}}),
            "country-pool bound20 is retained on deserialization");
        var badCareer=mixedCountries.ToArray();badCareer[3]=badCareer[3] with{Source=UefaDomesticResultSource.CompletedCareer,CompletedSeason=2007};
        Reject(()=>UefaSeasonAccessPlanner.Plan(access,2008,ranking,badCareer,winners,scores,true),
            "sampled country ranking cannot claim a completed career table without an actual league");
        check(!JsonSerializer.Serialize(new UefaDomesticFallbackTable(1,2008,32,new[]{new UefaDomesticFallbackRow(2,1000,100)})).Contains("CountryPool"),
            "new optional country-pool field does not alter serialized legacy fallback records");
        var futureDomestic=frozen.Plan.Domestic.ToArray();
        futureDomestic[0]=futureDomestic[0] with{Extra=new Dictionary<string,JsonElement>{
            ["FutureDomesticNote"]=JsonSerializer.SerializeToElement("keep")}};
        var futurePlan=frozen.Plan with{Domestic=futureDomestic,Extra=new Dictionary<string,JsonElement>{
            ["FutureAnnualNote"]=JsonSerializer.SerializeToElement(new{Value=17})}};
        var restored=roundtrip(frozen.Book with{AnnualAccessPlans=new[]{futurePlan}});
        var annual=restored.AnnualAccessPlans!.Single();
        check(annual.Entrants.Select(e=>(e.CompetitionUid,e.Seed,e.TeamUid)).SequenceEqual(
            frozen.Plan.Entrants.Select(e=>(e.CompetitionUid,e.Seed,e.TeamUid)))
            &&annual.Moves.Length==frozen.Plan.Moves.Length&&annual.Domestic[0].CompletedSeason==2007,
            "complete annual country results chosen clubs and move-ups survive real typed .uefa encode/decode");
        check(annual.Extra!["FutureAnnualNote"].GetProperty("Value").GetInt32()==17
            &&annual.Domestic[0].Extra!["FutureDomesticNote"].GetString()=="keep",
            "future annual and nested domestic properties survive companion roundtrip");
        var reused=UefaSeasonAccessPlanner.Freeze(restored,access,2008,Array.Empty<UefaAssociationAccessInput>(),
            Array.Empty<UefaDomesticSeasonInput>(),Array.Empty<UefaTitleholder>(),new Dictionary<int,long>(),false);
        check(ReferenceEquals(restored,reused.Book)&&ReferenceEquals(annual,reused.Plan),
            "loaded same-season annual plan wins without re-reading tables coefficients winners or RNG");
        var following=countries.Select(d=>d with{CompletedSeason=2008,LeagueTable=d.LeagueTable.Reverse().ToArray()}).ToArray();
        var nextWinners=winners.Select(w=>w with{Season=2008}).ToArray();
        var next=UefaSeasonAccessPlanner.Freeze(restored,access,2009,ranking,following,nextWinners,scores,true);
        var nextRestored=roundtrip(next.Book);
        check(nextRestored.AnnualAccessPlans!.Select(p=>p.Season).SequenceEqual(new[]{2008,2009})
            &&nextRestored.Seated.Any(e=>e.Season==2008)&&nextRestored.Seated.Any(e=>e.Season==2009)
            &&nextRestored.AnnualAccessPlans![0].Entrants.Select(e=>e.TeamUid).SequenceEqual(annual.Entrants.Select(e=>e.TeamUid)),
            "next-year plan appends new cohort while retaining previous year's exact qualification history");
        Reject(()=>roundtrip(restored with{AnnualAccessPlans=new[]{annual,annual}}),
            "duplicate annual season refused on actual companion serialization");
        var duplicate=annual.Entrants.ToArray();duplicate[1]=duplicate[0];
        Reject(()=>roundtrip(restored with{AnnualAccessPlans=new[]{annual with{Entrants=duplicate}}}),
            "tampered cross-cup duplicate annual entrant refused on companion load");
        Reject(()=>roundtrip(restored with{Seated=restored.Seated[..^1]}),
            "truncated top-level annual cohort cannot disagree with frozen plan");
        Reject(()=>UefaSeasonAccessPlanner.Freeze(emptyBook with{Seated=frozen.Plan.Entrants},access,2008,
            ranking,countries,winners,scores,true),"existing season clubs cannot be silently replaced by recalculation");
        var qualifying=UefaQualifyingSeason.Begin(annual);
        var phaseKey=new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Main,UefaQualifyingRound.LeaguePhase);
        check(UefaQualifyingSeason.Field(annual,qualifying,phaseKey) is null,
            "direct phase entries do not fabricate missing qualifying winners before rounds finish");
        var early=qualifying.Rounds.First(r=>r.Pairs is null&&UefaQualifyingSeason.Field(annual,qualifying,r.Key) is not null);
        Reject(()=>UefaQualifyingSeason.Complete(annual,qualifying,early.Key,annual.Season,early.NativeStage,new[]{1}),
            "native qualifier callback cannot complete a round before its frozen draw");
        int completedRounds=0;
        while(qualifying.Rounds.Any(r=>r.Results is null)) {
            var ready=qualifying.Rounds.FirstOrDefault(r=>r.Results is null&&UefaQualifyingSeason.Field(annual,qualifying,r.Key) is not null)
                ??throw new InvalidDataException("Saved qualifying graph stalled");
            var field=UefaQualifyingSeason.Field(annual,qualifying,ready.Key)!;
            bool split=ready.Key==new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Champions,UefaQualifyingRound.Q1);
            int[]? extra=split?Enumerable.Range(0,UefaQualificationPlan.Build(annual.Shape).ExtraConferenceQ3Losers).ToArray():null;
            qualifying=UefaQualifyingSeason.Draw(annual,qualifying,ready.Key,field,extra);
            var afterDraw=roundtrip(restored with{QualifyingSeasons=new[]{qualifying}}).QualifyingSeasons!.Single();
            check(afterDraw.Rounds.Single(r=>r.Key==ready.Key).Pairs!.SequenceEqual(field),
                "qualifying draw survives .uefa reload before its native match results");
            var winnersThisRound=Enumerable.Range(0,field.Length/2).Select(i=>field[i*2+(i%2)]).ToArray();
            Reject(()=>UefaQualifyingSeason.Complete(annual,afterDraw,ready.Key,annual.Season,ready.NativeStage+1,winnersThisRound),
                "foreign native stage index cannot complete another qualifying round");
            Reject(()=>UefaQualifyingSeason.Complete(annual,afterDraw,ready.Key,annual.Season-1,ready.NativeStage,winnersThisRound),
                "old-season native result cannot update the new year's identical qualifying stage");
            qualifying=UefaQualifyingSeason.Complete(annual,afterDraw,ready.Key,annual.Season,ready.NativeStage,winnersThisRound);
            check(ReferenceEquals(qualifying,UefaQualifyingSeason.Complete(annual,qualifying,ready.Key,annual.Season,ready.NativeStage,winnersThisRound)),
                "replayed native qualifier callback does not duplicate any inter-cup transfer");
            qualifying=roundtrip(restored with{QualifyingSeasons=new[]{qualifying}}).QualifyingSeasons!.Single();
            completedRounds++;
        }
        var phases=Enum.GetValues<UefaQualifyingCup>().Select(c=>UefaQualifyingSeason.Field(annual,qualifying,
            new UefaQualifyingKey(c,UefaQualifyingPath.Main,UefaQualifyingRound.LeaguePhase))!).ToArray();
        check(completedRounds>0&&phases.All(f=>f.Length==36)&&phases.SelectMany(f=>f).Distinct().Count()==108,
            "all saved qualifying outcomes and loser transfers produce exactly36 distinct clubs in each of three phases");
        var tamperedRounds=qualifying.Rounds.ToArray();var targetRound=tamperedRounds.First(r=>r.Results!.Length>=2);
        int badAt=Array.IndexOf(tamperedRounds,targetRound);var swapped=targetRound.Results!.ToArray();
        swapped[0]=swapped[0] with{TeamA=swapped[1].TeamA,TeamB=swapped[1].TeamB,Winner=swapped[1].Winner};
        tamperedRounds[badAt]=targetRound with{Results=swapped};
        Reject(()=>roundtrip(restored with{QualifyingSeasons=new[]{qualifying with{Rounds=tamperedRounds}}}),
            "saved result from another frozen tie cannot alter the CL Q1 extra draw and routing");
        Reject(()=>roundtrip(restored with{QualifyingSeasons=new[]{qualifying,qualifying}}),
            "duplicate qualifying season refused by real companion codec");
        Reject(()=>roundtrip(restored with{AnnualAccessPlans=null,QualifyingSeasons=new[]{qualifying}}),
            "orphan qualifying state cannot load without its authoritative annual allocation");
        var reverseRound=qualifying.Rounds.First(r=>r.Results!.Length>0);
        var reverseResults=reverseRound.Results!.Select(t=>t with{TeamA=t.TeamB,TeamB=t.TeamA}).ToArray();
        var reverseState=qualifying with{Rounds=qualifying.Rounds.Select(r=>r.Key==reverseRound.Key?r with{Results=reverseResults}:r).ToArray()};
        var reverseNative=UefaNativeQualifyingImage.Read(UefaNativeQualifyingImage.Encode(annual,reverseState),annual,reverseState);
        check(reverseNative.State.Rounds.Single(r=>r.Key==reverseRound.Key).Results![0].TeamA==reverseResults[0].TeamA
            &&ReferenceEquals(reverseState,UefaQualifyingSeason.Complete(annual,reverseState,reverseRound.Key,annual.Season,
                reverseRound.NativeStage,reverseResults.Select(t=>t.Winner).ToArray())),
            "native result orientation changes do not change winners or overwrite saved tie metadata");
        if(nativeBuild is not null) {
            string evidenceRoot=Path.GetDirectoryName(nativeBuild)!;
            AnnualInputSnapshotChecks.Run(check,File.ReadAllBytes(Path.Combine(evidenceRoot,
                "annual-input-read-20261119-142757423593","SNAPSHOT.json")),File.ReadAllBytes(Path.Combine(
                    Path.GetDirectoryName(evidenceRoot)!,"UEFA_ANNUAL_INPUT_BINDINGS_20261119","native-role-registry","COUNTRY_ROLE_REGISTRY_53.json")));
            string folder=Path.Combine(proofDirectory!,"annual-native");Directory.CreateDirectory(folder);int serial=0;
            byte[] Native(string mode,byte[] input) {
                string before=Path.Combine(folder,$"{serial:D3}-{mode}-in.bin"),after=Path.Combine(folder,$"{serial++:D3}-{mode}-out.bin");
                using(var file=new FileStream(before,FileMode.CreateNew,FileAccess.Write,FileShare.Read))file.Write(input);
                var start=new ProcessStartInfo(Path.Combine(nativeBuild,"NativeQualifierChecks.exe")){UseShellExecute=false,CreateNoWindow=true};
                start.ArgumentList.Add(mode);start.ArgumentList.Add(before);start.ArgumentList.Add(after);
                using(var process=Process.Start(start)??throw new InvalidDataException("Native qualifier fixture did not start")) {
                    process.WaitForExit();if(process.ExitCode!=0)throw new InvalidDataException("Native qualifier fixture failed: "+mode+"/"+process.ExitCode);
                }
                return File.ReadAllBytes(after);
            }
            var live=UefaQualifyingSeason.Begin(annual);uint eventRevision=0;
            while(live.Rounds.Any(r=>r.Results is null)) {
                foreach(string mode in new[]{"draw","step"}) {
                    var native=UefaNativeQualifyingImage.Read(Native(mode,UefaNativeQualifyingImage.Encode(annual,live)),annual,live);
                    check(native.Revision==++eventRevision,"actual x86 draw/result packet advances exactly one event");
                    live=roundtrip(restored with{QualifyingSeasons=new[]{native.State}}).QualifyingSeasons!.Single();
                    check(UefaNativeQualifyingImage.Encode(annual,live).SequenceEqual(native.Bytes),
                        "x86 native state ->typed .uefa save/load ->native restore bytes retain all direct places draws and winners");
                }
            }
            byte[] phaseBytes=Native("fields",UefaNativeQualifyingImage.Encode(annual,live));
            var nativePhases=Enumerable.Range(0,108).Select(i=>BinaryPrimitives.ReadInt32LittleEndian(phaseBytes.AsSpan(i*4,4))).ToArray();
            var managedPhases=Enum.GetValues<UefaQualifyingCup>().SelectMany(c=>UefaQualifyingSeason.Field(annual,live,
                new UefaQualifyingKey(c,UefaQualifyingPath.Main,UefaQualifyingRound.LeaguePhase))!).ToArray();
            check(nativePhases.SequenceEqual(managedPhases)&&nativePhases.Distinct().Count()==108,
                "C native qualifier graph and independent managed graph agree on every ordered final phase entrant");
            byte[] badYear=UefaNativeQualifyingImage.Encode(annual,live);BinaryPrimitives.WriteInt32LittleEndian(badYear.AsSpan(8,4),2007);
            Reject(()=>UefaNativeQualifyingImage.Read(badYear,annual,live),"native annual transport cannot import another year's qualifier state");
            byte[] badDirect=UefaNativeQualifyingImage.Encode(annual,live);BinaryPrimitives.WriteInt32LittleEndian(badDirect.AsSpan(108,4),999999);
            Reject(()=>UefaNativeQualifyingImage.Read(badDirect,annual,live),"native transport cannot replace a frozen domestic qualifier");
            byte[] badPadding=UefaNativeQualifyingImage.Encode(annual,live);badPadding[^1]=1;
            Reject(()=>UefaNativeQualifyingImage.Read(badPadding,annual,live),"native transport unused storage must remain empty");
            // Combined phase+qualifier transport must bind to the ACTUAL old
            // native final winners, rather than unrelated fixture holders.
            byte[] oldFull=File.ReadAllBytes(Path.Combine(nativeBuild,"full-final-2007.bin"));
            var oldPhase=UefaNativeRuntimeImage.Read(oldFull.AsSpan(UefaNativeFullImage.PhaseOffset,
                UefaNativeRuntimeImage.ByteLength).ToArray());
            var replaced=winners.Select((w,c)=>(Old:w.TeamUid,New:oldPhase.Cups[c].Winners[22])).ToDictionary(p=>p.Old,p=>p.New);
            int Replace(int uid)=>replaced.TryGetValue(uid,out var replacement)?replacement:uid;
            var fullCountries=countries.Select(d=>d with{LeagueTable=d.LeagueTable.Select(Replace).ToArray(),
                MainCupWinner=d.MainCupWinner is int cw?Replace(cw):null,EligibleSeniorUids=d.EligibleSeniorUids.Select(Replace).ToArray()}).ToArray();
            var fullScores=scores.ToDictionary(p=>Replace(p.Key),p=>p.Value);
            var fullHolders=winners.Select(w=>w with{TeamUid=Replace(w.TeamUid)}).ToArray();
            var fullFrozen=UefaSeasonAccessPlanner.Freeze(emptyBook,access,2008,ranking,fullCountries,fullHolders,fullScores,true);
            var drawRows=fullFrozen.Plan.Entrants.Select(e=>new UefaQualifyingClubMetadata(e.TeamUid,
                fullCountries.Single(d=>d.EligibleSeniorUids.Contains(e.TeamUid)).NationUid,fullScores[e.TeamUid]*100,new[]{0L})).ToArray();
            drawRows[^1]=drawRows[^1] with{RecentSeasonMilli=new[]{42L}};
            var metadataPlan=UefaNativeQualifyingMetadata.Freeze(fullFrozen.Plan,drawRows);
            byte[] frozenMetadata=UefaNativeQualifyingMetadata.Encode(metadataPlan);
            check(frozenMetadata.Length==16400&&BinaryPrimitives.ReadInt32LittleEndian(frozenMetadata.AsSpan(16,4))==drawRows[^1].TeamUid,
                "frozen D.8 ordering prioritizes the latest unequal season entry at tied five-year coefficients");
            var changedRows=drawRows.ToArray();changedRows[^1]=changedRows[^1] with{RecentSeasonMilli=new[]{41L}};
            // Changing a history entry without changing its order must still be
            // rejected as a different immutable annual source, not re-frozen.
            Reject(()=>UefaNativeQualifyingMetadata.Freeze(metadataPlan,changedRows),"frozen source history cannot be replaced during a qualifying season");
            var missingRow=drawRows.Take(drawRows.Length-1).ToArray();
            Reject(()=>UefaNativeQualifyingMetadata.Freeze(fullFrozen.Plan,missingRow),"every frozen direct entrant requires explicit association and coefficient metadata");
            var fineRows=drawRows.ToArray();fineRows[0]=fineRows[0] with{CoefficientMilli=fineRows[0].CoefficientMilli+1};
            var finePlan=UefaNativeQualifyingMetadata.Freeze(fullFrozen.Plan,fineRows);
            check(BinaryPrimitives.ReadInt32LittleEndian(UefaNativeQualifyingMetadata.Encode(finePlan).AsSpan(16,4))==fineRows[0].TeamUid,
                "seeding retains milli precision above the history tiebreak while allocation keeps reference mu_score tenths");
            var edgeRows=drawRows.ToArray();edgeRows[0]=edgeRows[0] with{CoefficientMilli=699,NativeCoefficientPoints=0.7f};
            var edgePlan=fullFrozen.Plan with{Scores=fullFrozen.Plan.Scores.Select(s=>s.TeamUid==edgeRows[0].TeamUid?
                s with{CoefficientTenths=7}:s).ToArray()};
            var frozenEdge=UefaNativeQualifyingMetadata.Freeze(edgePlan,edgeRows);
            check(UefaNativeQualifyingMetadata.Encode(frozenEdge).Length==16400,
                "explicit native float retains the x87 milli699 versus source float mu_score7 boundary without silently rounding either");
            var changedFloat=edgeRows.ToArray();changedFloat[0]=changedFloat[0] with{NativeCoefficientPoints=0.69999999f};
            // The literal above rounds to the same source float; freezing it
            // again is idempotent, preserving the captured input bit value.
            check(ReferenceEquals(UefaNativeQualifyingMetadata.Freeze(frozenEdge,changedFloat),frozenEdge),
                "identical native single-precision source is not reinterpreted as a new coefficient");
            var wrongUnits=drawRows.ToArray();wrongUnits[0]=wrongUnits[0] with{CoefficientMilli=wrongUnits[0].CoefficientMilli+100};
            Reject(()=>UefaNativeQualifyingMetadata.Freeze(fullFrozen.Plan,wrongUnits),"tenths-to-milli conversion must agree with frozen annual coefficient scores");
            var metadataBook=roundtrip(fullFrozen.Book with{AnnualAccessPlans=new[]{metadataPlan}});
            fullFrozen=(metadataBook,metadataBook.AnnualAccessPlans!.Single(p=>p.Season==2008));
            check(UefaNativeQualifyingMetadata.Encode(fullFrozen.Plan).SequenceEqual(frozenMetadata),
                "actual season-history inputs and the exact native metadata packet survive typed companion storage");
            var fullRun=UefaQualifyingSeason.Begin(fullFrozen.Plan);
            var phaseBaseline=NativeCheckpointBridgeChecks.Baseline(oldPhase);
            var fullBook=fullFrozen.Book with{Tables=phaseBaseline.Seeding.Tables.Concat(fullFrozen.Book.Tables).ToArray(),
                Seated=phaseBaseline.Seeding.Seated.Concat(fullFrozen.Book.Seated).ToArray()};
            var baseline=phaseBaseline with{Seeding=fullBook};
            const string exe="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
            string rules=new('B',64);Guid career=Guid.NewGuid(),epoch=Guid.NewGuid();
            var publisher=new UefaStatePublisher(epoch,UefaDomainCodec.Encode(baseline,career,Guid.NewGuid(),2007,1,exe,rules),baseline.Runs.World);
            check(UefaNativeFullImage.Read(oldFull,phaseBaseline.Seeding).Watermark==414,
                "ABI2 reader accepts the actual C32 first-season checkpoint without fabricating annual data");
            int fullSerial=0;
            void FullPoint(byte[] qualifyingBytes){
                byte[] frame=oldFull.ToArray();qualifyingBytes.CopyTo(frame,UefaNativeFullImage.AnnualOffset);
                uint revision=BinaryPrimitives.ReadUInt32LittleEndian(qualifyingBytes.AsSpan(104,4));
                if(BinaryPrimitives.ReadInt32LittleEndian(qualifyingBytes)==2)revision&=255;
                BinaryPrimitives.WriteUInt32LittleEndian(frame.AsSpan(20,4),415+revision);
                UefaNativeCheckpointBridge.PublishFull(publisher,epoch,oldPhase.Epoch,frame);
                var checkpoint=publisher.FreezeAtCheckpoint(epoch,415+revision);
                Reject(()=>UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(checkpoint,baseline.Runs.World,epoch,oldPhase.Epoch,frame),
                    "previous-season finals cannot acknowledge still-pending or not-yet-played new annual phases");
                string save=Path.Combine(folder,$"full-{fullSerial:D2}-owned-nonplayable.fm");
                using(var file=new FileStream(save,FileMode.CreateNew))file.Write(System.Text.Encoding.UTF8.GetBytes(
                    "OWNED_NONPLAYABLE_COMBINED_TRANSPORT_"+fullSerial));
                UefaCompanionStore.CommitCompletedSave(save,checkpoint.Frozen.Read());
                var loaded=UefaCompanionStore.Load(save,career,exe,rules);
                var decoded=UefaDomainCodec.Decode(loaded,baseline.Runs.World);
                byte[] restore=UefaNativeCheckpointBridge.RestoreFullImage(loaded,baseline.Runs.World);
                check(loaded.Season==2007&&decoded.Runs.NativeCheckpoint!.Schema==2
                    &&decoded.Seeding.QualifyingSeasons!.Single().Season==2008&&restore.SequenceEqual(frame),
                    "hash-bound full .uefa retains old phase year and exact next-year qualifying native bytes");
                Reject(()=>UefaNativeCheckpointBridge.RestoreImage(loaded,baseline.Runs.World),
                    "ABI2 full frame cannot be supplied to the legacy phase-only restore entrypoint");
                var full=UefaNativeFullImage.Read(restore,decoded.Seeding);
                byte[] wrongYear=restore.ToArray();BinaryPrimitives.WriteInt32LittleEndian(wrongYear.AsSpan(8,4),2008);
                Reject(()=>UefaNativeFullImage.Read(wrongYear,decoded.Seeding),"full frame cannot label pending next-year qualifiers as an active phase season");
                byte[] wrongMark=restore.ToArray();BinaryPrimitives.WriteUInt32LittleEndian(wrongMark.AsSpan(20,4),revision);
                Reject(()=>UefaNativeFullImage.Read(wrongMark,decoded.Seeding),"full frame rejects a reset phase-only watermark");
                byte[] wrongField=restore.ToArray();BinaryPrimitives.WriteInt32LittleEndian(wrongField.AsSpan(UefaNativeFullImage.AnnualOffset+108,4),999999);
                Reject(()=>UefaNativeFullImage.Read(wrongField,decoded.Seeding),"full frame cannot replace the frozen actual country allocation");
                string nativeInput=Path.Combine(folder,$"full-{fullSerial:D2}-native-input.bin"),nativeOutput=Path.Combine(folder,$"full-{fullSerial++:D2}-native-restored");
                using(var file=new FileStream(nativeInput,FileMode.CreateNew))file.Write(restore);
                Directory.CreateDirectory(nativeOutput);
                var start=new ProcessStartInfo(Path.Combine(nativeBuild,"NativeHostChecks.exe")){UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true};
                string metadataInput=Path.Combine(folder,$"metadata-{fullSerial:D2}-native-input.bin");
                using(var file=new FileStream(metadataInput,FileMode.CreateNew))file.Write(frozenMetadata);
                start.ArgumentList.Add("restore-seeded");start.ArgumentList.Add(nativeInput);start.ArgumentList.Add(nativeOutput);
                start.ArgumentList.Add(metadataInput);
                using(var process=Process.Start(start)??throw new InvalidDataException("Full native fixture did not start")){
                    string log=process.StandardOutput.ReadToEnd();process.WaitForExit();File.WriteAllText(Path.Combine(nativeOutput,"checks.log"),log);
                    if(process.ExitCode!=0)throw new InvalidDataException("Actual C32 full frame restore failed: "+log);
                }
                var restoredNative=UefaNativeFullImage.Read(File.ReadAllBytes(Path.Combine(nativeOutput,"full-restored.bin")),decoded.Seeding);
                check(restoredNative.LogicalSha256==full.LogicalSha256,
                    "actual C32 phase+annual packet survives typed companion storage and independent C32 restore without logical changes");
                var repeated=checkpoint.Revision;
                UefaNativeCheckpointBridge.PublishFull(publisher,epoch,oldPhase.Epoch,frame);
                check(publisher.FreezeAtCheckpoint(epoch,415+revision).Revision==repeated,"identical full capture cannot reroll or publish a duplicate revision");
                if(tracePath is not null)PrivateSaveMonitorChecks.RunFullCapture(frame,baseline,tracePath,
                    Path.Combine(folder,$"full-monitor-{fullSerial:D2}"),rules,check);
            }
            FullPoint(UefaNativeQualifyingImage.Encode(fullFrozen.Plan,fullRun));
            foreach(string mode in new[]{"draw","step"}){
                var fromC=UefaNativeQualifyingImage.Read(Native(mode,UefaNativeQualifyingImage.Encode(fullFrozen.Plan,fullRun)),fullFrozen.Plan,fullRun);
                fullRun=fromC.State;FullPoint(fromC.Bytes);
            }
            // New annual protocol: every future round is drawn before any
            // result, retaining source-tie identities rather than guessed UIDs.
            publisher=new UefaStatePublisher(epoch=Guid.NewGuid(),UefaDomainCodec.Encode(baseline,career=Guid.NewGuid(),
                Guid.NewGuid(),2007,1,exe,rules),baseline.Runs.World);
            var forecast=UefaQualifyingSeason.Begin(fullFrozen.Plan,true);
            var forecastBook=fullFrozen.Book with{QualifyingSeasons=new[]{forecast}};
            var failedNative=UefaNativeQualifyingImage.Read(Native("forecast_fail",UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast)),fullFrozen.Plan,forecast);
            check(failedNative.Revision==1&&failedNative.State.FailedDraw is not null,
                "actual native failed-attempt marker is typed and advances exactly one event");
            var failedRestored=roundtrip(forecastBook with{QualifyingSeasons=new[]{failedNative.State}}).QualifyingSeasons!.Single();
            check(UefaNativeQualifyingImage.Encode(fullFrozen.Plan,failedRestored).SequenceEqual(failedNative.Bytes),
                "spent failed draw survives companion load with no change of native event bits");
            Reject(()=>UefaQualifyingSeason.Draw(fullFrozen.Plan,failedRestored,failedRestored.FailedDraw!,
                UefaQualifyingSeason.ForecastField(fullFrozen.Plan,failedRestored,failedRestored.FailedDraw!)!,
                Enumerable.Range(0,UefaQualificationPlan.Build(fullFrozen.Plan.Shape).ExtraConferenceQ3Losers).ToArray()),
                "restored failed draw cannot be retried using a fresh RNG state");
            FullPoint(failedNative.Bytes);
            publisher=new UefaStatePublisher(epoch=Guid.NewGuid(),UefaDomainCodec.Encode(baseline,career=Guid.NewGuid(),
                Guid.NewGuid(),2007,1,exe,rules),baseline.Runs.World);
            uint forecastRevision=0;
            while(forecast.Rounds.Any(r=>r.Pairs is null)){
                var packet=UefaNativeQualifyingImage.Read(Native("forecast_draw",UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast)),fullFrozen.Plan,forecast);
                check(packet.Revision==++forecastRevision,"early source-token draw advances one count independently of exception bits");
                forecast=roundtrip(forecastBook with{QualifyingSeasons=new[]{packet.State}}).QualifyingSeasons!.Single();
                check(UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast).SequenceEqual(packet.Bytes),
                    "native early draw ->typed .uefa ->native bytes retains exact future pair tokens and country exceptions");
            }
            check(forecast.Rounds.All(r=>r.Results is null)&&forecast.Rounds.Any(r=>r.Pairs!.Any(t=>t<0))
                &&forecast.Rounds.Any(r=>r.AssociationException),"all qualifying rounds retain future-seat and country-exception identities before a match result");
            check(UefaQualifyingSeason.PairUids(fullFrozen.Plan,forecast,forecast.Rounds[1].Key) is null,
                "managed native-seat lookup refuses an unresolved source instead of returning a negative token as a TEAM UID");
            var frozenPairs=forecast.Rounds.Select(r=>r.Pairs!.ToArray()).ToArray();
            var forecastBytes=UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast);FullPoint(forecastBytes);
            byte[] nativeSides=Native("metadata",forecastBytes.Concat(frozenMetadata).ToArray());
            int sideCount=BinaryPrimitives.ReadInt32LittleEndian(nativeSides.AsSpan(4,4));
            check(sideCount==24&&nativeSides.Length==8+sideCount*84&&BinaryPrimitives.ReadInt32LittleEndian(nativeSides)==1,
                "actual C32 resolver consumes the managed frozen metadata and returns the next round's future-seat descriptions");
            for(int si=0;si<sideCount;si++){
                int at=8+si*84,token=BinaryPrimitives.ReadInt32LittleEndian(nativeSides.AsSpan(at,4)),
                    representative=BinaryPrimitives.ReadInt32LittleEndian(nativeSides.AsSpan(at+4,4)),
                    nationCount=BinaryPrimitives.ReadInt32LittleEndian(nativeSides.AsSpan(at+16,4));
                check(forecast.Rounds[1].Pairs!.Contains(token)&&drawRows.Any(c=>c.TeamUid==representative)
                    &&nationCount is >=1 and <=16,"future-side native description retains its stable token and a real frozen club representative");
            }
            byte[] corruptException=forecastBytes.ToArray();
            BinaryPrimitives.WriteUInt32LittleEndian(corruptException.AsSpan(104,4),
                BinaryPrimitives.ReadUInt32LittleEndian(corruptException.AsSpan(104,4))^(1u<<15));
            Reject(()=>UefaNativeQualifyingImage.Read(corruptException,fullFrozen.Plan,forecast),
                "native load cannot change a previously recorded country exception");
            var corruptRounds=forecast.Rounds.ToArray();int foreign=Array.FindIndex(corruptRounds,r=>r.Pairs!.Any(t=>t<0));
            var wrongTokens=corruptRounds[foreign].Pairs!.ToArray();wrongTokens[0]=-2433;
            corruptRounds[foreign]=corruptRounds[foreign] with{Pairs=wrongTokens};
            Reject(()=>roundtrip(forecastBook with{QualifyingSeasons=new[]{forecast with{Rounds=corruptRounds}}}),
                "foreign source-tie token is rejected by typed companion validation");
            while(forecast.Rounds.Any(r=>r.Results is null)){
                var packet=UefaNativeQualifyingImage.Read(Native("forecast_step",UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast)),fullFrozen.Plan,forecast);
                check(packet.Revision==++forecastRevision,"actual source result advances future graph once without redrawing later rounds");
                forecast=roundtrip(forecastBook with{QualifyingSeasons=new[]{packet.State}}).QualifyingSeasons!.Single();
                check(UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast).SequenceEqual(packet.Bytes)
                    &&forecast.Rounds.Select((r,i)=>r.Pairs!.SequenceEqual(frozenPairs[i])).All(x=>x),
                    "source winners replace forecast participants while every saved pairing remains unchanged");
            }
            var forecastPhases=Enum.GetValues<UefaQualifyingCup>().SelectMany(c=>UefaQualifyingSeason.Field(fullFrozen.Plan,forecast,
                new UefaQualifyingKey(c,UefaQualifyingPath.Main,UefaQualifyingRound.LeaguePhase))!).ToArray();
            byte[] actualPhasePacket=Native("fields",UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast));
            check(forecastPhases.Length==108&&forecastPhases.Distinct().Count()==108&&forecastPhases.SequenceEqual(
                Enumerable.Range(0,108).Select(i=>BinaryPrimitives.ReadInt32LittleEndian(actualPhasePacket.AsSpan(i*4,4)))),
                "native and typed forecast graphs resolve the same108 unique earned phase entrants after all real source outcomes");
            FullPoint(UefaNativeQualifyingImage.Encode(fullFrozen.Plan,forecast));
            AnnualHistoryChecks(check,nativeBuild,Path.Combine(folder,"two-year-history"),tracePath!);
        }
    }
}
