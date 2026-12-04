using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Replays the frozen FM capture without attaching to a process. Only the
// annual handshake phase/result are reconstructed to their pre-refusal values.
internal static class ModernInitialRegistrationChecks
{
    internal static int Main(string[] args)
    {
        string evidence=args[0],output=args[3];Directory.CreateDirectory(output);
        byte[] original=File.ReadAllBytes(Path.Combine(evidence,"modern-capture.bin"));
        byte[] full=File.ReadAllBytes(Path.Combine(evidence,"held-annual-full.bin"));
        byte[] header=File.ReadAllBytes(Path.Combine(evidence,"fm08_uefa_annual_boundary_control.bin"));
        BitConverter.GetBytes(1u).CopyTo(header,16);BitConverter.GetBytes(0u).CopyTo(header,56);
        byte[] rates=File.ReadAllBytes(args[1]),approval=File.ReadAllBytes(args[2]);
        uint U(int at)=>BitConverter.ToUInt32(header,at);
        string hash=new('a',64);int checks=0,writes=0,calls=0;
        void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
        var world=UefaPrivateWorldIdentity.Register(U(40),U(44),hash);
        UefaDomainState Empty()=>new(new(world,Array.Empty<UefaStageState>()),
            new(Array.Empty<UefaPairTable>(),Array.Empty<UefaFixtureState>(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),
            new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),
            new(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>()),
            new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()));
        var baseline=UefaModernFinancialFacts.EnsurePolicy(Empty(),rates,approval);
        bool refused=false;try{UefaDomainCodec.Encode(baseline,Guid.NewGuid(),Guid.NewGuid(),2007,1,UefaPrivateProcessOwner.GameSha256,hash);}
        catch(InvalidDataException e){refused=e.Message.Contains("cannot downgrade to legacy mode");}
        Need(refused,"missing World4 checkpoint must STILL refuse modern facts");
        const uint control=0x20000000,transport=0x21000000,load=0x23000000;
        var regions=new Dictionary<uint,byte[]>{{control,new byte[UefaPrivateAnnualTransport.Size]},
            {transport,original.ToArray()},{load,new byte[64]}};
        header.CopyTo(regions[control],0);full.CopyTo(regions[control],64);
        byte[] Read(uint at,int count){foreach(var r in regions)if(at>=r.Key&&(ulong)at-r.Key+(uint)count<=(ulong)r.Value.Length)
                return r.Value.AsSpan((int)(at-r.Key),count).ToArray();throw new InvalidDataException("Unmapped owned memory");}
        void Write(uint at,byte[] bytes){writes++;throw new Exception("Initial registration must not write native memory");}
        UefaPrivateSaveMonitor Monitor()=>new(Read,Write,0,0,transport,2007,hash,Path.Combine(output,"journals"),_=>world,_=>baseline,_=>{},modernMoney:true);
        var monitor=Monitor();var annual=new UefaPrivateAnnualMonitor(Read,Write,control,transport,load,monitor,hash,
            context=>{calls++;Need(context.State.Runs.NativeCheckpoint is {Schema:4},"provider receives authenticated modern checkpoint");return null;},_=>{},modernMoney:true);
        annual.Tick();
        if(args.Length>4&&args[4]=="expect-old-failure"){
            Need(annual.Problem?.Contains("cannot downgrade to legacy mode")==true,"real capture reproduces old initial registration failure");
            Console.WriteLine(JsonSerializer.Serialize(new{Status="REPRODUCED_OLD_INITIAL_REGISTRATION_FAILURE",checks,annual.Problem}));return 0;
        }
        Need(annual.Problem is null,"initial annual registration: "+annual.Problem);
        Need(monitor.Session is not null&&monitor.RegisteredWorld is not null,"registration published after complete validation");
        Need(monitor.Session!.Publisher.Season==U(32)&&U(32)==U(36),
            "actual held native source year overrides the monitor's technical2007 template");
        var first=monitor.Session!.Publisher.ReadPublished(monitor.RuntimeEpoch);
        var state=UefaDomainCodec.Decode(first.Frozen.Read(),world);
        var image=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        Need(image.Bytes.SequenceEqual(original.AsSpan(32,UefaNativeWorld4Image.ByteLength).ToArray()),"actual FM World4 bytes preserved exactly");
        Need(image.Full.InitialQualifyingPending&&image.Finance.Years.Length==0&&image.Watermark==0,"only pristine pre-qualifying world seeded");
        Need(state.Accounting.Extra!.ContainsKey(UefaModernFinancialFacts.Key),"approved policy retained, not stripped");
        annual.Tick();Need(annual.Problem is null&&calls==2,"held provider can wait and retry without re-registering");
        Need(monitor.Session.Publisher.ReadPublished(monitor.RuntimeEpoch).Revision==first.Revision,"repeated held poll is idempotent");
        var request=new UefaPrivateAnnualRequest(header,full);
        foreach(int offset in new[]{16,20}){
            var other=Monitor();BitConverter.GetBytes(99u).CopyTo(regions[transport],offset);
            bool rejected=false;try{other.BindAnnualSource(request,0,world);}catch(InvalidDataException){rejected=true;}
            Need(rejected,"mismatched capture identity rejected at "+offset);
            Need(other.Session is null&&other.RegisteredWorld is null&&other.RuntimeEpoch==Guid.Empty&&other.NativeEpoch==0,"failed binding has no partial registration");
            regions[transport]=original.ToArray();other.BindAnnualSource(request,0,world);
            Need(other.Session is not null,"same monitor can bind valid capture after refused candidate");
        }
        Need(writes==0,"no native writes/payment/ACK during registration");
        string json=JsonSerializer.Serialize(new{Status="PASS_FROZEN_RUNTIME_CAPTURE_MANAGED_REGISTRATION_NOT_NEW_FM_TEST",Checks=checks,
            CaptureSha256=Convert.ToHexString(SHA256.HashData(original)),ReconstructedHeaderFields=new[]{"phase(-5 to1)","result(-5 to0)"},NativeWrites=writes});
        File.WriteAllText(Path.Combine(output,"RESULT.json"),json);Console.WriteLine(json);return 0;
    }
}
