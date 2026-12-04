using System;
using System.IO;
using System.Linq;
using System.Text;

namespace FmLauncher;

// Readonly PE32 export/section lookup for our hash-verified private module.
// Forwarded exports are deliberately unsupported for native callback bindings.
internal sealed class UefaPrivatePeImage
{
    private readonly byte[] bytes;
    private readonly int sections, count;
    private readonly uint exportRva, exportSize;
    internal uint PreferredBase { get; }
    internal uint ImageSize { get; }
    internal uint EntryPoint { get; }

    internal UefaPrivatePeImage(byte[] source, bool requireDll)
    {
        bytes = source.ToArray();
        if (bytes.Length < 256 || U16(0) != 0x5A4D) throw Invalid();
        int pe = checked((int)U32(0x3C));
        if (U32(pe) != 0x4550 || U16(pe + 4) != 0x14C || U16(pe + 24) != 0x10B
            || (requireDll && (U16(pe + 22) & 0x2000) == 0)) throw Invalid();
        count = U16(pe + 6); sections = checked(pe + 24 + U16(pe + 20));
        if (count is < 1 or > 96 || sections > bytes.Length - count * 40) throw Invalid();
        PreferredBase = U32(pe + 24 + 28); ImageSize = U32(pe + 24 + 56);
        EntryPoint = U32(pe + 24 + 16);
        exportRva = U32(pe + 24 + 96); exportSize = U32(pe + 24 + 100);
    }
    private ushort U16(int offset)
    { if (offset < 0 || offset > bytes.Length - 2) throw Invalid(); return BitConverter.ToUInt16(bytes, offset); }
    private uint U32(int offset)
    { if (offset < 0 || offset > bytes.Length - 4) throw Invalid(); return BitConverter.ToUInt32(bytes, offset); }
    private int Offset(uint rva, int size)
    {
        for (int i = 0; i < count; i++) {
            int at = sections + i * 40; uint start = U32(at + 12), length = U32(at + 16);
            if (rva >= start && (ulong)rva - start + (uint)size <= length) {
                long offset = (long)U32(at + 20) + rva - start;
                if (offset < 0 || offset + size > bytes.Length) throw Invalid();
                return (int)offset;
            }
        }
        throw Invalid();
    }
    internal byte[] AtAddress(uint address, int size)
    {
        if (address < PreferredBase || size < 0) throw Invalid();
        return bytes.AsSpan(Offset(address - PreferredBase, size), size).ToArray();
    }
    internal uint ExportRva(string name) => FindExportRva(name)
        ?? throw new InvalidDataException("Private UEFA module is missing export " + name);

    internal uint? FindExportRva(string name)
    {
        if (exportRva == 0) throw Invalid();
        int directory = Offset(exportRva, 40);
        uint functions = U32(directory + 20), names = U32(directory + 24);
        if (functions > 65536 || names > functions) throw Invalid();
        int functionTable = Offset(U32(directory + 28), checked((int)functions * 4));
        int nameTable = Offset(U32(directory + 32), checked((int)names * 4));
        int ordinals = Offset(U32(directory + 36), checked((int)names * 2));
        for (int i = 0; i < names; i++) {
            uint stringRva = U32(nameTable + i * 4); int start = Offset(stringRva, 1), end = start;
            while (end < bytes.Length && end - start < 512 && bytes[end] != 0) end++;
            if (end >= bytes.Length || end - start >= 512) throw Invalid();
            if (!Encoding.ASCII.GetString(bytes, start, end - start).Equals(name, StringComparison.Ordinal)) continue;
            int ordinal = U16(ordinals + i * 2); if (ordinal >= functions) throw Invalid();
            uint rva = U32(functionTable + ordinal * 4);
            if (rva == 0 || rva >= ImageSize || ((ulong)rva >= exportRva && (ulong)rva < (ulong)exportRva + exportSize)) throw Invalid();
            return rva;
        }
        return null;
    }
    private static InvalidDataException Invalid() => new("Unsupported or malformed private UEFA PE32 image");
}
