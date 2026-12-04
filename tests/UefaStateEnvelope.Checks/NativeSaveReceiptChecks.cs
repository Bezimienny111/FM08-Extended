using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class NativeSaveReceiptChecks
{
    public static void Main(string[] args)
    {
        var events = new List<UefaNativeSaveEvent>();
        using var log = new StreamReader(new FileStream(args[0], FileMode.Open, FileAccess.Read, FileShare.ReadWrite));
        string? line;
        while ((line = log.ReadLine()) is not null)
        {
            using var doc = JsonDocument.Parse(line); var r = doc.RootElement;
            string type = r.GetProperty("Event").GetString()!;
            if (type is "read-failed" or "dropped-observations" or "observer-error")
                throw new InvalidDataException("Recorded stream is not complete");
            if (type != "native-save-observation") continue;
            uint U(string n) => r.GetProperty(n).GetUInt32();
            string? Text(string n) { var p = r.GetProperty(n); return p.TryGetProperty("Captured", out var captured) && captured.GetBoolean() ? p.GetProperty("Text").GetString() : null; }
            events.Add(new((int)U("Kind"), U("ThreadId"), U("Context"), U("Mode"), U("SavePhase"),
                Text("Source"), Text("Target"), U("NativeResultRaw"), U("ArchiveReferenceObserved"), U("CareerToken"), U("PackedDate")));
        }
        if (events.Count != 12) throw new InvalidDataException("Expected the two recorded F transactions");
        var checks = new List<string>();
        void Check(bool value, string name) { if (!value) throw new Exception(name); checks.Add(name); }
        var tracker = new UefaNativeSaveTracker(Guid.NewGuid());
        var receipts = events.Select(tracker.Observe).Where(r => r is not null).ToArray();
        Check(receipts.Length == 2 && receipts[0]!.Transaction == 1 && receipts[1]!.Transaction == 2,
            "actual F new-file and overwrite traces yield separate completed receipts");
        Check(receipts.All(r => r!.FullPath == Path.GetFullPath("J:/FM08dev/Dane/games/UEFA_P0_F.fm")), "actual absolute native paths preserved");
        var first = events.Take(6).ToArray();
        bool Refuses(IEnumerable<UefaNativeSaveEvent> sample, Action<UefaNativeSaveTracker>? intervene = null)
        {
            var t = new UefaNativeSaveTracker(Guid.NewGuid()); int count = 0;
            foreach (var e in sample) { if (e.Kind == 7) intervene?.Invoke(t); if (t.Observe(e) is not null) count++; }
            return count == 0;
        }
        IEnumerable<UefaNativeSaveEvent> Change(int kind, Func<UefaNativeSaveEvent, UefaNativeSaveEvent> change)
            => first.Select(e => e.Kind == kind ? change(e) : e);
        Check(Refuses(first.Take(4)), "archive release alone is never completion");
        Check(Refuses(Change(5, e => e with { Result = 0 })), "failed open refused");
        Check(Refuses(Change(5, e => e with { Target = "J:/other/OtherCareer.fm" })), "wrong save name refused");
        Check(Refuses(Change(5, e => e with { Target = "UEFA_P0_F.fm" })), "relative path refused");
        Check(Refuses(Change(2, e => e with { Mode = 0 })), "cancelled finalization refused");
        Check(Refuses(Change(4, e => e with { Result = 6 })), "native helper error refused");
        Check(Refuses(Change(6, e => e with { Result = e.Result | 0x20 })), "CRT pending write error refused");
        Check(Refuses(Change(6, e => e with { ArchiveOrFile = 0x12340000 })), "foreign FILE before close refused");
        Check(Refuses(Change(7, e => e with { Result = uint.MaxValue })), "failed fclose refused");
        Check(Refuses(Change(7, e => e with { Mode = 2 })), "latched native error refused");
        Check(Refuses(Change(7, e => e with { ThreadId = e.ThreadId + 1 })), "cross-thread receipt refused");
        Check(Refuses(first.Where(e => e.Kind != 6)), "missing preclose refused");
        Check(Refuses(first, t => t.RejectObservationStream("dropped test event")), "dropped stream invalidated");
        Check(Refuses(first, t => t.ResetWorld(Guid.NewGuid())), "world reset invalidates pending receipt");
        Check(tracker.Observe(first[^1]) is null, "duplicate close cannot commit twice");
        Directory.CreateDirectory(args[1]);
        using var output = new FileStream(Path.Combine(args[1], "RESULT.json"), FileMode.CreateNew);
        JsonSerializer.Serialize(output, new { Status = "PASS", Checks = checks, Count = checks.Count, ActualNativeReceipts = receipts,
            CompanionCommit = "NOT_CONNECTED", SnapshotFreeze = "PENDING", FullLoadIdentity = "PENDING" }, new JsonSerializerOptions { WriteIndented = true });
        output.Flush(true); Console.WriteLine("PASS " + checks.Count + " native receipt checks; no files committed");
    }
}
