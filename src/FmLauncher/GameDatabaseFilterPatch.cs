using System.Buffers.Binary;
using System.Text;

namespace FmLauncher;

// Scoped NEW-CAREER selector only. Never hook the general database resolver.
// Paths must come from a separately authenticated compatible-database catalog;
// this patch deliberately has no name/suffix heuristic or filesystem effects.
internal static class GameDatabaseFilterPatch
{
    internal const uint EnumerationCall = 0x005073D4, PreferredCall = 0x00507410;
    internal const uint Enumerate = 0x00C5A420, Preferred = 0x00C5B1E0;
    internal const uint ActiveListVtable = 0x01670248;
    internal const int MaximumPaths = 128, MaximumPathChars = 1023;
    internal const int SnapshotPathOffset = 64, EntriesOffset = 0x1000, StringsOffset = 0x2000;
    internal static ReadOnlySpan<byte> EnumerationOriginal => [0xE8,0x47,0x30,0x75,0];
    internal static ReadOnlySpan<byte> PreferredOriginal => [0xE8,0xCB,0x3D,0x75,0];

    internal sealed record NativeTargets(uint Enumerate, uint Preferred, uint PropertyList,
        uint FindProperty, uint TypedListValue, uint FileConstructor, uint ResolveFolder, uint FolderPath,
        uint StringDestructor, uint FileDestructor, uint BaseDestructor, uint ListVtable, uint StringVtable);
    internal static NativeTargets GameTargets { get; } = new(Enumerate, Preferred,
        0x00F5BF40, 0x00F4C200, 0x00F5BF50, 0x00F82AB0, 0x00F84C90, 0x00F832F0,
        0x00F4F520, 0x00F823B0, 0x00F81BD0, ActiveListVtable, 0x0166A398);

    internal static byte[] Data(uint address, IReadOnlyList<string> paths,bool excludeMatches=false)
    {
        if (paths.Count > MaximumPaths) throw new ArgumentException("Too many explicitly compatible databases");
        var normalized = paths.Select(NormalizePath).ToArray();
        if (normalized.Distinct(StringComparer.Ordinal).Count() != normalized.Length)
            throw new ArgumentException("Duplicate compatible database path");
        int size = checked(StringsOffset + normalized.Sum(p => checked((p.Length + 1) * 2)));
        _ = checked(address + (uint)size);
        var data = new byte[size];
        Put(0, 1); Put(4, (uint)size); Put(8, (uint)paths.Count); Put(12, address + EntriesOffset);
        // Diagnostic declaration only; policy is compiled into immutable CODE.
        // It is not a mutable switch in the native producer's data region.
        Put(0x900,excludeMatches?1u:0u);
        int cursor = StringsOffset;
        for (int i = 0; i < normalized.Length; i++)
        {
            Put(EntriesOffset + 8 * i, (uint)normalized[i].Length);
            Put(EntriesOffset + 8 * i + 4, checked(address + (uint)cursor));
            byte[] text = Encoding.Unicode.GetBytes(normalized[i] + "\0");
            text.CopyTo(data, cursor); cursor += text.Length;
        }
        return data;
        void Put(int offset, uint value) => BinaryPrimitives.WriteUInt32LittleEndian(data.AsSpan(offset,4),value);
    }

    private static string NormalizePath(string path)
    {
        // Native comparison intentionally normalizes only ASCII case and slash.
        // Reject non-ASCII catalog inputs until their native comparison is proved.
        if (!Path.IsPathFullyQualified(path) || !Path.GetExtension(path).Equals(".xml", StringComparison.OrdinalIgnoreCase)
            || path.Length > MaximumPathChars || path.Any(c => c < 32 || c > 126))
            throw new ArgumentException("An absolute ASCII XML path is required");
        string directory=Path.TrimEndingDirectorySeparator(Path.GetDirectoryName(path)!);
        // F832F0(flag1) includes the virtual filesystem's computer root. Actual
        // FM witness: DESKTOP-367BDC5/J:/FM08dev/Dane/db/<database>. This is
        // identity from the local machine/root, never a guessed EXT suffix.
        if(directory.Length<3||directory[1]!=':'||directory.StartsWith("\\\\",StringComparison.Ordinal))
            throw new ArgumentException("Native network database roots are not mapped yet");
        string native=(Environment.MachineName+"/"+directory).Replace('/', '\\').ToLowerInvariant();
        if(native.Length>MaximumPathChars||native.Any(c=>c<32||c>126))
            throw new ArgumentException("Native database root exceeds the supported path representation");
        return native;
    }

    internal static byte[] Build(uint codeAddress, uint data, NativeTargets? fixtureTargets = null,bool excludeMatches=false)
    {
        var t = fixtureTargets ?? GameTargets;
        var c = new NativeCode(codeAddress);
        // cdecl(list*, kind): original is called exactly once with unchanged args.
        c.Emit(0x55,0x8B,0xEC,0x53,0x56,0x57,0x83,0xEC,0x18);
        c.Emit(0xFF,0x75,0x0C,0xFF,0x75,0x08); c.Call(t.Enumerate); c.Emit(0x83,0xC4,8);
        c.Emit(0x89,0x45,0xF0,0x8B,0x5D,8); // original result; EBX=list
        c.Emit(0xFF,0x05); c.Dword(data+16); // observations, diagnostic only
        c.Emit(0x89,0x1D); c.Dword(data+36);
        c.Emit(0xC7,0x05); c.Dword(data+32); c.Dword(0);
        c.Emit(0x81,0x3B); c.Dword(t.ListVtable); c.Branch(0x85,"invalidList");
        c.Emit(0x0F,0xBF,0x43,8,0x85,0xC0); c.Branch(0x88,"invalidList");
        c.Emit(0x3D); c.Dword(4096); c.Branch(0x87,"invalidList");
        c.Emit(0x0F,0xBF,0x53,0x0C,0x85,0xD2); c.Branch(0x88,"invalidList");
        c.Emit(0x3B,0xC2); c.Branch(0x87,"invalidList");
        c.Emit(0x85,0xC0); c.Branch(0x84,"listReady");
        c.Emit(0x83,0x7B,4,0); c.Branch(0x84,"invalidList");
        c.Mark("listReady");
        c.Emit(0xA3); c.Dword(data+20); c.Emit(0x89,0x45,0xEC); // original count
        c.Emit(0x33,0xF6,0x33,0xFF); // read/write indices
        c.Mark("next");
        c.Emit(0x3B,0x75,0xEC); c.Branch(0x83,"complete");
        c.Emit(0x8B,0x43,4,0x8B,0x04,0xB0,0x89,0x45,0xE8,0x85,0xC0); // slot value
        c.Emit(0xA3); c.Dword(data+52); // borrowed pointer, diagnostic only
        c.Branch(0x84,"reject");
        c.Emit(0x8B,0x50,4,0x89,0x15); c.Dword(data+40);
        c.Emit(0x8B,0xC8); c.Call(t.PropertyList); c.Emit(0x85,0xC0); c.Branch(0x84,excludeMatches?"accept":"reject");
        c.Emit(0x8B,0x10,0x89,0x15); c.Dword(data+44);
        c.Emit(0x8B,0xC8); c.Call("folderPath");
        c.Emit(0x85,0xC0); c.Branch(0x84,excludeMatches?"accept":"reject");
        c.Emit(0x8B,0x0D); c.Dword(data+48);
        c.Emit(0x89,0x45,0xE4,0x89,0x4D,0xE0);
        c.Emit(0x33,0xD2); // allowed entry index
        c.Mark("allowed");
        c.Emit(0x3B,0x15); c.Dword(data+8); c.Branch(0x83,excludeMatches?"accept":"reject");
        c.Emit(0xB8); c.Dword(data+EntriesOffset); c.Emit(0x8D,0x04,0xD0);
        c.Emit(0x8B,0x4D,0xE0,0x3B,0x08); c.Branch(0x85,"nextAllowed");
        c.Emit(0x8B,0x40,4,0x89,0x45,0xDC,0x33,0xC9);
        c.Mark("character");
        c.Emit(0x8B,0x45,0xE4,0x0F,0xB7,0x04,0x48); // candidate char
        c.Emit(0x83,0xF8,0x41); c.Branch(0x82,"slash");
        c.Emit(0x83,0xF8,0x5A); c.Branch(0x87,"slash"); c.Emit(0x83,0xC0,0x20);
        c.Mark("slash"); c.Emit(0x83,0xF8,0x2F); c.Branch(0x85,"compare"); c.Emit(0xB8); c.Dword(0x5C);
        c.Mark("compare"); c.Emit(0x50,0x8B,0x45,0xDC,0x0F,0xB7,0x04,0x48,0x3B,0x04,0x24,0x8D,0x64,0x24,4);
        c.Branch(0x85,"nextAllowed"); c.Emit(0x41,0x3B,0x4D,0xE0); c.Branch(0x82,"character");
        c.Jump(excludeMatches?"reject":"accept");
        c.Mark("nextAllowed"); c.Emit(0x42); c.Jump("allowed");
        c.Mark("accept");
        // Classification changes ONLY an owned512-byte bitset. Native list
        // ownership remains intact if a filesystem/string helper throws.
        c.Emit(0x0F,0xAB,0x35); c.Dword(data+0xC00); c.Jump("advance");
        c.Mark("reject"); c.Emit(0x0F,0xB3,0x35); c.Dword(data+0xC00);
        c.Mark("advance"); c.Emit(0x46); c.Jump("next");
        c.Mark("complete"); c.Emit(0x33,0xF6,0x33,0xFF);
        c.Mark("compact"); c.Emit(0x3B,0x75,0xEC); c.Branch(0x83,"tail");
        c.Emit(0x0F,0xA3,0x35); c.Dword(data+0xC00); c.Branch(0x83,"release");
        c.Emit(0x8B,0x43,4,0x8B,0x0C,0xB0,0x89,0x0C,0xB8,0x47); c.Jump("compactNext");
        c.Mark("release");
        // Native +34 releases/zeros exactly this old slot; +30 is NOT erase.
        c.Emit(0x8B,0x43,4,0x8D,0x04,0xB0,0x50,0x8B,0xCB,0x8B,0x13,0xFF,0x52,0x34);
        c.Mark("compactNext"); c.Emit(0x46); c.Jump("compact");
        c.Mark("tail"); c.Emit(0x89,0xF9,0x8B,0x43,4);
        c.Mark("clearTail"); c.Emit(0x3B,0x4D,0xEC); c.Branch(0x83,"publish");
        c.Emit(0xC7,0x04,0x88,0,0,0,0,0x41); c.Jump("clearTail");
        c.Mark("publish");
        c.Emit(0x66,0x89,0x7B,8,0x89,0x3D); c.Dword(data+24);
        c.Emit(0x8B,0x45,0xEC,0x2B,0xC7,0xA3); c.Dword(data+28);
        c.Emit(0x8B,0xC7); c.Jump("return");
        c.Mark("invalidList");
        // Unsupported ownership must not be guessed or partially compacted.
        // Return zero to the SCOPED new-career caller, which takes its no-DB
        // branch. Leave the unknown object intact for its native destructor.
        c.Emit(0xC7,0x05); c.Dword(data+32); c.Dword(1);
        c.Emit(0x33,0xC0);
        c.Mark("return"); c.Emit(0x83,0xC4,0x18,0x5F,0x5E,0x5B,0x5D,0xC3);
        AppendFolderPath(c,data,t);
        return c.Finish();
    }

    // Mirrors502688..5026E2 native folder resolution ABI. Borrow the typed
    // path list; create one44-byte SI_FILE with virtual base at+24, reconstruct
    // read-only (create=0), obtain SI_STRING, copy characters before destruction.
    private static void AppendFolderPath(NativeCode c,uint data,NativeTargets t)
    {
        c.Mark("folderPath"); c.Emit(0x55,0x8B,0xEC,0x53,0x56,0x57,0x81,0xEC); c.Dword(0x80);
        c.Emit(0xC7,0x45,0xEC,0,0,0,0);
        c.Emit(0xC7,0x05);c.Dword(data+48);c.Dword(0);
        c.Emit(0xC7,0x05);c.Dword(data+60);c.Dword(1);
        c.Emit(0x68);c.Dword(0x666F6C64);c.Call(t.FindProperty);
        c.Emit(0x85,0xC0);c.Branch(0x84,"folderDone");
        c.Emit(0x8B,0xC8);c.Call(t.TypedListValue);c.Emit(0x85,0xC0);c.Branch(0x84,"folderDone");
        c.Emit(0x89,0x45,0xE8,0x6A,1,0x8D,0x4D,0xA0);c.Call(t.FileConstructor);
        c.Emit(0xC7,0x45,0xE4,1,0,0,0);
        c.Emit(0xC7,0x05);c.Dword(data+60);c.Dword(2);
        c.Emit(0x6A,0,0xFF,0x75,0xE8,0x8D,0x45,0xE4,0x50,0x8D,0x4D,0xA0);c.Call(t.ResolveFolder);
        c.Emit(0x83,0x7D,0xE4,0);c.Branch(0x85,"fileCleanup");
        c.Emit(0xC7,0x05);c.Dword(data+60);c.Dword(3);
        c.Emit(0x6A,1,0x8D,0x45,0x80,0x50,0x8D,0x4D,0xA0);c.Call(t.FolderPath);
        c.Emit(0x85,0xC0);c.Branch(0x84,"stringCleanup");
        c.Emit(0x8B,0x10,0x89,0x15);c.Dword(data+56);
        c.Emit(0x81,0x38);c.Dword(t.StringVtable);c.Branch(0x85,"stringCleanup");
        c.Emit(0x8B,0x40,8,0x85,0xC0);c.Branch(0x84,"stringCleanup");
        c.Emit(0x0F,0xB7,0x48,4,0x85,0xC9);c.Branch(0x84,"stringCleanup");
        c.Emit(0x81,0xF9);c.Dword(MaximumPathChars);c.Branch(0x87,"stringCleanup");
        c.Emit(0x8B,0x70,8,0x85,0xF6);c.Branch(0x84,"stringCleanup");
        c.Emit(0x89,0x0D);c.Dword(data+48);c.Emit(0xBF);c.Dword(data+SnapshotPathOffset);
        c.Emit(0xF3,0x66,0xA5,0x66,0xC7,7,0,0);
        c.Emit(0xC7,0x45,0xEC);c.Dword(data+SnapshotPathOffset);
        c.Emit(0xC7,0x05);c.Dword(data+60);c.Dword(0);
        c.Mark("stringCleanup");c.Emit(0x8D,0x4D,0x80);c.Call(t.StringDestructor);
        c.Mark("fileCleanup");c.Emit(0x8D,0x4D,0xA0);c.Call(t.FileDestructor);
        c.Emit(0x8D,0x4D,0xC4);c.Call(t.BaseDestructor); // SI_FILE+24, NOT SI_FILE itself
        c.Mark("folderDone");c.Emit(0x8B,0x45,0xEC,0x81,0xC4);c.Dword(0x80);
        c.Emit(0x5F,0x5E,0x5B,0x5D,0xC3);
    }

    internal static byte[] BuildPreferred(uint codeAddress, uint originalPreferred = Preferred)
    {
        var c = new NativeCode(codeAddress);
        c.Emit(0x8B,0x44,0x24,8,0x66,0x83,0x78,8,0); c.Branch(0x85,"native");
        // Filtered zero must not invoke C5B1E0's unfiltered rescan.
        c.Emit(0xB8); c.Dword(0xFFFF); c.Emit(0xC3);
        c.Mark("native"); c.Jump(originalPreferred); return c.Finish();
    }

    internal static byte[] Call(uint site, uint target)
    { var c = new NativeCode(site); c.Call(target); return c.Finish(); }

    internal sealed record Installation(uint DataAddress, uint CodeAddress, int CompatiblePaths,
        string CatalogPayloadSha256, string CodeSha256,bool ExcludeMatches=false);

    // The caller supplies ONLY its fresh owned child's capabilities while game
    // entry is still held. There is no PID/attach/start/close interface here.
    internal static Installation Install(IReadOnlyList<string> compatiblePaths,
        Func<uint,int,byte[]> read, Action<uint,byte[]> write, Func<int,uint> allocate,
        Action<uint,int,uint> protect, Action<uint,int> flush,
        Action<uint,byte[],byte[]> installVerified,bool excludeMatches=false)
    {
        byte[] enumeration=EnumerationOriginal.ToArray(),preferred=PreferredOriginal.ToArray();
        if(!read(EnumerationCall,5).SequenceEqual(enumeration)||!read(PreferredCall,5).SequenceEqual(preferred))
            throw new InvalidDataException("New-career database selector sites changed; entry remains held");
        int dataSize=Data(0x10000,compatiblePaths,excludeMatches).Length;
        uint state=allocate(dataSize),code=allocate(0x2000);
        byte[] data=Data(state,compatiblePaths,excludeMatches),filter=Build(code,state,excludeMatches:excludeMatches),defaultChoice=BuildPreferred(code+0x1000);
        if(filter.Length>0x1000||defaultChoice.Length>0x1000)
            throw new InvalidDataException("Database filter exceeds its owned code pages");
        write(state,data);write(code,filter);write(code+0x1000,defaultChoice);
        if(!read(state,data.Length).SequenceEqual(data)||!read(code,filter.Length).SequenceEqual(filter)
            ||!read(code+0x1000,defaultChoice.Length).SequenceEqual(defaultChoice))
            throw new InvalidDataException("Database filter payload readback differs; entry remains held");
        // Diagnostic header/path remains writable. The compatible path list
        // cannot be altered after bootstrap release by a stale UI setting.
        protect(state+EntriesOffset,data.Length-EntriesOffset,0x02);
        protect(code,0x2000,0x20);flush(code,0x2000);
        installVerified(EnumerationCall,enumeration,Call(EnumerationCall,code));
        installVerified(PreferredCall,preferred,Call(PreferredCall,code+0x1000));
        return new(state,code,compatiblePaths.Count,
            Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(data)),
            Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(filter.Concat(defaultChoice).ToArray())),excludeMatches);
    }
}
