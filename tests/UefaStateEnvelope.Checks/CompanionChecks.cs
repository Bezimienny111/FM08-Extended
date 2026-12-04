using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class UefaCompanionChecks
{
    private static readonly Guid Career = Guid.Parse("a471f6ed-c33d-49c8-87c7-4f035729e501");
    private const string Exe = "157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
    private static readonly string Rules = new('A', 64);
    private static readonly List<string> Passed = new();

    public static int Main(string[] args)
    {
        string folder = args[0]; Directory.CreateDirectory(folder);
        string save = Path.Combine(folder, "Career.fm");
        byte[] first = System.Text.Encoding.UTF8.GetBytes("SYNTHETIC SAVE REVISION ONE - NOT A REAL FM CAREER");
        byte[] second = System.Text.Encoding.UTF8.GetBytes("SYNTHETIC SAVE REVISION TWO - NOT A REAL FM CAREER");
        File.WriteAllBytes(save, first);
        var a = Sample(1); var b = Sample(2);
        var storedA = UefaCompanionStore.CommitCompletedSave(save, a);
        Check(File.ReadAllBytes(save).SequenceEqual(first), "native save not modified by commit");
        Check(Load(save).RevisionId == a.RevisionId, "separate companion roundtrip");
        string digestA = Digest(storedA.Path);
        Check(UefaCompanionStore.CommitCompletedSave(save, a).Path == storedA.Path
            && Digest(storedA.Path) == digestA, "identical retry is idempotent");
        Reject<InvalidDataException>(() => UefaCompanionStore.CommitCompletedSave(save, b),
            "same native bytes with conflicting state rejected");
        Check(Digest(storedA.Path) == digestA, "conflicting commit preserves old companion");

        File.WriteAllBytes(save, second); // Test fixture only: simulate native autosave rotation.
        var storedB = UefaCompanionStore.CommitCompletedSave(save, b);
        Check(storedB.Path != storedA.Path && Load(save).RevisionId == b.RevisionId,
            "same filename selects newer native bytes");
        Check(File.Exists(storedA.Path) && Digest(storedA.Path) == digestA,
            "autosave preserves older revision companion");
        File.WriteAllBytes(save, first); // Test fixture only: restore an old native revision.
        Check(Load(save).RevisionId == a.RevisionId, "rollback selects exact older revision");
        string renamed = Path.Combine(folder, "Renamed.fm"); File.Copy(save, renamed);
        Check(Load(renamed).RevisionId == a.RevisionId, "copy or rename in same directory uses content identity");

        string moved = Path.Combine(folder, "Portable"); Directory.CreateDirectory(moved);
        string portableSave = Path.Combine(moved, "Shared.fm"); File.Copy(save, portableSave);
        Reject<FileNotFoundException>(() => Load(portableSave), "missing companion rejected");
        string portable = Path.ChangeExtension(portableSave, ".uefa");
        UefaCompanionStore.ExportPortable(save, portable, Career, Exe, Rules);
        Check(Load(portableSave).RevisionId == a.RevisionId, "two-file portable pair works in a different directory");
        UefaCompanionStore.ExportPortable(save, portable, Career, Exe, Rules);
        Check(File.ReadAllBytes(portableSave).SequenceEqual(first), "export retry does not alter native save");
        Reject<InvalidDataException>(() => UefaCompanionStore.Load(portableSave, Guid.NewGuid(), Exe, Rules),
            "portable companion cannot impersonate another career");
        File.WriteAllBytes(portableSave, second);
        Reject<InvalidDataException>(() => Load(portableSave), "same-name mismatched portable file rejected");
        File.WriteAllBytes(portableSave, first);

        var bytes = File.ReadAllBytes(portable); bytes[^1] ^= 1; File.WriteAllBytes(portable, bytes);
        Reject<InvalidDataException>(() => Load(portableSave), "corrupt portable payload rejected");
        Check(Digest(storedA.Path) == digestA, "portable corruption leaves cached revision intact");
        Reject<InvalidDataException>(() => UefaCompanionStore.ExportPortable(save, portable, Career, Exe, Rules),
            "existing corrupt export is preserved instead of overwritten");

        string saveAsFolder = Path.Combine(folder, "SaveAs"); Directory.CreateDirectory(saveAsFolder);
        string saveAs = Path.Combine(saveAsFolder, "Branch.fm"); File.Copy(save, saveAs);
        UefaCompanionStore.CommitCompletedSave(saveAs, a);
        Check(Load(saveAs).RevisionId == a.RevisionId, "Save As stores a companion beside its new location");
        using (var writer = new FileStream(save, FileMode.Open, FileAccess.Write, FileShare.None))
            Reject<IOException>(() => UefaCompanionStore.CommitCompletedSave(save, a),
                "active native writer is rejected");
        string empty = Path.Combine(folder, "Empty.fm"); File.WriteAllBytes(empty, Array.Empty<byte>());
        Reject<InvalidDataException>(() => UefaCompanionStore.CommitCompletedSave(empty, a), "empty save rejected");

        string partialFolder = Path.Combine(folder, "Interrupted"); Directory.CreateDirectory(partialFolder);
        string partial = Path.Combine(partialFolder, "Career.fm"); File.Copy(save, partial);
        string cache = Path.Combine(partialFolder, ".fm08-uefa"); Directory.CreateDirectory(cache);
        File.Copy(storedA.Path, Path.Combine(cache, storedA.SaveSha256 + ".interrupted.pending"));
        Reject<FileNotFoundException>(() => Load(partial), "pending file is never mistaken for committed state");
        UefaCompanionStore.CommitCompletedSave(partial, a);
        Check(Load(partial).RevisionId == a.RevisionId && Directory.GetFiles(cache, "*.pending").Length == 1,
            "interrupted staged data retained and a clean commit succeeds");
        Check(File.ReadAllBytes(save).SequenceEqual(first), "all store operations preserve current native bytes");
        using var result = new FileStream(Path.Combine(folder, "RESULT.json"), FileMode.CreateNew);
        JsonSerializer.Serialize(result, new { Status = "PASS", Checks = Passed.Count, Passed,
            Scope = "Companion storage on synthetic native-file fixtures; no game hooks",
            ActualFmSaveCompletion = "PENDING", GameStarted = false, FileDeletion = false });
        Console.WriteLine("PASS " + Passed.Count + " companion checks; real native save/load integration PENDING");
        return 0;
    }

    private static UefaStateSnapshot Sample(ulong sequence) => new(Career, Guid.NewGuid(), 2007, sequence,
        Exe, Rules, new Dictionary<int, byte[]> {
            [1] = new byte[] { 1, 2 }, [2] = new byte[] { 3, 4 }, [3] = new byte[] { 5 },
            [4] = new byte[] { 6 }, [5] = new byte[] { 7 }, [99] = new byte[] { 8 }
        });
    private static UefaStateSnapshot Load(string path) => UefaCompanionStore.Load(path, Career, Exe, Rules);
    private static string Digest(string path) => Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path)));
    private static void Check(bool value, string message)
    { if (!value) throw new Exception(message); Passed.Add(message); }
    private static void Reject<T>(Action action, string message) where T : Exception
    {
        try { action(); } catch (T) { Passed.Add(message); return; }
        throw new Exception("Invalid operation accepted: " + message);
    }
}
