using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Component timings on an authenticated save/current paused native world.
// This is not a sampled CPU stack profile or a complete new-career replay.
internal static class UefaInitializationProfile20261124
{
    [DllImport("kernel32.dll",SetLastError=true)]private static extern IntPtr OpenProcess(uint access,bool inherit,int pid);
    [DllImport("kernel32.dll",SetLastError=true)]private static extern bool ReadProcessMemory(IntPtr process,IntPtr at,byte[] bytes,nuint count,out nuint copied);
    [DllImport("kernel32.dll")]private static extern bool CloseHandle(IntPtr handle);
    internal static int Main(string[] args)
    {
        if(args.Length!=4)throw new ArgumentException("save manifest pid NEW-output-directory");
        string folder=Path.GetFullPath(args[3]);if(Directory.Exists(folder))throw new IOException("New output directory required");
        Directory.CreateDirectory(folder);var timings=new List<object>();
        T Time<T>(string name,Func<T> body){var cpu=Process.GetCurrentProcess().TotalProcessorTime;long allocated=GC.GetTotalAllocatedBytes(true);
            var watch=Stopwatch.StartNew();T result=body();watch.Stop();
            var item=new{Operation=name,WallMilliseconds=watch.Elapsed.TotalMilliseconds,CpuMilliseconds=(Process.GetCurrentProcess().TotalProcessorTime-cpu).TotalMilliseconds,
                AllocatedBytes=GC.GetTotalAllocatedBytes(true)-allocated};timings.Add(item);Console.WriteLine(JsonSerializer.Serialize(item));return result;}
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));string rules=manifest.RootElement.GetProperty("RulesSha256").GetString()!;
        string saveSha=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(args[0])));
        var snapshot=Time("LoadMatchedSave",()=>UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,rules));
        var world=UefaDomainCodec.ReadStoredWorld(snapshot);
        var state=Time("DecodeAndValidate",()=>UefaDomainCodec.Decode(snapshot,world));
        var frozen=new UefaFrozenSnapshot(snapshot);_=Time("FrozenFirstDecode",()=>frozen.Decode(world));
        var wire=Time("FrozenFirstCopyEncoded",frozen.CopyEncoded);_=Time("FrozenCachedCopyEncoded",frozen.CopyEncoded);
        for(int i=0;i<3;i++)_=Time("MutableStateSerializeAndHash"+i,()=>SHA256.HashData(JsonSerializer.SerializeToUtf8Bytes(state)));
        for(int i=0;i<3;i++)_=Time("HeldStateBinaryFingerprint"+i,()=>UefaAnnualNativeOwnerSource.HeldStateFingerprint(state));
        _=Time("FrozenCachedDecode",()=>frozen.Decode(world));
        string identity=UefaAnnualNativeOwnerSource.HeldStateFingerprint(state);
        var image=state.Runs.NativeCheckpoint!.Image;int last=image.Length-1;byte original=image[last];image[last]^=1;
        if(UefaAnnualNativeOwnerSource.HeldStateFingerprint(state)==identity)throw new Exception("Native image mutation not detected");
        image[last]=original;if(UefaAnnualNativeOwnerSource.HeldStateFingerprint(state)!=identity)throw new Exception("Fingerprint restoration mismatch");
        var changed=state with{Runs=state.Runs with{World=world with{Token=world.Token+1}}};
        if(UefaAnnualNativeOwnerSource.HeldStateFingerprint(changed)==identity)throw new Exception("World metadata mutation not detected");
        var changedSections=state.UnknownSections.ToDictionary(p=>p.Key,p=>p.Value);
        changedSections.Add(777,new byte[]{1,2,3});
        if(UefaAnnualNativeOwnerSource.HeldStateFingerprint(state with{UnknownSections=changedSections})==identity)throw new Exception("Unknown section mutation not detected");
        if(UefaAnnualNativeOwnerSource.HeldStateFingerprint(state)!=identity)throw new Exception("Unknown section restoration mismatch");
        _=Time("DetachMutableDomain",()=>UefaDomainCodec.Detach(state));
        Time("ValidateCoefficientClosure",()=>{UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(state);return 1;});
        Time("ValidateProjectionReceipts",()=>{UefaCoefficientProjectionReceipts.ValidateState(state);return 1;});
        Time("ValidateFrozenAccessPlans",()=>{foreach(var plan in state.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>())UefaSeasonAccessPlanner.ValidateFrozen(plan,state.Seeding);return 1;});
        Time("ValidateQualifyingRuns",()=>{foreach(var run in state.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>())UefaQualifyingSeason.Validate(state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==run.Season),run);return 1;});
        Time("CombinedClosureValidationAndNegativeGuards",()=>ClosureGuards(state));
        var nativeWorld=Time("ModernNativeImageAndFinancialFacts",()=>UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state));
        Time("FinancialFactsReplayOnly",()=>{UefaModernFinancialFacts.Validate(state,nativeWorld.Full,nativeWorld.Finance);return 1;});
        var phaseState=state with{Runs=state.Runs with{NativeCheckpoint=nativeWorld.Full.Checkpoint(state.Runs.NativeCheckpoint!.NativeSaveDate)}};
        Time("FullSportingProjectionOnly",()=>{UefaNativeFullImage.ValidateProjection(phaseState,true);return 1;});
        var ownedEpoch=Guid.NewGuid();
        var publisher=Time("OwnedPublisherInitialValidation",()=>new UefaStatePublisher(ownedEpoch,snapshot,world,nativeWorld.Watermark));
        var before=publisher.ReadPublished(ownedEpoch);
        Time("OwnedIdenticalModernPublication",()=>{UefaNativeCheckpointBridge.PublishWorld4(publisher,ownedEpoch,nativeWorld.Epoch,nativeWorld.Bytes,state.Runs.NativeCheckpoint!.NativeSaveDate);return 1;});
        if(publisher.ReadPublished(ownedEpoch).Revision!=before.Revision)throw new Exception("Identical owned publication changed revision");
        if(args[2]=="0"){
            File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="OFFLINE_AUTHENTICATED_COMPONENT_PROFILE_NOT_WHOLE_INIT_CPU_STACK",Save=args[0],SaveSha256=saveSha,NativePid=0,RemoteCalls=0,RemoteWrites=0,MutationChecks="PASS_NATIVE_IMAGE_WORLD_UNKNOWN_SECTIONS",IdenticalPublicationRevisionRetained=true,Timings=timings},new JsonSerializerOptions{WriteIndented=true}));
            return 0;
        }
        int reads=0;long readBytes=0;var process=OpenProcess(0x410,false,int.Parse(args[2]));if(process==IntPtr.Zero)throw new System.ComponentModel.Win32Exception();
        try{
            byte[] Read(uint at,int count){if(count<0||count>16000000)throw new InvalidDataException("Bounded read required");
                byte[] bytes=new byte[count];if(!ReadProcessMemory(process,new IntPtr((long)at),bytes,(nuint)count,out nuint copied)||copied!=(nuint)count)
                    throw new System.ComponentModel.Win32Exception();reads++;readBytes+=count;return bytes;}
            uint date=BitConverter.ToUInt32(Read(0x01B1EE14,4)),token=BitConverter.ToUInt32(Read(0x01911160,4));
            string registryPath=manifest.RootElement.GetProperty("Annual").GetProperty("CountryRegistry").GetProperty("Path").GetString()!;
            registryPath=Path.GetFullPath(Path.Combine(Path.GetDirectoryName(Path.GetFullPath(args[1]))!,registryPath));byte[] registry=File.ReadAllBytes(registryPath);
            var native=Time("ReadNativeAnnualSnapshot",()=>UefaAnnualNativeInputReader.ReadSnapshot(Read,registry,int.Parse(args[2]),date,UefaPrivateProcessOwner.GameSha256));
            if(date!=BitConverter.ToUInt32(Read(0x01B1EE14,4))||token!=BitConverter.ToUInt32(Read(0x01911160,4)))throw new InvalidDataException("Native date/token changed during profile");
            if(saveSha!=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(args[0]))))throw new InvalidDataException("Source save changed");
            File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="COMPONENT_PROFILE_AUTHENTICATED_JUNE_SAVE_NOT_FULL_INIT_CPU_STACK",Save=args[0],SaveSha256=saveSha,
                NativePid=int.Parse(args[2]),PackedDate=date,Token=token,WireBytes=wire.Length,NativeReads=reads,NativeReadBytes=readBytes,
                RemoteWrites=0,RemoteCalls=0,NativeClubs=native.Clubs.Length,Timings=timings},new JsonSerializerOptions{WriteIndented=true}));
        }finally{CloseHandle(process);}
        return 0;
    }
    private static int ClosureGuards(UefaDomainState state)
    {
        int checks=0;
        void Reject(UefaDomainState candidate,string label){try{UefaCoefficientProjectionReceipts.ValidateStateAndClosures(candidate);}catch(InvalidDataException){checks++;return;}throw new Exception(label);}
        UefaCoefficientProjectionReceipts.ValidateStateAndClosures(state);checks++;
        var extra=new Dictionary<string,JsonElement>(state.Accounting.Extra!);
        extra.Remove(UefaCoefficientProjectionReceipts.ClosedKey);
        var plans=state.Seeding.AnnualAccessPlans!.Select(p=>{
            var properties=new Dictionary<string,JsonElement>(p.Extra!);
            properties.Remove(UefaCoefficientProjectionReceipts.InitialKey);properties.Remove(UefaCoefficientProjectionReceipts.PolicyKey);
            return p with{Extra=properties};
        }).ToArray();
        var unreferenced=state with{Accounting=state.Accounting with{Extra=extra},Seeding=state.Seeding with{AnnualAccessPlans=plans}};
        // ALL closures still need validation even without a native projection.
        UefaCoefficientProjectionReceipts.ValidateStateAndClosures(unreferenced);checks++;
        var closures=extra[UefaCoefficientSeasonAccounting.ClosureKey].Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()!;
        closures[0]=closures[0] with{Sha256=new string('0',64)};
        var bad=new Dictionary<string,JsonElement>(extra){[UefaCoefficientSeasonAccounting.ClosureKey]=JsonSerializer.SerializeToElement(closures)};
        Reject(unreferenced with{Accounting=unreferenced.Accounting with{Extra=bad}},"Unreferenced corrupt closure accepted");
        var missing=new Dictionary<string,JsonElement>(extra);missing.Remove(UefaCoefficientSeasonAccounting.ClosureKey);
        Reject(unreferenced with{Accounting=unreferenced.Accounting with{Extra=missing}},"Coefficient ledger without closure accepted");
        var ledger=state.Accounting.AppliedEvents.ToArray();int at=Array.FindIndex(ledger,e=>e.Key.RuleCode.StartsWith("coef-",StringComparison.Ordinal));
        if(at<0)throw new Exception("Real closed coefficient ledger required");
        ledger[at]=ledger[at] with{CoefficientMilli=checked(ledger[at].CoefficientMilli+1)};
        Reject(state with{Accounting=state.Accounting with{AppliedEvents=ledger}},"Changed coefficient ledger accepted");
        UefaCoefficientProjectionReceipts.ValidateStateAndClosures(state);checks++;
        return checks;
    }
}
