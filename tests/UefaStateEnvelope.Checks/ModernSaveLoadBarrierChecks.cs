using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using FmLauncher;

// Mock process memory and NONPLAYABLE native file. Exercises actual managed
// barriers/physical companion binding, not the yet-unwired FM native callbacks.
internal static class ModernSaveLoadBarrierChecks
{
    internal static int Main(string[] args)
    {
        byte[] envelope=Path.GetExtension(args[0]).Equals(".fm",StringComparison.OrdinalIgnoreCase)
            ?UefaStateEnvelope.Encode(UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,args[2]))
            :File.ReadAllBytes(args[0]);string folder=Path.GetFullPath(args[1]);
        if(Directory.Exists(folder))throw new IOException("New test directory required");Directory.CreateDirectory(folder);
        var snapshot=UefaStateEnvelope.Decode(envelope,new Guid(envelope.AsSpan(32,16)),
            Convert.ToHexString(envelope.AsSpan(64,32)),Convert.ToHexString(envelope.AsSpan(96,32)));
        var world=UefaDomainCodec.ReadStoredWorld(snapshot);var state=UefaDomainCodec.Decode(snapshot,world);
        var source=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        uint date=state.Runs.NativeCheckpoint!.NativeSaveDate!.Value;int checks=0;
        void Need(bool yes,string why){if(!yes)throw new Exception(why);checks++;}
        string save=Path.Combine(folder,"owned-modern.fm");File.WriteAllBytes(save,Encoding.ASCII.GetBytes("OWNED_NONPLAYABLE_MODERN_SAVE"));
        var location=UefaCompanionStore.CommitCompletedSave(save,snapshot);
        Need(File.Exists(location.Path),"physical .fm/.uefa hash-bound pair created");
        const uint gate=0x20000000,probes=0x21000000,transport=0x22000000,control=0x24000000,context=0x01911208,name=0x26000000;
        var regions=new Dictionary<uint,byte[]>{{gate,new byte[4096]},{probes,new byte[UefaSaveProbePatch.StateSize]},
            {transport,new byte[UefaPrivateTransportReader.ModernWorldSize]},{control,new byte[UefaPrivateLoadMonitor.ModernSize]},
            {context,new byte[4096]},{name,new byte[4096]}};
        (byte[] Bytes,int Offset) Find(uint at,int count){foreach(var r in regions)if(at>=r.Key&&(ulong)at-r.Key+(uint)count<=(ulong)r.Value.Length)
            return(r.Value,checked((int)(at-r.Key)));throw new InvalidDataException("Unmapped owned memory");}
        Action<uint,int>? afterRead=null;
        byte[] Read(uint at,int count){var r=Find(at,count);byte[] copy=r.Bytes.AsSpan(r.Offset,count).ToArray();afterRead?.Invoke(at,count);return copy;}
        string journal=Path.Combine(folder,"journal"),loadedJournal=Path.Combine(folder,"loads");bool durableBeforeAck=false;
        void Write(uint at,byte[] bytes){if(at==gate+UefaSaveBarrierPatch.AckRequest&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1)
                durableBeforeAck=Directory.Exists(loadedJournal)&&Directory.EnumerateFiles(loadedJournal,"*.pending").Count()==1;
            var r=Find(at,bytes.Length);bytes.CopyTo(r.Bytes,r.Offset);}
        void P(uint at,uint value)=>Write(at,BitConverter.GetBytes(value));
        var logs=new List<string>();var monitor=new UefaPrivateSaveMonitor(Read,Write,gate,probes,transport,2007,
            snapshot.RulesSha256,journal,_=>world,_=>state,logs.Add,modernMoney:true);
        bool coefficientsReady=false;int coefficientCalls=0;
        using var loader=new UefaPrivateLoadMonitor(Read,Write,control,monitor,snapshot.RulesSha256,world.DatabaseSha256,
            loadedJournal,logs.Add,coefficientLoad:(_,_)=>{coefficientCalls++;return coefficientsReady;},modernMoney:true);
        void Phase(uint phase){P(control,5);P(control+4,UefaPrivateLoadMonitor.ModernSize);P(control+8,phase);
            P(control+12,9);P(control+16,1);P(control+24,17);}
        Phase(1);loader.Tick();Need(loader.Problem is null&&BitConverter.ToUInt32(Read(control+36,4))==1,"begin-load ACK after retiring old session");
        Write(control+64,Encoding.Unicode.GetBytes(save));P(control+48,(uint)save.Length);Phase(3);loader.Tick();
        if(loader.Problem is not null)throw new Exception(loader.Problem);
        Need(BitConverter.ToUInt32(Read(control+40,4))==1,"authenticated complete modern image staged before native archive");
        byte[] staged=Read(control+UefaPrivateLoadMonitor.RestoreOffset,UefaNativeWorld4Image.ByteLength),expected=source.Bytes;
        BitConverter.GetBytes(17u).CopyTo(expected,8);BitConverter.GetBytes(17u).CopyTo(expected,UefaNativeWorld4Image.FullOffset+UefaNativeFullImage.PhaseOffset+80);
        Need(staged.SequenceEqual(expected),"ONLY lifecycle epoch rebased; every original price/receipt retained");
        // Before July the completed phase book can still belong to the prior
        // year while the frozen annual qualifier book already owns the next.
        int metadataSeason=source.Full.Annual!.State.Season;
        byte[] metadata=UefaNativeQualifyingMetadata.Encode(state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==metadataSeason));
        Need(Read(control+(uint)UefaPrivateLoadMonitor.ModernMetadataOffset,metadata.Length).SequenceEqual(metadata),"complete frozen qualifying metadata staged");
        bool locked=false;try{using var file=new FileStream(save,FileMode.Open,FileAccess.Write,FileShare.Read);}catch(IOException){locked=true;}
        Need(locked,"native source write-locked until readiness and archive verification");
        P(control+28,world.Token);P(control+32,date);P(control+60,1);Phase(5);loader.Tick();
        Need(loader.Problem is null&&BitConverter.ToUInt32(Read(control+44,4))==1&&monitor.Session is null,"world/date verified before finish ACK");
        Phase(7);loader.Tick();Need(loader.Problem is null&&monitor.Session is null&&coefficientCalls==1,"coefficient pending holds session adoption/gameplay release");
        coefficientsReady=true;loader.Tick();
        Need(loader.Problem is null&&monitor.Session is not null&&monitor.Session.Publisher.Season==source.Season
            &&BitConverter.ToUInt32(Read(control+44,4))==2,"exact paid session adopted after readiness; actual year beats stale2007 seed");
        using(var file=new FileStream(save,FileMode.Open,FileAccess.Write,FileShare.Read))Need(file.CanWrite,"source unlocked only after completed restore");
        byte[] wire=regions[transport];BitConverter.GetBytes(5u).CopyTo(wire,0);BitConverter.GetBytes(wire.Length).CopyTo(wire,4);
        BitConverter.GetBytes(1u).CopyTo(wire,12);BitConverter.GetBytes(17u).CopyTo(wire,16);
        BitConverter.GetBytes((uint)source.Watermark).CopyTo(wire,20);staged.CopyTo(wire,32);
        P(context+0x30,name);Write(name,Encoding.Unicode.GetBytes("owned-modern-after-load\0"));
        foreach(var item in new[]{(UefaSaveBarrierPatch.Enabled,1u),(UefaSaveBarrierPatch.Lock,1u),
            (UefaSaveBarrierPatch.Request,1u),(UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting),
            (UefaSaveBarrierPatch.Token,world.Token),(UefaSaveBarrierPatch.Date,date),(UefaSaveBarrierPatch.Generation,9u),
            (UefaSaveBarrierPatch.Thread,77u),(UefaSaveBarrierPatch.CapturedLow,(uint)source.Watermark),(UefaSaveBarrierPatch.Context,context)})
            P(gate+(uint)item.Item1,item.Item2);
        monitor.HandleSaveRequest();if(monitor.Problem is not null)throw new Exception(monitor.Problem);
        Need(durableBeforeAck&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1,"post-load save journals complete modern state BEFORE native ACK");
        var retained=UefaDomainCodec.Decode(monitor.Session!.Publisher.ReadPublished(monitor.RuntimeEpoch).Frozen.Read(),world);
        Need(UefaNativeWorld4Image.FromCheckpoint(retained.Runs.NativeCheckpoint!,retained).Finance.Bytes.SequenceEqual(source.Finance.Bytes),"all source paid receipts/prices survive load and save barrier");
        Need(retained.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText()==state.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText(),"original financial fact/source epoch bytes unchanged");
        // The next native begin may invalidate a copied terminal header while
        // diagnostics are read. Never reuse the old staged world for that copy.
        var priorSession=monitor.Session;int priorCoefficientCalls=coefficientCalls;
        P(control+12,10);P(control+44,0);
        afterRead=(at,count)=>{
            if(at!=control+(uint)UefaPrivateLoadMonitor.ModernLogOffset||count!=UefaPrivateLoadMonitor.LogBytes)return;
            afterRead=null;P(control+8,0);P(control+28,0);P(control+32,0);P(control+60,0);
        };
        loader.Tick();
        Need(loader.Problem is null&&coefficientCalls==priorCoefficientCalls&&ReferenceEquals(priorSession,monitor.Session)
            &&BitConverter.ToUInt32(Read(control+44,4))==0,
            "changing native load header defers without coefficient call, old-session adoption or acknowledgement");
        string json=JsonSerializer.Serialize(new{Status="PASS_OWNED_MANAGED_MODERN_SAVE_LOAD_BARRIERS_NOT_NATIVE_FM_OR_COMPLETED_SECOND_SAVE",
            Checks=checks,NativeReceipts=source.Finance.Years.Sum(y=>y.Credits),PhysicalCompanion=true,
            CoefficientReadinessHeld=true,DurableJournalBeforeSaveAck=durableBeforeAck,GameNativeCallbacks="PENDING"});
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),json);Console.WriteLine(json);return 0;
    }
}
