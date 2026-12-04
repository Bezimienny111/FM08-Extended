using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class NativeWorld4CodecChecks
{
    private static int checks;
    private static void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
    private static void Reject(Action action,string why)
    {try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Expected rejection: "+why);}
    private static void Put(byte[] b,int p,uint v)=>BinaryPrimitives.WriteUInt32LittleEndian(b.AsSpan(p,4),v);
    internal static int Main(string[] args)
    {
        Need(args.Length is 2 or 3&&!Directory.Exists(args[1]),"actual owned C phase and NEW output folder required");
        byte[] phase=File.ReadAllBytes(args[0]);var observed=UefaNativeRuntimeImage.Read(phase);
        Need(observed.Watermark==0,"untouched actual C phase fixture");
        var world=new UefaWorldKey(338370,0,2007,1,new string('a',64),observed.Cups.Select(c=>c.Uid).Order().ToArray());
        var state=new UefaDomainState(new(world,Array.Empty<UefaStageState>()),
            new(Array.Empty<UefaPairTable>(),Array.Empty<UefaFixtureState>(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),
            new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),
            new(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>()),
            new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()))
            {UnknownSections=new Dictionary<int,byte[]>{[99]=new byte[]{4,5,6}}};
        byte[] frame=new byte[UefaNativeWorld4Image.ByteLength];
        Put(frame,0,4);Put(frame,4,(uint)frame.Length);Put(frame,8,observed.Epoch);Put(frame,16,2007);Put(frame,24,2);
        Put(frame,32,2);Put(frame,36,UefaNativeFullImage.ByteLength);Put(frame,40,2007);Put(frame,48,4);
        phase.CopyTo(frame,32+UefaNativeFullImage.PhaseOffset);
        Put(frame,UefaNativeWorld4Image.FinanceOffset,2);Put(frame,UefaNativeWorld4Image.FinanceOffset+4,UefaNativeFinance2Image.ByteLength);
        if(args.Length==3)Need(File.ReadAllBytes(args[2]).SequenceEqual(frame),"actual x86 C World4 producer agrees byte for byte with managed layout");
        var image=UefaNativeWorld4Image.Read(frame,state);var projected=image.Project(state,0x07D700C0);
        Need(projected.Runs.NativeCheckpoint is {Schema:4}&&projected.Runs.Stages.Length==0,"no unearned technical field published");
        Guid career=Guid.NewGuid(),revision=Guid.NewGuid();string exe=UefaAnnualInputSnapshot.ExecutableSha256,rules=new('c',64);
        var snapshot=UefaDomainCodec.Encode(projected,career,revision,2007,1,exe,rules);
        Need(snapshot.Sections[6].Length==frame.Length&&snapshot.Sections[1].Length<4096,"required raw binary section, small run JSON");
        Need(Encoding.UTF8.GetString(snapshot.Sections[1]).Contains("\"Image\":\"\""),"explicit empty binary reference in metadata only");
        byte[] envelope=UefaStateEnvelope.Encode(snapshot);
        var decodedSnapshot=UefaStateEnvelope.Decode(envelope,career,exe,rules);
        var decoded=UefaDomainCodec.Decode(decodedSnapshot,world);
        Need(decoded.Runs.NativeCheckpoint!.Image.SequenceEqual(frame),"envelope restores exact complete modern bytes");
        Need(decoded.UnknownSections.Count==1&&decoded.UnknownSections[99].SequenceEqual(new byte[]{4,5,6}),"opaque sections retained separately");
        Need(UefaNativeCheckpointBridge.RestoreWorld4Image(decodedSnapshot,world).SequenceEqual(frame),"explicit required modern restore path");
        Need(UefaDomainCodec.Detach(decoded).Runs.NativeCheckpoint!.Image.SequenceEqual(frame),"thread detach keeps full native bytes");
        Need(UefaStateEnvelope.Encode(UefaDomainCodec.Encode(decoded,career,revision,2007,1,exe,rules)).SequenceEqual(envelope),"binary/domain roundtrip byte stable");
        var runtime=Guid.NewGuid();var publisher=new UefaStatePublisher(runtime,snapshot,world);
        UefaNativeCheckpointBridge.PublishWorld4(publisher,runtime,observed.Epoch,frame,0x07D700C0);
        Need(publisher.ReadPublished(runtime).Frozen.Read().RevisionId==revision,"same modern publication remains idempotent");
        Reject(()=>UefaNativeCheckpointBridge.Publish(publisher,runtime,observed.Epoch,2007,phase),"phase-only downgrade");
        Reject(()=>UefaNativeCheckpointBridge.PublishFull(publisher,runtime,observed.Epoch,frame.AsSpan(32,64372).ToArray()),"Full2 downgrade");
        Reject(()=>UefaNativeCheckpointBridge.RestoreWorldImage(snapshot,world),"World3 restore cannot omit modern receipts");
        Reject(()=>UefaNativeCheckpointBridge.RestoreForFullChannel(snapshot,world),"Full2 restore cannot omit modern receipts");
        Reject(()=>UefaNativeCheckpointBridge.RestoreImage(snapshot,world),"phase-only restore cannot omit modern receipts");
        Reject(()=>UefaDomainCodec.Encode(projected with{UnknownSections=new Dictionary<int,byte[]>{[6]=new byte[]{1}}},career,revision,2007,1,exe,rules),"unknown section collision");
        UefaStateSnapshot Replace(Dictionary<int,byte[]> sections)=>snapshot with{Sections=sections};
        var sections=snapshot.Sections.ToDictionary(p=>p.Key,p=>p.Value.ToArray());sections.Remove(6);
        Reject(()=>UefaDomainCodec.Decode(Replace(sections),world),"missing required binary section");
        sections=snapshot.Sections.ToDictionary(p=>p.Key,p=>p.Value.ToArray());sections[6]=sections[6][..^1];
        Reject(()=>UefaDomainCodec.Decode(Replace(sections),world),"truncated required binary section");
        sections=snapshot.Sections.ToDictionary(p=>p.Key,p=>p.Value.ToArray());sections[6][^1]=1;
        Reject(()=>UefaDomainCodec.Decode(Replace(sections),world),"binary checksum mismatch");
        sections=snapshot.Sections.ToDictionary(p=>p.Key,p=>p.Value.ToArray());
        sections[1]=Encoding.UTF8.GetBytes(Encoding.UTF8.GetString(sections[1]).Replace("\"Image\":\"\"","\"Image\":\"AQ==\""));
        Reject(()=>UefaDomainCodec.Decode(Replace(sections),world),"embedded and separate images ambiguous");
        foreach(var pair in new[]{(0,3u),(24,1u),(28,1u),(20,1u),(8,observed.Epoch+1)}){
            byte[] bad=frame.ToArray();Put(bad,pair.Item1,pair.Item2);
            Reject(()=>UefaNativeWorld4Image.Read(bad,state),"native frame guard "+pair.Item1);
        }
        byte[] orphan=frame.ToArray();Put(orphan,48,0);
        Reject(()=>UefaNativeWorld4Image.Read(orphan,state),"no unpriced active league phases");
        // Legacy section6 is NOT reinterpreted, discarded, or reserved.
        var legacy=state with{UnknownSections=new Dictionary<int,byte[]>{[6]=new byte[]{12,34},[99]=new byte[]{56}}};
        var old=UefaDomainCodec.Encode(legacy,career,revision,2007,1,exe,rules);
        Need(UefaDomainCodec.Decode(old,world).UnknownSections[6].SequenceEqual(new byte[]{12,34}),"legacy opaque section6 preserved");
        byte[] v3=new byte[UefaNativeWorldImage.ByteLength];frame.AsSpan(0,UefaNativeWorld4Image.FinanceOffset).CopyTo(v3);
        Put(v3,0,3);Put(v3,4,(uint)v3.Length);Put(v3,24,1);
        Put(v3,UefaNativeWorldImage.FinanceOffset,1);Put(v3,UefaNativeWorldImage.FinanceOffset+4,UefaNativeFinanceStateImage.ByteLength);
        var oldImage=UefaNativeWorldImage.Read(v3,state);var oldState=oldImage.Project(legacy);
        var oldSave=UefaDomainCodec.Encode(oldState,career,revision,2007,1,exe,rules);
        Need(UefaNativeCheckpointBridge.RestoreWorldImage(oldSave,world).SequenceEqual(v3),"unchanged World3 native format roundtrip");
        Need(UefaDomainCodec.Decode(oldSave,world).UnknownSections[6].SequenceEqual(new byte[]{12,34}),"World3 still retains opaque section6");
        Reject(()=>UefaNativeCheckpointBridge.RestoreWorld4Image(oldSave,world),"no implicit legacy-to-modern repricing on load");
        Need(frame.Length<=UefaStateEnvelope.MaximumSection&&((long)frame.Length+2)/3*4>UefaStateEnvelope.MaximumSection,
            "unchanged envelope bound permits binary but rejects old base64 layout");
        Directory.CreateDirectory(args[1]);File.WriteAllBytes(Path.Combine(args[1],"BOOTSTRAP.uefa.bin"),envelope);
        var result=new{Status=args.Length==3?"PASS_C_TO_MANAGED_WORLD4_CODEC_NOT_NATIVE_OWNER_OR_FM":"PASS_OWNED_WORLD4_CODEC_NOT_NATIVE_OWNER_OR_FM",Checks=checks,
            NativeFrameBytes=frame.Length,EnvelopeBytes=envelope.Length,RunJsonBytes=snapshot.Sections[1].Length,
            LegacyWorld3Preserved=true,NativePolicy2PaymentsIntegrated=false};
        File.WriteAllText(Path.Combine(args[1],"RESULT.json"),JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(result));return 0;
    }
}
