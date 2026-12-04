using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;

namespace FmLauncher;

// Transport only. No game hooks, native pointers, file I/O or configuration changes.
// The caller must freeze its native state before supplying the five section bodies.
internal sealed record UefaStateSnapshot(Guid CareerId, Guid RevisionId, int Season,
    ulong Sequence, string ExecutableSha256, string RulesSha256,
    IReadOnlyDictionary<int, byte[]> Sections);

internal static class UefaStateEnvelope
{
    internal const uint Version = 1;
    internal const uint CompressedVersion = 2;
    internal const int HeaderSize = 160;
    internal const int MaximumPayload = 16 * 1024 * 1024;
    internal const int MaximumSection = 8 * 1024 * 1024;
    // V1 wire limits remain unchanged. V2 permits bounded expanded history,
    // while the stored file still has the original 16 MiB payload ceiling.
    internal const int MaximumExpandedSection = 64 * 1024 * 1024;
    internal const int MaximumExpandedPayload = 128 * 1024 * 1024;
    internal const int MaximumSections = 64;
    // Mandatory families: run/stage state, pairings/bindings, discipline,
    // seeding/frozen tables, coefficients/processed awards. Bodies are versioned
    // by their owning engine module; this envelope does not invent their layout.
    private static ReadOnlySpan<byte> Magic => "FM08UEFA"u8;

    internal static byte[] Encode(UefaStateSnapshot value)
    {
        ValidateSnapshot(value);
        long rawSize = value.Sections.Sum(p => 8L + p.Value.Length);
        if (rawSize > MaximumPayload || value.Sections.Any(p => p.Value.Length > MaximumSection))
            return EncodeCompressed(value);
        ArgumentNullException.ThrowIfNull(value);
        ValidateIdentity(value.CareerId, value.RevisionId, value.Season, value.Sequence);
        var executable = HashBytes(value.ExecutableSha256);
        var rules = HashBytes(value.RulesSha256);
        ArgumentNullException.ThrowIfNull(value.Sections);
        if (value.Sections.Count is < 5 or > MaximumSections
            || Enumerable.Range(1, 5).Any(id => !value.Sections.ContainsKey(id)))
            throw Invalid("Missing mandatory UEFA state family or excessive section count.");
        long payloadSize = 0;
        foreach (var (id, body) in value.Sections)
        {
            if (id <= 0 || body is null || body.Length > MaximumSection)
                throw Invalid("Invalid UEFA section identifier or size.");
            payloadSize += 8L + body.Length;
            if (payloadSize > MaximumPayload) throw Invalid("UEFA state exceeds payload limit.");
        }
        var bytes = new byte[HeaderSize + (int)payloadSize];
        Magic.CopyTo(bytes);
        BinaryPrimitives.WriteUInt32LittleEndian(bytes.AsSpan(8), Version);
        BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(12), (int)payloadSize);
        BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(16), value.Sections.Count);
        BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(20), value.Season);
        BinaryPrimitives.WriteUInt64LittleEndian(bytes.AsSpan(24), value.Sequence);
        value.CareerId.TryWriteBytes(bytes.AsSpan(32, 16));
        value.RevisionId.TryWriteBytes(bytes.AsSpan(48, 16));
        executable.CopyTo(bytes, 64);
        rules.CopyTo(bytes, 96);
        var offset = HeaderSize;
        foreach (var (id, body) in value.Sections.OrderBy(pair => pair.Key))
        {
            BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(offset), id);
            BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(offset + 4), body.Length);
            body.CopyTo(bytes, offset + 8);
            offset += 8 + body.Length;
        }
        Digest(bytes).CopyTo(bytes, 128);
        return bytes;
    }

    // Hot publication paths validate owned logical sections without allocating,
    // hashing or compressing a second complete transport representation.
    internal static void ValidateSnapshot(UefaStateSnapshot value)
    {
        ArgumentNullException.ThrowIfNull(value);
        ValidateIdentity(value.CareerId, value.RevisionId, value.Season, value.Sequence);
        _ = HashBytes(value.ExecutableSha256); _ = HashBytes(value.RulesSha256);
        ArgumentNullException.ThrowIfNull(value.Sections);
        if (value.Sections.Count is < 5 or > MaximumSections
            || Enumerable.Range(1, 5).Any(id => !value.Sections.ContainsKey(id)))
            throw Invalid("Missing mandatory UEFA state family or excessive section count.");
        long expanded = 0;
        foreach (var (id, body) in value.Sections)
        {
            if (id <= 0 || body is null || body.Length > MaximumExpandedSection)
                throw Invalid("Invalid UEFA expanded section identifier or size.");
            expanded += 16L + body.Length;
            if (expanded > MaximumExpandedPayload) throw Invalid("UEFA expanded state exceeds payload limit.");
        }
    }

    private static byte[] EncodeCompressed(UefaStateSnapshot value)
    {
        using var payload = new MemoryStream();
        using var writer = new BinaryWriter(payload, System.Text.Encoding.UTF8, true);
        foreach (var (id, body) in value.Sections.OrderBy(p => p.Key))
        {
            byte[] packed = new byte[BrotliEncoder.GetMaxCompressedLength(body.Length)];
            if (!BrotliEncoder.TryCompress(body, packed, out int written, quality: 1, window: 22))
                throw Invalid("Could not compress UEFA state section.");
            bool compressed = written < body.Length;
            int size = compressed ? written : body.Length;
            if (payload.Length + 16L + size > MaximumPayload)
                throw Invalid("Compressed UEFA state exceeds stored payload limit.");
            writer.Write(id); writer.Write(body.Length); writer.Write(size); writer.Write(compressed ? 1 : 0);
            writer.Write(compressed ? packed.AsSpan(0, written) : body.AsSpan());
        }
        byte[] bytes = new byte[HeaderSize + checked((int)payload.Length)];
        Magic.CopyTo(bytes);
        BinaryPrimitives.WriteUInt32LittleEndian(bytes.AsSpan(8), CompressedVersion);
        BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(12), checked((int)payload.Length));
        BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(16), value.Sections.Count);
        BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(20), value.Season);
        BinaryPrimitives.WriteUInt64LittleEndian(bytes.AsSpan(24), value.Sequence);
        value.CareerId.TryWriteBytes(bytes.AsSpan(32, 16)); value.RevisionId.TryWriteBytes(bytes.AsSpan(48, 16));
        HashBytes(value.ExecutableSha256).CopyTo(bytes, 64); HashBytes(value.RulesSha256).CopyTo(bytes, 96);
        payload.GetBuffer().AsSpan(0, checked((int)payload.Length)).CopyTo(bytes.AsSpan(HeaderSize));
        Digest(bytes).CopyTo(bytes, 128);
        return bytes;
    }

    internal static UefaStateSnapshot Decode(ReadOnlySpan<byte> bytes, Guid expectedCareer,
        string expectedExecutableSha256, string expectedRulesSha256)
    {
        if (bytes.Length < HeaderSize || !bytes[..8].SequenceEqual(Magic))
            throw Invalid("Missing or truncated UEFA state header.");
        uint version = BinaryPrimitives.ReadUInt32LittleEndian(bytes[8..]);
        if (version != Version && version != CompressedVersion)
            throw Invalid("Unsupported UEFA state version; migration is required.");
        int length = BinaryPrimitives.ReadInt32LittleEndian(bytes[12..]);
        int count = BinaryPrimitives.ReadInt32LittleEndian(bytes[16..]);
        if (length is < 0 or > MaximumPayload || count is < 5 or > MaximumSections
            || bytes.Length != HeaderSize + length)
            throw Invalid("Invalid UEFA state length or section count.");
        if (!CryptographicOperations.FixedTimeEquals(Digest(bytes), bytes.Slice(128, 32)))
            throw Invalid("UEFA state checksum mismatch.");
        var career = new Guid(bytes.Slice(32, 16));
        var revision = new Guid(bytes.Slice(48, 16));
        int season = BinaryPrimitives.ReadInt32LittleEndian(bytes[20..]);
        ulong sequence = BinaryPrimitives.ReadUInt64LittleEndian(bytes[24..]);
        ValidateIdentity(career, revision, season, sequence);
        if (career != expectedCareer
            || !CryptographicOperations.FixedTimeEquals(bytes.Slice(64, 32), HashBytes(expectedExecutableSha256))
            || !CryptographicOperations.FixedTimeEquals(bytes.Slice(96, 32), HashBytes(expectedRulesSha256)))
            throw Invalid("UEFA state belongs to a different career, executable or ruleset.");
        var sections = new Dictionary<int, byte[]>();
        int offset = HeaderSize;
        long expanded = 0;
        for (int i = 0; i < count; i++)
        {
            int sectionHeader = version == Version ? 8 : 16;
            if (bytes.Length - offset < sectionHeader) throw Invalid("Truncated UEFA section header.");
            int id = BinaryPrimitives.ReadInt32LittleEndian(bytes[offset..]);
            int size = BinaryPrimitives.ReadInt32LittleEndian(bytes[(offset + 4)..]);
            int stored = version == Version ? size : BinaryPrimitives.ReadInt32LittleEndian(bytes[(offset + 8)..]);
            int codec = version == Version ? 0 : BinaryPrimitives.ReadInt32LittleEndian(bytes[(offset + 12)..]);
            offset += sectionHeader;
            int maximum = version == Version ? MaximumSection : MaximumExpandedSection;
            expanded += sectionHeader + (long)size;
            if (id <= 0 || size < 0 || size > maximum || stored < 0 || stored > bytes.Length - offset
                || expanded > (version == Version ? MaximumPayload : MaximumExpandedPayload)
                || codec is < 0 or > 1 || (codec == 0 && stored != size)
                || sections.ContainsKey(id)) throw Invalid("Invalid or duplicate UEFA section.");
            byte[] body;
            if (codec == 0) body = bytes.Slice(offset, size).ToArray();
            else
            {
                body = new byte[size];
                using var decoder = new BrotliDecoder();
                var status = decoder.Decompress(bytes.Slice(offset, stored), body, out int used, out int written);
                if (status != System.Buffers.OperationStatus.Done || used != stored || written != size)
                    throw Invalid("Invalid compressed UEFA section or expanded length.");
            }
            sections.Add(id, body);
            offset += stored;
        }
        if (offset != bytes.Length || Enumerable.Range(1, 5).Any(id => !sections.ContainsKey(id)))
            throw Invalid("Missing UEFA state family or trailing payload.");
        // Unknown positive section IDs are preserved for forward-compatible
        // roundtrips within this envelope version, never silently discarded.
        return new UefaStateSnapshot(career, revision, season, sequence,
            Convert.ToHexString(bytes.Slice(64, 32)), Convert.ToHexString(bytes.Slice(96, 32)), sections);
    }

    private static byte[] Digest(ReadOnlySpan<byte> bytes)
    {
        using var hash = IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
        hash.AppendData(bytes[..128]);
        hash.AppendData(bytes[HeaderSize..]);
        return hash.GetHashAndReset();
    }

    private static void ValidateIdentity(Guid career, Guid revision, int season, ulong sequence)
    {
        if (career == Guid.Empty || revision == Guid.Empty || season is < 1900 or > 2200 || sequence == 0)
            throw Invalid("Invalid UEFA career/revision/season identity.");
    }

    private static byte[] HashBytes(string value)
    {
        if (value is null || value.Length != 64 || value.Any(c => !Uri.IsHexDigit(c)))
            throw Invalid("Expected a SHA256 hexadecimal value.");
        return Convert.FromHexString(value);
    }

    private static InvalidDataException Invalid(string message) => new(message);
}
