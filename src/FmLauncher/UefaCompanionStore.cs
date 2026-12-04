using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;
using System.Security.Cryptography;

namespace FmLauncher;

internal sealed record UefaCompanionLocation(string SaveSha256, long SaveLength, string Path);
internal sealed record UefaNativeFileFingerprint(string Sha256, long Length);

// Storage for an ALREADY completed native save and its frozen snapshot.
// This class cannot prove native completion or snapshot timing. Callers must not
// invoke CommitCompletedSave from the existing generic SaveCompleted event.
// Native saves are opened read-only. Nothing is overwritten or deleted here.
internal static class UefaCompanionStore
{
    private const int HeaderSize = 56;
    private const int DigestSize = 32;
    private const uint Version = 1;
    private const int MaximumEnvelope = UefaStateEnvelope.HeaderSize + UefaStateEnvelope.MaximumPayload;
    private static ReadOnlySpan<byte> Magic => "FMUEFAC1"u8;

    internal static UefaCompanionLocation CommitCompletedSave(string savePath, UefaStateSnapshot snapshot,
        UefaNativeFileFingerprint? expected = null, Action<UefaNativeFileFingerprint>? inspected = null)
    {
        byte[] envelope = UefaStateEnvelope.Encode(snapshot);
        using var save = OpenSave(savePath);
        var (hash, length) = Fingerprint(save);
        if (expected is not null && (expected.Length != length
            || !expected.Sha256.Equals(hash, StringComparison.OrdinalIgnoreCase)))
            throw new InvalidDataException("Native save changed after the observed completed save; recovery is required.");
        // Called while the native bytes remain locked against writes. The
        // coordinator retains this identity before publishing any companion.
        inspected?.Invoke(new(hash, length));
        string folder = System.IO.Path.Combine(System.IO.Path.GetDirectoryName(System.IO.Path.GetFullPath(savePath))!, ".fm08-uefa");
        string destination = System.IO.Path.Combine(folder, hash + ".uefa");
        byte[] content = Bind(hash, length, envelope);
        Directory.CreateDirectory(folder);
        // Identical FM bytes cannot safely select two different mod snapshots.
        // Reuse the same frozen revision for unchanged state / exact copies.
        if (File.Exists(destination))
        {
            VerifySame(destination, content);
            return new(hash, length, destination);
        }
        string pending = System.IO.Path.Combine(folder, hash + "." + Guid.NewGuid().ToString("N") + ".pending");
        using (var output = new FileStream(pending, FileMode.CreateNew, FileAccess.Write, FileShare.None))
        {
            output.Write(content);
            output.Flush(true);
        }
        VerifySame(pending, content);
        try { File.Move(pending, destination); } // Same-volume publish; never overwrite.
        catch (IOException) when (File.Exists(destination))
        {
            VerifySame(destination, content); // A concurrent identical publisher is harmless.
            // Preserve our pending file as required by the project's no-delete rule.
        }
        VerifySame(destination, content);
        return new(hash, length, destination);
    }

    internal static UefaStateSnapshot Load(string savePath, Guid expectedCareer,
        string executableSha256, string rulesSha256)
    {
        using var save = OpenSave(savePath);
        var (hash, length) = Fingerprint(save);
        string full = System.IO.Path.GetFullPath(savePath);
        string primary = System.IO.Path.Combine(System.IO.Path.GetDirectoryName(full)!, ".fm08-uefa", hash + ".uefa");
        string portable = System.IO.Path.ChangeExtension(full, ".uefa");
        string path = File.Exists(primary) ? primary : portable;
        if (!File.Exists(path)) throw new FileNotFoundException("The exact UEFA companion is missing.", primary);
        byte[] envelope = Unbind(ReadBounded(path), hash, length);
        return UefaStateEnvelope.Decode(envelope, expectedCareer, executableSha256, rulesSha256);
    }

    // Discover the mod career ID only AFTER binding to the exact native bytes.
    // This supports a fresh controller process without a separate GUID registry.
    // Loaded-world token/date/source checks still follow in the load controller.
    internal static UefaStateSnapshot LoadMatchedSave(string savePath,string executableSha256,string rulesSha256)
    {
        using var save=OpenSave(savePath);
        var(hash,length)=Fingerprint(save);
        string full=System.IO.Path.GetFullPath(savePath);
        string primary=System.IO.Path.Combine(System.IO.Path.GetDirectoryName(full)!,".fm08-uefa",hash+".uefa");
        string path=File.Exists(primary)?primary:System.IO.Path.ChangeExtension(full,".uefa");
        if(!File.Exists(path))throw new FileNotFoundException("The exact UEFA companion is missing.",primary);
        byte[] envelope=Unbind(ReadBounded(path),hash,length);
        if(envelope.Length<UefaStateEnvelope.HeaderSize)throw new InvalidDataException("Truncated UEFA envelope");
        return UefaStateEnvelope.Decode(envelope,new Guid(envelope.AsSpan(32,16)),executableSha256,rulesSha256);
    }

    internal static void ExportPortable(string savePath, string destination,
        Guid expectedCareer, string executableSha256, string rulesSha256)
    {
        using var save = OpenSave(savePath);
        var (hash, length) = Fingerprint(save);
        string folder = System.IO.Path.GetDirectoryName(System.IO.Path.GetFullPath(savePath))!;
        string source = System.IO.Path.Combine(folder, ".fm08-uefa", hash + ".uefa");
        if (!File.Exists(source)) source = System.IO.Path.ChangeExtension(System.IO.Path.GetFullPath(savePath), ".uefa");
        byte[] content = ReadBounded(source);
        UefaStateEnvelope.Decode(Unbind(content, hash, length), expectedCareer, executableSha256, rulesSha256);
        destination = System.IO.Path.GetFullPath(destination);
        if (File.Exists(destination)) { VerifySame(destination, content); return; }
        using var output = new FileStream(destination, FileMode.CreateNew, FileAccess.Write, FileShare.None);
        output.Write(content);
        output.Flush(true);
    }

    private static FileStream OpenSave(string path)
    {
        if (!string.Equals(System.IO.Path.GetExtension(path), ".fm", StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Expected a Football Manager .fm save.");
        // Prevent replacement/writes during the hash and companion operation.
        // Obtaining this handle alone is NOT evidence of native save completion.
        return new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read);
    }

    private static (string Hash, long Length) Fingerprint(FileStream save)
    {
        long length = save.Length;
        save.Position = 0;
        string hash = Convert.ToHexString(SHA256.HashData(save)).ToLowerInvariant();
        if (length <= 0 || save.Length != length || save.Position != length)
            throw new InvalidDataException("Empty or unstable save file.");
        return (hash, length);
    }

    private static byte[] Bind(string hash, long length, byte[] envelope)
    {
        var bytes = new byte[HeaderSize + envelope.Length + DigestSize];
        Magic.CopyTo(bytes);
        BinaryPrimitives.WriteUInt32LittleEndian(bytes.AsSpan(8), Version);
        BinaryPrimitives.WriteInt64LittleEndian(bytes.AsSpan(12), length);
        Convert.FromHexString(hash).CopyTo(bytes, 20);
        BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(52), envelope.Length);
        envelope.CopyTo(bytes, HeaderSize);
        SHA256.HashData(bytes.AsSpan(0, bytes.Length - DigestSize)).CopyTo(bytes, bytes.Length - DigestSize);
        return bytes;
    }

    private static byte[] Unbind(byte[] bytes, string hash, long length)
    {
        if (bytes.Length < HeaderSize + DigestSize || !bytes.AsSpan(0, 8).SequenceEqual(Magic)
            || BinaryPrimitives.ReadUInt32LittleEndian(bytes.AsSpan(8)) != Version)
            throw new InvalidDataException("Invalid or unsupported UEFA companion header.");
        int size = BinaryPrimitives.ReadInt32LittleEndian(bytes.AsSpan(52));
        if (size is < UefaStateEnvelope.HeaderSize or > MaximumEnvelope
            || bytes.Length != HeaderSize + size + DigestSize
            || !CryptographicOperations.FixedTimeEquals(
                SHA256.HashData(bytes.AsSpan(0, bytes.Length - DigestSize)), bytes.AsSpan(bytes.Length - DigestSize)))
            throw new InvalidDataException("Corrupt UEFA companion length or checksum.");
        if (BinaryPrimitives.ReadInt64LittleEndian(bytes.AsSpan(12)) != length
            || !CryptographicOperations.FixedTimeEquals(bytes.AsSpan(20, 32), Convert.FromHexString(hash)))
            throw new InvalidDataException("This UEFA companion belongs to different save bytes.");
        return bytes.AsSpan(HeaderSize, size).ToArray();
    }

    private static byte[] ReadBounded(string path)
    {
        using var input = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        if (input.Length < HeaderSize + DigestSize || input.Length > HeaderSize + MaximumEnvelope + DigestSize)
            throw new InvalidDataException("Invalid UEFA companion file size.");
        var bytes = new byte[(int)input.Length];
        input.ReadExactly(bytes);
        return bytes;
    }

    private static void VerifySame(string path, byte[] expected)
    {
        if (!ReadBounded(path).AsSpan().SequenceEqual(expected))
            throw new InvalidDataException("Conflicting or incomplete UEFA companion; existing files were preserved.");
    }
}
