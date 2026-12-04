using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;

namespace FmLauncher;

// One private held owner, not an attach endpoint or publisher. All native IO
// uses the caller's trusted callbacks; no Python, file capture or game RNG here.
internal sealed class UefaAnnualNativeOwnerSource
{
    internal const string ProjectionReceiptKey="CoefficientProjectionReceipt",ProjectionPolicyKey="CoefficientProjectionPolicy";
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint annual,projection;
    private readonly byte[] registry;
    private readonly UefaAccessList access;
    private readonly UefaCoefficientPolicy policy;
    private readonly int pid;
    private readonly string executable;
    private readonly Action<UefaAnnualOwnerContext> assertSource;
    private readonly Func<UefaAnnualOwnerContext,UefaTitleholder[]> initialHolders;
    private readonly Func<UefaAnnualOwnerContext,int> earliest;
    private readonly Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot.CompletedTable[]> retained;
    private readonly UefaFirstDrawCoefficients? firstDraw;
    private readonly UefaInitialDomesticResults? initialDomestic;
    private readonly Action<UefaAnnualInputSnapshot>? domesticObserved;
    private readonly uint ownerAbi;
    private UefaAnnualOwnerContext? active;
    private string? contextKey;
    private Guid career;
    private uint generation,serial;
    private UefaPrivateAnnualTransport.ScoreArchiveRequest? archive;
    private UefaPrivateAnnualTransport.ProjectionRequest? projected;
    private UefaPrivateAnnualTransport.CoefficientRequest? initialized;
    private UefaNativeCoefficientProjectionImage.Request? projectionPlan;
    private UefaNativeCoefficientProjectionImage.Receipt? projectionReceipt;
    private UefaDomainState? closedState;
    private UefaCoefficientSeasonAccounting.Envelope? closure;
    private UefaAnnualOwnerDraft? draft;
    private UefaSeedingBook? completedBook;
    private UefaAnnualInputSnapshot? before;
    private bool faulted;
    internal UefaDomainState? PreparedClosedState=>closedState is null||projectionReceipt is null?null:Detach(closedState);
    internal UefaNativeCoefficientProjectionImage.Receipt? ProjectionReceipt=>projectionReceipt is null?null:Clone(projectionReceipt);

    internal UefaAnnualNativeOwnerSource(Func<uint,int,byte[]> readMemory,Action<uint,byte[]> writeMemory,uint annualAddress,uint projectionAddress,
        byte[] reviewedRegistry,UefaAccessList access,UefaCoefficientPolicy policy,int trustedPid,string trustedExecutableSha256,
        Action<UefaAnnualOwnerContext> assertHeldSource,Func<UefaAnnualOwnerContext,UefaTitleholder[]> configuredInitialHolders,
        Func<UefaAnnualOwnerContext,int> earliestCompletedSeason,
        Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot.CompletedTable[]>? retainedTables=null,
        UefaFirstDrawCoefficients? firstDrawCoefficients=null,uint nativeOwnerAbi=1,UefaInitialDomesticResults? initialDomesticResults=null,
        Action<UefaAnnualInputSnapshot>? domesticSnapshotObserved=null)
    {
        ArgumentNullException.ThrowIfNull(readMemory);ArgumentNullException.ThrowIfNull(writeMemory);ArgumentNullException.ThrowIfNull(reviewedRegistry);
        ArgumentNullException.ThrowIfNull(access);ArgumentNullException.ThrowIfNull(policy);ArgumentNullException.ThrowIfNull(assertHeldSource);
        ArgumentNullException.ThrowIfNull(configuredInitialHolders);ArgumentNullException.ThrowIfNull(earliestCompletedSeason);
        Need(trustedPid>0&&string.Equals(trustedExecutableSha256,UefaAnnualInputSnapshot.ExecutableSha256,StringComparison.OrdinalIgnoreCase),"trusted PID/pinned EXE required");
        ulong aEnd=(ulong)annualAddress+UefaPrivateAnnualTransport.Size,pEnd=(ulong)projectionAddress+UefaPrivateAnnualTransport.ProjectionRequest.ControlBytes;
        Need(annualAddress>=0x10000&&projectionAddress>=0x10000&&(annualAddress&3)==0&&(projectionAddress&3)==0&&aEnd<=0x100000000UL&&pEnd<=0x100000000UL
            &&(aEnd<=projectionAddress||pEnd<=annualAddress),"bounded distinct aligned control addresses required");
        _=policy.ExportFrozen();read=readMemory;write=writeMemory;annual=annualAddress;projection=projectionAddress;registry=reviewedRegistry.ToArray();
        this.access=access;this.policy=policy;pid=trustedPid;executable=trustedExecutableSha256;assertSource=assertHeldSource;
        Need(nativeOwnerAbi is 1 or 2,"explicit native coefficient owner ABI required");ownerAbi=nativeOwnerAbi;
        initialHolders=configuredInitialHolders;earliest=earliestCompletedSeason;retained=retainedTables??(_=>Array.Empty<UefaAnnualInputSnapshot.CompletedTable>());firstDraw=firstDrawCoefficients;initialDomestic=initialDomesticResults;
        domesticObserved=domesticSnapshotObserved;
    }
    private static void Need(bool valid,string why){if(!valid)throw new InvalidDataException("UEFA actual annual owner source: "+why);}
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static T Clone<T>(T value)=>JsonSerializer.Deserialize<T>(JsonSerializer.SerializeToUtf8Bytes(value))??throw new InvalidDataException("Null annual owner value");
    private static UefaDomainState Detach(UefaDomainState state)=>new(Clone(state.Runs),Clone(state.Draws),Clone(state.Discipline),Clone(state.Seeding),Clone(state.Accounting))
        {UnknownSections=state.UnknownSections.ToDictionary(p=>p.Key,p=>p.Value.ToArray())};
    // Preserve every mutable field/byte in the held-context identity while
    // avoiding repeatedly base64-encoding the multi-megabyte native image.
    // This is a fingerprint representation only, never a save-format change.
    internal static string HeldStateFingerprint(UefaDomainState value)
    {
        ArgumentNullException.ThrowIfNull(value);
        var native=value.Runs.NativeCheckpoint;
        var metadata=native is null?value:value with{Runs=value.Runs with{NativeCheckpoint=native with{Image=Array.Empty<byte>()}}};
        return Hash(JsonSerializer.SerializeToUtf8Bytes(new{Metadata=Hash(JsonSerializer.SerializeToUtf8Bytes(metadata)),
            NativeImageBytes=native?.Image.Length??-1,NativeImageSha256=native is null?null:Hash(native.Image),
            Unknown=value.UnknownSections.OrderBy(p=>p.Key).Select(p=>new{p.Key,Sha=Hash(p.Value)})}));
    }
    private static string Key(UefaAnnualOwnerContext c)=>Hash(JsonSerializer.SerializeToUtf8Bytes(new{
        c.Checkpoint.RuntimeEpoch,c.Checkpoint.ProcessedEvent,c.Checkpoint.Revision,Frozen=Hash(c.Checkpoint.Frozen.CopyEncoded()),
        c.Request.Generation,c.Request.NativeEpoch,c.Request.Events,c.Request.SourceYear,c.Request.TargetYear,c.Request.WorldToken,c.Request.PackedDate,c.Request.Initial,
        Full=Hash(c.Request.ReadCaptured()),State=HeldStateFingerprint(c.State),Unknown=c.State.UnknownSections.OrderBy(p=>p.Key).Select(p=>new{p.Key,Sha=Hash(p.Value)})}));
    private void Assert()
    {
        Need(!faulted&&active is not null,"refused or absent authenticated pending context");assertSource(active!);
        Need(contextKey==Key(active!),"publisher/career/state/source changed during held preparation");
    }
    private T Guard<T>(Func<T> action){Assert();try{return action();}finally{Assert();}}
    private void Start(UefaAnnualOwnerContext context)
    {
        assertSource(context);Need(context.Request.ExtendedProtocol,"actual projection owner requires explicit ABI2");
        var snapshot=context.Checkpoint.Frozen.Read();
        Need(context.Checkpoint.RuntimeEpoch!=Guid.Empty&&context.Checkpoint.Revision==snapshot.RevisionId&&string.Equals(snapshot.ExecutableSha256,UefaAnnualInputSnapshot.ExecutableSha256,StringComparison.OrdinalIgnoreCase),
            "actual publisher checkpoint identity required");
        Need(context.Checkpoint.ProcessedEvent==context.Request.Events&&context.State.Runs.World.Token==context.Request.WorldToken,
            "publisher event/native source watermark or actual world token mismatch");
        var decoded=context.Checkpoint.Frozen.Decode(context.State.Runs.World);
        Need(Hash(JsonSerializer.SerializeToUtf8Bytes(decoded))==Hash(JsonSerializer.SerializeToUtf8Bytes(context.State))
            &&decoded.UnknownSections.Count==context.State.UnknownSections.Count&&decoded.UnknownSections.All(p=>context.State.UnknownSections.TryGetValue(p.Key,out var value)&&p.Value.SequenceEqual(value)),
            "owner context differs from its immutable publisher state");
        if(active is not null){
            Need(completedBook is not null&&context.Request.Generation>generation&&snapshot.CareerId==career,"pending source replacement/reload or nonmonotonic generation unsupported");
        }
        active=context;contextKey=Key(context);generation=context.Request.Generation;career=snapshot.CareerId;
        archive=null;projected=null;initialized=null;projectionPlan=null;projectionReceipt=null;closedState=null;closure=null;draft=null;completedBook=null;before=null;
        UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(context.State);
        Need(context.State.Accounting.Extra is null||!context.State.Accounting.Extra.TryGetValue(UefaCoefficientSeasonAccounting.ClosureKey,out var entries)
            ||!(entries.Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()??throw new InvalidDataException("Null season closures")).Any(e=>e.Receipt.Season==context.Request.SourceYear),
            "existing current-season closure requires unsupported native AFTER/reload adoption; do not reapply a year");
        Need(!(context.State.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).Any(p=>p.Season==context.Request.TargetYear),
            "existing target-season plan requires explicit persisted projection/adoption binding");
        var full=UefaNativeFullImage.Read(context.Request.ReadCaptured(),context.State.Seeding,true);
        Need(full.Epoch==context.Request.NativeEpoch&&full.Watermark==context.Request.Events&&full.Season==context.Request.SourceYear,"held current Full mismatch");
        if(context.Request.Initial)Need(context.Request.TargetYear==full.Season&&full.InitialQualifyingPending&&full.AnnualFlags==4&&full.Annual is null&&full.Watermark==0,"initial owner requires untouched source4");
        else Need(context.Request.TargetYear==full.Season+1&&full.Annual is not null&&full.AnnualFlags is 3 or 7
            &&full.Phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23),"ordinary owner requires actual19 qualifications and three completed finals");
        Assert();
    }
    private UefaNativeCoefficientProjectionImage.Identity Identity()
    {
        Need(serial<uint.MaxValue,"projection command serial overflow");serial++;
        // Cryptographic identity only; not a sporting RNG or a fallback factor.
        byte[] nonce=RandomNumberGenerator.GetBytes(32);ulong operation=BitConverter.ToUInt64(SHA256.HashData(nonce.Concat(System.Text.Encoding.UTF8.GetBytes(contextKey!)).ToArray()),0);
        if(operation==0)operation=1;var r=active!.Request;return new(r.SourceYear,r.NativeEpoch,r.WorldToken,r.Generation,serial,operation);
    }
    private UefaAnnualInputSnapshot ReadBefore()
    {
        var source=active!;var value=Guard(()=>UefaAnnualNativeInputReader.ReadSnapshot(read,registry,pid,source.Request.PackedDate,executable));
        Need(new[]{1301394,1301396,99000001}.All(uid=>value.Competitions.Any(c=>c.Uid==uid&&c.Actual&&c.Season==source.Request.SourceYear)),
            "actual three UEFA COMP years missing/differ before native projection");domesticObserved?.Invoke(value);return value;
    }
    internal UefaAnnualOwnerDraft? Prepare(UefaAnnualOwnerContext context)
    {
        Need(!faulted,"previous source/operation refusal requires owner hold, not a retry with changed inputs");
        try{return PrepareCore(context);}catch{faulted=true;throw;}
    }
    private UefaAnnualOwnerDraft? PrepareCore(UefaAnnualOwnerContext context)
    {
        ArgumentNullException.ThrowIfNull(context);
        if(active is null||context.Request.Generation!=generation)Start(context);
        else Need(Key(context)==contextKey,"conflicting repeated generation/publisher context");
        Assert();if(draft is not null)return draft;
        var source=active!;var request=source.Request;
        if(projectionPlan is null){
            if(!request.Initial){
                archive??=Guard(()=>new UefaPrivateAnnualTransport.ScoreArchiveRequest(read,write,annual,request));
                var scores=Guard(()=>archive.Poll());if(scores is null)return null;
                before??=ReadBefore();
                var full=UefaNativeFullImage.Read(request.ReadCaptured(),source.State.Seeding,true);
                var actual=UefaCoefficientSeasonAccounting.BindActualArchive(source.State,policy,full,scores.Bytes,request.PackedDate);
                var calculated=UefaCoefficientSeasonAccounting.Close(policy,actual,full,scores.Bytes,UefaCoefficientSeasonAccounting.ReadBaseline(before,request.SourceYear));
                closedState=UefaCoefficientSeasonAccounting.Update(actual,calculated,policy);closure=calculated.ClosedSeason;
                projectionPlan=UefaNativeCoefficientProjectionImage.EncodeClosure(before,closedState,closure,Identity());
            }else{
                before??=ReadBefore();
                projectionPlan=UefaNativeCoefficientProjectionImage.EncodeInitial(before,policy,Identity());
            }
            projected=Guard(()=>new UefaPrivateAnnualTransport.ProjectionRequest(read,write,annual,projection,request,projectionPlan,ownerAbi));
        }
        projectionReceipt??=Guard(()=>projected!.Poll());if(projectionReceipt is null)return null;
        var working=closedState is null?source:source with{State=closedState};
        var provider=new UefaAnnualNativeProvider(read,registry,access,pid,executable,_=>Assert(),
            _=>Guard(()=>earliest(source)),(_,_)=>closedState is null?throw new InvalidDataException("No actual closed EPS"):UefaCoefficientSeasonAccounting.ReadEps(closedState,policy,request.TargetYear),
            _=>Guard(()=>initialHolders(source)),(_,original,year,selected)=>{
                Assert();Need(year==request.TargetYear,"native selected cohort year changed");
                if(initialized is null)initialized=Guard(()=>new UefaPrivateAnnualTransport.CoefficientRequest(read,write,annual,request,original,selected));
                Need(initialized.SourceSnapshotSha256==original.SnapshotSha256&&initialized.Selected.SequenceEqual(selected),"selected cohort/source changed while native init pending");
                return Guard(()=>initialized.Poll());
            },_=>Guard(()=>retained(source)),firstDraw,initialDomestic);
        var prepared=Guard(()=>provider.Prepare(working));
        UefaSeedingBook? CompleteCore(byte[] factors)
        {
            Assert();var value=prepared.Complete(factors);Assert();if(value is null)return null;
            if(completedBook is null){
                var detached=Clone(value);var plans=detached.AnnualAccessPlans??throw new InvalidDataException("Prepared annual plan absent");
                var plan=plans.Single(p=>p.Season==request.TargetYear);var extra=plan.Extra is null?new Dictionary<string,JsonElement>():new(plan.Extra);
                Need(!extra.ContainsKey(ProjectionReceiptKey)&&!extra.ContainsKey(ProjectionPolicyKey),"projection provenance already supplied by another owner");
                extra[ProjectionReceiptKey]=JsonSerializer.SerializeToElement(projectionReceipt);extra[ProjectionPolicyKey]=JsonSerializer.SerializeToElement(policy.ExportFrozen());
                plan=plan with{Extra=extra};detached=detached with{AnnualAccessPlans=plans.Select(p=>p.Season==plan.Season?plan:p).ToArray()};
                UefaSeasonAccessPlanner.ValidateFrozen(plan,detached);_=UefaNativeQualifyingMetadata.Encode(plan);completedBook=Clone(detached);
            }
            Assert();return Clone(completedBook);
        }
        UefaSeedingBook? Complete(byte[] factors){try{return CompleteCore(factors);}catch{faulted=true;throw;}}
        draft=new(prepared.FactorCount,Complete,()=>PreparedClosedState,()=>ProjectionReceipt);Assert();return draft;
    }
}
