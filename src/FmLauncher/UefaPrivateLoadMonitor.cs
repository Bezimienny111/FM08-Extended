using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

// Two owner acknowledgements around a native archive: preload the exact mod
// book before reading, then verify actual loaded world/date before releasing.
internal sealed class UefaPrivateLoadMonitor : IDisposable
{
    internal const int Abi=3,HeaderSize=64,PathSize=2048,RestoreOffset=2112,
        MetadataOffset=RestoreOffset+UefaNativeFullImage.ByteLength,
        LogOffset=MetadataOffset+UefaNativeQualifyingMetadata.ByteLength,LogRows=64,LogBytes=8+LogRows*256,Size=LogOffset+LogBytes;
    internal const int WorldAbi=4,WorldMetadataOffset=RestoreOffset+UefaNativeWorldImage.ByteLength,
        WorldLogOffset=WorldMetadataOffset+UefaNativeQualifyingMetadata.ByteLength,WorldSize=WorldLogOffset+LogBytes;
    internal const int ModernAbi=5,ModernMetadataOffset=RestoreOffset+UefaNativeWorld4Image.ByteLength,
        ModernLogOffset=ModernMetadataOffset+UefaNativeQualifyingMetadata.ByteLength,ModernSize=ModernLogOffset+LogBytes;
    private readonly bool world3;
    private readonly bool modernMoney;
    private bool RequiredMoney=>world3||modernMoney;
    private int SelectedAbi=>modernMoney?ModernAbi:world3?WorldAbi:Abi;
    private int SelectedSize=>modernMoney?ModernSize:world3?WorldSize:Size;
    private int MetadataAt=>modernMoney?ModernMetadataOffset:world3?WorldMetadataOffset:MetadataOffset;
    private int LogAt=>modernMoney?ModernLogOffset:world3?WorldLogOffset:LogOffset;
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint control;
    private readonly UefaPrivateSaveMonitor saves;
    private readonly string rules,databaseSource,journals;
    private readonly Action<string> log;
    private readonly Func<UefaDomainState,byte[],bool>? coefficientLoad;
    private readonly Action<UefaDomainState,byte[]>? rankInfoLoad;
    private uint began,opened,verified,completed;
    private uint lastLogSerial;
    private FileStream? sourceLock;
    private UefaStateSnapshot? loaded;
    private UefaDomainState? domain;
    private UefaSaveSession? staged;
    private string? nativeProblem;
    internal string? Problem {get;private set;}

    internal UefaPrivateLoadMonitor(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint control,
        UefaPrivateSaveMonitor saves,string rulesSha256,string databaseSourceSha256,string journalDirectory,Action<string> log,bool world3=false,
        Func<UefaDomainState,byte[],bool>? coefficientLoad=null,bool modernMoney=false,Action<UefaDomainState,byte[]>? rankInfoLoad=null)
    {if(world3&&modernMoney||world3!=saves.World3||modernMoney!=saves.ModernMoney)throw new InvalidOperationException("Save/load UEFA financial modes differ");
        if(modernMoney&&coefficientLoad is null)throw new InvalidOperationException("Modern load requires authenticated coefficient readiness");
        if(!modernMoney&&rankInfoLoad is not null)throw new InvalidOperationException("Rank-info load requires the modern world channel");
        this.world3=world3;this.modernMoney=modernMoney;this.read=read;this.write=write;this.control=control;this.saves=saves;rules=rulesSha256;databaseSource=databaseSourceSha256;journals=journalDirectory;this.log=log;this.coefficientLoad=coefficientLoad;this.rankInfoLoad=rankInfoLoad;}
    internal void Tick()
    {
        byte[] h=read(control,HeaderSize);
        uint U(int at)=>BitConverter.ToUInt32(h,at);
        if(h.Length!=HeaderSize||U(0)!=SelectedAbi||U(4)!=SelectedSize)throw new InvalidDataException("Invalid private native load control ABI");
        byte[] diagnostic=read(control+(uint)LogAt,LogBytes);
        uint serial=BitConverter.ToUInt32(diagnostic,4);
        if(BitConverter.ToInt32(diagnostic)==0&&serial!=lastLogSerial){
            byte[] latest=read(control+(uint)LogAt,8);
            if(BitConverter.ToInt32(latest)==0&&BitConverter.ToUInt32(latest,4)==serial){
                uint pending=unchecked(serial-lastLogSerial);
                if(pending>LogRows){log("UEFA native diagnostic buffer exceeded; showing the latest64 entries");pending=LogRows;}
                for(uint n=pending;n>0;n--){
                    uint entry=unchecked(serial-n);int at=8+(int)(entry%LogRows)*256;
                    int end=Array.IndexOf(diagnostic,(byte)0,at,256);if(end<0)end=at+256;
                    log(Encoding.ASCII.GetString(diagnostic,at,end-at).TrimEnd());
                }
                lastLogSerial=serial;
            }
        }
        // Diagnostics can span a native begin/reset. A copied terminal phase
        // must not be paired with a new generation or an old staged session.
        if(!read(control,HeaderSize).AsSpan().SequenceEqual(h))return;
        int phase=BitConverter.ToInt32(h,8);uint generation=U(12);
        if(phase<0){string message="Native load blocked: "+phase;if(nativeProblem!=message){nativeProblem=message;Problem=message;log(message);}return;}
        try
        {
            if(phase==1&&generation!=began)
            {
                began=generation;saves.DrainObservations();
                if(!saves.CanBeginLoad)throw new InvalidOperationException("Previous native save has not been committed");
                saves.RetireForLoad();sourceLock?.Dispose();sourceLock=null;loaded=null;domain=null;staged=null;Problem=null;
                Reply(generation,1,36,1);log("UEFA full-load beginning: generation "+generation);return;
            }
            if(phase==3&&generation!=opened)
            {
                opened=generation;uint length=U(48);
                if(length==0||length>=1024)throw new InvalidDataException("Missing or truncated native career path");
                string path=Encoding.Unicode.GetString(read(control+HeaderSize,checked((int)length*2)));
                if(!Path.IsPathFullyQualified(path)||!Path.GetExtension(path).Equals(".fm",StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Native load source is not a complete career path");
                // Keep the actual file write-locked until native deserialization
                // and world verification finish, not only during its SHA check.
                sourceLock=new(path,FileMode.Open,FileAccess.Read,FileShare.Read);
                try {loaded=UefaCompanionStore.LoadMatchedSave(path,UefaPrivateProcessOwner.GameSha256,rules);}
                catch(FileNotFoundException){Reply(generation,3,40,2);log("Source has no companion; awaiting native classic/enhanced classification");return;}
                var storedWorld=UefaDomainCodec.ReadStoredWorld(loaded);
                domain=UefaDomainCodec.Decode(loaded,storedWorld);
                _=UefaDomesticTableRetention.Read(domain,loaded.CareerId);
                if(domain.Runs.NativeCheckpoint?.NativeSaveDate is not uint date)throw new InvalidDataException("Enhanced companion has no captured native save date");
                _=UefaPrivateWorldIdentity.VerifyLoaded(domain,storedWorld.Token,date,databaseSource);
                byte[] restore=modernMoney?UefaNativeCheckpointBridge.RestoreWorld4Image(loaded,storedWorld)
                    :world3?UefaNativeCheckpointBridge.RestoreWorldImage(loaded,storedWorld)
                    :UefaNativeCheckpointBridge.RestoreForFullChannel(loaded,storedWorld);
                if(restore.Length!=(modernMoney?UefaNativeWorld4Image.ByteLength:world3?UefaNativeWorldImage.ByteLength:UefaNativeFullImage.ByteLength))
                    throw new InvalidDataException("Incomplete selected UEFA restore image");
                int fullOffset=modernMoney?UefaNativeWorld4Image.FullOffset:world3?UefaNativeWorldImage.FullOffset:0;
                byte[] sporting=RequiredMoney?restore.AsSpan(fullOffset,UefaNativeFullImage.ByteLength).ToArray():restore;
                var annual=UefaNativeFullImage.Read(sporting,domain.Seeding,RequiredMoney).Annual;
                if(RequiredMoney){
                    // Rebind ONLY the ephemeral native lifecycle in the staged
                    // transport copy. Keep the verified saved schema3 image/hash.
                    BitConverter.GetBytes(U(24)).CopyTo(restore,8);
                    BitConverter.GetBytes(U(24)).CopyTo(restore,fullOffset+UefaNativeFullImage.PhaseOffset+80);
                    if(modernMoney)_=UefaNativeWorld4Image.Header(restore);else _=UefaNativeWorldImage.Header(restore);
                }
                byte[] metadata=annual is null?new byte[UefaNativeQualifyingMetadata.ByteLength]:
                    UefaNativeQualifyingMetadata.Encode((domain.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>())
                        .Single(p=>p.Season==annual.State.Season));
                write(control+(uint)MetadataAt,metadata);write(control+RestoreOffset,restore);Reply(generation,3,40,1);
                log("UEFA companion authenticated and staged before native archive read");return;
            }
            if(phase==5&&generation!=verified)
            {
                verified=generation;
                if(loaded is null||domain is null||U(60)!=1)throw new InvalidDataException("Enhanced native world requires its matching companion");
                var actual=UefaPrivateWorldIdentity.VerifyLoaded(domain,U(28),U(32),databaseSource);
                rankInfoLoad?.Invoke(domain,h.ToArray());
                Guid epoch=Guid.NewGuid();
                staged=new(new(epoch,loaded,actual,domain.Runs.NativeCheckpoint!.EventWatermark),actual,generation,journals);
                Reply(generation,5,44,1);log("Loaded native world/date match the authenticated UEFA companion");return;
            }
            if((phase==6||phase==7)&&generation!=completed)
            {
                if(phase==7){
                    if(staged is null||domain is null)throw new InvalidDataException("Native restore completed without its staged managed session");
                    rankInfoLoad?.Invoke(domain,h.ToArray());
                    if(RequiredMoney&&coefficientLoad is not null&&!coefficientLoad(domain,h.ToArray()))return;
                    saves.AdoptLoaded(staged,domain.Runs.World,U(24),generation);
                }else if(loaded is not null)throw new InvalidDataException("A classic native world unexpectedly has an enhanced companion");
                completed=generation;
                sourceLock?.Dispose();sourceLock=null;
                Reply(generation,phase,44,2);log(phase==7?"UEFA native/managed restore complete; gameplay released":"Classic career loaded with native behavior");
            }
        }
        catch(Exception error)
        {
            Problem=error.GetBaseException().Message;log("UEFA load blocked: "+Problem);
            int offset=phase==1?36:phase==3?40:44;
            try{Reply(generation,phase,offset,3);}catch(Exception replyError){log("Load refusal could not be delivered: "+replyError.GetBaseException().Message);}
        }
    }
    private void Reply(uint generation,int phase,int offset,uint decision)
    {
        byte[] latest=read(control,HeaderSize);
        if(BitConverter.ToUInt32(latest,12)!=generation||BitConverter.ToInt32(latest,8)!=phase||BitConverter.ToUInt32(latest,16)!=1)
            throw new InvalidOperationException("Native load request expired or changed");
        write(control+(uint)offset,BitConverter.GetBytes(decision));
    }
    public void Dispose(){sourceLock?.Dispose();sourceLock=null;}
}

// Runs only inside LoadMonitor's authenticated, still write-locked phase7.
// No native history push, save publication or sidecar rewrite occurs here.
internal sealed class UefaPrivateCoefficientLoad
{
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint load,projection;
    private readonly byte[] registry;
    private readonly int pid;
    private readonly UefaCoefficientPolicy policy;
    private readonly Action<UefaDomainState,byte[]> assertHeld;
    private readonly bool modernMoney;
    private uint generation;
    private string? stateHash;
    private byte[]? header;
    private UefaNativeCoefficientProjectionImage.Request? pending,operational;
    private UefaNativeCoefficientProjectionImage.Receipt? savedClosure;
    private byte[]? savedNative;
    private int step;
    internal UefaPrivateCoefficientLoad(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint loadAddress,uint projectionAddress,
        byte[] reviewedRegistry,int trustedPid,UefaCoefficientPolicy policy,Action<UefaDomainState,byte[]> assertHeld,bool modernMoney=false)
    {this.read=read;this.write=write;load=loadAddress;projection=projectionAddress;registry=reviewedRegistry.ToArray();pid=trustedPid;this.policy=policy;this.assertHeld=assertHeld;this.modernMoney=modernMoney;}
    private static uint U(byte[] b,int at)=>BitConverter.ToUInt32(b,at);
    private static void Need(bool value,string message){if(!value)throw new InvalidDataException("UEFA matched-load coefficients: "+message);}
    private static string Digest(UefaDomainState state)=>Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(
        JsonSerializer.SerializeToUtf8Bytes(new{State=state,Unknown=state.UnknownSections.OrderBy(p=>p.Key).Select(p=>new{p.Key,Bytes=p.Value})}))).ToLowerInvariant();
    private byte[] Control()
    {
        byte[] h=read(projection,64);Need(h.Length==64&&U(h,0)==2&&U(h,4)==692632&&U(h,8)==1
            &&BitConverter.ToInt32(h,16)>=0&&U(h,28)==0&&h.AsSpan(44,20).IndexOfAnyExcept((byte)0)<0,"owner ABI2/terminal/header mismatch");return h;
    }
    private void Assert(UefaDomainState state)
    {
        assertHeld(state,header!);
        Need(stateHash==Digest(state)&&read(load,64).SequenceEqual(header!),"matched companion/native load source changed");
    }
    internal bool Poll(UefaDomainState state,byte[] loadHeader)
    {
        Need(loadHeader.Length==64&&U(loadHeader,0)==(modernMoney?UefaPrivateLoadMonitor.ModernAbi:UefaPrivateLoadMonitor.WorldAbi)
            &&U(loadHeader,4)==(modernMoney?UefaPrivateLoadMonitor.ModernSize:UefaPrivateLoadMonitor.WorldSize)
            &&U(loadHeader,8)==7&&U(loadHeader,16)==1&&U(loadHeader,44)==0&&U(loadHeader,60)==1,"not authenticated pending enhanced load phase7");
        uint gen=U(loadHeader,12);
        if(generation!=gen){generation=gen;header=loadHeader.ToArray();stateHash=Digest(state);pending=null;operational=null;savedClosure=null;savedNative=null;step=0;}
        byte[] loadedHeader=header??throw new InvalidDataException("Missing matched-load header");
        Need(loadedHeader.SequenceEqual(loadHeader),"same generation changed loaded identity");Assert(state);
        byte[] h=Control();
        if(step==0){
            // Native resets ephemeral owner state ONLY after it has authenticated
            // this very load generation, never on the first managed observation.
            if(U(h,20)!=generation||U(h,12)!=0||U(h,16)!=0)return false;
            UefaCoefficientProjectionReceipts.ValidateState(state);
            var snapshot=UefaAnnualNativeInputReader.ReadSnapshot(read,registry,pid,U(loadedHeader,32),UefaAnnualInputSnapshot.ExecutableSha256);
            Assert(state);
            Need(snapshot.NativeNextCoefficientRollover is not null,"loaded native rollover deadline missing");
            int expectedClosed=snapshot.NativeNextCoefficientRollover!.Value.Year-1;
            var receipts=state.Accounting.Extra is not null&&state.Accounting.Extra.TryGetValue(UefaCoefficientProjectionReceipts.ClosedKey,out var rows)
                ?rows.Deserialize<UefaNativeCoefficientProjectionImage.Receipt[]>()??throw new InvalidDataException("Null saved closed receipts")
                :Array.Empty<UefaNativeCoefficientProjectionImage.Receipt>();
            savedClosure=receipts.SingleOrDefault(r=>r.Binding.Season==expectedClosed);
            byte[] source=read(load+UefaPrivateLoadMonitor.RestoreOffset+(uint)(modernMoney?UefaNativeWorld4Image.FullOffset:UefaNativeWorldImage.FullOffset),UefaNativeFullImage.ByteLength);
            var full=UefaNativeFullImage.Read(source,state.Seeding,true);
            Need(full.Epoch==U(loadedHeader,24)&&full.Watermark==U(loadedHeader,56),"loaded complete Full identity differs");
            ulong operation;do{operation=BitConverter.ToUInt64(System.Security.Cryptography.RandomNumberGenerator.GetBytes(8));}while(operation==0);
            pending=UefaNativeCoefficientProjectionImage.EncodeMatchedLoad(snapshot,policy,full,state,
                new(full.Season,U(loadedHeader,24),U(loadedHeader,28),generation,1,operation));
            operational=pending;Submit(state,h,pending.CopyEncoded(),new byte[40]);step=1;return false;
        }
        if(step==3){Assert(state);return true;}
        if(U(h,12)!=0||U(h,16)==1)return false;
        Need(U(h,16)==2&&U(h,20)==generation&&U(h,24) is 1 or 2,"native cache/adoption did not complete");
        Need(read(projection+64,UefaNativeCoefficientProjectionImage.ByteLength).SequenceEqual(pending!.CopyEncoded()),"native request changed before load receipt");
        _=UefaNativeCoefficientProjectionImage.ReadReceipt(operational!,read(projection+692592,40));
        Need(Control().SequenceEqual(h),"native receipt control changed during load readback");Assert(state);
        if(step==1&&savedClosure is not null){
            var closure=state.Accounting.Extra![UefaCoefficientSeasonAccounting.ClosureKey]
                .Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()!.Single(e=>e.Receipt.Season==savedClosure.Binding.Season);
            pending=UefaCoefficientProjectionReceipts.ValidateStored(savedClosure,closure.Receipt.FrozenPolicy,closure);
            // The immutable saved pair is INPUT. Only a detached operational
            // copy rebinds epoch for native readonly adoption; do not serialize it.
            operational=new(pending.ProjectionMode,pending.Binding with{Epoch=U(loadedHeader,24)},pending.SourceSnapshotSha256,pending.ClosureSha256,pending.Clubs,pending.Nations);
            savedNative=savedClosure.NativeReceipt.ToArray();Submit(state,h,pending.CopyEncoded(),savedNative);step=2;return false;
        }
        step=3;Assert(state);return true;
    }
    private void Submit(UefaDomainState state,byte[] before,byte[] request,byte[] receipt)
    {
        Assert(state);Need(U(before,12)==0&&U(before,16) is 0 or 2,"owner is not idle for a load request");
        write(projection+64,request);write(projection+692592,receipt);
        Need(read(projection+64,request.Length).SequenceEqual(request)&&read(projection+692592,40).SequenceEqual(receipt)
            &&Control().SequenceEqual(before),"load coefficient request write/readback/control mismatch");
        Assert(state);write(projection+16,BitConverter.GetBytes(1)); //publish phase1 LAST
    }
}
