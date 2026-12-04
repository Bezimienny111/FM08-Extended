using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Dedicated managed publication proof. Native World is an actual OWNED x86
// FinancialWorld export; next aggregate combines actual sporting prepare bytes
// with that unchanged archive/counter exactly once. Never accesses FM.
internal static class AnnualCoefficientPublicationChecks
{
    private static readonly List<string> passed=new();
    private static readonly string Rules=new('b',64);
    private static void Check(bool okay,string message){if(!okay)throw new Exception(message);passed.Add(message);}
    private static void Reject(Action action,string message){try{action();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){Check(true,message);return;}throw new Exception("Accepted: "+message);}
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static void W(byte[] b,int at,int n)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),n);
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static T Clone<T>(T value)=>JsonSerializer.Deserialize<T>(JsonSerializer.SerializeToUtf8Bytes(value))!;
    private sealed record Fixture(byte[] SourceWorld,byte[] PreparedWorld,UefaDomainState Source,UefaDomainState Closed,UefaSeedingBook Prepared,
        UefaNativeCoefficientProjectionImage.Receipt Receipt,uint Date,UefaCoefficientPolicy Policy);
    private static UefaAnnualAccessPlan NextPlan(byte[] frame,byte[] metadata,UefaNativeRuntimeImage previous)
    {
        int start=UefaNativeFullImage.AnnualOffset,year=I(frame,start+8);var shape=new UefaQualifyingShape(I(frame,start+12),I(frame,start+16),I(frame,start+20),I(frame,start+24));
        var graph=UefaQualificationPlan.Build(shape);var entrants=new List<UefaSeatedEntrant>();
        for(int n=0;n<graph.Nodes.Count;n++){var node=graph.Nodes[n];if(node.NewEntries==0)continue;
            int max=node.Key.Cup==UefaQualifyingCup.Champions?8:node.Key.Cup==UefaQualifyingCup.Europa?5:4;
            int seed=Enumerable.Range(0,max).Single(s=>UefaAccessList.Entry(node.Key.Cup,s)==node.Key);
            for(int j=0;j<node.NewEntries;j++)entrants.Add(new(UefaQualificationPlan.CompetitionUid(node.Key.Cup),year,seed,I(frame,start+108+(n*128+j)*4)));
        }
        var original=Enumerable.Range(0,I(metadata,12)).Select(i=>new UefaQualifyingClubMetadata(I(metadata,16+i*16),I(metadata,20+i*16),I(metadata,24+i*16),Array.Empty<long>())).ToArray();
        var ids=entrants.Select(e=>e.TeamUid).ToHashSet();var missing=original.Where(r=>!ids.Contains(r.TeamUid)).ToArray();var added=ids.Except(original.Select(r=>r.TeamUid)).ToArray();
        if(missing.Length!=added.Length||missing.Length>1)throw new InvalidDataException("Unexpected native fixture changed cohort");
        var rows=original.Select(r=>missing.Length==1&&r.TeamUid==missing[0].TeamUid?r with{TeamUid=added[0]}:r).ToArray();
        var nations=rows.Select(r=>r.NationUid).Distinct().Order().ToArray();
        var ranking=nations.Select((n,i)=>new UefaAssociationAccessInput(n,1000000-i*1000,100-i)).ToArray();
        var domestic=nations.Select(n=>new UefaDomesticSeasonInput(n,20000+n,year-1,UefaDomesticResultSource.CompletedCareer,
            rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).Take(128).ToArray(),null,null,rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).ToArray())).ToArray();
        var holders=previous.Cups.Select((c,i)=>new UefaRebalanceHolder((UefaQualifyingCup)i,c.Winners[22],rows.Single(r=>r.TeamUid==c.Winners[22]).NationUid,false)).ToArray();
        return new(1,year,false,ranking,domestic,holders,shape,entrants.ToArray(),rows.Select(r=>new UefaAnnualClubScore(r.TeamUid,r.CoefficientMilli/100)).ToArray(),Array.Empty<UefaAccessMove>()){
            DrawClubs=rows,Extra=new(){["OWNED_SYNTHETIC_COUNTRIES_NOT_REAL_RESULTS"]=JsonSerializer.SerializeToElement(true)}};
    }
    private static Fixture Build(string worldPath,string templatePath,string preparedPath,string metadataPath,string policyPath)
    {
        byte[] world=File.ReadAllBytes(worldPath),rawNext=File.ReadAllBytes(preparedPath),metadata=File.ReadAllBytes(metadataPath);
        var template=JsonSerializer.Deserialize<UefaDomainState>(File.ReadAllBytes(templatePath))!;
        var oldClosure=template.Accounting.Extra![UefaCoefficientSeasonAccounting.ClosureKey].Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()!.Single();
        var oldReceipt=template.Accounting.Extra[UefaCoefficientProjectionReceipts.ClosedKey].Deserialize<UefaNativeCoefficientProjectionImage.Receipt[]>()!.Single();
        var policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(policyPath));var oldRequest=UefaCoefficientProjectionReceipts.ValidateStored(oldReceipt,policy,oldClosure);
        byte[] full=world.AsSpan(UefaNativeWorldImage.FullOffset,UefaNativeFullImage.ByteLength).ToArray();int season=I(full,8);uint date=oldClosure.Receipt.PackedDate;
        var phase=UefaNativeRuntimeImage.Read(full.AsSpan(24,33324).ToArray());
        var firstPlan=template.Seeding.AnnualAccessPlans!.Single(p=>p.Season==season);
        // Repair only toy fixture table IDs for the full Codec contract. These
        // country records are owned inputs, never represented as game results.
        firstPlan=firstPlan with{Domestic=firstPlan.Domestic.Select(d=>d with{LeagueUid=20000+d.NationUid}).ToArray()};
        var tables=phase.Cups.Select(c=>new UefaFrozenTable(Guid.NewGuid(),UefaRankingPurpose.Draw,UefaRankingEntity.Club,season,season-5,season-1,
            c.Seeds.OrderByDescending(s=>s[9]).ThenBy(s=>s[10]).Select((s,i)=>new UefaRankingRow(i+1,s[0],s[9])).ToArray())).ToArray();
        var registration=UefaPrivateWorldIdentity.Register(oldReceipt.Binding.OwnerToken,(2007u<<16),template.Runs.World.DatabaseSha256);
        var basis=template with{Runs=template.Runs with{World=registration,NativeCheckpoint=null},
            Draws=template.Draws with{Fixtures=template.Draws.Fixtures.Select(f=>f with{Result=null,NativeCompleted=false}).ToArray()},
            Discipline=new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),
            Seeding=template.Seeding with{AnnualAccessPlans=new[]{firstPlan},Tables=tables,Extra=new(){["RetainSeedingNote"]=JsonSerializer.SerializeToElement("same")}},
            Accounting=new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()){
                Extra=new(){["RetainAccountingNote"]=JsonSerializer.SerializeToElement(73)}},UnknownSections=new Dictionary<int,byte[]>{{99,new byte[]{4,5,6}}}};
        var source=UefaNativeWorldImage.Read(world,basis).Project(basis,date);UefaDomainCodec.Validate(source);
        Check(source.Runs.NativeCheckpoint is {Schema:3,EventWatermark:990}&&source.Draws.Fixtures.All(f=>f.Result is null),"source actual financialWorld990 has no invented actual scores/accounting");
        var actual=UefaCoefficientSeasonAccounting.BindActualArchive(source,policy,UefaNativeFullImage.Read(full,source.Seeding,true),oldClosure.Receipt.Archive,date);
        var calculated=UefaCoefficientSeasonAccounting.Close(policy,actual,UefaNativeFullImage.Read(full,source.Seeding,true),oldClosure.Receipt.Archive,oldClosure.Receipt.Before);
        var closed=UefaCoefficientSeasonAccounting.Update(actual,calculated,policy);
        var binding=oldRequest.Binding with{Epoch=U(full,104),OwnerToken=source.Runs.World.Token,AnnualGeneration=1,CommandSerial=1};
        var request=new UefaNativeCoefficientProjectionImage.Request(UefaNativeCoefficientProjectionImage.Mode.ClosureExact,binding,
            calculated.ClosedSeason.Receipt.Before.SnapshotSha256,calculated.ClosedSeason.Sha256,oldRequest.Clubs,oldRequest.Nations);
        // CONSTRUCTED owned native40 echo for publication consistency. It is
        // not relabeled as an actual53-nation native projection transaction.
        var echo=oldReceipt.NativeReceipt.ToArray();W(echo,12,(int)binding.Epoch);W(echo,16,(int)binding.OwnerToken);
        var receipt=UefaNativeCoefficientProjectionImage.ReadReceipt(request,echo);closed=UefaCoefficientProjectionReceipts.StoreClosed(closed,receipt,policy);
        var target=NextPlan(rawNext,metadata,phase);target=target with{Extra=new(target.Extra!){
            ["VerifiedSingleSeasonEpsSources"]=JsonSerializer.SerializeToElement(UefaCoefficientSeasonAccounting.ReadEps(closed,policy,target.Season)),
            [UefaCoefficientProjectionReceipts.InitialKey]=JsonSerializer.SerializeToElement(receipt),
            [UefaCoefficientProjectionReceipts.PolicyKey]=JsonSerializer.SerializeToElement(policy.ExportFrozen())}};
        var prepared=source.Seeding with{AnnualAccessPlans=source.Seeding.AnnualAccessPlans!.Append(target).ToArray(),Seated=source.Seeding.Seated.Concat(target.Entrants).ToArray(),
            Titleholders=source.Seeding.Titleholders.Concat(target.Holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),target.Season-1,h.TeamUid))).ToArray()};
        UefaSeasonAccessPlanner.ValidateFrozen(target,prepared);
        int financial=I(world,20);W(rawNext,12,checked(I(rawNext,12)+financial));W(rawNext,20,checked(I(rawNext,20)+financial));
        var nextWorld=world.ToArray();rawNext.CopyTo(nextWorld,32);W(nextWorld,8,(int)binding.Epoch);W(nextWorld,12,I(rawNext,20));
        UefaNativeWorldImage.Read(nextWorld,source with{Seeding=prepared});
        Check(I(nextWorld,12)==991&&nextWorld.AsSpan(64404).SequenceEqual(world.AsSpan(64404)),"actual rawprepare870 plus SAME121financeevents gives991 once, unchanged archive");
        Check(Hash(calculated.ClosedSeason.Receipt.SourceFull)==Hash(full),"closure source full is exact aggregateFull990 from actual FinancialWorld");
        return new(world,nextWorld,source,closed,prepared,receipt,date,policy);
    }
    private static (UefaStatePublisher Publisher,Guid Epoch) Publisher(Fixture f)
    {
        var epoch=Guid.NewGuid();var snapshot=UefaDomainCodec.Encode(f.Source,Guid.NewGuid(),Guid.NewGuid(),2008,1,UefaAnnualInputSnapshot.ExecutableSha256,Rules);
        return(new(epoch,snapshot,f.Source.Runs.World,990),epoch);
    }
    private static UefaDomainState Read(UefaStatePublisher publisher,Guid epoch,UefaWorldKey world)=>UefaDomainCodec.Decode(publisher.ReadPublished(epoch).Frozen.Read(),world);
    private static void Direct(Fixture f)
    {
        var (p,e)=Publisher(f);var before=p.ReadPublished(e);
        void Apply(UefaDomainState? candidate,UefaNativeCoefficientProjectionImage.Receipt? receipt,uint? nativeEpoch=null)
            =>UefaNativeCheckpointBridge.PublishNextWorldAnnual(p,e,nativeEpoch??f.Receipt.Binding.Epoch,f.PreparedWorld,f.Prepared,f.Date,candidate,receipt);
        Reject(()=>Apply(f.Closed,f.Receipt,f.Receipt.Binding.Epoch+1),"stale native epoch refuses before publication");
        Check(p.ReadPublished(e).Revision==before.Revision&&p.ReadPublished(e).ProcessedEvent==990,"stale epoch leaves exact old immutable revision/watermark");
        Reject(()=>Apply(f.Closed,null),"closed math without actual native confirmation refuses");
        var foreign=f.Closed with{Runs=f.Closed.Runs with{Extra=new(){["UnrelatedChange"]=JsonSerializer.SerializeToElement(true)}}};
        Reject(()=>Apply(foreign,f.Receipt),"closed candidate cannot alter unrelated run metadata");
        var alteredUnknown=UefaDomainCodec.Detach(f.Closed);alteredUnknown.UnknownSections[99][0]^=1;
        Reject(()=>Apply(alteredUnknown,f.Receipt),"closed candidate cannot rewrite unrelated unknown-section bytes");
        var unrelatedAccounting=new Dictionary<string,JsonElement>(f.Closed.Accounting.Extra!){["RetainAccountingNote"]=JsonSerializer.SerializeToElement(74)};
        Reject(()=>Apply(f.Closed with{Accounting=f.Closed.Accounting with{Extra=unrelatedAccounting}},f.Receipt),"closed coefficient candidate cannot rewrite unrelated existing accounting metadata");
        var envelope=f.Closed.Accounting.Extra![UefaCoefficientSeasonAccounting.ClosureKey].Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()!.Single();
        var wrongEnvelope=envelope with{Receipt=envelope.Receipt with{SourceFullSha256=new string('a',64)}};
        var extra=new Dictionary<string,JsonElement>(f.Closed.Accounting.Extra){[UefaCoefficientSeasonAccounting.ClosureKey]=JsonSerializer.SerializeToElement(new[]{wrongEnvelope})};
        Reject(()=>Apply(f.Closed with{Accounting=f.Closed.Accounting with{Extra=extra}},f.Receipt),"stale source Full hash refuses without publishing scores or next plan");

        // Fully self-consistent math/native wrapper for a DIFFERENT source Full,
        // not merely a corrupt digest. Only the current publisher binding may
        // reject it; candidate scores and exact math remain independently valid.
        var foreignFull=f.SourceWorld.AsSpan(32,64372).ToArray();W(foreignFull,12,I(foreignFull,12)+1);W(foreignFull,20,I(foreignFull,20)+1);
        var foreignImage=UefaNativeFullImage.Read(foreignFull,f.Source.Seeding,true);
        var foreignActual=UefaCoefficientSeasonAccounting.BindActualArchive(f.Source,f.Policy,foreignImage,envelope.Receipt.Archive,f.Date);
        var foreignMath=UefaCoefficientSeasonAccounting.Close(f.Policy,foreignActual,foreignImage,envelope.Receipt.Archive,envelope.Receipt.Before);
        var foreignClosed=UefaCoefficientSeasonAccounting.Update(foreignActual,foreignMath,f.Policy);
        var originalRequest=UefaCoefficientProjectionReceipts.ValidateStored(f.Receipt,f.Policy,envelope);
        var foreignRequest=new UefaNativeCoefficientProjectionImage.Request(originalRequest.ProjectionMode,originalRequest.Binding,originalRequest.SourceSnapshotSha256,
            foreignMath.ClosedSeason.Sha256,originalRequest.Clubs,originalRequest.Nations);
        var foreignReceipt=UefaNativeCoefficientProjectionImage.ReadReceipt(foreignRequest,f.Receipt.NativeReceipt.ToArray());
        foreignClosed=UefaCoefficientProjectionReceipts.StoreClosed(foreignClosed,foreignReceipt,f.Policy);UefaDomainCodec.Validate(foreignClosed);
        Check(true,"foreign source closure is fully valid/rehashed including actual math native40 and retained confirmation");
        var foreignBook=f.Prepared with{AnnualAccessPlans=f.Prepared.AnnualAccessPlans!.Select(plan=>plan.Season!=2009?plan:plan with{Extra=new(plan.Extra!){
            [UefaCoefficientProjectionReceipts.InitialKey]=JsonSerializer.SerializeToElement(foreignReceipt),
            ["VerifiedSingleSeasonEpsSources"]=JsonSerializer.SerializeToElement(UefaCoefficientSeasonAccounting.ReadEps(foreignClosed,f.Policy,2009))}}).ToArray()};
        Reject(()=>UefaNativeCheckpointBridge.PublishNextWorldAnnual(p,e,f.Receipt.Binding.Epoch,f.PreparedWorld,foreignBook,f.Date,foreignClosed,foreignReceipt),
            "self-consistent foreign sourceFull991 closure cannot replace held actual sourceFull990");

        Check(p.ReadPublished(e).Revision==before.Revision&&Read(p,e,f.Source.Runs.World).Draws.Fixtures.All(x=>x.Result is null),"all failed candidates retain unscored990 and no coefficient ledger");
        Apply(f.Closed,f.Receipt);var published=p.ReadPublished(e);var result=Read(p,e,f.Source.Runs.World);
        Check(published.ProcessedEvent==991&&published.Frozen.Read().Sequence==before.Frozen.Read().Sequence+1&&published.Revision!=before.Revision,"oneprepare+1 publishes exactly one new state revision990to991");
        Check(result.Accounting.Extra!.ContainsKey(UefaCoefficientProjectionReceipts.ClosedKey)&&result.Draws.Fixtures.All(x=>x.Result is not null)
            &&result.Seeding.AnnualAccessPlans!.Any(x=>x.Season==2009),"native mode2 confirmation actual959scores accounting and next plan retained together");
        Check(result.Accounting.AppliedEvents.Length>4000&&result.UnknownSections[99].SequenceEqual(new byte[]{4,5,6})
            &&result.Accounting.Extra["RetainAccountingNote"].GetInt32()==73,"atomic closure keeps exact unknown bytes and unrelated accounting metadata");
        Check(result.Runs.NativeCheckpoint is {Schema:3,EventWatermark:991}&&UefaNativeCheckpointBridge.RestoreWorldImage(published.Frozen.Read(),f.Source.Runs.World).SequenceEqual(f.PreparedWorld),"published requiredWorld is exact prepared991 image with financial archive");
        Apply(result,f.Receipt);Check(p.ReadPublished(e).Revision==published.Revision&&p.ReadPublished(e).Frozen.Read().Sequence==published.Frozen.Read().Sequence,"duplicate exact preparedWorld/closedstate idempotent");
        var repeatUnknown=UefaDomainCodec.Detach(result);repeatUnknown.UnknownSections[99][1]^=1;
        Reject(()=>Apply(repeatUnknown,f.Receipt),"equalwatermark repeat cannot change unknown bytes");
    }
    private static void Monitor(Fixture f,string folder,bool missingReceipt)
    {
        const uint control=0x30000000,transport=0x31000000,load=0x32000000,gate=0x33000000,probes=0x34000000;
        var memory=new Dictionary<uint,byte[]>{{control,new byte[UefaPrivateAnnualTransport.Size]},{transport,new byte[UefaPrivateTransportReader.WorldSize]},
            {load,new byte[UefaPrivateLoadMonitor.WorldSize]},{gate,new byte[UefaSaveBarrierPatch.Size]},{probes,new byte[UefaSaveProbePatch.StateSize]}};
        (byte[] B,int At) Find(uint at,int count){foreach(var r in memory)if(at>=r.Key&&(ulong)at-r.Key+(uint)count<=(ulong)r.Value.Length)return(r.Value,(int)(at-r.Key));throw new InvalidDataException("Owned publication memory");}
        byte[] ReadMemory(uint at,int count){var r=Find(at,count);return r.B.AsSpan(r.At,count).ToArray();}
        UefaPrivateSaveMonitor? saves=null;bool ackObserved=false;int acknowledgements=0;
        void Write(uint at,byte[] bytes){if(at==control+52&&BitConverter.ToUInt32(bytes)==3){var cp=saves!.Session!.Publisher.ReadPublished(saves.RuntimeEpoch);
                var state=UefaDomainCodec.Decode(cp.Frozen.Read(),f.Source.Runs.World);ackObserved=cp.ProcessedEvent==991&&state.Draws.Fixtures.All(x=>x.Result is not null)
                    &&state.Accounting.Extra!.ContainsKey(UefaCoefficientProjectionReceipts.ClosedKey)&&state.Seeding.AnnualAccessPlans!.Any(x=>x.Season==2009)&&state.UnknownSections[99].SequenceEqual(new byte[]{4,5,6});acknowledgements++;}
            var r=Find(at,bytes.Length);bytes.CopyTo(r.B,r.At);}
        void Put(uint at,uint value)=>Write(at,BitConverter.GetBytes(value));
        var (publisher,epoch)=Publisher(f);saves=new(ReadMemory,Write,gate,probes,transport,2007,Rules,Path.Combine(folder,"journal"),_=>f.Source.Runs.World,_=>f.Source,_=>{},true);
        saves.AdoptLoaded(new(publisher,f.Source.Runs.World,8,Path.Combine(folder,"journal")),f.Source.Runs.World,f.Receipt.Binding.Epoch,8);
        Put(load+12,8);Put(control,2);Put(control+4,UefaPrivateAnnualTransport.Size);Put(control+8,1);Put(control+12,1);Put(control+16,1);Put(control+20,1);
        Put(control+24,f.Receipt.Binding.Epoch);Put(control+28,990);Put(control+32,2008);Put(control+36,2009);Put(control+40,f.Source.Runs.World.Token);Put(control+44,f.Date);Put(control+48,1301394);
        Write(control+64,f.SourceWorld.AsSpan(32,64372).ToArray());
        void Capture(byte[] world,uint serial){Put(transport,4);Put(transport+4,UefaPrivateTransportReader.WorldSize);Put(transport+12,serial);Put(transport+16,f.Receipt.Binding.Epoch);Put(transport+20,U(world,12));Write(transport+32,world);}
        Capture(f.SourceWorld,1);int collections=0;
        var candidate=UefaDomainCodec.Detach(f.Closed);var plan=Clone(f.Prepared);
        var monitor=new UefaPrivateAnnualMonitor(ReadMemory,Write,control,transport,load,saves,f.Source.Runs.World.DatabaseSha256,_=>{
            collections++;return new(0,_=>plan,()=>candidate,()=>missingReceipt?null:f.Receipt);},_=>{},true);
        var old=publisher.ReadPublished(epoch);monitor.Tick();
        if(missingReceipt){Check(monitor.Problem is not null&&saves.AnnualPending&&!saves.CanBeginLoad&&U(ReadMemory(control+52,4),0)==0
                &&publisher.ReadPublished(epoch).Revision==old.Revision,"monitor missing native mode2 receipt holds before submit/ACK and retains990");return;}
        Check(monitor.Problem is null&&U(ReadMemory(control+52,4),0)==1&&publisher.ReadPublished(epoch).ProcessedEvent==990
            &&Read(publisher,epoch,f.Source.Runs.World).Draws.Fixtures.All(x=>x.Result is null),"monitor submits plan while scores/accounting stay unpublished at990");
        // Mutating source-owner aliases after submit cannot change the detached
        // prepared candidate later used by the polling publication callback.
        candidate.Draws.Fixtures[0]=candidate.Draws.Fixtures[0] with{Result=new(127,127)};
        Capture(f.PreparedWorld,2);Put(control+12,0);Put(control+16,2);Put(control+56,1);monitor.Tick();
        Check(monitor.Problem is null&&ackObserved&&acknowledgements==1&&U(ReadMemory(control+52,4),0)==3,"monitor ACK3 only after atomic991 scores/accounting/plan/unknownbytes publication");
        var committed=publisher.ReadPublished(epoch);monitor.Tick();
        Check(collections==1&&acknowledgements==1&&publisher.ReadPublished(epoch).Revision==committed.Revision&&!saves.AnnualPending&&saves.CanBeginLoad,"duplicate monitor tick does not recollect or republish closure");
        Check(!Directory.Exists(Path.Combine(folder,"journal")),"annual publication creates no fictitious FM save or unpaired physical journal");
    }
    public static int Main(string[] args)
    {
        string output=args[0];Directory.CreateDirectory(output);var f=Build(args[1],args[2],args[3],args[4],args[5]);
        Direct(f);Monitor(f,Path.Combine(output,"monitor"),false);Monitor(f,Path.Combine(output,"missing-receipt"),true);
        File.WriteAllText(Path.Combine(output,"RESULT.json"),JsonSerializer.Serialize(new{Status="PASS_OWNED_ATOMIC_COEFFICIENT_PUBLICATION_NOT_FM",Checks=passed.Count,Passed=passed,SourceEvent=990,PreparedEvent=991,NativeWorldFinanceEvents=121},new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS",Checks=passed.Count,SourceEvent=990,PreparedEvent=991}));return 0;
    }
}
