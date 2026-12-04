using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class UefaSaveSessionChecks
{
    internal static void Run(UefaDomainState sample, UefaStateSnapshot initial,
        string root, string tracePath, Action<bool, string> check)
    {
        var trace = new List<UefaNativeSaveEvent>();
        foreach (string line in File.ReadLines(tracePath))
        {
            using var doc = JsonDocument.Parse(line); var r = doc.RootElement;
            string type = r.GetProperty("Event").GetString()!;
            if (type is "read-failed" or "dropped-observations" or "observer-error") throw new Exception("Invalid recorded trace");
            if (type != "native-save-observation") continue;
            uint U(string n) => r.GetProperty(n).GetUInt32();
            string? S(string n) => r.GetProperty(n).GetProperty("Captured").GetBoolean() ? r.GetProperty(n).GetProperty("Text").GetString() : null;
            trace.Add(new((int)U("Kind"), U("ThreadId"), U("Context"), U("Mode"), U("SavePhase"),
                S("Source"), S("Target"), U("NativeResultRaw"), U("ArchiveReferenceObserved"), U("CareerToken"), U("PackedDate")));
        }
        if (!trace.Select(e => e.Kind).SequenceEqual(new[] { 1, 5, 2, 4, 6, 7, 1, 5, 2, 4, 6, 7 }))
            throw new Exception("Expected recorded F new-file and overwrite lifecycle");
        void Refuse(Action action, string name)
        {
            try { action(); }
            catch (Exception error) when (error is IOException or InvalidDataException or InvalidOperationException)
            { check(true, name); return; }
            throw new Exception("Accepted: " + name);
        }
        (UefaSaveSession Session, UefaSaveRequest Request, UefaNativeSaveEvent[] Events, string Path) Make(string name)
        {
            string folder = Path.Combine(root, name); Directory.CreateDirectory(folder);
            string path = Path.Combine(folder, "UEFA_P0_F.fm");
            using (var output = new FileStream(path, FileMode.CreateNew))
                output.Write(Encoding.UTF8.GetBytes("SYNTHETIC_FIXTURE_NOT_A_PLAYABLE_FM_SAVE " + name));
            var epoch = Guid.NewGuid();
            var publisher = new UefaStatePublisher(epoch, initial, sample.Runs.World);
            var session = new UefaSaveSession(publisher, sample.Runs.World, 8, Path.Combine(folder, "journal"));
            // Reuse actual native event order/ABI data; only owned path and
            // synthetic world/date are rebound. No real saved career is opened.
            var events = trace.Take(6).Select(e => e with { NativeToken = sample.Runs.World.Token,
                PackedDate = 0x07D700B4, Target = e.Kind == 5 ? path : e.Target }).ToArray();
            var request = new UefaSaveRequest(epoch, 1, 8, events[0].ThreadId, sample.Runs.World.Token,
                events[0].PackedDate, 0, "UEFA_P0_F");
            return (session, request, events, path);
        }
        UefaCompanionLocation Feed((UefaSaveSession Session, UefaSaveRequest Request, UefaNativeSaveEvent[] Events, string Path) c)
        { UefaCompanionLocation? result = null; foreach (var e in c.Events) result = c.Session.Observe(e); return result!; }
        var baseline = Make("baseline");
        var prepared = baseline.Session.Prepare(baseline.Request);
        using (var journal = JsonDocument.Parse(File.ReadAllBytes(prepared.JournalPath)))
            check(journal.RootElement.GetProperty("Envelope").GetBytesFromBase64().SequenceEqual(prepared.Checkpoint.Frozen.CopyEncoded()),
                "pre-save journal retains the exact frozen packet before native acknowledgement");
        Refuse(() => baseline.Session.Prepare(baseline.Request with { RequestId = 2 }), "next save blocked while prior intent unresolved");
        baseline.Session.Publisher.Apply(baseline.Request.RuntimeEpoch, 1, 2008, s => s);
        foreach (var e in baseline.Events.Take(5)) check(baseline.Session.Observe(e) is null, "no companion commit at native event " + e.Kind);
        check(!Directory.Exists(Path.Combine(Path.GetDirectoryName(baseline.Path)!, ".fm08-uefa")), "archive release and preclose create no companion");
        var committed = baseline.Session.Observe(baseline.Events[^1])!;
        var loaded = UefaCompanionStore.Load(baseline.Path, initial.CareerId, initial.ExecutableSha256, initial.RulesSha256);
        check(loaded.Season == 2007 && loaded.RevisionId == initial.RevisionId && File.Exists(committed.Path),
            "actual close commits the prepared revision despite later managed state changes");
        check(baseline.Session.PendingJournal is null && Directory.GetFiles(Path.GetDirectoryName(prepared.JournalPath)!).Length == 2,
            "successful publication retains pre-save and fingerprinted completion journals");
        string older = Path.Combine(Path.GetDirectoryName(baseline.Path)!, "older.fm"); File.Copy(baseline.Path, older);
        using (var append = new FileStream(baseline.Path, FileMode.Append)) append.WriteByte(99);
        baseline.Session.Prepare(baseline.Request with { RequestId = 2, EventWatermark = 1 });
        _ = Feed(baseline);
        check(UefaCompanionStore.Load(older, initial.CareerId, initial.ExecutableSha256, initial.RulesSha256).Season == 2007
            && UefaCompanionStore.Load(baseline.Path, initial.CareerId, initial.ExecutableSha256, initial.RulesSha256).Season == 2008,
            "older and newer native byte revisions restore their own managed state");
        var fresh = Guid.NewGuid();
        var restored = UefaSaveSession.RestoreManagedState(older, initial.CareerId, initial.ExecutableSha256,
            initial.RulesSha256, sample.Runs.World, fresh, 12, Path.Combine(root, "restored-journal"));
        check(restored.Publisher.FreezeAtCheckpoint(fresh, 0).Frozen.Read().RevisionId == initial.RevisionId,
            "restore retains the saved revision but creates a fresh runtime epoch");
        Refuse(() => restored.Prepare(baseline.Request), "old runtime request cannot operate on the restored world");
        Refuse(() => UefaSaveSession.RestoreManagedState(older, initial.CareerId, initial.ExecutableSha256,
            initial.RulesSha256, sample.Runs.World with { Token = 1 }, Guid.NewGuid(), 12, Path.Combine(root, "wrong-world")),
            "managed restore refuses a different loaded native world");

        var retry = Make("retry"); retry.Session.Prepare(retry.Request);
        string blocker = Path.Combine(Path.GetDirectoryName(retry.Path)!, ".fm08-uefa");
        using (var f = new FileStream(blocker, FileMode.CreateNew)) f.WriteByte(1);
        Refuse(() => Feed(retry), "companion directory failure preserves completed native receipt");
        check(retry.Session.Problem is not null && File.Exists(retry.Session.PendingJournal), "failed publication retains frozen intent and error");
        retry.Session.RetireForLoad(); File.Move(blocker, blocker + ".retained-blocker");
        check(File.Exists(retry.Session.RetryCompletedSave().Path), "completed old-world save can finish after retirement when fingerprint unchanged");

        var changed = Make("changed-after-close"); changed.Session.Prepare(changed.Request);
        blocker = Path.Combine(Path.GetDirectoryName(changed.Path)!, ".fm08-uefa");
        using (var f = new FileStream(blocker, FileMode.CreateNew)) f.WriteByte(1);
        Refuse(() => Feed(changed), "recovery test retains original native fingerprint");
        File.Move(blocker, blocker + ".retained-blocker");
        using (var append = new FileStream(changed.Path, FileMode.Append)) append.WriteByte(99);
        Refuse(() => changed.Session.RetryCompletedSave(), "retry refuses a later overwritten native save at the same path");
        check(!Directory.Exists(blocker), "fingerprint mismatch publishes no companion for later native bytes");

        var unknown = Make("no-fingerprint"); unknown.Session.Prepare(unknown.Request);
        foreach (var e in unknown.Events.Take(5)) _ = unknown.Session.Observe(e);
        using (var locked = new FileStream(unknown.Path, FileMode.Open, FileAccess.Read, FileShare.None))
            Refuse(() => unknown.Session.Observe(unknown.Events[^1]), "inaccessible native file cannot be fingerprinted or paired");
        Refuse(() => unknown.Session.RetryCompletedSave(), "receipt path alone never authorizes automatic recovery");

        var failed = Make("failed-close"); failed.Session.Prepare(failed.Request);
        foreach (var e in failed.Events.Take(5)) _ = failed.Session.Observe(e);
        Refuse(() => failed.Session.Observe(failed.Events[^1] with { Result = 1 }), "failed native close cannot produce a companion");
        Refuse(() => failed.Session.Prepare(failed.Request with { RequestId = 2 }), "failed native transaction blocks enhanced continuation");
        var retired = Make("load-before-close"); var retiredIntent = retired.Session.Prepare(retired.Request);
        foreach (var e in retired.Events.Take(5)) _ = retired.Session.Observe(e);
        retired.Session.RetireForLoad();
        Refuse(() => retired.Session.Observe(retired.Events[^1]), "load invalidation refuses delayed old-world close events");
        check(File.Exists(retiredIntent.JournalPath), "world invalidation preserves the prior frozen journal");
    }
}
