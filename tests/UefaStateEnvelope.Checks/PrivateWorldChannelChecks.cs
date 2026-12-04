using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using FmLauncher;
internal static class PrivateWorldChannelChecks
{
    static int checks;
    static void Check(bool value,string reason){checks++;if(!value)throw new Exception(reason);}
    static void Reject(Action action,string reason){try{action();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){checks++;return;}throw new Exception("Accepted "+reason);}
    static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    static void Put(byte[] b,int at,uint value)=>BinaryPrimitives.WriteUInt32LittleEndian(b.AsSpan(at,4),value);
    static UefaDomainState Context(byte[] world,string native)
    {
        byte[] full=world.AsSpan(32,64372).ToArray(),metadata=File.ReadAllBytes(Path.Combine(native,"annual-seeded","qualifier-metadata.bin"));
        byte[] previous=File.ReadAllBytes(Path.Combine(native,"full-final-2007.bin"));
        var phase=UefaNativeRuntimeImage.Read(full.AsSpan(24,33324).ToArray());var baseline=NativeCheckpointBridgeChecks.Baseline(phase,2008);
        byte[] q=full.AsSpan(UefaNativeFullImage.AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray();int year=I(q,8);
        var shape=new UefaQualifyingShape(I(q,12),I(q,16),I(q,20),I(q,24));var graph=UefaQualificationPlan.Build(shape);
        var entries=new List<UefaSeatedEntrant>();
        for(int n=0;n<graph.Nodes.Count;n++){
            var node=graph.Nodes[n];if(node.NewEntries==0)continue;
            int limit=node.Key.Cup==UefaQualifyingCup.Champions?8:node.Key.Cup==UefaQualifyingCup.Europa?5:4;
            int seed=Enumerable.Range(0,limit).Single(s=>UefaAccessList.Entry(node.Key.Cup,s)==node.Key);
            for(int i=0;i<node.NewEntries;i++)entries.Add(new(UefaQualificationPlan.CompetitionUid(node.Key.Cup),year,seed,I(q,108+(n*128+i)*4)));
        }
        var rows=Enumerable.Range(0,I(metadata,12)).Select(i=>new UefaQualifyingClubMetadata(I(metadata,16+i*16),I(metadata,20+i*16),I(metadata,24+i*16),Array.Empty<long>())).ToArray();
        var nations=rows.Select(r=>r.NationUid).Distinct().Order().ToArray();
        var ranking=nations.Select((n,i)=>new UefaAssociationAccessInput(n,1000000-i*1000,100-i)).ToArray();
        var domestic=nations.Select(n=>new UefaDomesticSeasonInput(n,20000+n,year-1,UefaDomesticResultSource.CompletedCareer,
            rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).Take(128).ToArray(),null,null,rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).ToArray())).ToArray();
        var prior=UefaNativeRuntimeImage.Read(previous.AsSpan(24,33324).ToArray());
        var holders=prior.Cups.Select((c,i)=>new UefaRebalanceHolder((UefaQualifyingCup)i,c.Winners[22],rows.Single(r=>r.TeamUid==c.Winners[22]).NationUid,false)).ToArray();
        var plan=new UefaAnnualAccessPlan(1,year,false,ranking,domestic,holders,shape,entries.ToArray(),rows.Select(r=>new UefaAnnualClubScore(r.TeamUid,r.CoefficientMilli/100)).ToArray(),Array.Empty<UefaAccessMove>()){
            DrawClubs=rows,Extra=new(){["OWNED_SYNTHETIC_COUNTRIES_NOT_REAL_RESULTS"]=JsonSerializer.SerializeToElement(true)}};
        var run=UefaNativeQualifyingImage.Read(q,plan).State;
        return baseline with{Seeding=baseline.Seeding with{AnnualAccessPlans=new[]{plan},QualifyingSeasons=new[]{run},Seated=plan.Entrants,
            Titleholders=plan.Holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid)).ToArray()}};
    }
    static UefaNativeSaveEvent[] Trace(string path,string save,UefaWorldKey world,uint date)
    {
        var result=new List<UefaNativeSaveEvent>();
        foreach(string line in File.ReadLines(path)){
            using var doc=JsonDocument.Parse(line);var r=doc.RootElement;if(r.GetProperty("Event").GetString()!="native-save-observation")continue;
            uint U(string n)=>r.GetProperty(n).GetUInt32();string? S(string n)=>r.GetProperty(n).GetProperty("Captured").GetBoolean()?r.GetProperty(n).GetProperty("Text").GetString():null;
            int kind=(int)U("Kind");result.Add(new(kind,U("ThreadId"),U("Context"),U("Mode"),U("SavePhase"),S("Source"),
                kind==5?save:kind is 1 or 2 or 4?Path.GetFileNameWithoutExtension(save):S("Target"),U("NativeResultRaw"),U("ArchiveReferenceObserved"),world.Token,date));
            if(result.Count==6)break;
        }return result.ToArray();
    }
    public static int Main(string[] args)
    {
        string packet=args[0],native=args[1],trace=args[2],folder=args[3];Directory.CreateDirectory(folder);
        byte[] wire=File.ReadAllBytes(packet);const uint address=0x22000000;
        byte[] ReadWire(uint at,int count)=>wire.AsSpan(checked((int)(at-address)),count).ToArray();
        var captured=UefaPrivateTransportReader.Read(ReadWire,address,true);
        Check(captured.Abi==4&&captured.Bytes.Length==1064944&&captured.Calendar is {Length:7936},"actual x86 ABI4 packet decoded explicitly with calendar");
        Check(captured.FullRawBytes.SequenceEqual(captured.Bytes.AsSpan(32,64372).ToArray())&&captured.Watermark==990,"nested aggregateFull remains financialwhole once");
        Reject(()=>UefaPrivateTransportReader.Read(ReadWire,address),"legacy reader cannot silently accept World4");
        foreach(var change in new[]{(0,3u),(4,72332u),(8,1u),(24,2u),(28,1u),(32+20,120u)}){
            byte[] old=wire.ToArray();Put(wire,change.Item1,change.Item2);Reject(()=>UefaPrivateTransportReader.Read(ReadWire,address,true),"malformed required channel refused at"+change.Item1);wire=old;
        }
        byte[] exact=captured.Bytes.ToArray();wire[32]=99;Check(captured.Bytes.SequenceEqual(exact),"reader owns capturedWorld bytes without input alias");wire=File.ReadAllBytes(packet);
        var state=Context(captured.Bytes,native);const uint date=0x07D800FA;string rules=new('b',64),source=new('a',64);
        var world=UefaPrivateWorldIdentity.Register(338370,date,source);state=state with{Runs=state.Runs with{World=world}};
        var image=UefaNativeWorldImage.Read(captured.Bytes,state);state=image.Project(state,date);
        var snapshot=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),2008,1,UefaPrivateProcessOwner.GameSha256,rules);
        Check(UefaDomainCodec.Decode(snapshot,world).Runs.NativeCheckpoint is {Schema:3},"actualfinancialarchive bound through REQUIREDnativecheckpoint schema3");
        Check(UefaDomainCodec.Decode(snapshot,world).Accounting.AppliedEvents.Length==0,"nativebase money not mislabeled fabricated GBPledger rows");
        Guid managedEpoch=Guid.NewGuid();var session=new UefaSaveSession(new(managedEpoch,snapshot,world,captured.Watermark),world,8,Path.Combine(folder,"journals"));
        const uint gate=0x20000000,probes=0x21000000,control=0x23000000,nativeContext=0x01911208,name=0x24000000;
        var regions=new Dictionary<uint,byte[]>{{address,wire},{gate,new byte[4096]},{probes,new byte[UefaSaveProbePatch.StateSize]},
            {control,new byte[UefaPrivateLoadMonitor.WorldSize]},{nativeContext,new byte[4096]},{name,new byte[4096]}};
        (byte[] B,int At) Find(uint at,int count){foreach(var r in regions)if(at>=r.Key&&(ulong)at-r.Key+(uint)count<=(ulong)r.Value.Length)return(r.Value,(int)(at-r.Key));throw new InvalidDataException("Owned World4 monitor address");}
        byte[] Read(uint at,int count){var r=Find(at,count);return r.B.AsSpan(r.At,count).ToArray();}
        bool journalBeforeAck=false;
        void Write(uint at,byte[] b){if(at==gate+UefaSaveBarrierPatch.AckRequest&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1)journalBeforeAck=Directory.GetFiles(Path.Combine(folder,"journals"),"*.pending").Length==1;
            var r=Find(at,b.Length);b.CopyTo(r.B,r.At);}
        void P(uint at,uint value)=>Write(at,BitConverter.GetBytes(value));
        var logs=new List<string>();
        var monitor=new UefaPrivateSaveMonitor(Read,Write,gate,probes,address,2007,rules,Path.Combine(folder,"journals"),_=>world,_=>state,logs.Add,true);
        monitor.AdoptLoaded(session,world,captured.Epoch,8);
        string save=Path.Combine(folder,"owned-money.fm");var events=Trace(trace,save,world,date);
        P(nativeContext+0x30,name);Write(name,Encoding.Unicode.GetBytes("owned-money\0"));
        P(gate+UefaSaveBarrierPatch.Enabled,1);P(gate+UefaSaveBarrierPatch.Lock,1);P(gate+UefaSaveBarrierPatch.Request,1);P(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);
        P(gate+UefaSaveBarrierPatch.Token,world.Token);P(gate+UefaSaveBarrierPatch.Date,date);P(gate+UefaSaveBarrierPatch.Generation,8);P(gate+UefaSaveBarrierPatch.Thread,events[0].ThreadId);
        P(gate+UefaSaveBarrierPatch.CapturedLow,(uint)captured.Watermark);P(gate+UefaSaveBarrierPatch.Context,nativeContext);
        monitor.HandleSaveRequest();Check(monitor.Problem is null&&journalBeforeAck&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1,"World3 save monitor journals requiredmoney BEFOREnativeACK");
        using(var file=new FileStream(save,FileMode.CreateNew))file.Write(Encoding.ASCII.GetBytes("OWNED_NONPLAYABLE_WORLD3_SAVE"));
        for(int i=0;i<events.Length;i++){var e=events[i];uint row=probes+UefaSaveProbePatch.HeaderSize+(uint)i*UefaSaveProbePatch.EntrySize;
            P(row,(uint)e.Kind);P(row+4,e.ThreadId);P(row+12,e.Context);P(row+16,e.Mode);P(row+20,e.Phase);P(row+32,e.Result);P(row+36,e.ArchiveOrFile);P(row+40,e.NativeToken);P(row+44,e.PackedDate);
            void Text(string? text,int len,int at){P(row+(uint)len,text is null?uint.MaxValue:(uint)text.Length);if(text is not null)Write(row+(uint)at,Encoding.Unicode.GetBytes(text));}
            Text(e.Source,UefaSaveProbePatch.SourceLengthOffset,UefaSaveProbePatch.SourceTextOffset);Text(e.Target,UefaSaveProbePatch.TargetLengthOffset,UefaSaveProbePatch.TargetTextOffset);
        }
        P(probes+4,(uint)events.Length);monitor.DrainObservations();Check(monitor.Problem is null&&monitor.CanBeginLoad,"actualobservedclose trace commits pairedrequiredmoneycompanion");
        var paired=UefaCompanionStore.LoadMatchedSave(save,UefaPrivateProcessOwner.GameSha256,rules);
        Check(UefaNativeCheckpointBridge.RestoreWorldImage(paired,world).SequenceEqual(captured.Bytes),"physicalowned .fm/.uefa hashpair preserves exactnativefinancialWorld");
        Reject(()=>UefaNativeCheckpointBridge.RestoreForFullChannel(paired,world),"requiredmoney pair refuseslegacyFull2restore");
        using var loader=new UefaPrivateLoadMonitor(Read,Write,control,monitor,rules,source,Path.Combine(folder,"loads"),logs.Add,true);
        void Phase(uint phase){P(control,4);P(control+4,UefaPrivateLoadMonitor.WorldSize);P(control+8,phase);P(control+12,9);P(control+16,1);P(control+24,3);}
        Phase(1);loader.Tick();Check(loader.Problem is null&&BitConverter.ToUInt32(Read(control+36,4))==1,"World4 load retires exactoldsave before nativebeginACK");
        Write(control+64,Encoding.Unicode.GetBytes(save));P(control+48,(uint)save.Length);Phase(3);loader.Tick();
        byte[] staged=Read(control+UefaPrivateLoadMonitor.RestoreOffset,UefaNativeWorldImage.ByteLength);
        Check(loader.Problem is null&&BitConverter.ToUInt32(Read(control+40,4))==1&&BitConverter.ToUInt32(staged,8)==3&&BitConverter.ToUInt32(staged,136)==3,"Worldload stages complete archive with ONLYnew nativeepoch rebased");
        Check(staged.AsSpan(UefaNativeWorldImage.FinanceOffset).SequenceEqual(captured.Bytes.AsSpan(UefaNativeWorldImage.FinanceOffset)),"all frozenfacts/prices/receipts unchanged before nativearchive");
        byte[] metadata=UefaNativeQualifyingMetadata.Encode(state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==2008));
        Check(Read(control+UefaPrivateLoadMonitor.WorldMetadataOffset,metadata.Length).SequenceEqual(metadata),"Worldload retains authenticated qualifyingmetadata alongside finances");
        bool locked=false;try{using var f=new FileStream(save,FileMode.Open,FileAccess.Write,FileShare.Read);}catch(IOException){locked=true;}Check(locked,"source remains writelocked until actual nativeload verification");
        P(control+28,world.Token);P(control+32,date);P(control+60,1);Phase(5);loader.Tick();Check(loader.Problem is null&&BitConverter.ToUInt32(Read(control+44,4))==1&&monitor.Session is null,"Worldload native token/date verified before finish andpublisheradoption");
        Phase(7);loader.Tick();Check(loader.Problem is null&&monitor.Session is not null&&monitor.Session.Publisher.Season==2008&&BitConverter.ToUInt32(Read(control+44,4))==2,"requiredmoney session adopted before gameplayrelease, actualseason surviveswrong2007seed");
        using(var writable=new FileStream(save,FileMode.Open,FileAccess.Write,FileShare.Read))Check(writable.CanWrite,"loadsource lock released after completedWorldrestore");
        byte[] recapture=wire.ToArray();staged.CopyTo(recapture,UefaPrivateTransportReader.WorldHeaderSize);Put(recapture,16,3);Put(recapture,12,5);regions[address]=recapture;
        P(gate+UefaSaveBarrierPatch.Request,2);P(gate+UefaSaveBarrierPatch.Generation,9);P(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);P(gate+UefaSaveBarrierPatch.AckRequest,0);
        monitor.HandleSaveRequest();Check(monitor.Problem is null&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1,"postload World3 save doesnotlose financialarchive ordoubleincrements");
        // OWNED initial-season derivative of actual native bodies: remove ONLY
        // preceding sporting lifetime, keep every annual/field/card/price/receipt.
        // This tests same-year pending->phase dispatch, not imported real history.
        byte[] firstActive=captured.Bytes.ToArray();Put(firstActive,32+16,7);Put(firstActive,32+12,121);
        uint firstWhole=414+41+121;Put(firstActive,32+20,firstWhole);Put(firstActive,12,firstWhole);
        byte[] firstPending=firstActive.ToArray();Put(firstPending,32+16,4);Put(firstPending,32+12,0);Put(firstPending,32+20,39);Put(firstPending,12,39);Put(firstPending,20,0);
        int ph=32+24;Array.Clear(firstPending,ph+52,16);Array.Clear(firstPending,ph+8736,33324-8736);
        Array.Clear(firstPending,UefaNativeWorldImage.FinanceOffset,UefaNativeFinanceStateImage.ByteLength);
        Put(firstPending,UefaNativeWorldImage.FinanceOffset,1);Put(firstPending,UefaNativeWorldImage.FinanceOffset+4,UefaNativeFinanceStateImage.ByteLength);
        Array.Clear(firstPending,32+UefaNativeFullImage.ProposalOffset,UefaNativeFullImage.ByteLength-UefaNativeFullImage.ProposalOffset);
        Put(firstPending,32+UefaNativeFullImage.ProposalOffset,1);Put(firstPending,32+UefaNativeFullImage.ProposalOffset+4,2008);
        int firstHolder=state.Seeding.AnnualAccessPlans!.Single().Holders.Single(h=>h.Title==UefaQualifyingCup.Champions).TeamUid;
        Put(firstPending,32+UefaNativeFullImage.ProposalOffset+8,(uint)firstHolder);
        Check(I(firstActive,32+UefaNativeFullImage.ProposalOffset+8)==firstHolder,"owned firstphase retains explicit holder provenance in proposal, no physicalslot0 assumption");
        var pendingState=UefaNativeWorldImage.Read(firstPending,state).Project(state,date);
        var pendingSnapshot=UefaDomainCodec.Encode(pendingState,Guid.NewGuid(),Guid.NewGuid(),2008,1,UefaPrivateProcessOwner.GameSha256,rules);
        Check(pendingState.Draws.PairTables.Length==0,"pendingfirstseason has no fabricatedtemplatefield pairtables");
        var firstEpoch=Guid.NewGuid();var firstSession=new UefaSaveSession(new(firstEpoch,pendingSnapshot,world,39),world,11,Path.Combine(folder,"first-journals"));
        var firstMonitor=new UefaPrivateSaveMonitor(Read,Write,gate,probes,address,2007,rules,Path.Combine(folder,"first-journals"),_=>world,_=>pendingState,logs.Add,true);
        firstMonitor.AdoptLoaded(firstSession,world,captured.Epoch,11);
        byte[] firstWire=wire.ToArray();firstActive.CopyTo(firstWire,32);Put(firstWire,20,firstWhole);regions[address]=firstWire;
        P(gate+UefaSaveBarrierPatch.Request,3);P(gate+UefaSaveBarrierPatch.Generation,11);P(gate+UefaSaveBarrierPatch.CapturedLow,firstWhole);P(gate+UefaSaveBarrierPatch.Status,UefaSaveBarrierPatch.Waiting);P(gate+UefaSaveBarrierPatch.AckRequest,0);
        firstMonitor.HandleSaveRequest();Check(firstMonitor.Problem is null&&BitConverter.ToUInt32(Read(gate+UefaSaveBarrierPatch.AckDecision,4))==1,"SAMEYEAR pending4->active7 dispatches explicitphasecalendar bridge before financialWorld validation");
        var firstPublished=UefaDomainCodec.Decode(firstSession.Publisher.ReadPublished(firstEpoch).Frozen.Read(),world);
        Check(firstPublished.Draws.PairTables.Length==3&&firstPublished.Runs.NativeCheckpoint is {Schema:3}
            &&UefaNativeCheckpointBridge.RestoreWorldImage(firstSession.Publisher.ReadPublished(firstEpoch).Frozen.Read(),world).SequenceEqual(firstActive),"firstactive completeearned108 plusfinances persist exactly without futureseed phases");
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="SOURCE_OWNED_NATIVE_PACKET_MANAGED_SAVE_LOAD_PASS_NOT_FM",Checks=checks}));
        Console.WriteLine("PASS "+checks+" World4 nativepacket managedsave/load checks; no FM");return 0;
    }
}
