using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using FmLauncher;

// A user-confirmed completed FM save is copied into a PRIVATE diagnostic folder.
// Section bodies are deliberately NOT playable UEFA state. This is not an
// automatic native completion test and never writes a companion in user games.
internal static class ConfirmedNativePairChecks
{
    public static void Main(string[] args)
    {
        string sourcePath = Path.GetFullPath(args[0]), folder = Path.GetFullPath(args[1]);
        Directory.CreateDirectory(folder);
        string copyPath = Path.Combine(folder, "native-copy.fm");
        string sourceHash;
        using (var source = new FileStream(sourcePath, FileMode.Open, FileAccess.Read, FileShare.Read))
        {
            sourceHash = Convert.ToHexString(SHA256.HashData(source));
            source.Position = 0;
            using var copy = new FileStream(copyPath, FileMode.CreateNew, FileAccess.Write, FileShare.None);
            source.CopyTo(copy); copy.Flush(true);
        }
        const string executable = "157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
        string rules = Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes("DIAGNOSTIC-NOT-PLAYABLE-UEFA-STATE/v1")));
        var bodies = Enumerable.Range(1, 5).ToDictionary(id => id,
            id => Encoding.UTF8.GetBytes("DIAGNOSTIC_NOT_UEFA_DOMAIN_STATE;section=" + id));
        var snapshot = new UefaStateSnapshot(Guid.NewGuid(), Guid.NewGuid(), 2007, 1, executable, rules, bodies);
        var committed = UefaCompanionStore.CommitCompletedSave(copyPath, snapshot);
        if (!string.Equals(committed.SaveSha256, sourceHash, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Private native copy is not byte-identical to the confirmed source");
        var loaded = UefaCompanionStore.Load(copyPath, snapshot.CareerId, executable, rules);
        if (!UefaStateEnvelope.Encode(loaded).SequenceEqual(UefaStateEnvelope.Encode(snapshot)))
            throw new InvalidDataException("Companion state changed during cached roundtrip");
        string portableFolder = Path.Combine(folder, "portable-diagnostic-pair");
        Directory.CreateDirectory(portableFolder);
        string portableNative = Path.Combine(portableFolder, "NativeDiagnostic.fm");
        File.Copy(copyPath, portableNative, overwrite: false);
        string portablePacket = Path.ChangeExtension(portableNative, ".uefa");
        UefaCompanionStore.ExportPortable(copyPath, portablePacket, snapshot.CareerId, executable, rules);
        if (Directory.Exists(Path.Combine(portableFolder, ".fm08-uefa")))
            throw new InvalidDataException("Portable test unexpectedly has a cache");
        var portableLoaded = UefaCompanionStore.Load(portableNative, snapshot.CareerId, executable, rules);
        if (!UefaStateEnvelope.Encode(portableLoaded).SequenceEqual(UefaStateEnvelope.Encode(snapshot)))
            throw new InvalidDataException("Portable state changed during roundtrip");
        string sourceAfter;
        using (var source = new FileStream(sourcePath, FileMode.Open, FileAccess.Read, FileShare.Read))
            sourceAfter = Convert.ToHexString(SHA256.HashData(source));
        if (sourceAfter != sourceHash) throw new InvalidDataException("Source native save changed during the experiment");
        var result = new {
            Status = "PASS_PRIVATE_COPY_OF_USER_CONFIRMED_NATIVE_SAVE", Source = sourcePath,
            SourceSha256 = sourceHash, SourceUnchanged = true, NativeLength = committed.SaveLength,
            CachedNativeCopy = copyPath, CachedCompanion = committed.Path,
            PortableNative = portableNative, PortableCompanion = portablePacket,
            PortablePacketBytes = new FileInfo(portablePacket).Length,
            CachedRoundtrip = "PASS", PortableRoundtripWithoutCache = "PASS",
            StateBodies = "DIAGNOSTIC_NOT_PLAYABLE_UEFA_STATE", SnapshotCareer = snapshot.CareerId,
            SnapshotRevision = snapshot.RevisionId, RulesSha256 = rules,
            NativeCompletion = "MANUALLY_CONFIRMED_BY_USER;AUTOMATIC_HOOK_INTEGRATION_PENDING",
            NativeLoadIntoFM = "NOT_TESTED", NoOriginalCareerWrites = true, NoFilesDeleted = true
        };
        using var output = new FileStream(Path.Combine(folder, "RESULT.json"), FileMode.CreateNew);
        JsonSerializer.Serialize(output, result, new JsonSerializerOptions { WriteIndented = true });
        output.Flush(true);
        Console.WriteLine(JsonSerializer.Serialize(result));
    }
}
