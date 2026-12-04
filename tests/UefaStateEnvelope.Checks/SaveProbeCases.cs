using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using FmLauncher;

internal static class UefaSaveProbeCases
{
    private const uint State = 0x11000000, Stub = 0x10100000, MainCode = 0x10102000;
    private const uint Scratch = 0x10200000, Context = 0x10300000, Continuation = 0x10400000;
    public static void Main(string[] args)
    {
        Directory.CreateDirectory(args[0]);
        foreach (int kind in new[] { 1, 2, 4 })
        foreach (string scenario in new[] { "normal", "busy", "full" })
            Write(args[0], kind, scenario, kind == 1 ? uint.MaxValue : 1u, 0);
        Write(args[0], 2, "mode-zero", 0, 0);
        Write(args[0], 4, "close-mode-zero", 0, 0);
    }

    private static void Write(string folder, int kind, string scenario, uint mode, uint status)
    {
        var entry = UefaSaveProbePatch.Site(kind);
        var main = new NativeCode(MainCode);
        void Imm(byte opcode, uint value) { main.Emit(opcode); main.Dword(value); }
        main.Emit(0x9C, 0x60, 0x89, 0x25); main.Dword(Scratch + 64);
        main.Emit(0x64, 0xA1); main.Dword(0); main.Emit(0xA3); main.Dword(Scratch + 68);
        Imm(0xB8, 0x11223344); Imm(0xB9, Context); Imm(0xBA, 0x88776655);
        Imm(0xBB, 0x12345678); Imm(0xBD, 0x55556666);
        Imm(0xBE, kind == 4 ? Context : 0x33334444); Imm(0xBF, 0x77778888);
        if (kind == 4)
        {
            main.Emit(0x83, 0xEC, 32, 0xC7, 0x44, 0x24, 28); main.Dword(mode);
        }
        else Imm(0x68, kind == 1 ? Context + 0x100 : mode);
        Imm(0x68, 0x246); main.Emit(0x9D);
        if (kind == 4) main.Jump(Stub); else main.Call(Stub);
        main.Mark("done"); main.Emit(0x61, 0x9D, 0x31, 0xC0, 0xC3);
        var continuation = new NativeCode(Continuation);
        for (int register = 0; register < 8; register++)
        { continuation.Emit(0x89, (byte)(5 | register << 3)); continuation.Dword(Scratch + (uint)register * 4); }
        continuation.Emit(0x9C, 0x8F, 0x05); continuation.Dword(Scratch + 32);
        if (kind == 4) { continuation.Emit(0x83, 0xC4, 32); continuation.Jump(main.At("done")); }
        else continuation.Emit(0x83, 0xC4, kind == 1 ? (byte)4 : (byte)8, 0xC2, 4, 0);
        const string sourceName = "UEFA_P0_A (Backup)", targetName = "UEFA_P0_A";
        byte[] context = new byte[4096]; Put(context, 0x7C, Context + 0x400);
        Put(context, 0x30, Context + 0x600);
        Put(context, 0x80, 0x003E0000); Put(context, 0x100, 0x003E0000);
        Put(context, 0x400, (uint)sourceName.Length << 8 | 1);
        Encoding.Unicode.GetBytes(sourceName).CopyTo(context, 0x404);
        Encoding.Unicode.GetBytes(targetName + "\0").CopyTo(context, 0x600);
        // CLR may occupy FM's low-address globals: the fixture substitutes
        // equivalent owned storage, without writing existing CLR allocations.
        Put(context, 0x300, 35); Put(context, 0x304, 1234567); Put(context, 0x308, 0x07D700B4);
        byte[] state = new byte[UefaSaveProbePatch.StateSize]; bool busy = scenario == "busy", full = scenario == "full";
        Put(state, 0, busy ? 1u : 0); Put(state, 4, full ? (uint)UefaSaveProbePatch.Capacity : 0);
        byte[] probe = UefaSaveProbePatch.BuildWithReadAddresses(Stub, State, kind,
            Context + 0x300, Context + 0x304, Context + 0x308);
        uint nativeReturn = unchecked(Stub + (uint)probe.Length + BitConverter.ToUInt32(probe, probe.Length - 4));
        if (probe[^5] != 0xE9 || nativeReturn != entry.Address + entry.Original.Length)
            throw new InvalidOperationException("Unexpected original continuation");
        // Relocate only the already-verified final branch into the fixture's
        // owned continuation; never reserve or overwrite an occupied CLR page.
        Put(probe, probe.Length - 4, unchecked(Continuation - Stub - (uint)probe.Length));
        var segments = new (uint Address, int Size, byte[] Data)[] {
            (State, UefaSaveProbePatch.StateSize, state), (Stub, 16384, probe),
            (Scratch, 4096, new byte[4096]), (Context, 4096, context),
            (Continuation, 4096, continuation.Finish())
        };
        // Main and stub share an allocation; materialize the complete code page.
        byte[] code = new byte[16384]; segments[1].Data.CopyTo(code, 0); main.Finish().CopyTo(code, 0x2000);
        segments[1] = (Stub, 16384, code);
        var expected = new List<(uint, uint)> {
            (State, busy ? 1u : 0), (State + 4, full ? UefaSaveProbePatch.Capacity : busy ? 0u : 1u),
            (State + 8, busy || full ? 1u : 0),
            (Scratch + 4, Context),
            (Scratch + 8, 0x88776655), (Scratch + 12, 0x12345678),
            (Scratch + 20, 0x55556666), (Scratch + 24, kind == 4 ? Context : 0x33334444), (Scratch + 28, 0x77778888)
        };
        if (kind != 1) expected.Add((Scratch, kind == 4 ? 0x11223300u | mode : 0x11223344u));
        if (!busy && !full)
        {
            uint e = State + UefaSaveProbePatch.HeaderSize;
            expected.AddRange(new[] { (e, (uint)kind), (e + 12, Context),
                (e + 16, kind == 1 ? uint.MaxValue : mode), (e + 20, 35u),
                (e + 24, kind == 1 ? 0u : Context + 0x400),
                (e + 28, Context + 0x600),
                (e + 32, kind == 4 ? 0u : uint.MaxValue), (e + 36, 0u),
                (e + 40, 1234567u), (e + 44, 0x07D700B4u),
                (e + UefaSaveProbePatch.SourceLengthOffset, kind == 1 ? uint.MaxValue : (uint)sourceName.Length),
                (e + UefaSaveProbePatch.TargetLengthOffset, (uint)targetName.Length),
                (e + UefaSaveProbePatch.TargetTextOffset, BitConverter.ToUInt32(Encoding.Unicode.GetBytes(targetName))) });
            if (kind != 1) expected.Add((e + UefaSaveProbePatch.SourceTextOffset,
                BitConverter.ToUInt32(Encoding.Unicode.GetBytes(sourceName))));
        }
        string path = Path.Combine(folder, kind + "-" + scenario + ".case");
        using var writer = new BinaryWriter(new FileStream(path, FileMode.CreateNew));
        writer.Write(0x55454641); writer.Write(segments.Length);
        foreach (var (address, size, data) in segments)
        { writer.Write(address); writer.Write(size); writer.Write(data.Length); writer.Write(data); }
        writer.Write(MainCode); writer.Write(kind); writer.Write(expected.Count);
        foreach (var (address, value) in expected) { writer.Write(address); writer.Write(value); }
    }
    private static void Put(byte[] bytes, int offset, uint value) => BitConverter.GetBytes(value).CopyTo(bytes, offset);
}
