using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class AnnualOwnerMonitorChecks
{
    internal static void Run(Action<bool,string> check,byte[] source,byte[] preparedFull,UefaDomainState baseline,
        UefaSeedingBook newBook,string folder,bool loaded,int factors)
    {
        Directory.CreateDirectory(folder);
        const uint control=0x30000000,transport=0x31000000,load=0x32000000,gate=0x33000000,probes=0x34000000;
        var regions=new System.Collections.Generic.Dictionary<uint,byte[]>{{control,new byte[UefaPrivateAnnualTransport.Size]},
            {transport,new byte[UefaPrivateTransportReader.CalendarSize]},{load,new byte[UefaPrivateLoadMonitor.Size]},
            {gate,new byte[UefaSaveBarrierPatch.Size]},{probes,new byte[UefaSaveProbePatch.StateSize]}};
        (byte[] B,int O) Find(uint at,int count){foreach(var r in regions)if(at>=r.Key&&(ulong)at-r.Key+(uint)count<=(ulong)r.Value.Length)
            return(r.Value,checked((int)(at-r.Key)));throw new InvalidDataException("Owned annual owner address");}
        byte[] Read(uint at,int count){var r=Find(at,count);return r.B.AsSpan(r.O,count).ToArray();}
        UefaPrivateSaveMonitor? saves=null;bool ackAfterPublication=false;
        void Write(uint at,byte[] bytes){
            if(at==control+52&&BitConverter.ToUInt32(bytes)==3){
                var cp=saves!.Session!.Publisher.ReadPublished(saves.RuntimeEpoch);
                var state=UefaDomainCodec.Decode(cp.Frozen.Read(),saves.RegisteredWorld!);
                ackAfterPublication=cp.ProcessedEvent==UefaNativeFullImage.Header(preparedFull).Watermark
                    &&state.Seeding.AnnualAccessPlans!.Any(p=>p.Season==UefaNativeFullImage.Header(source).Season+1);
            }
            var r=Find(at,bytes.Length);bytes.CopyTo(r.B,r.O);
        }
        void Put(uint at,uint value)=>Write(at,BitConverter.GetBytes(value));
        var sourceHeader=UefaNativeFullImage.Header(source);uint date=((uint)(sourceHeader.Season+1)<<16)|157;
        const string policy="BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB";
        string db=baseline.Runs.World.DatabaseSha256;
        saves=new(Read,Write,gate,probes,transport,2007,policy,Path.Combine(folder,"saves"),
            r=>UefaPrivateWorldIdentity.Current(saves?.RegisteredWorld,r,db),w=>baseline with{Runs=baseline.Runs with{World=w}},_=>{});
        if(loaded){
            var epoch=Guid.NewGuid();var snap=UefaDomainCodec.Encode(baseline,Guid.NewGuid(),Guid.NewGuid(),sourceHeader.Season,1,
                UefaPrivateProcessOwner.GameSha256,policy);
            var publisher=new UefaStatePublisher(epoch,snap,baseline.Runs.World,sourceHeader.Watermark);
            saves.AdoptLoaded(new(publisher,baseline.Runs.World,8,Path.Combine(folder,"saves")),baseline.Runs.World,sourceHeader.Epoch,8);
        }
        Put(load+12,8);Put(control,1);Put(control+4,UefaPrivateAnnualTransport.Size);Put(control+8,1);Put(control+12,1);Put(control+16,1);
        Put(control+20,1);Put(control+24,sourceHeader.Epoch);Put(control+28,sourceHeader.Watermark);
        Put(control+32,(uint)sourceHeader.Season);Put(control+36,(uint)sourceHeader.Season+1);
        Put(control+40,baseline.Runs.World.Token);Put(control+44,date);Put(control+48,1301394);
        Write(control+UefaPrivateAnnualTransport.CapturedOffset,source);
        void Capture(byte[] frame,uint serial){var h=UefaNativeFullImage.Header(frame);Put(transport,2);Put(transport+4,UefaPrivateTransportReader.Size);
            Put(transport+12,serial);Put(transport+16,h.Epoch);Put(transport+20,h.Watermark);Write(transport+24,frame);}
        Capture(source,1);
        int collect=0,complete=0,preparationPolls=0;var providerBook=JsonSerializer.Deserialize<UefaSeedingBook>(JsonSerializer.SerializeToUtf8Bytes(newBook))!;
        var monitor=new UefaPrivateAnnualMonitor(Read,Write,control,transport,load,saves,db,ctx=>{
            if(preparationPolls++==0)return null; // explicit held score/projection exchange not yet complete
            collect++;check(ctx.Request.Events==sourceHeader.Watermark&&ctx.Checkpoint.ProcessedEvent==sourceHeader.Watermark,
                "annual owner synchronizes actual closed source with its publisher before collecting inputs");
            return new(factors,values=>{complete++;check(values.Length==factors&&values.Select((v,i)=>(int)v==i%31).All(x=>x),
                "annual provider receives only exact native fallback factor bytes");return providerBook;});
        },_=>{});
        monitor.Tick();
        check(monitor.Problem is null&&saves.AnnualPending&&!saves.CanBeginLoad&&collect==0&&complete==0
            &&BitConverter.ToUInt32(Read(control+52,4))==0,
            "pending actual score/projection preparation keeps one held source before factor budgeting or allocation");
        monitor.Tick();
        check(monitor.Problem is null&&saves.AnnualPending&&!saves.CanBeginLoad&&collect==1,
            "annual owner registers or adopts one world and blocks saving/loading while preparing");
        if(factors>0){
            check(BitConverter.ToUInt32(Read(control+52,4))==2&&complete==0,"annual owner waits for native factors before committing any plan");
            for(int i=0;i<factors;i++)Write(control+UefaPrivateAnnualTransport.SamplesOffset+(uint)i,new[]{(byte)(i%31)});
            Put(control+UefaPrivateAnnualTransport.SampleSerialOffset,1);monitor.Tick();
            check(complete==0,"annual owner does not consume factors while native sampling decision is still2");
            Put(control+52,0);monitor.Tick();
        }
        check(monitor.Problem is null&&BitConverter.ToUInt32(Read(control+52,4))==1&&complete==1,
            "annual owner sends one validated fresh plan and exact previous history receipt");
        byte[] expected=preparedFull.AsSpan(UefaNativeFullImage.AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray();
        check(Read(control+UefaPrivateAnnualTransport.PlanOffset,expected.Length).SequenceEqual(expected),
            "managed owner writes the actual expected C32 next allocation bytes");
        var plan=providerBook.AnnualAccessPlans!.Single(p=>p.Season==sourceHeader.Season+1);
        plan.Entrants[0]=plan.Entrants[0] with{TeamUid=999999}; // mutate trusted caller's old alias AFTER submission
        Capture(preparedFull,2);Put(control+12,0);Put(control+16,2);Put(control+56,1);
        monitor.Tick();
        check(monitor.Problem is null&&ackAfterPublication&&BitConverter.ToUInt32(Read(control+52,4))==3
            &&!saves.AnnualPending&&saves.CanBeginLoad,"ACK3 releases native reset only AFTER atomic managed publication of the exact next plan");
        var published=saves.Session!.Publisher.ReadPublished(saves.RuntimeEpoch);monitor.Tick();
        check(collect==1&&complete==1&&saves.Session.Publisher.ReadPublished(saves.RuntimeEpoch).Revision==published.Revision,
            "completed annual owner does not recollect, reroll or republish on later ticks");
        check(!Directory.Exists(Path.Combine(folder,"saves")),"annual registration/publication invents no native save or pending save journal");
        var result=UefaDomainCodec.Decode(published.Frozen.Read(),saves.RegisteredWorld!);
        check(UefaNativeFullImage.FromCheckpoint(result.Runs.NativeCheckpoint!,result.Seeding).Bytes.SequenceEqual(preparedFull),
            "annual owner retains exact native prepared frame despite later provider-alias mutation");
        Put(control+12,1);Put(control+16,1);Put(control+20,2);Put(control+52,0);Put(control+56,0);Capture(source,3);
        monitor.Tick();
        check(monitor.Problem is not null&&saves.AnnualPending&&!saves.CanBeginLoad
            &&BitConverter.ToUInt32(Read(control+52,4))==0&&saves.Session.Publisher.ReadPublished(saves.RuntimeEpoch).Revision==published.Revision,
            "stale source cannot recollect or ACK another annual reset after its new plan was retained");
    }
}
