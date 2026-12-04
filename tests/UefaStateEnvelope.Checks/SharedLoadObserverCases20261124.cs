using System.Text.Json;
using System.Collections.Generic;
using FmLauncher;

// Generates x86 programs for the existing owned-allocation fixture protocol.
// Exercises both load owners without opening FM or any external process.
internal static class SharedLoadObserverCases20261124
{
    internal static int Main(string[] args)
    {
        string root = Path.GetFullPath(args[0]);
        if (Directory.Exists(root) || File.Exists(root)) throw new IOException("Fresh output required");
        Directory.CreateDirectory(root);
        var cases = new List<string>();
        foreach (bool begin in new[] { true, false })
        foreach (bool enabled in new[] { false, true })
        foreach (bool direction in new[] { false, true })
            Make(begin, enabled, direction, 0xA5, 0);
        foreach (byte mode in new byte[] { 0, 1, 255 }) Make(true, true, true, mode, 0);
        foreach (bool begin in new[] { true, false })
        foreach (int condition in new[] { 1, 2 }) Make(begin, true, true, 0, condition);
        foreach (bool begin in new[] { true, false }) Make(begin, true, true, 0, 0, standalone: true);
        File.WriteAllText(Path.Combine(root, "CASES.json"), JsonSerializer.Serialize(cases));
        Console.WriteLine(JsonSerializer.Serialize(new { Generated = cases.Count, Output = root, ActualFm = false }));
        return 0;

        void Make(bool begin, bool enabled, bool direction, byte mode, int condition, bool standalone = false)
        {
            const uint state = 0x22000000, result = state + 0x30000, callback = 0x23000000,
                payload = 0x24000000, observer = 0x25000000, driver = 0x26000000, stack = 0x27000000;
            string name = $"{(begin ? "begin" : "return")}-observer{enabled}-df{direction}-mode{mode}-condition{condition}-standalone{standalone}";
            var regions = new List<(uint Address, uint Size, byte[] Bytes)>();
            var checks = new Dictionary<uint, uint>();
            byte[] globals = new byte[65536];
            BitConverter.GetBytes((ushort)2007).CopyTo(globals, 0xEE16);
            BitConverter.GetBytes((ushort)187).CopyTo(globals, 0xEE14);
            regions.Add((0x01B10000, 65536, globals));
            byte[] data = new byte[0x40000];
            if (!begin) { Put(data, 12, 1); Put(data, 16, 1); }
            if (condition == 1) Put(data, 4, GameLeagueDiagnosticsPatch.Capacity);
            if (condition == 2) Put(data, 0, 1);
            regions.Add((state, 0x40000, data));
            byte[] stackBytes = new byte[0x20000];
            Put(stackBytes, 0x10000 - 4 + 0xC4C, 0xCAFE1234);
            regions.Add((stack, 0x20000, stackBytes));

            // The original begin pushes two SEH words. The continuation checks
            // and consumes them once; a missing/double replay cannot return.
            byte[] continuations = new byte[65536];
            var next = new NativeCode(begin ? 0x465217u : 0x46697Fu);
            if (begin)
            {
                next.Emit(0x50, 0x8B, 0x44, 0x24, 4); Store(next, result + 64);
                next.Emit(0x8B, 0x44, 0x24, 8); Store(next, result + 68);
                next.Emit(0x58, 0x8D, 0x64, 0x24, 8); // remove SEH words without changing flags
                checks[result + 64] = 0x01147498; checks[result + 68] = uint.MaxValue;
            }
            next.Emit(0xC3);
            next.Finish().CopyTo(continuations, begin ? 0x5217 : 0x697F);
            regions.Add((0x00460000, 65536, continuations));

            var cb = new NativeCode(callback);
            // Observe whether begin telemetry already invalidated snapshots,
            // or return telemetry incorrectly advertised completion early.
            cb.Emit(0xA1); cb.Dword(state + 16); Store(cb, result + 44);
            cb.Emit(0xA1); cb.Dword(state + 12); Store(cb, result + 48);
            if (begin) { cb.Emit(0x8B, 0x44, 0x24, 4); Store(cb, result + 40); }
            cb.Emit(0x9C, 0x58, 0x25); cb.Dword(0x400); Store(cb, result + 52);
            cb.Emit(0xFF, 0x05); cb.Dword(result + 56);
            cb.Emit(0xB8); cb.Dword(0xDEADBEEF);
            cb.Emit(0xB9); cb.Dword(0xBAD0C0DE);
            cb.Emit(0xBA); cb.Dword(0xABAD1DEA);
            cb.Emit(0xF8, 0xFD, 0xC3); // deliberately change CF/DF and volatiles
            regions.Add((callback, 65536, cb.Finish()));
            var kind = begin ? LeagueDiagnosticKind.LoadBegin : LeagueDiagnosticKind.LoadReturn;
            var original = begin ? GameLeagueDiagnosticsPatch.LoadOriginal : GameLeagueDiagnosticsPatch.ReturnOriginal;
            regions.Add((payload, 65536, standalone
                ? GameLeagueDiagnosticsPatch.Build(payload, state, kind, original)
                : UefaPrivateLoadPatch.Build(payload, callback, begin, enabled ? observer : 0)));
            regions.Add((observer, 65536, GameLeagueDiagnosticsPatch.Build(observer, state, kind, original, observerOnly: true)));

            var c = new NativeCode(driver);
            c.Emit(0x9C, 0x60, 0x89, 0x25); c.Dword(result); // retain host stack
            c.Emit(0xBC); c.Dword(stack + 0x10000);
            if (begin) { c.Emit(0x68); c.Dword(mode); c.Emit(0x68); c.Dword(0xFFEEDDCC); }
            foreach (var (opcode, value) in new (byte, uint)[] {
                (0xB8,1), (0xB9,begin ? 0x11223344u : 0x0BADF00Du), (0xBA,0x55667788), (0xBB,0x12345678),
                (0xBD,0x3456789A), (0xBE,begin ? 0x456789ABu : 0x11223344u), (0xBF,0x56789ABC) })
            { c.Emit(opcode); c.Dword(value); }
            c.Emit(0x68); c.Dword(direction ? 0x603u : 0x203u); c.Emit(0x9D);
            c.Call(payload);
            // Store results before any instruction which modifies flags.
            Store(c, result + 4);
            c.Emit(0x89, 0x0D); c.Dword(result + 8);
            c.Emit(0x89, 0x15); c.Dword(result + 12);
            c.Emit(0x89, 0x1D); c.Dword(result + 16);
            c.Emit(0x89, 0x2D); c.Dword(result + 20);
            c.Emit(0x89, 0x35); c.Dword(result + 24);
            c.Emit(0x89, 0x3D); c.Dword(result + 28);
            c.Emit(0x9C, 0x58, 0x25); c.Dword(0x401); Store(c, result + 32);
            c.Emit(0x89, 0x25); c.Dword(result + 36);
            c.Emit(0x8B, 0x25); c.Dword(result);
            c.Emit(0x61, 0x9D, 0x31, 0xC0, 0xC3);
            regions.Add((driver, 65536, c.Finish()));
            checks[result + 4] = 1;
            checks[result + 8] = begin ? 0x11223344u : 0xCAFE1234u;
            checks[result + 12] = 0x55667788; checks[result + 16] = 0x12345678;
            checks[result + 20] = 0x3456789A; checks[result + 24] = begin ? 0x456789ABu : 0x11223344u;
            checks[result + 28] = 0x56789ABC; checks[result + 32] = direction ? 0x401u : 1;
            checks[result + 36] = stack + 0x10000 - (begin ? 8u : 0);
            checks[result + 44] = standalone ? 0 : begin ? (enabled ? 1u : 0) : 1;
            checks[result + 48] = standalone ? 0 : begin ? (enabled ? 1u : 0) : 1;
            checks[result + 56] = standalone ? 0u : 1;
            checks[result + 52] = 0;
            if (begin) checks[result + 40] = standalone ? 0u : mode;
            // Callback DF must be clear; original CF/DF must be restored.
            checks[state] = condition == 2 ? 1u : 0;
            checks[state + 4] = condition == 1 ? (uint)GameLeagueDiagnosticsPatch.Capacity : enabled && condition == 0 ? 1u : 0;
            checks[state + 8] = enabled && condition != 0 ? 1u : 0;
            checks[state + 12] = begin ? (enabled ? 1u : 0) : 1;
            checks[state + 16] = begin ? (enabled ? 1u : 0) : enabled ? 0u : 1;
            if (enabled && condition == 0)
            {
                checks[state + 20] = (uint)kind;
                checks[state + 28] = 1; checks[state + 32] = 187; checks[state + 36] = 2007;
                checks[state + 40] = 0x11223344;
                checks[state + 44] = begin ? mode : uint.MaxValue;
                checks[state + 48] = begin ? uint.MaxValue : 1;
            }
            using var f = new BinaryWriter(new FileStream(Path.Combine(root, name + ".bin"), FileMode.CreateNew));
            f.Write(0x44424631u); f.Write(regions.Count);
            foreach (var region in regions) { f.Write(region.Address); f.Write(region.Size); f.Write(region.Bytes.Length); f.Write(region.Bytes); }
            f.Write(driver); f.Write(checks.Count);
            foreach (var check in checks) { f.Write(check.Key); f.Write(check.Value); }
            cases.Add(name + ".bin");
        }
    }
    private static void Put(byte[] bytes, int at, uint value) => BitConverter.GetBytes(value).CopyTo(bytes, at);
    private static void Store(NativeCode code, uint at) { code.Emit(0xA3); code.Dword(at); }
}
