using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Threading;
using FmLauncher;

// Private save-lifecycle experiment, independent of production UI/config/skins.
// Uses only a fresh suspended FM process, never attaches to a user's active FM.
internal static class UefaSaveProbeObserver
{
    private const string ExpectedSha = "157F484BE2EAD4AB27006D1002C2C666A7228197B88B14C8D026E76F31B1D62D";
    private static readonly BindingFlags Flags = BindingFlags.Instance | BindingFlags.NonPublic;
    public static int Main(string[] args)
    {
        string output = Path.GetFullPath(args[0]);
        Directory.CreateDirectory(output);
        using var log = new StreamWriter(new FileStream(Path.Combine(output, "events.jsonl"), FileMode.CreateNew)) { AutoFlush = true };
        void Log(object item) { string json = JsonSerializer.Serialize(item); log.WriteLine(json); Console.WriteLine(json); }
        try
        {
            foreach (var existing in Process.GetProcessesByName("fm"))
            { using (existing) { if (!existing.HasExited) throw new InvalidOperationException("Close FM manually before this private experiment"); } }
            const string game = @"J:\FM08dev\fm.exe";
            using var executable = new FileStream(game, FileMode.Open, FileAccess.Read, FileShare.Read);
            string actualSha = Convert.ToHexString(SHA256.HashData(executable));
            if (actualSha != ExpectedSha) throw new InvalidOperationException("Unverified executable; no process started");
            // Existing start-suspended memory helpers are reused; no old archive,
            // config writer, skin installer or unrelated gameplay patch runs.
            var assembly = Assembly.LoadFrom(@"J:\FM08dev\Launcher_0.1.3_R23\FmLauncher.dll");
            var type = assembly.GetType("FmLauncher.SuspendedGameProcess", throwOnError: true)!;
            bool observeLoads = args.Length > 1 && args[1] == "with-loads";
            var ctor = type.GetConstructor(Flags, null, new[] { typeof(string), typeof(string), typeof(bool) }, null)!;
            using var suspended = (IDisposable)ctor.Invoke(new object?[] { game, null, false });
            object? Invoke(string method, params object[] values) => type.GetMethod(method, Flags)!.Invoke(suspended, values);
            byte[] Read(uint address, int size) => (byte[])Invoke("Read", address, size)!;
            void Write(uint address, byte[] bytes) => Invoke("Write", address, bytes);
            uint Allocate(int size) => (uint)Invoke("Allocate", size)!;
            uint Protect(uint address, int size, uint protection) => (uint)Invoke("Protect", address, size, protection)!;
            void Flush(uint address, int size) => Invoke("Flush", address, size);
            foreach (int kind in new[] { 1, 2, 4, 5, 6, 7 })
            {
                var site = UefaSaveProbePatch.Site(kind);
                byte[] actual = Read(site.Address, site.Original.Length);
                if (!actual.SequenceEqual(site.Original))
                    throw new InvalidOperationException("Unexpected native entry before any patch: " + kind + " actual=" + Convert.ToHexString(actual));
                // Independently compare disk bytes using the PE section map.
                if (!ReadImage(executable, site.Address, site.Original.Length).SequenceEqual(site.Original))
                    throw new InvalidOperationException("Unexpected original image bytes: " + kind);
            }
            uint state = Allocate(UefaSaveProbePatch.StateSize);
            Write(state, new byte[UefaSaveProbePatch.StateSize]);
            var receipts = new List<object>();
            uint loadState = 0;
            if (observeLoads)
            {
                // Reuse the established R23 load observers, without annual
                // history, league changes, old SaveCompleted or any file writer.
                const BindingFlags staticFlags = BindingFlags.Static | BindingFlags.NonPublic;
                var patch = assembly.GetType("FmLauncher.GameLeagueDiagnosticsPatch", true)!;
                var enumType = assembly.GetType("FmLauncher.LeagueDiagnosticKind", true)!;
                loadState = Allocate((int)patch.GetField("StateSize", staticFlags)!.GetRawConstantValue()!);
                Write(loadState, new byte[(int)patch.GetField("StateSize", staticFlags)!.GetRawConstantValue()!]);
                foreach (var (kindName, addressName, originalName) in new[] {
                    ("LoadBegin", "LoadAddress", "LoadOriginal"), ("LoadReturn", "ReturnAddress", "ReturnOriginal") })
                {
                    uint site = (uint)patch.GetField(addressName, staticFlags)!.GetRawConstantValue()!;
                    byte[] original = (byte[])patch.GetField(originalName, staticFlags)!.GetValue(null)!;
                    if (!Read(site, original.Length).SequenceEqual(original)
                        || !ReadImage(executable, site, original.Length).SequenceEqual(original))
                        throw new InvalidOperationException("Unverified existing load site: " + kindName);
                    uint code = Allocate(4096);
                    byte[] payload = (byte[])patch.GetMethod("Build", staticFlags)!.Invoke(null,
                        new object[] { code, loadState, Enum.Parse(enumType, kindName), original, 0u })!;
                    Write(code, payload); Protect(code, payload.Length, 0x20); Flush(code, payload.Length);
                    var jump = new NativeCode(site); jump.Jump(code);
                    byte[] entry = Enumerable.Repeat((byte)0x90, original.Length).ToArray(); jump.Finish().CopyTo(entry, 0);
                    uint prior = Protect(site, entry.Length, 0x40); Write(site, entry);
                    Protect(site, entry.Length, prior); Flush(site, entry.Length);
                    receipts.Add(new { LoadKind = kindName, Address = site, Code = code,
                        Original = Convert.ToHexString(original), Installed = Convert.ToHexString(entry),
                        PayloadSha256 = Convert.ToHexString(SHA256.HashData(payload)) });
                }
            }
            foreach (int kind in new[] { 1, 2, 4, 5, 6, 7 })
            {
                var site = UefaSaveProbePatch.Site(kind);
                uint code = Allocate(4096);
                byte[] payload = UefaSaveProbePatch.Build(code, state, kind, loadState);
                Write(code, payload); Protect(code, payload.Length, 0x20); Flush(code, payload.Length);
                byte[] jump = UefaSaveProbePatch.EntryJump(code, kind);
                uint prior = Protect(site.Address, jump.Length, 0x40);
                Write(site.Address, jump); Protect(site.Address, jump.Length, prior); Flush(site.Address, jump.Length);
                receipts.Add(new { Kind = kind, Address = site.Address, Code = code,
                    Original = Convert.ToHexString(site.Original), Installed = Convert.ToHexString(jump),
                    PayloadSha256 = Convert.ToHexString(SHA256.HashData(payload)) });
            }
            using var process = (Process)Invoke("Resume")!;
            var started = new { Event = "observer-ready", Utc = DateTime.UtcNow, ProcessId = process.Id,
                ExecutableSha256 = actualSha, State = state, Sites = receipts,
                LoadState = loadState,
                ObservationOnly = true, CompanionCommitsEnabled = false, DatabaseChanges = false };
            WriteNew(Path.Combine(output, "observer-started.json"), started);
            Log(started);
            var timer = Stopwatch.StartNew();
            var nativeSaves = new UefaNativeSaveTracker(Guid.NewGuid());
            uint loadConsumed = 0;
            int consumed = 0; uint lastDropped = 0;
            while (!process.HasExited && timer.Elapsed < TimeSpan.FromMinutes(30))
            {
                try
                {
                    if (loadState != 0)
                    {
                        byte[] loadHeader = Read(loadState, 20);
                        uint loadCount = BitConverter.ToUInt32(loadHeader, 4);
                        if (BitConverter.ToUInt32(loadHeader, 8) != 0 || loadCount > 4096 || loadCount < loadConsumed)
                            throw new InvalidDataException("Incomplete existing load observation stream");
                        if (BitConverter.ToUInt32(loadHeader, 0) == 0 && loadCount > loadConsumed)
                        {
                            byte[] loadRows = Read(loadState + 20 + loadConsumed * 40, checked((int)(loadCount - loadConsumed) * 40));
                            for (uint row = 0; loadConsumed < loadCount; row++, loadConsumed++)
                            {
                                uint W(int offset) => BitConverter.ToUInt32(loadRows, checked((int)row * 40 + offset));
                                if (W(0) == 2) nativeSaves.ResetWorld(Guid.NewGuid());
                                Log(new { Event = "load-lifecycle-observation", Utc = DateTime.UtcNow,
                                    Kind = W(0), ThreadId = W(4), Generation = W(8), Day = W(12), Year = W(16),
                                    Context = W(20), Mode = W(24), Result = W(28), PendingSaveInvalidated = W(0) == 2,
                                    CompanionRestore = "DISABLED_UNTIL_NATIVE_WORLD_IDENTITY_AND_SOURCE_PATH_BINDING" });
                            }
                        }
                    }
                    byte[] header = Read(state, UefaSaveProbePatch.HeaderSize);
                    uint locked = BitConverter.ToUInt32(header, 0), count = BitConverter.ToUInt32(header, 4);
                    uint dropped = BitConverter.ToUInt32(header, 8);
                    if (count > UefaSaveProbePatch.Capacity) throw new InvalidDataException("Invalid diagnostic entry count");
                    if (dropped != lastDropped)
                    { nativeSaves.RejectObservationStream("Dropped native observations"); Log(new { Event = "dropped-observations", Utc = DateTime.UtcNow, Count = dropped }); lastDropped = dropped; }
                    if (locked == 0 && count > consumed)
                    {
                        byte[] entries = Read(state + UefaSaveProbePatch.HeaderSize + (uint)consumed * UefaSaveProbePatch.EntrySize,
                            checked(((int)count - consumed) * UefaSaveProbePatch.EntrySize));
                        // Entries are immutable after publication; a new in-progress
                        // append cannot alter an already counted record.
                        for (; consumed < count; consumed++)
                        {
                            int offset = (consumed - ((int)count - entries.Length / UefaSaveProbePatch.EntrySize)) * UefaSaveProbePatch.EntrySize;
                            uint V(int field) => BitConverter.ToUInt32(entries, offset + field);
                            uint kind = V(0), context = V(12);
                            string? Text(int lengthOffset, int textOffset)
                            {
                                uint length = V(lengthOffset);
                                return length < UefaSaveProbePatch.MaxPathCharacters
                                    ? Encoding.Unicode.GetString(entries, offset + textOffset, (int)length * 2) : null;
                            }
                            Log(new { Event = "native-save-observation", Utc = DateTime.UtcNow, Ordinal = consumed,
                                Kind = kind, ThreadId = V(4), Caller = V(8), Context = context, Mode = V(16),
                                SavePhase = V(20), SourceReference = V(24), TargetReference = V(28),
                                Source = CapturedString(entries, offset, UefaSaveProbePatch.SourceLengthOffset, UefaSaveProbePatch.SourceTextOffset),
                                Target = CapturedString(entries, offset, UefaSaveProbePatch.TargetLengthOffset, UefaSaveProbePatch.TargetTextOffset),
                                NativeResultRaw = V(32), ArchiveReferenceObserved = V(36), CareerToken = V(40),
                                PackedDate = V(44),
                                Meaning = kind switch {
                                    5 => "Source=open mode;Target=full .fm path;NativeResultRaw=FILE*;Mode=error flags",
                                    6 => "NativeResultRaw=CRT flags before close;ArchiveReferenceObserved=FILE*;Mode=error flags",
                                    7 => "NativeResultRaw=fclose return;ArchiveReferenceObserved=FILE*;Mode=error flags",
                                    4 => "NativeResultRaw=native helper status +44 after archive release",
                                    _ => "Native save lifecycle" },
                                CompletionProven = false, Note = "Raw diagnostic evidence; no .fm or companion write" });
                            var receipt = nativeSaves.Observe(new((int)kind, V(4), context, V(16), V(20),
                                Text(UefaSaveProbePatch.SourceLengthOffset, UefaSaveProbePatch.SourceTextOffset),
                                Text(UefaSaveProbePatch.TargetLengthOffset, UefaSaveProbePatch.TargetTextOffset),
                                V(32), V(36), V(40), V(44)));
                            if (receipt is not null)
                                Log(new { Event = "native-file-lifecycle-completed", Utc = DateTime.UtcNow,
                                    Receipt = receipt, CompanionCommit = "DISABLED_UNTIL_SNAPSHOT_AND_LOAD_BINDING" });
                        }
                    }
                }
                catch (Exception e) when (!process.HasExited)
                { nativeSaves.RejectObservationStream("Native memory read failed"); Log(new { Event = "read-failed", Utc = DateTime.UtcNow, Error = e.GetBaseException().Message }); break; }
                Thread.Sleep(20);
            }
            Log(new { Event = "observer-stopped", Utc = DateTime.UtcNow, ProcessExited = process.HasExited,
                Entries = consumed, Dropped = lastDropped, GameLeftRunningIfNotExited = true });
            return 0;
        }
        catch (Exception e)
        { Log(new { Event = "observer-error", Utc = DateTime.UtcNow, Error = e.GetBaseException().ToString() }); return 1; }
    }

    private static object CapturedString(byte[] entries, int record, int lengthOffset, int textOffset)
    {
        uint length = BitConverter.ToUInt32(entries, record + lengthOffset);
        if (length >= UefaSaveProbePatch.MaxPathCharacters)
            return new { Captured = false, Text = (string?)null, Reason = "unavailable or truncated native string" };
        return new { Captured = true, Text = Encoding.Unicode.GetString(entries, record + textOffset, (int)length * 2),
            Encoding = "UTF16 copied synchronously inside native observation", FullPathVerified = false };
    }

    private static byte[] ReadImage(FileStream image, uint address, int length)
    {
        using var reader = new BinaryReader(image, Encoding.UTF8, leaveOpen: true);
        image.Position = 0x3C; int pe = reader.ReadInt32();
        image.Position = pe + 6; ushort sections = reader.ReadUInt16();
        image.Position = pe + 20; ushort optionalSize = reader.ReadUInt16();
        image.Position = pe + 24 + 28; uint imageBase = reader.ReadUInt32();
        uint rva = checked(address - imageBase);
        for (int section = 0; section < sections; section++)
        {
            image.Position = pe + 24 + optionalSize + section * 40 + 8;
            uint virtualSize = reader.ReadUInt32(), sectionRva = reader.ReadUInt32();
            uint rawSize = reader.ReadUInt32(), rawOffset = reader.ReadUInt32();
            if (rva < sectionRva || rva + length > sectionRva + Math.Min(virtualSize, rawSize)) continue;
            image.Position = rawOffset + rva - sectionRva;
            return reader.ReadBytes(length);
        }
        throw new InvalidDataException("Native hook lies outside raw image sections");
    }

    private static void WriteNew(string path, object value)
    {
        using var stream = new FileStream(path, FileMode.CreateNew);
        JsonSerializer.Serialize(stream, value, new JsonSerializerOptions { WriteIndented = true });
        stream.Flush(true);
    }
}
