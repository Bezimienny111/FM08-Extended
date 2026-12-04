using System;
using System.IO;
using System.Threading;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

// Arms every persistence hook while the bootstrap is still waiting, then polls
// only the owned child's memory. The caller supplies a verified deployment and
// baseline, never source zero-money fixtures for an actual gameplay package.
internal sealed class UefaPrivateController:IDisposable
{
    private readonly UefaPrivateProcessOwner owner;
    private readonly UefaPrivateSaveMonitor saves;
    private readonly UefaPrivateLoadMonitor loads;
    private readonly UefaPrivateAnnualMonitor? annual;
    private readonly UefaPrivateMoneyMonitor? money;
    private readonly Action<string> log;
    private readonly uint annualControlAddress;
    private readonly uint moneyControlAddress;
    private readonly string databaseSourceSha256;
    private string? lastProblem;
    internal string? Problem => Volatile.Read(ref lastProblem);
    private UefaAnnualInputSnapshot? domesticBasis;
    private UefaSaveSession? domesticSession;
    private uint domesticEpoch,domesticToken,domesticDate;
    private readonly System.Collections.Generic.HashSet<(int Competition,int Season)> domesticKnown=new();
    private string? domesticProblem;
    private long domesticRetryAfter;
    private UefaPrivateController(UefaPrivateProcessOwner owner,UefaPrivateSeedState seed,string rules,string databaseSource,string journals,Action<string> log,
        Func<UefaAnnualOwnerContext,UefaAnnualOwnerDraft?>? annualSource,uint worldModeFlags,Func<UefaDomainState,byte[],bool>? coefficientLoad,
        byte[]? modernRates,byte[]? modernApproval,Func<UefaPrivateMoneyContext,UefaAnnualInputSnapshot>? modernTvSource,
        Action<UefaSeedingBook,uint,uint,Action>? displayPublished,(uint Begin,uint End) diagnosticObservers,bool annualRankInfo)
    {
        this.owner=owner;this.log=log;databaseSourceSha256=databaseSource;
        if((diagnosticObservers.Begin==0)!=(diagnosticObservers.End==0)
            ||diagnosticObservers.Begin!=0&&(diagnosticObservers.Begin<0x10000||diagnosticObservers.End<0x10000))
            throw new InvalidDataException("Shared league load observers must be a complete owned pair");
        if(worldModeFlags is not (0 or 1 or 3 or 5 or 7))throw new ArgumentOutOfRangeException(nameof(worldModeFlags));
        bool modernMoney=worldModeFlags is 5 or 7,world3=worldModeFlags is 1 or 3,requiredMoney=world3||modernMoney;
        if(requiredMoney&&annualSource is null)throw new InvalidOperationException("Required money needs its trusted complete qualifying provider before any private game consumer starts");
        if(requiredMoney&&coefficientLoad is null)throw new InvalidOperationException("Required money needs authenticated coefficient load readiness before any private game consumer starts");
        if(modernMoney!=(modernRates is not null&&modernApproval is not null&&modernTvSource is not null)
            ||!modernMoney&&(modernRates is not null||modernApproval is not null||modernTvSource is not null))
            throw new InvalidOperationException("Modern money requires explicit rates, approval and held native TV source; legacy cannot accept them");
        var rateBytes=modernRates?.ToArray();var approvalBytes=modernApproval?.ToArray();
        string Hash(byte[] b)=>Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(b)).ToLowerInvariant();
        var modernPolicy=modernMoney?UefaModernFinancePolicy.Read(rateBytes!,approvalBytes!,Hash(rateBytes!),Hash(approvalBytes!)):null;
        foreach(int kind in new[]{1,2,4,5,6,7}){var site=UefaSaveProbePatch.Site(kind);owner.AssertOriginal(site.Address,site.Original);}
        owner.AssertOriginal(UefaPrivateLoadPatch.Begin,UefaPrivateLoadPatch.BeginOriginal);
        owner.AssertOriginal(UefaPrivateLoadPatch.End,UefaPrivateLoadPatch.EndOriginal);
        uint load=owner.Export(modernMoney?"fm08_uefa_private_modern_load_control":world3?"fm08_uefa_private_world_load_control":"fm08_uefa_private_load_control"),
            transport=owner.Export(modernMoney?"fm08_uefa_private_modern_capture":world3?"fm08_uefa_private_world_capture":"fm08_uefa_private_transport");
        byte[] h=owner.Read(load,UefaPrivateLoadMonitor.HeaderSize);
        if(BitConverter.ToUInt32(h)!=(modernMoney?UefaPrivateLoadMonitor.ModernAbi:world3?UefaPrivateLoadMonitor.WorldAbi:UefaPrivateLoadMonitor.Abi)
            ||BitConverter.ToUInt32(h,4)!=(modernMoney?UefaPrivateLoadMonitor.ModernSize:world3?UefaPrivateLoadMonitor.WorldSize:UefaPrivateLoadMonitor.Size))
            throw new InvalidDataException("Private module load-control layout mismatch");
        uint gate=owner.Allocate(UefaSaveBarrierPatch.Size),probes=owner.Allocate(UefaSaveProbePatch.StateSize);
        var gateData=new byte[UefaSaveBarrierPatch.Size];BitConverter.GetBytes(1).CopyTo(gateData,UefaSaveBarrierPatch.Enabled);
        owner.Write(gate,gateData);owner.Write(probes,new byte[UefaSaveProbePatch.StateSize]);
        UefaPrivateSaveMonitor? monitor=null;
        UefaDomainState Baseline(UefaWorldKey world){var state=requiredMoney?EmptyWorld(world):seed.Create(world);
            return modernMoney?UefaModernFinancialFacts.EnsurePolicy(state,rateBytes!,approvalBytes!):state;}
        monitor=new(owner.Read,owner.Write,gate,probes,transport,seed.Season,rules,Path.Combine(journals,"saves"),
            request=>UefaPrivateWorldIdentity.Current(monitor?.RegisteredWorld,request,databaseSource),
            Baseline,log,world3,modernMoney,modernMoney?capture=>(money??throw new InvalidOperationException("Money owner not armed")).RetainedForCapture(capture):null);
        if(annualRankInfo&&!modernMoney)throw new InvalidOperationException("Annual rank info requires the modern world channel");
        UefaPrivateRankInfoLoad? rankInfo=annualRankInfo?new(owner.Read,owner.Write,load,owner.Export("fm08_reputation_rankinfo_control")):null;
        saves=monitor;loads=new(owner.Read,owner.Write,load,saves,rules,databaseSource,Path.Combine(journals,"loads"),log,world3,coefficientLoad,modernMoney,rankInfo is null?null:rankInfo.Observe);
        uint annualControl=0;
        if(annualSource is not null){
            annualControl=owner.Export("fm08_uefa_annual_boundary_control");
            byte[] boundary=owner.Read(annualControl,UefaPrivateAnnualTransport.HeaderSize);
            if(BitConverter.ToUInt32(boundary)!=UefaPrivateAnnualTransport.Abi||BitConverter.ToUInt32(boundary,4)!=UefaPrivateAnnualTransport.Size
                ||BitConverter.ToUInt32(boundary,8)!=0)throw new InvalidDataException("Annual boundary is not an unarmed compatible private control");
            if(requiredMoney)owner.Write(annualControl,BitConverter.GetBytes(UefaPrivateAnnualTransport.ExtendedAbi));
            annual=new(owner.Read,owner.Write,annualControl,transport,load,saves,databaseSource,annualSource,log,world3,modernMoney,displayPublished,
                rankInfo is null?null:(domain,request,header)=>rankInfo.TryStagePlan(domain,annualControl,request,header));
        }
        annualControlAddress=annualControl;
        if(modernMoney){
            moneyControlAddress=owner.Export("fm08_uefa_private_money");var control=owner.Read(moneyControlAddress,80);
            if(control.Length!=80||BitConverter.ToUInt32(control)!=1||BitConverter.ToUInt32(control,4)!=UefaPrivateMoneyTransport.Size
                ||control.AsSpan(8).IndexOfAnyExcept((byte)0)>=0)throw new InvalidDataException("Money control is not fresh and disabled");
            money=new(owner.Read,owner.Write,moneyControlAddress,transport,saves,rateBytes!,approvalBytes!,AssertMoneyContext,modernTvSource!,log);
        }
        uint Code(Func<uint,byte[]> build)
        {
            uint at=owner.Allocate(4096);byte[] bytes=build(at);
            if(bytes.Length>4096)throw new InvalidDataException("Private hook payload exceeds its page");
            owner.Write(at,bytes);owner.Protect(at,bytes.Length,0x20);owner.Flush(at,bytes.Length);return at;
        }
        uint prepare=Code(at=>UefaSaveProbePatch.Build(at,probes,1));
        uint sleep=BitConverter.ToUInt32(owner.Read(UefaPrivateBootstrapPatch.SleepIat,4));
        uint barrier=Code(at=>UefaSaveBarrierPatch.Build(at,gate,sleep,load,owner.Export("fm08_uefa_private_capture"),prepare));
        var hooks=new System.Collections.Generic.List<(uint Site,byte[] Original,byte[] Replacement)>();
        var first=UefaSaveProbePatch.Site(1);hooks.Add((first.Address,first.Original,UefaSaveProbePatch.EntryJump(barrier,1)));
        foreach(int kind in new[]{2,4,5,6,7})
        {
            uint callback=kind==5?owner.Export("fm08_uefa_private_load_open"):0;
            uint at=Code(code=>UefaSaveProbePatch.Build(code,probes,kind,0,callback));
            var site=UefaSaveProbePatch.Site(kind);hooks.Add((site.Address,site.Original,UefaSaveProbePatch.EntryJump(at,kind)));
        }
        foreach(bool begin in new[]{true,false})
        {
            uint callback=owner.Export(begin?"fm08_uefa_private_load_begin":"fm08_uefa_private_load_end");
            uint observer=begin?diagnosticObservers.Begin:diagnosticObservers.End;
            uint code=Code(at=>UefaPrivateLoadPatch.Build(at,callback,begin,observer));
            uint site=begin?UefaPrivateLoadPatch.Begin:UefaPrivateLoadPatch.End;
            byte[] original=begin?UefaPrivateLoadPatch.BeginOriginal:UefaPrivateLoadPatch.EndOriginal;
            hooks.Add((site,original,UefaCompetitionPatch.BuildEntryJump(site,code,original.Length)));
        }
        foreach(var hook in hooks)owner.Install(hook.Site,hook.Original,hook.Replacement);
        if(requiredMoney){
            uint coefficient=owner.Export("fm08_uefa_coefficient_owner_control");byte[] coefficientHeader=owner.Read(coefficient,64);
            if(coefficientHeader.Length!=64||BitConverter.ToUInt32(coefficientHeader)!=1
                ||BitConverter.ToUInt32(coefficientHeader,4)!=UefaPrivateAnnualTransport.ProjectionRequest.ControlBytes
                ||coefficientHeader.AsSpan(8).IndexOfAnyExcept((byte)0)>=0)
                throw new InvalidDataException("Coefficient owner is not a fresh disabled compatible control");
            owner.Write(coefficient,BitConverter.GetBytes(2)); //explicit matched-load owner ABI2, same byte size
            owner.Write(coefficient+8,BitConverter.GetBytes(1));
            if(BitConverter.ToUInt32(owner.Read(coefficient+8,4))!=1)
                throw new InvalidDataException("Coefficient owner enable readback failed; bootstrap remains held");
            uint options=owner.Export("fm08_uefa_private_world_options");byte[] optionBytes=owner.Read(options,32);
            if(optionBytes.Length!=32||BitConverter.ToUInt32(optionBytes)!=1||BitConverter.ToUInt32(optionBytes,4)!=32
                ||optionBytes.AsSpan(8).IndexOfAnyExcept((byte)0)>=0)
                throw new InvalidDataException("Financial options are not a fresh unsealed compatible control");
            if(modernMoney){
                uint policyAddress=owner.Export("fm08_uefa_private_modern_policy");var policyInput=owner.Read(policyAddress,48);
                if(policyInput.Length!=48||BitConverter.ToUInt32(policyInput)!=1||BitConverter.ToUInt32(policyInput,4)!=48
                    ||policyInput.AsSpan(8).IndexOfAnyExcept((byte)0)>=0)throw new InvalidDataException("Modern policy input is not fresh");
                BitConverter.GetBytes(1).CopyTo(policyInput,8);Convert.FromHexString(modernPolicy!.Sha256).CopyTo(policyInput,16);
                owner.Write(policyAddress,policyInput);
                if(!owner.Read(policyAddress,48).AsSpan().SequenceEqual(policyInput))throw new InvalidDataException("Modern approved policy readback failed");
                owner.Write(moneyControlAddress+8,BitConverter.GetBytes(1));
                if(BitConverter.ToUInt32(owner.Read(moneyControlAddress+8,4))!=1)throw new InvalidDataException("Modern money enable readback failed");
            }
            owner.Write(options+8,BitConverter.GetBytes(worldModeFlags));
            if(!owner.Read(options+8,4).AsSpan().SequenceEqual(BitConverter.GetBytes(worldModeFlags)))
                throw new InvalidDataException("World3 mode readback failed; bootstrap remains held");
            log(modernMoney?"Modern financial World4/capture5/load5/annual2 and approved quote owner selected before consumers"
                :"Required World3 financial save/load and annual ABI2 explicitly selected before consumers");
        }
        if(annual is not null){owner.Write(annualControl+8,BitConverter.GetBytes(1));log("UEFA annual owner armed while bootstrap is held");}
        log("UEFA save capture/receipt and full-load begin/read/end hooks armed");
    }
    internal static UefaPrivateController Arm(UefaPrivateProcessOwner owner,UefaPrivateSeedState seed,string rules,
        string databaseSource,string journals,Action<string> log,Func<UefaAnnualOwnerContext,UefaAnnualOwnerDraft?>? annualSource=null,uint worldModeFlags=0,
        Func<UefaDomainState,byte[],bool>? coefficientLoad=null,byte[]? modernRates=null,byte[]? modernApproval=null,
        Func<UefaPrivateMoneyContext,UefaAnnualInputSnapshot>? modernTvSource=null,
        Action<UefaSeedingBook,uint,uint,Action>? displayPublished=null,(uint Begin,uint End) diagnosticObservers=default,bool annualRankInfo=false)
        =>new(owner,seed,rules,databaseSource,journals,log,annualSource,worldModeFlags,coefficientLoad,modernRates,modernApproval,modernTvSource,displayPublished,diagnosticObservers,annualRankInfo);

    private static UefaDomainState EmptyWorld(UefaWorldKey world)=>new(
        new(world,Array.Empty<UefaStageState>()),
        new(Array.Empty<UefaPairTable>(),Array.Empty<UefaFixtureState>(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),
        new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),
        new(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>()),
        new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()));

    internal void SeedDomesticInput(UefaAnnualInputSnapshot snapshot,uint? observedNativeEpoch=null)
    {
        uint nativeEpoch=observedNativeEpoch??saves.NativeEpoch;
        if(snapshot.Pid!=owner.ProcessId||nativeEpoch==0||snapshot.PackedDate!=BitConverter.ToUInt32(owner.Read(0x01B1EE14,4)))
            throw new InvalidDataException("Domestic observer source differs from held loaded world/date");
        domesticBasis=snapshot;domesticEpoch=nativeEpoch;domesticToken=BitConverter.ToUInt32(owner.Read(0x01911160,4));
        domesticSession=null;domesticDate=0;domesticKnown.Clear();domesticProblem=null;domesticRetryAfter=0;
    }
    internal UefaAnnualInputSnapshot.CompletedTable[] RetainedDomesticTables(UefaAnnualOwnerContext context)
    {
        AssertAnnualContext(context);
        if(domesticProblem is not null)throw new InvalidDataException("Domestic observation remains unresolved: "+domesticProblem);
        return UefaDomesticTableRetention.Tables(context.State,context.Checkpoint.Frozen.Read().CareerId);
    }
    private void ObserveDomesticTables()
    {
        var session=saves.Session;var basis=domesticBasis;
        if(session is null||basis is null||saves.AnnualPending||saves.MoneyPending||saves.NativeEpoch!=domesticEpoch
            ||saves.RegisteredWorld?.Token!=domesticToken||Environment.TickCount64<domesticRetryAfter)return;
        // The load control is zero while gameplay is released; active native
        // deserialization must never feed a previous session's observer.
        uint loadAddress=owner.Export(saves.ModernMoney?"fm08_uefa_private_modern_load_control":saves.World3?"fm08_uefa_private_world_load_control":"fm08_uefa_private_load_control");
        var loadHeader=owner.Read(loadAddress,20);
        if(BitConverter.ToUInt32(loadHeader,16)!=0)return;
        uint date=BitConverter.ToUInt32(owner.Read(0x01B1EE14,4));
        if(ReferenceEquals(session,domesticSession)&&date==domesticDate)return;
        try{
            if(!ReferenceEquals(session,domesticSession)){
                var checkpoint=session.Publisher.ReadPublished(saves.RuntimeEpoch);var snapshot=checkpoint.Frozen.Read();
                var domain=checkpoint.Frozen.Decode(saves.RegisteredWorld!);
                domesticKnown.Clear();foreach(var table in UefaDomesticTableRetention.Read(domain,snapshot.CareerId).Tables)domesticKnown.Add((table.CompetitionUid,table.Season));
                domesticSession=session;
            }
            var observed=UefaAnnualNativeInputReader.ReadCompletedTables(owner.Read,basis,date,domesticKnown);
            if(!ReferenceEquals(saves.Session,session)||saves.NativeEpoch!=domesticEpoch
                ||BitConverter.ToUInt32(owner.Read(0x01911160,4))!=domesticToken||BitConverter.ToUInt32(owner.Read(0x01B1EE14,4))!=date
                ||!owner.Read(loadAddress,20).AsSpan().SequenceEqual(loadHeader))return;
            if(observed.Length>0){
                int added=session.Publisher.RetainDomesticTables(saves.RuntimeEpoch,observed);
                foreach(var table in observed)domesticKnown.Add((table.CompetitionUid,table.Season));
                log("UEFA completed domestic tables retained: "+added+"; "+string.Join(", ",observed.Select(t=>$"COMP{t.CompetitionUid}/season{t.Season}/{t.Rows.Length}clubs")));
            }
            domesticDate=date;domesticProblem=null;
        }catch(Exception error){
            string message=error.GetBaseException().Message;
            if(message!=domesticProblem)log("UEFA domestic observation postponed: "+message);
            domesticProblem=message;domesticRetryAfter=Environment.TickCount64+250;
        }
    }
    internal void AssertAnnualContext(UefaAnnualOwnerContext context)
    {
        if(annualControlAddress==0||owner.Process.HasExited||saves.Session is null||saves.RegisteredWorld is null
            ||saves.NativeEpoch!=context.Request.NativeEpoch||saves.RuntimeEpoch!=context.Checkpoint.RuntimeEpoch)
            throw new InvalidDataException("Annual source is not bound to this owned native/publisher lifecycle");
        var current=saves.Session.Publisher.ReadPublished(saves.RuntimeEpoch);
        byte[] h=owner.Read(annualControlAddress,UefaPrivateAnnualTransport.HeaderSize);
        if(current.Revision!=context.Checkpoint.Revision||current.ProcessedEvent!=context.Request.Events
            ||!context.Request.Matches(h)||BitConverter.ToUInt32(h,12)!=1||BitConverter.ToInt32(h,16)!=1
            ||BitConverter.ToUInt32(h,56)!=0||BitConverter.ToUInt32(h,60)!=0
            ||BitConverter.ToUInt32(owner.Read(0x01911160,4))!=context.Request.WorldToken
            ||BitConverter.ToUInt32(owner.Read(0x01B1EE14,4))!=context.Request.PackedDate
            ||!owner.Read(checked(annualControlAddress+UefaPrivateAnnualTransport.CapturedOffset),UefaNativeFullImage.ByteLength)
                .AsSpan().SequenceEqual(context.Request.ReadCaptured())
            ||!JsonSerializer.SerializeToUtf8Bytes(saves.RegisteredWorld).AsSpan()
                .SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(context.State.Runs.World)))
            throw new InvalidDataException("Held annual source frame/world/date/publication changed");
    }
    internal void AssertLoadedCoefficientContext(UefaDomainState state,byte[] header)
    {
        uint load=owner.Export(saves.ModernMoney?"fm08_uefa_private_modern_load_control":"fm08_uefa_private_world_load_control");
        if(owner.Process.HasExited||!saves.World3&&!saves.ModernMoney||header.Length!=64
            ||BitConverter.ToUInt32(header)!=(saves.ModernMoney?UefaPrivateLoadMonitor.ModernAbi:UefaPrivateLoadMonitor.WorldAbi)
            ||BitConverter.ToUInt32(header,4)!=(saves.ModernMoney?UefaPrivateLoadMonitor.ModernSize:UefaPrivateLoadMonitor.WorldSize)||BitConverter.ToUInt32(header,8)!=7
            ||BitConverter.ToUInt32(header,16)!=1||BitConverter.ToUInt32(header,36)!=1||BitConverter.ToUInt32(header,40)!=1
            ||BitConverter.ToUInt32(header,44)!=0||BitConverter.ToUInt32(header,60)!=1
            ||!owner.Read(load,64).AsSpan().SequenceEqual(header)
            ||BitConverter.ToUInt32(owner.Read(0x01911160,4))!=BitConverter.ToUInt32(header,28)
            ||BitConverter.ToUInt32(owner.Read(0x01B1EE14,4))!=BitConverter.ToUInt32(header,32))
            throw new InvalidDataException("Coefficient source is outside this owned authenticated held load");
        _=UefaPrivateWorldIdentity.VerifyLoaded(state,BitConverter.ToUInt32(header,28),BitConverter.ToUInt32(header,32),databaseSourceSha256);
    }
    internal void AssertMoneyContext(UefaPrivateMoneyRequest request)
    {
        if(moneyControlAddress==0||owner.Process.HasExited||!saves.ModernMoney||saves.Session is null||saves.RegisteredWorld is null
            ||saves.NativeEpoch!=request.NativeEpoch||saves.RegisteredWorld.Token!=request.WorldToken
            ||saves.AnnualPending||saves.Session.PendingJournal is not null
            ||saves.Session.Publisher.ReadPublished(saves.RuntimeEpoch).ProcessedEvent>request.Events
            ||!request.Matches(owner.Read(moneyControlAddress,80))
            ||!request.ReadCaptured().AsSpan().SequenceEqual(owner.Read(moneyControlAddress+UefaPrivateMoneyTransport.SourceOffset,UefaNativeFullImage.ByteLength))
            ||BitConverter.ToUInt32(owner.Read(0x01911160,4))!=request.WorldToken
            ||BitConverter.ToUInt32(owner.Read(0x01B1EE14,4))!=request.PackedDate)
            throw new InvalidDataException("Money source is outside this owned held world/date/epoch/publication");
    }
    internal void Tick()
    {
        // Old close receipts are drained BEFORE a full load retires a session.
        // Loaded session adoption precedes any save request queued at return.
        saves.DrainObservations();loads.Tick();annual?.Tick();money?.Tick();ObserveDomesticTables();saves.HandleSaveRequest();
        string? problem=loads.Problem??annual?.Problem??money?.Problem??saves.Problem;
        if(problem is not null&&problem!=Problem){Volatile.Write(ref lastProblem,problem);log("UEFA controller problem: "+problem);}
    }
    internal void Run()
    {
        while(!owner.Process.HasExited)
        {
            try{Tick();}
            catch(Exception error)
            {
                string problem="UEFA monitor stopped; pending save/load will remain blocked: "+error.GetBaseException().Message;
                Volatile.Write(ref lastProblem,problem);log(problem);return;
            }
            Thread.Sleep(10);
        }
        log("Owned FM process exited");
    }
    public void Dispose()=>loads.Dispose();
}
