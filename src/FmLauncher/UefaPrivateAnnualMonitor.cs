using System;
using System.IO;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

internal sealed record UefaAnnualOwnerContext(UefaPrivateAnnualRequest Request,UefaPublishedCheckpoint Checkpoint,
    UefaDomainState State);
// Provider collects actual inputs while the native thread is held. The ONLY
// randomness it receives is the once-only native factor batch. All policy and
// missing-source decisions must be resolved before enabling this owner.
internal sealed record UefaAnnualOwnerDraft(int FactorCount,Func<byte[],UefaSeedingBook?> Complete,
    Func<UefaDomainState?>? PreparedClosedState=null,
    Func<UefaNativeCoefficientProjectionImage.Receipt?>? ProjectionReceipt=null);

internal sealed class UefaPrivateAnnualMonitor
{
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint control,transport,loadControl;
    private readonly UefaPrivateSaveMonitor saves;
    private readonly string source;
    private readonly Func<UefaAnnualOwnerContext,UefaAnnualOwnerDraft?> provider;
    private readonly Action<string> log;
    private readonly Action<UefaSeedingBook,uint,uint,Action>? displayPublished;
    private readonly Func<UefaDomainState,UefaPrivateAnnualRequest,byte[],bool>? rankInfoStage;
    private readonly bool world3;
    private readonly bool modernMoney;
    private bool RequiredMoney=>world3||modernMoney;
    private UefaPrivateAnnualRequest? request;
    private UefaAnnualOwnerContext? context;
    private UefaAnnualOwnerDraft? draft;
    private UefaSeedingBook? prepared;
    private UefaDomainState? preparedClosedState;
    private UefaNativeCoefficientProjectionImage.Receipt? projectionReceipt;
    private byte[]? frozenFactors;
    private uint handled;
    private bool submitted;
    private UefaPublishedCheckpoint? retainedAnnual;
    internal string? Problem {get;private set;}

    internal UefaPrivateAnnualMonitor(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint control,uint transport,
        uint loadControl,UefaPrivateSaveMonitor saves,string databaseSourceSha256,
        Func<UefaAnnualOwnerContext,UefaAnnualOwnerDraft?> provider,Action<string> log,bool world3=false,bool modernMoney=false,
        Action<UefaSeedingBook,uint,uint,Action>? displayPublished=null,
        Func<UefaDomainState,UefaPrivateAnnualRequest,byte[],bool>? rankInfoStage=null)
    {if(world3&&modernMoney||world3!=saves.World3||modernMoney!=saves.ModernMoney)throw new InvalidOperationException("Annual/save money modes differ");
        this.read=read;this.write=write;this.control=control;this.transport=transport;this.loadControl=loadControl;
        if(rankInfoStage is not null&&!modernMoney)throw new InvalidOperationException("Annual rank info requires the modern world channel");
        this.saves=saves;source=databaseSourceSha256;this.provider=provider;this.log=log;this.world3=world3;this.modernMoney=modernMoney;this.displayPublished=displayPublished;this.rankInfoStage=rankInfoStage;}
    private static uint U(byte[] h,int at)=>BitConverter.ToUInt32(h,at);
    private static int I(byte[] h,int at)=>BitConverter.ToInt32(h,at);
    private byte[] Header()
    {
        byte[] h=read(control,UefaPrivateAnnualTransport.HeaderSize);
        if(h.Length!=UefaPrivateAnnualTransport.HeaderSize||U(h,0)!=(RequiredMoney?UefaPrivateAnnualTransport.ExtendedAbi:UefaPrivateAnnualTransport.Abi)
            ||U(h,4)!=UefaPrivateAnnualTransport.Size)throw new InvalidDataException("Wrong annual control ABI");return h;
    }
    internal void Tick()
    {
        if(Problem is not null)return;
        try{
            byte[] h=Header();if(U(h,8)==0)return;
            if(I(h,16)<0)throw new InvalidDataException("Native annual preparation blocked: "+I(h,16));
            if(request is null){
                if(I(h,16)!=1||U(h,20)==handled)return;
                if(!saves.CanBeginLoad)throw new InvalidOperationException("Unresolved save/load prevents annual allocation");
                saves.AnnualPending=true;
                uint loadGeneration=BitConverter.ToUInt32(read(loadControl+12,4));
                request=UefaPrivateAnnualTransport.ReadRequest(read,control,r=>{
                    var world=UefaPrivateWorldIdentity.Current(saves.RegisteredWorld,r.WorldToken,r.PackedDate,source);
                    return saves.BindAnnualSource(r,loadGeneration,world);
                },RequiredMoney);
                var capture=modernMoney?UefaPrivateTransportReader.ReadModern(read,transport):UefaPrivateTransportReader.Read(read,transport,world3);
                var checkpoint=saves.SynchronizeAnnualSource(request,capture);
                // Frozen owns exact validated section bytes and returns detached graphs.
                var state=checkpoint.Frozen.Decode(saves.RegisteredWorld!);
                context=new(request,checkpoint,state);
            }
            if(!submitted&&(!request.Matches(h)||U(h,12)!=1||I(h,16)!=1||U(h,56)!=0||U(h,60)!=0
                ||!read(checked(control+UefaPrivateAnnualTransport.CapturedOffset),UefaNativeFullImage.ByteLength)
                    .AsSpan().SequenceEqual(request.ReadCaptured())))
                throw new InvalidDataException("Held annual source changed while its score/projection/input preparation was pending");
            if(draft is null){
                // A closed-season score/projection request can await the same
                // held native thread BEFORE allocation/factor budgeting. Keep
                // the authenticated context, never recollect its source or RNG.
                draft=provider(context!);
                if(draft is null)return;
                if(draft.FactorCount is <0 or >UefaPrivateAnnualTransport.SampleCapacity||draft.Complete is null)
                    throw new InvalidDataException("Annual fallback factor budget is invalid");
                if(draft.FactorCount>0)UefaPrivateAnnualTransport.RequestSamples(read,write,control,request,draft.FactorCount);
                log("UEFA annual allocation held for "+request.TargetYear+"; native fallback factors="+draft.FactorCount);
            }
            if(!submitted){
                if(draft is null)throw new InvalidDataException("Missing held annual allocation draft");
                byte[]? factors=frozenFactors??(draft!.FactorCount==0?Array.Empty<byte>():UefaPrivateAnnualTransport.ReadSamples(read,control,request));
                if(factors is null)return;
                if(factors.Length!=draft.FactorCount)throw new InvalidDataException("Annual factor batch differs from the exact input pool");
                frozenFactors??=factors.ToArray();
                var value=draft.Complete(frozenFactors.ToArray());
                if(value is null)return; // explicit held native initialization still pending; never redraw factors
                // Detach every nested array/extension before committing native
                // bytes; caller aliases cannot mutate the later publication.
                prepared=JsonSerializer.Deserialize<UefaSeedingBook>(JsonSerializer.SerializeToUtf8Bytes(value))
                    ??throw new InvalidDataException("Unreadable prepared annual allocation");
                var plan=prepared.AnnualAccessPlans?.Single(p=>p.Season==request.TargetYear)
                    ??throw new InvalidDataException("Missing unique prepared annual plan");
                UefaSeasonAccessPlanner.ValidateFrozen(plan,prepared);
                preparedClosedState=draft.PreparedClosedState?.Invoke();
                projectionReceipt=draft.ProjectionReceipt?.Invoke();
                bool modern=RequiredMoney&&plan.Extra?.ContainsKey("VerifiedSingleSeasonEpsSources")==true;
                if(modern&&(projectionReceipt is null||(request.Initial?
                    preparedClosedState is not null||projectionReceipt.ProjectionMode!=UefaNativeCoefficientProjectionImage.Mode.InitialCache20:
                    preparedClosedState is null||projectionReceipt.ProjectionMode!=UefaNativeCoefficientProjectionImage.Mode.ClosureExact)))
                    throw new InvalidDataException("Modern annual allocation has no verified native coefficient commit");
                if(preparedClosedState is not null){
                    if(!RequiredMoney||request.Initial||projectionReceipt is null)
                        throw new InvalidDataException("Closed coefficient state cannot enter a legacy/initial publication");
                    preparedClosedState=UefaDomainCodec.Detach(preparedClosedState);
                    var closure=preparedClosedState.Accounting.Extra![UefaCoefficientSeasonAccounting.ClosureKey]
                        .Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()!.Single(e=>e.Receipt.Season==request.SourceYear);
                    preparedClosedState=UefaCoefficientProjectionReceipts.StoreClosed(preparedClosedState,projectionReceipt,
                        UefaCoefficientPolicy.FromFrozen(closure.Receipt.FrozenPolicy));
                    foreach(var fixture in preparedClosedState.Draws.Fixtures.Where(f=>f.Key.Stage.Season==request.SourceYear))
                        if(fixture.Extra?.TryGetValue(UefaCoefficientSeasonAccounting.NativeLegOrderKey,out var orderValue)==true){
                            var order=orderValue.Deserialize<UefaCoefficientSeasonAccounting.NativeLegOrder>()
                                ??throw new InvalidDataException("Missing native played leg-order receipt");
                            log($"UEFA native played leg order retained: cup{fixture.Key.Stage.CompetitionUid} season{request.SourceYear} stage{fixture.Key.Stage.Stage} slot{fixture.Key.Slot}; logical leg1 {order.FirstPlayed:yyyy-MM-dd}, leg2 {order.SecondPlayed:yyyy-MM-dd}; archive {order.ArchiveSha256}");
                        }
                }
                var image=UefaNativeFullImage.Read(request.ReadCaptured(),context!.State.Seeding,request.ExtendedProtocol);
                UefaAnnualHistoryReceipt? receipt=image.Annual is null?null:UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(
                    context.Checkpoint,context.State.Runs.World,saves.RuntimeEpoch,saves.NativeEpoch,request.ReadCaptured());
                UefaPrivateAnnualTransport.Submit(read,write,control,request,plan,receipt);submitted=true;return;
            }
            h=Header();
            if(!request.Matches(h))throw new InvalidDataException("Annual world/generation changed before publication");
            if(I(h,16)==1&&U(h,52)==1)return;
            if(U(h,12)!=0||I(h,16)!=2||U(h,52)!=1||I(h,56)!=1)
                throw new InvalidDataException("Native annual preparation has no successful publication receipt");
            if(retainedAnnual is null){
            var next=modernMoney?UefaPrivateTransportReader.TryReadModernAfter(read,transport,request.NativeEpoch,checked(request.Events+1))
                :UefaPrivateTransportReader.Read(read,transport,world3);
            if(next is null)return; // native phase2 precedes its stable prepared capture; no publication/ACK yet
            var header=UefaNativeFullImage.Header(next.FullRawBytes);
            if(next.Abi<2||next.Epoch!=request.NativeEpoch||header.Season!=request.SourceYear
                ||next.Watermark!=checked(request.Events+1))throw new InvalidDataException("Native annual prepared frame is not the held next event");
            if(modernMoney)UefaNativeCheckpointBridge.PublishNextWorld4Annual(saves.Session!.Publisher,saves.RuntimeEpoch,saves.NativeEpoch,
                next.Bytes,prepared!,request.PackedDate,preparedClosedState,projectionReceipt);
            else if(world3)UefaNativeCheckpointBridge.PublishNextWorldAnnual(saves.Session!.Publisher,saves.RuntimeEpoch,saves.NativeEpoch,
                next.Bytes,prepared!,request.PackedDate,preparedClosedState,projectionReceipt);
            else UefaNativeCheckpointBridge.PublishNextAnnual(saves.Session!.Publisher,saves.RuntimeEpoch,saves.NativeEpoch,
                next.Bytes,prepared!,request.PackedDate);
            retainedAnnual=saves.Session!.Publisher.ReadPublished(saves.RuntimeEpoch);
            }
            byte[] after=Header();
            if(!h.AsSpan().SequenceEqual(after))throw new InvalidDataException("Annual gate changed before managed publication acknowledgement");
            if(rankInfoStage is not null){
                var published=saves.Session!.Publisher.ReadPublished(saves.RuntimeEpoch);
                if(published.Revision!=retainedAnnual.Revision||published.ProcessedEvent!=checked(request.Events+1))
                    throw new InvalidDataException("Annual publisher changed before rank-info staging");
                if(!rankInfoStage(retainedAnnual.Frozen.Decode(saves.RegisteredWorld!),request,h))return;
            }
            displayPublished?.Invoke(prepared!,request.NativeEpoch,request.WorldToken,()=>{
                if(!h.AsSpan().SequenceEqual(Header()))throw new InvalidDataException("Annual display source is no longer held");
            });
            // Native wrapper is STILL held before D648F0 clears old stages.
            // Only a successful atomic publisher transaction releases it.
            write(control+52,BitConverter.GetBytes(3));handled=request.Generation;
            log("UEFA "+request.TargetYear+" annual plan retained; native reset publication acknowledged");
            request=null;context=null;draft=null;prepared=null;preparedClosedState=null;projectionReceipt=null;frozenFactors=null;submitted=false;retainedAnnual=null;saves.AnnualPending=false;
        }catch(Exception e){
            Problem=e.GetBaseException().Message;saves.AnnualPending=true;saves.RejectAnnual(Problem);
            log("UEFA annual owner BLOCKED before native reset: "+Problem);
        }
    }
}
