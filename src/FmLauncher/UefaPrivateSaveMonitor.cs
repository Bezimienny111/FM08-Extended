using System;
using System.IO;
using System.Linq;
using System.Text;

namespace FmLauncher;

// One polling controller, with synchronous game-thread capture/journal/ACK.
// Memory delegates belong to the newly created process; never attach by PID.
internal sealed class UefaPrivateSaveMonitor
{
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint gate, probes, transport;
    private readonly Func<UefaSaveRequest,UefaWorldKey> worldProvider;
    private readonly Func<UefaWorldKey,UefaDomainState> baseline;
    private readonly string journals, rules;
    private readonly int season;
    private readonly bool world3;
    private readonly bool modernMoney;
    private readonly Func<UefaCapturedNativeState,UefaModernFinancialFacts.Retained[]>? modernFactReceipts;
    private bool RequiredMoney=>world3||modernMoney;
    private readonly Action<string> log;
    private int consumed;
    private uint handled, nativeEpoch, generation;
    private Guid epoch;
    private UefaWorldKey? world;
    // At most one private byte-for-byte witness for this owned publisher.
    // Never retain mutable domain graphs or reuse validation across revisions,
    // save dates, native epochs or sessions. Only the money-source path uses it.
    private UefaSaveSession? moneySourceSession;
    private Guid moneySourceRevision, moneySourceEpoch;
    private uint moneySourceNativeEpoch, moneySourceDate;
    private ulong moneySourceEvents;
    private byte[]? moneySourceBytes, moneySourceCalendar;
    internal int IdenticalMoneySourcesReused {get;private set;}
    internal UefaSaveSession? Session { get; private set; }
    internal UefaWorldKey? RegisteredWorld => world;
    internal Guid RuntimeEpoch=>epoch;
    internal bool World3=>world3;
    internal bool ModernMoney=>modernMoney;
    internal uint NativeEpoch=>nativeEpoch;
    internal bool AnnualPending {get;set;}
    internal bool MoneyPending {get;set;}
    internal string? Problem { get; private set; }
    internal Action<UefaNativeSaveEvent>? Observed { get; set; }
    internal bool CanBeginLoad => Problem is null && Session?.PendingJournal is null && !AnnualPending&&!MoneyPending;
    private void ResetMoneySourceWitness()
    {
        moneySourceSession=null;moneySourceBytes=null;moneySourceCalendar=null;
        moneySourceRevision=moneySourceEpoch=Guid.Empty;moneySourceNativeEpoch=moneySourceDate=0;moneySourceEvents=0;
    }
    internal UefaPublishedCheckpoint SynchronizeMoneySource(UefaPrivateMoneyRequest request,UefaCapturedNativeState capture)
    {
        if(!modernMoney||Problem is not null||AnnualPending||Session is null||Session.PendingJournal is not null
            ||world is null||world.Token!=request.WorldToken||request.NativeEpoch!=nativeEpoch||capture.Abi!=5
            ||capture.Epoch!=nativeEpoch||capture.Watermark!=request.Events||!capture.FullRawBytes.SequenceEqual(request.ReadCaptured()))
            throw new InvalidDataException("Held money source differs from this owned current publisher/capture");
        var published=Session.Publisher.ReadPublished(epoch);
        bool sameCalendar=moneySourceCalendar is null?capture.Calendar is null:
            capture.Calendar is not null&&moneySourceCalendar.AsSpan().SequenceEqual(capture.Calendar);
        if(ReferenceEquals(moneySourceSession,Session)&&moneySourceEpoch==epoch&&moneySourceNativeEpoch==nativeEpoch
            &&moneySourceDate==request.PackedDate&&moneySourceEvents==request.Events&&moneySourceRevision==published.Revision
            &&moneySourceBytes is not null&&moneySourceBytes.AsSpan().SequenceEqual(capture.Bytes)&&sameCalendar){
            // A new retained fact can require publication even with the same
            // native bytes; never hide it behind a matching sporting image.
            var receipts=modernFactReceipts?.Invoke(capture with{Bytes=capture.Bytes.ToArray(),Calendar=capture.Calendar?.ToArray()})
                ??Array.Empty<UefaModernFinancialFacts.Retained>();
            var confirmed=Session.Publisher.ReadPublished(epoch);
            if(receipts.Length==0&&ReferenceEquals(moneySourceSession,Session)&&confirmed.Revision==moneySourceRevision){
                var exact=Session.Publisher.FreezeAtCheckpoint(epoch,request.Events);
                IdenticalMoneySourcesReused++;
                return exact;
            }
        }
        PublishCapture(capture,request.PackedDate);
        var result=Session.Publisher.FreezeAtCheckpoint(epoch,request.Events);
        moneySourceSession=Session;moneySourceEpoch=epoch;moneySourceNativeEpoch=nativeEpoch;
        moneySourceDate=request.PackedDate;moneySourceEvents=request.Events;moneySourceRevision=result.Revision;
        moneySourceBytes=capture.Bytes.ToArray();moneySourceCalendar=capture.Calendar?.ToArray();
        return result;
    }

    private void InitializeSession(UefaWorldKey currentWorld,uint currentNativeEpoch,uint loadGeneration,int? actualSeason=null,
        UefaCapturedNativeState? firstCapture=null,uint? packedDate=null)
    {
        var candidate=baseline(currentWorld);
        if(modernMoney){
            if(firstCapture is not {Abi:5}||packedDate is null||currentNativeEpoch==0||firstCapture.Epoch!=currentNativeEpoch)
                throw new InvalidDataException("First modern registration requires its exact held native World4 capture");
            var image=UefaNativeWorld4Image.Read(firstCapture.Bytes,candidate);
            if(image.Epoch!=currentNativeEpoch||image.Season!=(actualSeason??season)||image.Watermark!=firstCapture.Watermark
                ||!image.Full.InitialQualifyingPending||image.Full.Annual is not null||image.Watermark!=0||image.Finance.Years.Length!=0)
                throw new InvalidDataException("First modern registration refuses progressed worlds without their authenticated companion");
            // The policy and native checkpoint must enter the FIRST publication
            // together. Encoding policy-only EmptyWorld correctly fails the
            // downgrade guard; never strip facts or invent a legacy checkpoint.
            candidate=image.Project(candidate,packedDate);
        }
        var nextEpoch=Guid.NewGuid();
        var initial=UefaDomainCodec.Encode(candidate,Guid.NewGuid(),Guid.NewGuid(),actualSeason??season,1,
            UefaPrivateProcessOwner.GameSha256,rules);
        var nextSession=new UefaSaveSession(new(nextEpoch,initial,currentWorld),currentWorld,loadGeneration,journals);
        // Failed validation must leave no partial world/epoch registration.
        ResetMoneySourceWitness();
        epoch=nextEpoch;world=currentWorld;nativeEpoch=currentNativeEpoch;generation=loadGeneration;Session=nextSession;
    }
    internal UefaSeedingBook BindAnnualSource(UefaPrivateAnnualRequest request,uint loadGeneration,UefaWorldKey currentWorld)
    {
        if(Problem is not null||Session?.PendingJournal is not null)throw new InvalidOperationException("Unresolved save cannot allocate another season");
        if(Session is null){
            if(!RequiredMoney&&request.SourceYear!=season)throw new InvalidDataException("Annual source has no retained original-year session");
            UefaCapturedNativeState? capture=null;
            if(modernMoney){
                if(!request.Initial||currentWorld.Token!=request.WorldToken)
                    throw new InvalidDataException("First modern annual binding requires its pending initial world");
                capture=UefaPrivateTransportReader.ReadModern(read,transport);
                if(capture.Epoch!=request.NativeEpoch||capture.Watermark!=request.Events
                    ||!capture.FullRawBytes.SequenceEqual(request.ReadCaptured()))
                    throw new InvalidDataException("First modern annual source differs from its atomic capture");
            }
            InitializeSession(currentWorld,request.NativeEpoch,loadGeneration,RequiredMoney?request.SourceYear:null,capture,request.PackedDate);
        }
        if(request.NativeEpoch!=nativeEpoch||generation!=loadGeneration||!SameWorld(world!,currentWorld))
            throw new InvalidDataException("Annual allocation belongs to another loaded world");
        return Session!.Publisher.ReadPublished(epoch).Frozen.Decode(world!).Seeding;
    }
    internal UefaPublishedCheckpoint SynchronizeAnnualSource(UefaPrivateAnnualRequest request,UefaCapturedNativeState capture)
    {
        if(Session is null||capture.Abi<2||capture.Epoch!=nativeEpoch||capture.Watermark!=request.Events
            ||!capture.FullRawBytes.SequenceEqual(request.ReadCaptured()))throw new InvalidDataException("Annual source differs from its atomic native capture");
        PublishCapture(capture,request.PackedDate);
        return Session.Publisher.FreezeAtCheckpoint(epoch,request.Events);
    }
    internal void RejectAnnual(string message)=>Fail(message);
    private void PublishCapture(UefaCapturedNativeState captured,uint date)
    {
        if(Session is null)throw new InvalidOperationException("Missing UEFA publisher session");
        if(modernMoney){
            if(captured.Abi!=5)throw new InvalidDataException("Modern-money monitor requires explicit capture ABI5");
            var incomingWorld=UefaNativeWorld4Image.Header(captured.Bytes);
            var receipts=modernFactReceipts?.Invoke(captured with{Bytes=captured.Bytes.ToArray(),Calendar=captured.Calendar?.ToArray()})
                ??Array.Empty<UefaModernFinancialFacts.Retained>();
            var old=Session.Publisher.ReadPublished(epoch);var state=old.Frozen.Decode(world!);
            bool firstActivation=state.Runs.NativeCheckpoint is {Schema:4} prior
                &&UefaNativeWorld4Image.FromCheckpoint(prior,state).Full.InitialQualifyingPending
                &&(BitConverter.ToUInt32(captured.FullRawBytes,16)&3u)==3u;
            if(incomingWorld.Season>Session.Publisher.Season||firstActivation){
                if(captured.Calendar is null)throw new InvalidDataException("New modern financial phases require their atomic native calendar");
                var full=UefaNativeFullImage.Read(captured.FullRawBytes,state.Seeding,true);
                var calendar=UefaNativeCalendarImage.Read(captured.Calendar,full);
                UefaNativeCheckpointBridge.PublishNextWorld4Phases(Session.Publisher,epoch,nativeEpoch,captured.Bytes,calendar.ReadRecords(),date,receipts);
            }else UefaNativeCheckpointBridge.PublishWorld4(Session.Publisher,epoch,nativeEpoch,captured.Bytes,date,receipts);
            return;
        }
        if(world3){
            if(captured.Abi!=4)throw new InvalidDataException("Required-money monitor refuses sporting-only capture");
            var incomingWorld=UefaNativeWorldImage.Header(captured.Bytes);
            var old=Session.Publisher.ReadPublished(epoch);var state=old.Frozen.Decode(world!);
            bool firstActivation=state.Runs.NativeCheckpoint is {Schema:3} prior
                &&UefaNativeWorldImage.FromCheckpoint(prior,state).Full.InitialQualifyingPending
                &&(BitConverter.ToUInt32(captured.FullRawBytes,16)&3u)==3u;
            if(incomingWorld.Season>Session.Publisher.Season||firstActivation){
                if(captured.Calendar is null)throw new InvalidDataException("New financial phases require their atomic native calendar");
                // New year's financial field cannot be validated against old
                // pair tables until the bridge publishes those actual fields.
                var full=UefaNativeFullImage.Read(captured.FullRawBytes,state.Seeding,true);
                var calendar=UefaNativeCalendarImage.Read(captured.Calendar,full);
                UefaNativeCheckpointBridge.PublishNextWorldPhases(Session.Publisher,epoch,nativeEpoch,captured.Bytes,calendar.ReadRecords(),date);
            }else UefaNativeCheckpointBridge.PublishWorld(Session.Publisher,epoch,nativeEpoch,captured.Bytes,date);
            return;
        }
        if(captured.Abi>=4)throw new InvalidDataException("Legacy monitor refuses required-money capture");
        if(captured.Abi<2){UefaNativeCheckpointBridge.Publish(Session.Publisher,epoch,nativeEpoch,Session.Publisher.Season,captured.Bytes,date);return;}
        var incoming=UefaNativeFullImage.Header(captured.Bytes);
        if(incoming.Season>Session.Publisher.Season){
            var old=Session.Publisher.ReadPublished(epoch);var state=old.Frozen.Decode(world!);
            var image=UefaNativeFullImage.Read(captured.Bytes,state.Seeding);
            if(captured.Calendar is null)throw new InvalidDataException("New UEFA phases need their atomic native fixture calendar before saving");
            var calendar=UefaNativeCalendarImage.Read(captured.Calendar,image);
            UefaNativeCheckpointBridge.PublishNextPhases(Session.Publisher,epoch,nativeEpoch,captured.Bytes,calendar.ReadRecords(),date);
        }else UefaNativeCheckpointBridge.PublishFull(Session.Publisher,epoch,nativeEpoch,captured.Bytes,date);
    }

    internal UefaPrivateSaveMonitor(Func<uint,int,byte[]> read, Action<uint,byte[]> write,
        uint gate, uint probes, uint transport, int season, string rulesSha256, string journalDirectory,
        Func<UefaSaveRequest,UefaWorldKey> worldProvider, Func<UefaWorldKey,UefaDomainState> baseline, Action<string> log,bool world3=false,
        bool modernMoney=false,Func<UefaCapturedNativeState,UefaModernFinancialFacts.Retained[]>? modernFactReceipts=null)
    {
        if(world3&&modernMoney)throw new InvalidOperationException("Choose exactly one financial save channel");
        if(!modernMoney&&modernFactReceipts is not null)throw new InvalidOperationException("Modern fact receipts require their explicit modern save channel");
        this.read=read; this.write=write; this.gate=gate; this.probes=probes; this.transport=transport;
        this.world3=world3;this.modernMoney=modernMoney;this.season=season; rules=rulesSha256; journals=journalDirectory;
        this.modernFactReceipts=modernFactReceipts;
        this.worldProvider=worldProvider; this.baseline=baseline; this.log=log;
    }
    internal void DrainObservations()
    {
        byte[] header = read(probes, UefaSaveProbePatch.HeaderSize);
        uint U(int at) => BitConverter.ToUInt32(header, at);
        uint count = U(4);
        if (U(8) != 0 || count > UefaSaveProbePatch.Capacity || count < consumed) { Fail("Native save observations were lost"); return; }
        if (U(0) != 0 || count == consumed) return;
        byte[] rows = read(checked(probes + UefaSaveProbePatch.HeaderSize + (uint)consumed * UefaSaveProbePatch.EntrySize),
            checked(((int)count - consumed) * UefaSaveProbePatch.EntrySize));
        int first = consumed;
        for (; consumed < count; consumed++) {
            int offset = (consumed - first) * UefaSaveProbePatch.EntrySize;
            uint V(int at) => BitConverter.ToUInt32(rows, offset + at);
            string? Text(int length, int text) => V(length) < UefaSaveProbePatch.MaxPathCharacters
                ? Encoding.Unicode.GetString(rows, offset + text, checked((int)V(length) * 2)) : null;
            var e = new UefaNativeSaveEvent((int)V(0),V(4),V(12),V(16),V(20),
                Text(UefaSaveProbePatch.SourceLengthOffset,UefaSaveProbePatch.SourceTextOffset),
                Text(UefaSaveProbePatch.TargetLengthOffset,UefaSaveProbePatch.TargetTextOffset),V(32),V(36),V(40),V(44));
            e=UefaNativeSaveText.NormalizeObservation(read,V(28),e);
            Observed?.Invoke(e);
            if (Session?.PendingJournal is not null && Problem is null) {
                try { var completed = Session.Observe(e); if (completed is not null) log("UEFA companion committed: " + completed.Path); }
                catch (Exception error) { Fail(error.GetBaseException().Message); }
            }
        }
    }
    internal void HandleSaveRequest()
    {
        byte[] frame = read(gate,UefaSaveBarrierPatch.Size);
        uint U(int at) => BitConverter.ToUInt32(frame,at);
        uint request = U(UefaSaveBarrierPatch.Request);
        if (U(UefaSaveBarrierPatch.Status) != UefaSaveBarrierPatch.Waiting || request == handled) return;
        handled = request;
        try {
            if (Problem is not null) throw new InvalidDataException(Problem);
            if(AnnualPending||MoneyPending)throw new InvalidOperationException("UEFA allocation/money has not completed its publication acknowledgement");
            if (U(UefaSaveBarrierPatch.Lock) != 1 || request == 0) throw new InvalidDataException("Invalid native save request");
            var captured = modernMoney?UefaPrivateTransportReader.ReadModern(read,transport):UefaPrivateTransportReader.Read(read,transport,world3);
            ulong watermark = U(UefaSaveBarrierPatch.CapturedLow) | ((ulong)U(UefaSaveBarrierPatch.CapturedHigh) << 32);
            if (captured.Watermark != watermark) throw new InvalidDataException("Native capture does not match this save barrier");
            string name = SaveName(U(UefaSaveBarrierPatch.Context));
            var provisional = new UefaSaveRequest(epoch,request,U(UefaSaveBarrierPatch.Generation),U(UefaSaveBarrierPatch.Thread),
                U(UefaSaveBarrierPatch.Token),U(UefaSaveBarrierPatch.Date),watermark,name);
            UefaWorldKey currentWorld = worldProvider(provisional);
            if (Session is null) {
                InitializeSession(currentWorld,captured.Epoch,provisional.LoadGeneration,modernMoney?UefaNativeWorld4Image.Header(captured.Bytes).Season:
                    world3?UefaNativeWorldImage.Header(captured.Bytes).Season:null,modernMoney?captured:null,provisional.PackedDate);
            }
            if (captured.Epoch != nativeEpoch || provisional.LoadGeneration != generation || !SameWorld(world!,currentWorld))
                throw new InvalidDataException("Loaded world must be restored before saving UEFA state");
            var actual = provisional with { RuntimeEpoch = epoch };
            PublishCapture(captured,actual.PackedDate);
            _ = Session!.Prepare(actual); // durable journal/readback BEFORE ACK
            byte[] after = read(gate,UefaSaveBarrierPatch.Size);
            if (!Waiting(after,request,actual.LoadGeneration)) throw new InvalidOperationException("Native save gate expired before journal acknowledgement");
            Ack(request,1); log("UEFA save snapshot journaled and acknowledged: " + request + ", event " + watermark);
        }
        catch (Exception error) {
            Fail(error.GetBaseException().Message);
            byte[] after = read(gate,UefaSaveBarrierPatch.Size);
            if (BitConverter.ToUInt32(after,UefaSaveBarrierPatch.Status) == UefaSaveBarrierPatch.Waiting
                && BitConverter.ToUInt32(after,UefaSaveBarrierPatch.Request) == request) Ack(request,2);
        }
    }
    internal void RetireForLoad()
    {
        if (!CanBeginLoad) throw new InvalidOperationException("Previous native save is unresolved");
        Session?.RetireForLoad();ResetMoneySourceWitness(); Session=null; world=null; epoch=Guid.Empty; nativeEpoch=0;
    }
    internal void AdoptLoaded(UefaSaveSession session,UefaWorldKey loadedWorld,uint loadedNativeEpoch,uint loadGeneration)
    { ResetMoneySourceWitness();Session=session; world=loadedWorld; epoch=session.Publisher.RuntimeEpoch; nativeEpoch=loadedNativeEpoch; generation=loadGeneration; Problem=null; }
    internal void RetryCompletedSave()
    {
        if (Session?.CanRetryCompletedSave != true) throw new InvalidOperationException("No completed native save awaiting companion publication");
        var completed=Session.RetryCompletedSave(); Problem=null; log("UEFA companion recovered: "+completed.Path);
    }
    private void Ack(uint request,uint decision)
    {
        write(gate+UefaSaveBarrierPatch.AckDecision,BitConverter.GetBytes(decision));
        write(gate+UefaSaveBarrierPatch.AckRequest,BitConverter.GetBytes(request));
    }
    private static bool Waiting(byte[] frame,uint request,uint loadGeneration) =>
        BitConverter.ToUInt32(frame,UefaSaveBarrierPatch.Status)==UefaSaveBarrierPatch.Waiting
        && BitConverter.ToUInt32(frame,UefaSaveBarrierPatch.Lock)==1
        && BitConverter.ToUInt32(frame,UefaSaveBarrierPatch.Request)==request
        && BitConverter.ToUInt32(frame,UefaSaveBarrierPatch.Generation)==loadGeneration;
    private string SaveName(uint context)
    {
        if (context != 0x01911208) throw new InvalidDataException("Unknown native save receiver");
        uint reference=BitConverter.ToUInt32(read(context+0x30,4));
        return UefaNativeSaveText.ReadName(read,reference);
    }
    private void Fail(string message)
    {
        Problem=message;
        if (Session?.CanRetryCompletedSave != true) Session?.RejectObservationStream(message);
        log("UEFA save blocked: "+message);
    }
    private static bool SameWorld(UefaWorldKey a,UefaWorldKey b)=>a.Token==b.Token&&a.CreatedDay==b.CreatedDay
        &&a.CreatedYear==b.CreatedYear&&a.Marker==b.Marker&&a.DatabaseSha256.Equals(b.DatabaseSha256,StringComparison.OrdinalIgnoreCase)
        &&a.CompetitionUids.SequenceEqual(b.CompetitionUids);
}
