using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;
using FmLauncher;

internal static class NativeFinanceStateImageChecks
{
    internal static void Run(Action<bool,string> check,string folder,string nativeBuild)
    {
        void Reject(Action action,string label){try{action();}catch(InvalidDataException){check(true,label);return;}throw new Exception("accepted: "+label);}
        byte[] Packet(string name)=>File.ReadAllBytes(Path.Combine(folder,"finance-state-"+name+".bin"));
        void Int(byte[] b,int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),value);
        var empty=UefaNativeFinanceStateImage.Read(Packet("empty"));
        var frozen=UefaNativeFinanceStateImage.Read(Packet("frozen"));
        var partial=UefaNativeFinanceStateImage.Read(Packet("partial"));
        var complete=UefaNativeFinanceStateImage.Read(Packet("complete"));
        var next=UefaNativeFinanceStateImage.Read(Packet("next-year"));
        check(empty.Events==0&&empty.Years.Length==0,"actual native empty financial archive");
        check(frozen.Events==5&&frozen.Years[0].Season==2008&&frozen.Years[0].Flags==15,"actual native four frozen plans plus year event");
        check(partial.Events==17&&partial.Years[0].Credits==12&&complete.Events==121&&complete.Years[0].Credits==116,
            "actual native partial and116 returned receipt archive");
        check(next.Events==122&&next.Years.Length==2&&next.Years[1].Season==2009&&next.Years[0].Bytes.SequenceEqual(complete.Years[0].Bytes),
            "actual native next year retains completed preceding financial book byte for byte");
        check(frozen.NewEventsSince(empty)==5&&partial.NewEventsSince(frozen)==12&&complete.NewEventsSince(partial)==104
            &&next.NewEventsSince(complete)==1&&next.NewEventsSince(next)==0,"exact native freeze/partial/completion/newyear event deltas");
        check(complete.Years[0].TeamUids.SequenceEqual(Enumerable.Range(1001,108)),"independent native canonical108 packet order");
        byte[] alias=Packet("complete");var immutable=UefaNativeFinanceStateImage.Read(alias);alias[0]=99;
        immutable.Bytes[0]=99;immutable.Years[0].Bytes[0]=99;immutable.Years[0].TeamUids[0]=99;
        check(immutable.Sha256==complete.Sha256,"financial archive input/output copies do not alias retained receipts");
        Reject(()=>UefaNativeFinanceStateImage.Read(Packet("complete")[..^1]),"truncated archive rejected");
        foreach(var change in new[]{(0,2),(4,1000539),(8,302),(12,120),(16+4,31),(16+1740+12,2),
            (16+2340+4,1),(16+3268,1001),(16+3316,1001),(16+3324,1)}){
            byte[] bad=Packet("complete");Int(bad,change.Item1,change.Item2);
            Reject(()=>UefaNativeFinanceStateImage.Read(bad),"native archive mutation refused at"+change.Item1);
        }
        byte[] changed=Packet("frozen");Int(changed,16+2340+4,123);
        var repriced=UefaNativeFinanceStateImage.Read(changed);
        Reject(()=>repriced.NewEventsSince(frozen),"unpaid frozen entry price cannot change before resume");
        // Swapping the actual valid final identities keeps all prices, but is
        // nevertheless a forbidden rewrite of the frozen sporting subset.
        changed=Packet("frozen");int a=BinaryPrimitives.ReadInt32LittleEndian(changed.AsSpan(16+3316,4));
        int b=BinaryPrimitives.ReadInt32LittleEndian(changed.AsSpan(16+3320,4));Int(changed,16+3316,b);Int(changed,16+3320,a);
        var changedField=UefaNativeFinanceStateImage.Read(changed);
        Reject(()=>changedField.NewEventsSince(frozen),"EL final field cannot rewrite at identical money");
        Reject(()=>partial.NewEventsSince(complete),"returned credits cannot disappear");
        Reject(()=>complete.NewEventsSince(next),"new-year archive cannot be truncated");
        changed=Packet("next-year");Int(changed,16+3324,2010);
        Reject(()=>UefaNativeFinanceStateImage.Read(changed),"nonconsecutive archive years refused");

        // Required World3 bootstrap roundtrip through the real domain codec.
        // Sporting input is an actual owned C32 snapshot, not live FM evidence.
        byte[] phase=File.ReadAllBytes(Path.Combine(nativeBuild,"snapshot-initial.bin"));
        var native=UefaNativeRuntimeImage.Read(phase);
        var state=NativeCheckpointBridgeChecks.Baseline(native,2008);
        byte[] world=new byte[UefaNativeWorldImage.ByteLength];
        Int(world,0,3);Int(world,4,world.Length);Int(world,8,(int)native.Epoch);Int(world,16,2008);Int(world,24,1);
        Int(world,32,2);Int(world,36,UefaNativeFullImage.ByteLength);Int(world,40,2008);
        phase.CopyTo(world,32+UefaNativeFullImage.PhaseOffset);empty.Bytes.CopyTo(world,UefaNativeWorldImage.FinanceOffset);
        var image=UefaNativeWorldImage.Read(world,state);var projected=image.Project(state);
        Guid career=Guid.Parse("60cff8c5-26d6-47f4-99d2-c921b81759ea");string rules=new('c',64);
        const string exe="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
        var snapshot=UefaDomainCodec.Encode(projected,career,Guid.NewGuid(),2008,1,exe,rules);
        var decoded=UefaDomainCodec.Decode(snapshot,state.Runs.World);
        check(decoded.Runs.NativeCheckpoint is {Schema:3}&&UefaNativeCheckpointBridge.RestoreWorldImage(snapshot,state.Runs.World).SequenceEqual(world),
            "required World3 exact raw financial frame survives authenticated companion codec and restore selection");
        Reject(()=>UefaNativeCheckpointBridge.RestoreForFullChannel(snapshot,state.Runs.World),"required financial checkpoint cannot downgrade to Full2 load");
        var runtime=Guid.NewGuid();var publisher=new UefaStatePublisher(runtime,snapshot,state.Runs.World);
        Reject(()=>UefaNativeCheckpointBridge.PublishFull(publisher,runtime,native.Epoch,world.AsSpan(32,64372).ToArray()),
            "legacy Full2 publication cannot omit already-required financial archive");
        Reject(()=>UefaNativeCheckpointBridge.Publish(publisher,runtime,native.Epoch,2008,phase),
            "legacy phase-only publication cannot omit financial archive");
        UefaNativeCheckpointBridge.PublishWorld(publisher,runtime,native.Epoch,world);
        check(publisher.ReadPublished(runtime).Frozen.Read().RevisionId==snapshot.RevisionId,"equal required World3 publication keeps revision");
        byte[] altered=world.ToArray();Int(altered,20,1);
        Reject(()=>UefaNativeWorldImage.Read(altered,state),"World3 financial event summary mismatch rejected");
        altered=world.ToArray();Int(altered,12,1);Int(altered,32+20,1);Int(altered,32+12,1);
        Reject(()=>UefaNativeWorldImage.Read(altered,state),"nonempty sporting lifetime cannot claim an absent financial archive");
        var legacy=native.Project(state,2008);
        var legacySnapshot=UefaDomainCodec.Encode(legacy,career,Guid.NewGuid(),2008,1,exe,rules);
        Reject(()=>UefaNativeCheckpointBridge.RestoreWorldImage(legacySnapshot,state.Runs.World),"legacy companion cannot be treated as unpaid financial mode");
        byte[] pending=world.ToArray();Int(pending,32+16,4);
        var pendingImage=UefaNativeWorldImage.Read(pending,state);var pendingState=pendingImage.Project(state);
        var pendingSnapshot=UefaDomainCodec.Encode(pendingState,career,Guid.NewGuid(),2008,1,exe,rules);
        var pendingReload=UefaDomainCodec.Decode(pendingSnapshot,state.Runs.World);
        check(pendingImage.Full.InitialQualifyingPending&&pendingReload.Draws.PairTables.Length==0
            &&pendingReload.Draws.Fixtures.Length==0&&pendingReload.Seeding.Seated.Length==0&&pendingReload.Runs.Stages.Length==0,
            "explicit initial qualifier World3 does not publish technical template108 as earned phase participants");
        Reject(()=>UefaNativeFullImage.Read(pending.AsSpan(32,64372).ToArray(),state.Seeding),
            "legacy Full2 decoder cannot silently accept initial qualifying mode");
        check(UefaNativeCheckpointBridge.RestoreWorldImage(pendingSnapshot,state.Runs.World).SequenceEqual(pending),
            "pending initial mode and empty financial book survive required companion without invented previous finals");

        // Owned integration derivative: preserve the actual native partial
        // entry book, bind its UIDs to the actual C32 phase fixture, and leave
        // TV unfrozen because this phase has not played a final yet.
        byte[] entry=Packet("partial");int[] field=native.Cups.SelectMany(c=>c.Slots).ToArray();
        Int(entry,12,15);Int(entry,16+4,3);
        Array.Clear(entry,16+1740,600);Array.Clear(entry,16+2916,408);
        for(int i=0;i<108;i++)Int(entry,16+12+i*16,field[i]);
        for(int i=0;i<36;i++){Int(entry,16+2340+i*8,field[i]);Int(entry,16+2628+i*8,field[36+i]);}
        var entryArchive=UefaNativeFinanceStateImage.Read(entry);
        check(entryArchive.Events==15&&entryArchive.Years[0].Credits==12,"owned phase-bound partial entry integration keeps12 actual receipt amounts");
        byte[] paidWorld=world.ToArray();Int(paidWorld,12,15);Int(paidWorld,20,15);Int(paidWorld,32+12,15);Int(paidWorld,32+20,15);
        entry.CopyTo(paidWorld,UefaNativeWorldImage.FinanceOffset);
        UefaNativeCheckpointBridge.PublishWorld(publisher,runtime,native.Epoch,paidWorld);
        var paid=publisher.ReadPublished(runtime).Frozen.Read();
        var disk=UefaStateEnvelope.Encode(paid);
        var verified=UefaStateEnvelope.Decode(disk,career,exe,rules);
        var loaded=UefaNativeWorldImage.FromCheckpoint(UefaDomainCodec.Decode(verified,state.Runs.World).Runs.NativeCheckpoint!,state);
        check(loaded.Finance.Events==15&&loaded.Finance.Years[0].Credits==12&&loaded.Bytes.SequenceEqual(paidWorld),
            "required paid World3 retains exact partial12 amounts through real envelope serialization and validated restore");
        UefaNativeCheckpointBridge.PublishWorld(publisher,runtime,native.Epoch,paidWorld);
        check(publisher.ReadPublished(runtime).Revision==paid.RevisionId,"repeated paid publication has no new revision or replay receipt");
        byte[] missing=paidWorld.ToArray();world.AsSpan(UefaNativeWorldImage.FinanceOffset).CopyTo(missing.AsSpan(UefaNativeWorldImage.FinanceOffset));
        Int(missing,20,0);Reject(()=>UefaNativeWorldImage.Read(missing,state),"paid sporting world cannot drop complete financial archive");
        byte[] price=paidWorld.ToArray();int off=UefaNativeWorldImage.FinanceOffset+16+2340+35*8+4;
        Int(price,off,BinaryPrimitives.ReadInt32LittleEndian(price.AsSpan(off,4))+1);
        Reject(()=>UefaNativeCheckpointBridge.PublishWorld(publisher,runtime,native.Epoch,price),"unpaid frozen future price cannot change through publisher at equal receipts");
    }
}
