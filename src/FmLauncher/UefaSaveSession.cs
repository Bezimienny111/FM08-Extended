using System;
using System.IO;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

internal sealed record UefaSaveRequest(Guid RuntimeEpoch, uint RequestId, uint LoadGeneration,
    uint ThreadId, uint NativeToken, uint PackedDate, ulong EventWatermark, string SaveName);
internal sealed record UefaPreparedSave(UefaSaveRequest Request, UefaPublishedCheckpoint Checkpoint, string JournalPath);

// One verified loaded world. Host must drain native observations before handling
// another gate, and must keep unresolved old sessions across load/restart.
// This coordinator does not install hooks, acknowledge native memory, infer a
// loaded world, or restore native fixture objects from managed state.
internal sealed class UefaSaveSession
{
    private sealed class Pending(UefaPreparedSave save)
    {
        internal readonly UefaPreparedSave Save = save;
        internal ulong? Transaction;
        internal UefaNativeSaveReceipt? Receipt;
        internal UefaNativeFileFingerprint? Fingerprint;
        internal string? CompletionJournal;
    }
    private readonly object gate = new();
    private readonly UefaWorldKey world;
    private readonly uint generation;
    private readonly string journals;
    private readonly UefaNativeSaveTracker tracker;
    private Pending? pending;
    private uint lastRequest;
    private bool retired;
    internal UefaStatePublisher Publisher { get; }
    internal string? Problem { get; private set; }
    internal string? PendingJournal { get { lock (gate) return pending?.Save.JournalPath; } }
    internal bool CanRetryCompletedSave { get { lock (gate) return pending is { Receipt: not null, Fingerprint: not null }; } }

    internal UefaSaveSession(UefaStatePublisher publisher, UefaWorldKey verifiedWorld,
        uint loadGeneration, string journalDirectory)
    {
        Publisher = publisher;
        world = verifiedWorld with { CompetitionUids = verifiedWorld.CompetitionUids.ToArray() };
        generation = loadGeneration; journals = Path.GetFullPath(journalDirectory);
        tracker = new(publisher.RuntimeEpoch);
    }

    // Return is permission to *consider* ACK only after the runtime host has
    // rechecked request ID/status/generation. The game might have timed out
    // during journaling; this method cannot prove a native ACK was accepted.
    internal UefaPreparedSave Prepare(UefaSaveRequest request)
    {
        lock (gate)
        {
            if (retired || pending is not null || Problem is not null)
                throw new InvalidOperationException("Previous UEFA save or world is unresolved");
            if (request.RuntimeEpoch != Publisher.RuntimeEpoch || request.LoadGeneration != generation
                || request.NativeToken != world.Token || request.ThreadId == 0
                || request.RequestId == 0 || request.RequestId <= lastRequest
                || string.IsNullOrWhiteSpace(request.SaveName) || request.SaveName is "." or ".."
                || request.SaveName.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0)
                throw new InvalidDataException("Save request does not identify this loaded world and target");
            int year = (int)(request.PackedDate >> 16), day = (int)(request.PackedDate & 0xFFFF);
            if (year is < 1900 or > 2200 || day >= (DateTime.IsLeapYear(year) ? 366 : 365))
                throw new InvalidDataException("Invalid native save date");
            var checkpoint = Publisher.FreezeAtCheckpoint(request.RuntimeEpoch, request.EventWatermark);
            var domain = UefaDomainCodec.Decode(checkpoint.Frozen.Read(), world);
            if (domain.Runs.NativeCheckpoint is { } native && native.EventWatermark != request.EventWatermark)
                throw new InvalidDataException("Native UEFA checkpoint has not reached the save barrier");
            if (domain.Runs.NativeCheckpoint?.NativeSaveDate is uint date && date != request.PackedDate)
                throw new InvalidDataException("Native UEFA checkpoint date differs from the save request");
            string journal = Journal("prepared", request, checkpoint, null);
            var prepared = new UefaPreparedSave(request, checkpoint, journal);
            pending = new(prepared); lastRequest = request.RequestId;
            return prepared;
        }
    }

    internal UefaCompanionLocation? Observe(UefaNativeSaveEvent e)
    {
        lock (gate)
        {
            if (retired || Problem is not null || pending is not { } p)
                throw new InvalidOperationException("No active prepared UEFA save");
            var r = p.Save.Request;
            if (e.NativeToken != r.NativeToken || e.PackedDate != r.PackedDate || e.ThreadId != r.ThreadId)
                Fail("Native save does not match the frozen world/date/thread");
            if (e.Kind == 1 && (p.Transaction is not null || !string.Equals(e.Target, r.SaveName, StringComparison.OrdinalIgnoreCase)))
                Fail("Duplicate prepare or wrong frozen save name");
            if (e.Kind != 1 && p.Transaction is null) Fail("Missing native prepare after the gate");
            var receipt = tracker.Observe(e);
            if (tracker.LastRejection is not null) Fail(tracker.LastRejection);
            if (e.Kind == 1) p.Transaction = tracker.PendingTransaction;
            if (receipt is null) return null;
            if (receipt.RuntimeEpoch != r.RuntimeEpoch || receipt.Transaction != p.Transaction)
                Fail("Native close belongs to another save transaction");
            p.Receipt = receipt;
            return Commit(p);
        }
    }

    // A failed commit retains both the frozen state and successful native-close
    // receipt. It can be retried, including after retiring the loaded world.
    internal UefaCompanionLocation RetryCompletedSave()
    {
        lock (gate)
        {
            if (pending is not { Receipt: not null, Fingerprint: not null } p)
                throw new InvalidOperationException("No fingerprinted completed save to retry; explicit recovery is required");
            return Commit(p);
        }
    }

    internal void RetireForLoad()
    {
        lock (gate)
        {
            retired = true;
            tracker.RejectObservationStream("World load started; old in-flight observations are invalid");
            // Do not discard a previous completed receipt awaiting disk commit.
        }
    }

    internal void RejectObservationStream(string reason)
    {
        lock (gate) { Problem = reason; tracker.RejectObservationStream(reason); }
    }

    internal static UefaSaveSession RestoreManagedState(string savePath, Guid career,
        string executableSha256, string rulesSha256, UefaWorldKey verifiedWorld,
        Guid freshEpoch, uint loadGeneration, string journalDirectory)
    {
        var snapshot = UefaCompanionStore.Load(savePath, career, executableSha256, rulesSha256);
        var state = UefaDomainCodec.Decode(snapshot, verifiedWorld);
        return new(new(freshEpoch, snapshot, verifiedWorld, state.Runs.NativeCheckpoint?.EventWatermark ?? 0),
            verifiedWorld, loadGeneration, journalDirectory);
    }

    private UefaCompanionLocation Commit(Pending p)
    {
        try
        {
            var result = UefaCompanionStore.CommitCompletedSave(p.Receipt!.FullPath, p.Save.Checkpoint.Frozen.Read(),
                p.Fingerprint, fingerprint => {
                    p.Fingerprint = fingerprint;
                    p.CompletionJournal ??= Journal("native-close-observed", p.Save.Request, p.Save.Checkpoint, p.Receipt, fingerprint);
                });
            pending = null; Problem = null;
            return result;
        }
        catch (Exception error) when (error is IOException or InvalidDataException or UnauthorizedAccessException)
        { Problem = "Native save completed; companion publication failed: " + error.Message; throw; }
    }

    private string Journal(string kind, UefaSaveRequest request, UefaPublishedCheckpoint checkpoint,
        UefaNativeSaveReceipt? receipt, UefaNativeFileFingerprint? fingerprint = null)
    {
        // Diagnostic recovery evidence, not an automatically replayable receipt:
        // a restart must not infer native-byte identity from this path alone.
        byte[] bytes = JsonSerializer.SerializeToUtf8Bytes(new { Schema = 1, Kind = kind,
            Request = request, Receipt = receipt, Fingerprint = fingerprint, Envelope = checkpoint.Frozen.CopyEncoded() });
        Directory.CreateDirectory(journals);
        string path = Path.Combine(journals, request.RuntimeEpoch.ToString("N") + "-" + request.RequestId
            + "-" + kind + "-" + Guid.NewGuid().ToString("N") + ".pending");
        using (var file = new FileStream(path, FileMode.CreateNew, FileAccess.Write, FileShare.None))
        { file.Write(bytes); file.Flush(true); }
        if (!File.ReadAllBytes(path).AsSpan().SequenceEqual(bytes))
            throw new InvalidDataException("UEFA pre-save journal readback failed");
        return path;
    }

    private void Fail(string reason)
    { Problem = reason; tracker.RejectObservationStream(reason); throw new InvalidDataException(reason); }
}
