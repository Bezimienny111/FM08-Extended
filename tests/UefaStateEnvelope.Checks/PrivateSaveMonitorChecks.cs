using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class PrivateSaveMonitorChecks
{
    internal static void RunPhaseCapture(byte[] prepared,byte[] active,UefaDomainState before,byte[] calendar,
        string tracePath,string output,string rules,Action<bool,string> check,byte[] actualTransport)
    {
        // Produced by the actual x86 PrivateTransport/CalendarReader over owned
        // native fixtures. Its deliberately fresh native epoch101 is preserved.
        active=actualTransport.AsSpan(24,UefaNativeFullImage.ByteLength).ToArray();
        calendar=actualTransport.AsSpan(UefaPrivateTransportReader.Size,UefaNativeCalendarImage.ByteLength).ToArray();
        foreach(bool includeCalendar in new[]{false,true}){
            string folder=Path.Combine(output,includeCalendar?"with-calendar":"missing-calendar");Directory.CreateDirectory(folder);
            const uint gate=0x20000000,probes=0x21000000,transport=0x22000000,context=0x01911208,name=0x23000000,date=0x07D800FA;
            var regions=new Dictionary<uint,byte[]>{{gate,new byte[4096]},{probes,new byte[UefaSaveProbePatch.StateSize]},
                {transport,new byte[UefaPrivateTransportReader.CalendarSize]},{context,new byte[4096]},{name,new byte[4096]}};
            (byte[] Bytes,int Offset) Find(uint at,int length){
                foreach(var r in regions)if(at>=r.Key&&(ulong)at-r.Key+(uint)length<=(ulong)r.Value.Length)
                    return(r.Value,checked((int)(at-r.Key)));throw new InvalidDataException("Owned calendar-monitor address");
            }
            byte[] Read(uint at,int count){var r=Find(at,count);return r.Bytes.AsSpan(r.Offset,count).ToArray();}
            bool journalBeforeAck=false;
            void Write(uint at,byte[] bytes){
                if(at==gate+UefaSaveBarrierPatch.AckRequest&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1)
                    journalBeforeAck=Directory.GetFiles(Path.Combine(folder,"saves"),"*.pending").Length==1;
                var r=Find(at,bytes.Length);bytes.CopyTo(r.Bytes,r.Offset);
            }
            void Put(uint at,uint value)=>Write(at,BitConverter.GetBytes(value));
            var epoch=Guid.NewGuid();uint nativeEpoch=UefaNativeFullImage.Header(active).Epoch;
            var initial=UefaDomainCodec.Encode(before,Guid.NewGuid(),Guid.NewGuid(),2007,1,UefaPrivateProcessOwner.GameSha256,rules);
            var publisher=new UefaStatePublisher(epoch,initial,before.Runs.World,UefaNativeFullImage.Header(prepared).Watermark);
            var old=publisher.ReadPublished(epoch);
            var session=new UefaSaveSession(publisher,before.Runs.World,8,Path.Combine(folder,"saves"));
            var monitor=new UefaPrivateSaveMonitor(Read,Write,gate,probes,transport,2007,rules,Path.Combine(folder,"saves"),
                _=>before.Runs.World,_=>before,_=>{});
            monitor.AdoptLoaded(session,before.Runs.World,nativeEpoch,8);
            Put(transport,includeCalendar?3u:2u);Put(transport+4,(uint)(includeCalendar?UefaPrivateTransportReader.CalendarSize:UefaPrivateTransportReader.Size));
            Put(transport+12,1);Put(transport+16,nativeEpoch);Put(transport+20,UefaNativeFullImage.Header(active).Watermark);
            Write(transport+24,active);if(includeCalendar)Write(transport+UefaPrivateTransportReader.Size,calendar);
            if(includeCalendar)Write(transport,actualTransport);
            var capture=UefaPrivateTransportReader.Read(Read,transport);
            check(capture.Bytes.SequenceEqual(active)&&(includeCalendar?capture.Calendar!.SequenceEqual(calendar):capture.Calendar is null),
                "atomic transport preserves actual full frame and optional detached calendar ABI"+(includeCalendar?3:2));
            Put(context+0x30,name);Write(name,Encoding.Unicode.GetBytes("calendar-monitor\0"));
            string save=Path.Combine(folder,"calendar-monitor.fm");var events=Trace(tracePath,save,before.Runs.World,date);
            Put(gate+UefaSaveBarrierPatch.Enabled,1);Put(gate+UefaSaveBarrierPatch.Lock,1);Put(gate+UefaSaveBarrierPatch.Request,1);
            Put(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);Put(gate+UefaSaveBarrierPatch.Generation,8);
            Put(gate+UefaSaveBarrierPatch.Thread,events[0].ThreadId);Put(gate+UefaSaveBarrierPatch.Token,before.Runs.World.Token);
            Put(gate+UefaSaveBarrierPatch.Date,date);Put(gate+UefaSaveBarrierPatch.CapturedLow,UefaNativeFullImage.Header(active).Watermark);
            Put(gate+UefaSaveBarrierPatch.Context,context);monitor.HandleSaveRequest();
            if(!includeCalendar){
                check(monitor.Problem is not null&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==2
                    &&publisher.ReadPublished(epoch).Revision==old.Revision&&session.PendingJournal is null,
                    "new phase without atomic calendar refuses before journal/ACK and retains old publisher exactly");continue;
            }
            check(monitor.Problem is null&&journalBeforeAck&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1
                &&publisher.Season==2008,"real save monitor publishes the new phase with native calendar and journals before ACK");
            using(var file=new FileStream(save,FileMode.CreateNew))file.Write(Encoding.ASCII.GetBytes("OWNED_ATOMIC_CALENDAR_MONITOR_NOT_FM_SAVE"));
            for(int i=0;i<events.Length;i++){
                var e=events[i];uint row=checked(probes+UefaSaveProbePatch.HeaderSize+(uint)i*UefaSaveProbePatch.EntrySize);
                Put(row,(uint)e.Kind);Put(row+4,e.ThreadId);Put(row+12,e.Context);Put(row+16,e.Mode);Put(row+20,e.Phase);
                Put(row+32,e.Result);Put(row+36,e.ArchiveOrFile);Put(row+40,e.NativeToken);Put(row+44,e.PackedDate);
                void Text(string? value,int length,int at){Put(row+(uint)length,value is null?uint.MaxValue:(uint)value.Length);
                    if(value is not null)Write(row+(uint)at,Encoding.Unicode.GetBytes(value));}
                Text(e.Source,UefaSaveProbePatch.SourceLengthOffset,UefaSaveProbePatch.SourceTextOffset);
                Text(e.Target,UefaSaveProbePatch.TargetLengthOffset,UefaSaveProbePatch.TargetTextOffset);
            }
            Put(probes+4,(uint)events.Length);monitor.DrainObservations();
            check(monitor.Problem is null&&monitor.CanBeginLoad,"atomic-calendar save waits for native close before committing its companion");
            var saved=publisher.ReadPublished(epoch).Frozen.Read();var loaded=UefaCompanionStore.Load(save,saved.CareerId,saved.ExecutableSha256,rules);
            var restored=UefaDomainCodec.Decode(loaded,before.Runs.World);
            check(UefaNativeCheckpointBridge.RestoreFullImage(loaded,before.Runs.World).SequenceEqual(active)
                &&UefaNativeCalendarImage.Read(calendar,UefaNativeFullImage.Read(active,before.Seeding)).ReadRecords().All(c=>
                    restored.Draws.Fixtures.Count(f=>f.Key.Stage.Season==2008&&f.Key.Stage.CompetitionUid==c.CompetitionUid
                        &&f.HomeUid==c.HomeUid&&f.AwayUid==c.AwayUid&&f.Date==c.Date)==1),
                "monitor-driven hash-bound companion restores exact full frame and all396 actual input dates");
        }
    }
    internal static void Run(byte[] partial,UefaDomainState baseline,string tracePath,string output,string rules,Action<bool,string> check)
    {
        foreach(uint captureAbi in new[]{1u,2u})foreach(bool packed in new[]{false,true})
        {
            string folder=Path.Combine(output,"monitor-abi"+captureAbi+(packed?"-packed-name":"-literal-name"));Directory.CreateDirectory(folder);
            const uint gate=0x10000000,probes=0x11000000,transport=0x12000000,context=0x01911208,nameAddress=0x13000000;
            var regions=new Dictionary<uint,byte[]> {{gate,new byte[4096]},{probes,new byte[UefaSaveProbePatch.StateSize]},
                {transport,new byte[UefaPrivateTransportReader.Size]},{context,new byte[4096]},{nameAddress,new byte[4096]}};
            (byte[] Bytes,int Offset) Find(uint address,int length)
            {
                foreach(var r in regions)if(address>=r.Key&&(ulong)address-r.Key+(uint)length<=(ulong)r.Value.Length)
                    return(r.Value,checked((int)(address-r.Key)));
                throw new InvalidDataException("Owned monitor fixture address");
            }
            byte[] Read(uint address,int length){var r=Find(address,length);return r.Bytes.AsSpan(r.Offset,length).ToArray();}
            bool ackAfterJournal=false;
            void Write(uint address,byte[] bytes)
            {
                if(address==gate+UefaSaveBarrierPatch.AckRequest&&BitConverter.ToUInt32(bytes)==1
                    &&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1)
                    ackAfterJournal=Directory.GetFiles(Path.Combine(folder,"journal"),"*.pending").Length==1;
                var r=Find(address,bytes.Length);bytes.CopyTo(r.Bytes,r.Offset);
            }
            void Put(uint address,uint value)=>Write(address,BitConverter.GetBytes(value));
            var image=UefaNativeRuntimeImage.Read(partial);
            byte[] capture=captureAbi==1?partial:UefaNativeFullImage.FromLegacy(image.Checkpoint(2007),baseline.Seeding).Bytes;
            Put(transport,captureAbi);Put(transport+4,(uint)(captureAbi==1?UefaPrivateTransportReader.LegacySize:UefaPrivateTransportReader.Size));Put(transport+12,1);
            Put(transport+16,image.Epoch);Put(transport+20,(uint)image.Watermark);Write(transport+24,capture);
            const string saveName="monitor-control";
            Put(context+0x30,nameAddress);
            if(packed){Put(nameAddress,((uint)saveName.Length<<8)|1);Write(nameAddress+4,Encoding.Unicode.GetBytes(saveName));}
            else Write(nameAddress,Encoding.Unicode.GetBytes(saveName+"\0"));
            var events=Trace(tracePath,Path.Combine(folder,saveName+".fm"),baseline.Runs.World);
            Put(gate+UefaSaveBarrierPatch.Enabled,1);Put(gate+UefaSaveBarrierPatch.Lock,1);
            Put(gate+UefaSaveBarrierPatch.Request,1);Put(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);
            Put(gate+UefaSaveBarrierPatch.Token,baseline.Runs.World.Token);Put(gate+UefaSaveBarrierPatch.Date,0x07D700B4);
            Put(gate+UefaSaveBarrierPatch.Generation,8);Put(gate+UefaSaveBarrierPatch.Thread,events[0].ThreadId);
            Put(gate+UefaSaveBarrierPatch.CapturedLow,3);Put(gate+UefaSaveBarrierPatch.Context,context);
            var log=new List<string>();
            var monitor=new UefaPrivateSaveMonitor(Read,Write,gate,probes,transport,2007,rules,Path.Combine(folder,"journal"),
                _=>baseline.Runs.World,_=>baseline,log.Add);
            monitor.HandleSaveRequest();
            check(monitor.Problem is null&&ackAfterJournal&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckRequest,4))==1,
                "memory monitor journals before ACK, "+(packed?"packed":"literal")+" native name");
            check(!monitor.CanBeginLoad,"memory monitor keeps prepared native save unresolved until its close");
            using(var file=new FileStream(events[1].Target!,FileMode.CreateNew))file.Write(Encoding.UTF8.GetBytes("OWNED_NONPLAYABLE_MONITOR_NATIVE_FILE"));
            for(int i=0;i<events.Length;i++)
            {
                var e=events[i];uint row=checked(probes+UefaSaveProbePatch.HeaderSize+(uint)i*UefaSaveProbePatch.EntrySize);
                Put(row,(uint)e.Kind);Put(row+4,e.ThreadId);Put(row+12,e.Context);Put(row+16,e.Mode);Put(row+20,e.Phase);
                Put(row+32,e.Result);Put(row+36,e.ArchiveOrFile);Put(row+40,e.NativeToken);Put(row+44,e.PackedDate);
                void Text(string? text,int length,int data)
                {Put(row+(uint)length,text is null?uint.MaxValue:(uint)text.Length);if(text is not null)Write(row+(uint)data,Encoding.Unicode.GetBytes(text));}
                Text(e.Source,UefaSaveProbePatch.SourceLengthOffset,UefaSaveProbePatch.SourceTextOffset);
                Text(e.Target,UefaSaveProbePatch.TargetLengthOffset,UefaSaveProbePatch.TargetTextOffset);
            }
            Put(probes+4,(uint)events.Length);monitor.DrainObservations();
            check(monitor.Problem is null&&monitor.CanBeginLoad,"memory monitor consumes close receipt and completes companion publication");
            var frozen=monitor.Session!.Publisher.FreezeAtCheckpoint(monitor.Session.Publisher.RuntimeEpoch,3).Frozen.Read();
            var loaded=UefaCompanionStore.Load(events[1].Target!,frozen.CareerId,frozen.ExecutableSha256,rules);
            byte[] stored=UefaDomainCodec.Decode(loaded,baseline.Runs.World).Runs.NativeCheckpoint!.Schema==1
                ?UefaNativeCheckpointBridge.RestoreImage(loaded,baseline.Runs.World):UefaNativeCheckpointBridge.RestoreFullImage(loaded,baseline.Runs.World);
            check(stored.SequenceEqual(capture)
                &&UefaDomainCodec.Decode(loaded,baseline.Runs.World).Runs.NativeCheckpoint!.NativeSaveDate==0x07D700B4,
                "monitor-driven .uefa contains exact actual x86 bytes and native save date");
            CheckLoad(loaded,regions,Read,Write,Put,folder,rules,check);
            var changed=capture.ToArray();BitConverter.GetBytes(image.Epoch+1).CopyTo(changed,captureAbi==1?80:UefaNativeFullImage.PhaseOffset+80);
            Write(transport+24,changed);Put(transport+16,image.Epoch+1);Put(transport+12,2);
            Put(gate+UefaSaveBarrierPatch.Request,2);Put(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);
            Put(gate+UefaSaveBarrierPatch.Lock,1);Put(gate+UefaSaveBarrierPatch.AckRequest,0);
            monitor.HandleSaveRequest();
            check(monitor.Problem is not null&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==2,
                "monitor refuses a new native world before an explicit load restore");
        }
    }
    internal static void RunFullCapture(byte[] frame,UefaDomainState baseline,string tracePath,string folder,string rules,Action<bool,string> check)
    {
        Directory.CreateDirectory(folder);const uint gate=0x20000000,probes=0x21000000,transport=0x22000000,context=0x01911208,name=0x23000000;
        var regions=new Dictionary<uint,byte[]>{{gate,new byte[4096]},{probes,new byte[UefaSaveProbePatch.StateSize]},
            {transport,new byte[UefaPrivateTransportReader.Size]},{context,new byte[4096]},{name,new byte[4096]}};
        (byte[] Bytes,int Offset) Find(uint address,int count){
            foreach(var r in regions)if(address>=r.Key&&(ulong)address-r.Key+(uint)count<=(ulong)r.Value.Length)
                return(r.Value,checked((int)(address-r.Key)));
            throw new InvalidDataException("Full monitor owned address");
        }
        byte[] Read(uint address,int count){var r=Find(address,count);return r.Bytes.AsSpan(r.Offset,count).ToArray();}
        bool journalBeforeAck=false;
        void Write(uint address,byte[] bytes){
            if(address==gate+UefaSaveBarrierPatch.AckRequest&&BitConverter.ToUInt32(bytes)==1
                &&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1)
                journalBeforeAck=Directory.GetFiles(Path.Combine(folder,"journal"),"*.pending").Length==1;
            var r=Find(address,bytes.Length);bytes.CopyTo(r.Bytes,r.Offset);
        }
        void Put(uint at,uint value)=>Write(at,BitConverter.GetBytes(value));
        var header=UefaNativeFullImage.Header(frame);const uint date=0x07D800A0;
        Put(transport,2);Put(transport+4,UefaPrivateTransportReader.Size);Put(transport+12,1);
        Put(transport+16,header.Epoch);Put(transport+20,header.Watermark);Write(transport+24,frame);
        Put(context+0x30,name);Write(name,Encoding.Unicode.GetBytes("annual-control\0"));
        var events=Trace(tracePath,Path.Combine(folder,"annual-control.fm"),baseline.Runs.World,date);
        Put(gate+UefaSaveBarrierPatch.Enabled,1);Put(gate+UefaSaveBarrierPatch.Lock,1);Put(gate+UefaSaveBarrierPatch.Request,1);
        Put(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);Put(gate+UefaSaveBarrierPatch.Generation,8);
        Put(gate+UefaSaveBarrierPatch.Token,baseline.Runs.World.Token);Put(gate+UefaSaveBarrierPatch.Date,date);
        Put(gate+UefaSaveBarrierPatch.Thread,events[0].ThreadId);Put(gate+UefaSaveBarrierPatch.CapturedLow,header.Watermark);
        Put(gate+UefaSaveBarrierPatch.Context,context);
        var log=new List<string>();
        var monitor=new UefaPrivateSaveMonitor(Read,Write,gate,probes,transport,header.Season,rules,Path.Combine(folder,"journal"),
            _=>baseline.Runs.World,_=>baseline,log.Add);
        monitor.HandleSaveRequest();
        check(monitor.Problem is null&&journalBeforeAck&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1,
            "annual native producer frame is projected and journaled by the real save monitor before its ACK: "+string.Join(";",log));
        using(var file=new FileStream(events[1].Target!,FileMode.CreateNew))file.Write(Encoding.UTF8.GetBytes("OWNED_NONPLAYABLE_ANNUAL_MONITOR_NATIVE_FILE"));
        for(int i=0;i<events.Length;i++){
            var e=events[i];uint row=checked(probes+UefaSaveProbePatch.HeaderSize+(uint)i*UefaSaveProbePatch.EntrySize);
            Put(row,(uint)e.Kind);Put(row+4,e.ThreadId);Put(row+12,e.Context);Put(row+16,e.Mode);Put(row+20,e.Phase);
            Put(row+32,e.Result);Put(row+36,e.ArchiveOrFile);Put(row+40,e.NativeToken);Put(row+44,e.PackedDate);
            void Text(string? value,int length,int at){Put(row+(uint)length,value is null?uint.MaxValue:(uint)value.Length);
                if(value is not null)Write(row+(uint)at,Encoding.Unicode.GetBytes(value));}
            Text(e.Source,UefaSaveProbePatch.SourceLengthOffset,UefaSaveProbePatch.SourceTextOffset);
            Text(e.Target,UefaSaveProbePatch.TargetLengthOffset,UefaSaveProbePatch.TargetTextOffset);
        }
        Put(probes+4,(uint)events.Length);monitor.DrainObservations();
        check(monitor.Problem is null&&monitor.CanBeginLoad,"annual save monitor publishes the hash-bound companion only after the observed successful native close");
        var current=monitor.Session!.Publisher.FreezeAtCheckpoint(monitor.Session.Publisher.RuntimeEpoch,header.Watermark).Frozen.Read();
        var loaded=UefaCompanionStore.Load(events[1].Target!,current.CareerId,current.ExecutableSha256,rules);
        check(UefaNativeCheckpointBridge.RestoreFullImage(loaded,baseline.Runs.World).SequenceEqual(frame),
            "annual monitor-driven companion preserves complete pre-save phase and qualifying bytes");
        CheckLoad(loaded,regions,Read,Write,Put,folder,rules,check);
    }
    private static void CheckLoad(UefaStateSnapshot saved,Dictionary<uint,byte[]> regions,
        Func<uint,int,byte[]> read,Action<uint,byte[]> write,Action<uint,uint> put,string folder,string rules,Action<bool,string> check)
    {
        const uint control=0x14000000,gate=0x15000000,probes=0x16000000,transport=0x17000000;
        regions.Add(control,new byte[UefaPrivateLoadMonitor.Size]);regions.Add(gate,new byte[4096]);
        regions.Add(probes,new byte[UefaSaveProbePatch.StateSize]);regions.Add(transport,new byte[UefaPrivateTransportReader.Size]);
        // The stored fixture above tests generic persistence. A loadable private
        // career additionally requires the explicit registration identity scheme.
        var old=UefaDomainCodec.ReadStoredWorld(saved);
        var original=UefaDomainCodec.Decode(saved,old);
        uint date=original.Runs.NativeCheckpoint!.NativeSaveDate!.Value;
        uint watermark=checked((uint)original.Runs.NativeCheckpoint.EventWatermark);
        const string source="AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";
        var request=new UefaSaveRequest(Guid.NewGuid(),1,1,1,old.Token,date,watermark,"private-load");
        var world=UefaPrivateWorldIdentity.Register(request,source);
        var state=original;
        state=state with {Runs=state.Runs with {World=world}};
        var registered=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),saved.Season,1,UefaPrivateProcessOwner.GameSha256,rules);
        string path=Path.Combine(folder,"private-load.fm");
        using(var file=new FileStream(path,FileMode.CreateNew))file.Write(Encoding.ASCII.GetBytes("OWNED_PRIVATE_LOAD_NONPLAYABLE"));
        UefaCompanionStore.CommitCompletedSave(path,registered);
        // Deliberately different startup seed year. An authenticated loaded
        // envelope must retain its own season when the NEXT save is prepared.
        var monitor=new UefaPrivateSaveMonitor(read,write,gate,probes,transport,2006,rules,Path.Combine(folder,"load-saves"),
            _=>world,_=>state,_=>{});
        var loadLogs=new List<string>();
        using var loader=new UefaPrivateLoadMonitor(read,write,control,monitor,rules,source,Path.Combine(folder,"loads"),loadLogs.Add);
        void Phase(uint phase){put(control,UefaPrivateLoadMonitor.Abi);put(control+4,UefaPrivateLoadMonitor.Size);put(control+8,phase);put(control+12,1);put(control+16,1);}
        Phase(1);loader.Tick();check(loader.Problem is null&&BitConverter.ToUInt32(read(control+36,4))==1,"full-load monitor retires old session before begin ACK");
        write(control+UefaPrivateLoadMonitor.LogOffset+8,Encoding.ASCII.GetBytes("UEFA fixture exception1\0"));
        write(control+UefaPrivateLoadMonitor.LogOffset+264,Encoding.ASCII.GetBytes("UEFA fixture exception2\0"));
        put(control+UefaPrivateLoadMonitor.LogOffset+4,2);loader.Tick();loader.Tick();
        check(loadLogs.Count(s=>s=="UEFA fixture exception1")==1&&loadLogs.Count(s=>s=="UEFA fixture exception2")==1,
            "owner drains every queued native association exception once instead of showing only the latest warning");
        write(control+64,Encoding.Unicode.GetBytes(path));put(control+48,(uint)path.Length);Phase(3);loader.Tick();
        byte[] fullImage=UefaNativeCheckpointBridge.RestoreForFullChannel(registered,world);
        check(loader.Problem is null&&BitConverter.ToUInt32(read(control+40,4))==1
            &&read(control+UefaPrivateLoadMonitor.RestoreOffset,fullImage.Length).SequenceEqual(fullImage),"full-load monitor authenticates native bytes and stages the complete ABI2 restore image before archive");
        var annual=UefaNativeFullImage.Read(fullImage,state.Seeding).Annual;
        byte[] metadata=annual is null?new byte[UefaNativeQualifyingMetadata.ByteLength]:
            UefaNativeQualifyingMetadata.Encode(state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==annual.State.Season));
        check(read(control+UefaPrivateLoadMonitor.MetadataOffset,metadata.Length).SequenceEqual(metadata),
            "native load receives only the exact metadata derived from the authenticated annual companion before archive ACK");
        bool locked=false;try{using var writer=new FileStream(path,FileMode.Open,FileAccess.Write,FileShare.Read);}catch(IOException){locked=true;}
        check(locked,"native source stays write-locked through archive restore");
        put(control+24,2);put(control+28,world.Token);put(control+32,date);put(control+60,1);Phase(5);loader.Tick();
        check(loader.Problem is null&&BitConverter.ToUInt32(read(control+44,4))==1,"full-load monitor verifies actual native token and save date before finish ACK");
        check(monitor.Session is null,"staged restored session is not published before native restore completes");
        Phase(7);loader.Tick();check(loader.Problem is null&&monitor.Session is not null
            &&BitConverter.ToUInt32(read(control+44,4))==2,"native completion adopts restored session before releasing gameplay");
        check(monitor.Session!.Publisher.Season==saved.Season,"loaded envelope season overrides startup seed year");
        byte[] recaptured=fullImage.ToArray();BitConverter.GetBytes(2u).CopyTo(recaptured,UefaNativeFullImage.PhaseOffset+80);
        put(transport,2);put(transport+4,UefaPrivateTransportReader.Size);put(transport+12,1);
        put(transport+16,2);put(transport+20,watermark);write(transport+24,recaptured);
        put(gate+UefaSaveBarrierPatch.Enabled,1);put(gate+UefaSaveBarrierPatch.Lock,1);
        put(gate+UefaSaveBarrierPatch.Request,1);put(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);
        put(gate+UefaSaveBarrierPatch.Token,world.Token);put(gate+UefaSaveBarrierPatch.Date,date);
        put(gate+UefaSaveBarrierPatch.Generation,1);put(gate+UefaSaveBarrierPatch.Thread,1);
        put(gate+UefaSaveBarrierPatch.CapturedLow,watermark);put(gate+UefaSaveBarrierPatch.Context,0x01911208);
        monitor.HandleSaveRequest();
        check(monitor.Problem is null&&BitConverter.ToUInt32(read(gate+UefaSaveBarrierPatch.AckDecision,4))==1
            &&monitor.Session.Publisher.Season==saved.Season,"post-load save journals using authenticated season rather than seed year");
        using var writable=new FileStream(path,FileMode.Open,FileAccess.Write,FileShare.Read);
        check(writable.CanWrite,"native source write lock released only after restore completion");
    }
    private static UefaNativeSaveEvent[] Trace(string path,string save,UefaWorldKey world,uint date=0x07D700B4)
    {
        var events=new List<UefaNativeSaveEvent>();
        foreach(string line in File.ReadLines(path))
        {
            using var doc=JsonDocument.Parse(line);var r=doc.RootElement;
            if(r.GetProperty("Event").GetString()!="native-save-observation")continue;
            uint U(string n)=>r.GetProperty(n).GetUInt32();
            string? S(string n)=>r.GetProperty(n).GetProperty("Captured").GetBoolean()?r.GetProperty(n).GetProperty("Text").GetString():null;
            int kind=(int)U("Kind");events.Add(new(kind,U("ThreadId"),U("Context"),U("Mode"),U("SavePhase"),S("Source"),
                kind==5?save:kind is 1 or 2 or 4?Path.GetFileNameWithoutExtension(save):S("Target"),
                U("NativeResultRaw"),U("ArchiveReferenceObserved"),world.Token,date));
            if(events.Count==6)break;
        }
        return events.ToArray();
    }
}
