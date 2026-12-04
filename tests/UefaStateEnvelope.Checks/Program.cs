using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class UefaStateEnvelopeChecks
{
    private static readonly Guid Career = Guid.Parse("a471f6ed-c33d-49c8-87c7-4f035729e501");
    private static readonly Guid Revision = Guid.Parse("8ab314fd-b6ae-4d4a-adbe-42e45c515768");
    private const string Executable = "157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
    private static readonly string Rules = new('A', 64);
    private static readonly List<string> Passed = new();

    public static int Main(string[] args)
    {
        string output = args[0];
        Directory.CreateDirectory(output);
        var sample = Sample();
        var bytes = UefaStateEnvelope.Encode(sample);
        var decoded = Read(bytes);
        Check(decoded.Season == 2007 && decoded.Sequence == 17 && decoded.RevisionId == Revision,
            "identity and season survive roundtrip");
        Check(bytes.SequenceEqual(UefaStateEnvelope.Encode(decoded)), "deterministic complete roundtrip");
        Check(decoded.Sections[99].SequenceEqual(new byte[] { 13, 37, 42 }), "unknown section preserved");
        var reversed = sample with { Sections = sample.Sections.Reverse().ToDictionary(x => x.Key, x => x.Value) };
        Check(bytes.SequenceEqual(UefaStateEnvelope.Encode(reversed)), "dictionary order does not change stream");
        foreach (var (id, body) in sample.Sections)
            Check(body.SequenceEqual(decoded.Sections[id]), "section " + id + " is lossless");
        Reject(() => UefaStateEnvelope.Decode(bytes, Guid.NewGuid(), Executable, Rules), "wrong career rejected");
        Reject(() => UefaStateEnvelope.Decode(bytes, Career, new string('B', 64), Rules), "wrong executable rejected");
        Reject(() => UefaStateEnvelope.Decode(bytes, Career, Executable, new string('B', 64)), "wrong rules rejected");
        var corrupt = (byte[])bytes.Clone(); corrupt[^1] ^= 1;
        Reject(() => Read(corrupt), "payload corruption rejected");
        corrupt = (byte[])bytes.Clone(); corrupt[24] ^= 1;
        Reject(() => Read(corrupt), "metadata corruption rejected");
        corrupt = (byte[])bytes.Clone(); BinaryPrimitives.WriteUInt32LittleEndian(corrupt.AsSpan(8), 2);
        Reject(() => Read(corrupt), "newer schema rejected without rewrite");
        Reject(() => Read(bytes[..^1]), "truncated stream rejected");
        Reject(() => Read(bytes.Concat(new byte[1]).ToArray()), "trailing stream bytes rejected");
        corrupt = (byte[])bytes.Clone(); BinaryPrimitives.WriteInt32LittleEndian(corrupt.AsSpan(12), int.MaxValue);
        Reject(() => Read(corrupt), "oversized declared payload rejected before allocation");
        var missing = sample.Sections.Where(x => x.Key != 5).ToDictionary(x => x.Key, x => x.Value);
        Reject(() => UefaStateEnvelope.Encode(sample with { Sections = missing }), "missing mandatory family rejected");
        corrupt = (byte[])bytes.Clone();
        int second = UefaStateEnvelope.HeaderSize + 8 + sample.Sections[1].Length;
        BinaryPrimitives.WriteInt32LittleEndian(corrupt.AsSpan(second), 1); Sign(corrupt);
        Reject(() => Read(corrupt), "duplicate section rejected even with valid checksum");
        corrupt = (byte[])bytes.Clone();
        BinaryPrimitives.WriteInt32LittleEndian(corrupt.AsSpan(UefaStateEnvelope.HeaderSize + 4), -1); Sign(corrupt);
        Reject(() => Read(corrupt), "negative section size rejected even with valid checksum");
        Reject(() => UefaStateEnvelope.Encode(sample with { RevisionId = Guid.Empty }), "empty revision rejected");
        Reject(() => UefaStateEnvelope.Encode(sample with { ExecutableSha256 = "not a hash" }), "malformed hash rejected");
        var different = UefaStateEnvelope.Encode(sample with { RevisionId = Guid.NewGuid(), Sequence = 18 });
        Check(!bytes.SequenceEqual(different) && Read(different).Sequence == 18,
            "two saves on same game date retain different revisions");
        decoded.Sections[1][0] ^= 1;
        Check(Read(bytes).Sections[1][0] == sample.Sections[1][0], "decoded bodies do not alias original bytes");
        // Fixtures are new files in a new folder. No temp cleanup or deletion.
        WriteNew(Path.Combine(output, "sample.uefa"), bytes);
        using (var file = new FileStream(Path.Combine(output, "RESULT.json"), FileMode.CreateNew))
            JsonSerializer.Serialize(file, new { Status = "PASS", Checks = Passed.Count, Passed,
                Scope = "Transport envelope only; opaque sample bodies, not native game state",
                GameStarted = false, NativeArchiveIntegration = "PENDING", DatabaseModified = false });
        Console.WriteLine("PASS " + Passed.Count + " UEFA state envelope checks; native integration PENDING");
        return 0;
    }

    private static UefaStateSnapshot Sample() => new(Career, Revision, 2007, 17, Executable, Rules,
        new Dictionary<int, byte[]> {
            [1] = new byte[] { 1, 2, 3 }, [2] = new byte[] { 4, 5, 6, 7 },
            [3] = new byte[] { 8, 9 }, [4] = new byte[] { 10, 11 },
            [5] = new byte[] { 12 }, [99] = new byte[] { 13, 37, 42 }
        });
    private static UefaStateSnapshot Read(byte[] data) => UefaStateEnvelope.Decode(data, Career, Executable, Rules);
    private static void Sign(byte[] bytes)
    {
        using var hash = IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
        hash.AppendData(bytes.AsSpan(0, 128)); hash.AppendData(bytes.AsSpan(UefaStateEnvelope.HeaderSize));
        hash.GetHashAndReset().CopyTo(bytes, 128);
    }
    private static void WriteNew(string path, byte[] bytes)
    {
        using var file = new FileStream(path, FileMode.CreateNew, FileAccess.Write);
        file.Write(bytes); file.Flush(true);
    }
    private static void Check(bool condition, string message)
    { if (!condition) throw new Exception(message); Passed.Add(message); }
    private static void Reject(Action action, string message)
    {
        try { action(); } catch (InvalidDataException) { Passed.Add(message); return; }
        throw new Exception("Invalid data accepted: " + message);
    }
}
