using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using FmLauncher;

internal static class UefaFileOpenProbeCases
{
    private const uint State = 0x11000000, Stub = 0x10100000, Entry = 0x10102000;
    private const uint Scratch = 0x10200000, Data = 0x10300000, Continue = 0x10400000;
    public static void Main(string[] args)
    {
        Directory.CreateDirectory(args[0]);
        foreach (string scenario in new[] { "normal", "busy", "full", "inactive", "failed-open", "unicode", "long-path", "settings", "read-mode", "upper-ext", "load-read", "load-inactive", "load-unicode", "load-write", "callback-write", "callback-read", "callback-failed" })
            Write(args[0], scenario);
    }

    private static void Write(string folder, string scenario)
    {
        bool busy = scenario == "busy", full = scenario == "full", loading = scenario.StartsWith("load-"), active = scenario != "inactive" && !loading;
        bool loadActive = loading && scenario != "load-inactive";
        string path = scenario is "unicode" or "load-unicode" ? "J:\\Własne zapisy\\Łódź.fm" :
            scenario == "long-path" ? new string('x', 1025) : scenario == "settings" ? "J:\\settings.xml" :
            scenario == "upper-ext" ? "J:\\custom saves\\UEFA_P0_D.FM" : "J:\\custom saves\\UEFA_P0_D.fm";
        bool callback=scenario.StartsWith("callback-");
        string mode = scenario is "read-mode" or "callback-read" || loading && scenario != "load-write" ? "rb" : "wb";
        bool qualifies = (active && mode == "wb" || loadActive && mode == "rb") && path.Length < UefaSaveProbePatch.MaxPathCharacters && path.EndsWith(".fm", StringComparison.OrdinalIgnoreCase);
        bool logged = qualifies && !busy && !full;
        uint nativeReturn = scenario is "failed-open" or "callback-failed" ? 0u : 0x12345678u;
        var main = new NativeCode(Entry);
        void Imm(byte opcode, uint value) { main.Emit(opcode); main.Dword(value); }
        main.Emit(0x9C, 0x60, 0x89, 0x25); main.Dword(Scratch + 64);
        Imm(0xB8, nativeReturn); Imm(0xB9, 0x22223333); Imm(0xBA, 0x88776655);
        Imm(0xBB, 0x11223344); Imm(0xBD, 0x55556666); Imm(0xBE, 0x33334444); Imm(0xBF, 0x77778888);
        main.Emit(0x83, 0xEC, 16, 0xC7, 4, 0x24); main.Dword(Data + 0x400);
        main.Emit(0xC7, 0x44, 0x24, 4); main.Dword(Data + 0x100);
        Imm(0x68, 0x246); main.Emit(0x9D); main.Jump(Stub);
        main.Mark("done"); main.Emit(0x61, 0x9D, 0x31, 0xC0, 0xC3);
        var continuation = new NativeCode(Continue);
        for (int register = 0; register < 8; register++)
        { continuation.Emit(0x89, (byte)(5 | register << 3)); continuation.Dword(Scratch + (uint)register * 4); }
        continuation.Emit(0x9C, 0x8F, 5); continuation.Dword(Scratch + 32);
        continuation.Emit(0x83, 0xC4, 8); continuation.Jump(main.At("done"));
        byte[] probe = UefaSaveProbePatch.BuildWithReadAddresses(Stub, State, 5, Data + 0x300, Data + 0x304, Data + 0x308, callback?0:Data + 0xB00,callback?Stub+0x3000:0);
        var site = UefaSaveProbePatch.Site(5);
        if (probe[^5] != 0xE9 || unchecked(Stub + (uint)probe.Length + BitConverter.ToUInt32(probe, probe.Length - 4)) != site.Address + site.Original.Length)
            throw new InvalidOperationException("Unexpected native return branch");
        Put(probe, probe.Length - 4, unchecked(Continue - Stub - (uint)probe.Length));
        byte[] code = new byte[16384]; probe.CopyTo(code, 0); main.Finish().CopyTo(code, 0x2000);
        if(callback){
            var call=new NativeCode(Stub+0x3000);
            for(int i=0;i<3;i++) {call.Emit(0x8B,0x44,0x24,(byte)(4+i*4),0xA3);call.Dword(Scratch+80+(uint)i*4);}
            for(int i=0;i<8;i++)if(i!=4){call.Emit((byte)(0xB8+i));call.Dword(0xDEADBEEF);}
            call.Emit(0x68);call.Dword(0x202);call.Emit(0x9D,0xC3);call.Finish().CopyTo(code,0x3000);
        }
        byte[] state = new byte[UefaSaveProbePatch.StateSize]; Put(state, 0, busy ? 1u : 0);
        Put(state, 4, full ? (uint)UefaSaveProbePatch.Capacity : 0); Put(state, 12, active ? 1u : 0);
        byte[] data = new byte[4096]; Encoding.Unicode.GetBytes(mode + "\0").CopyTo(data, 0x100);
        Encoding.Unicode.GetBytes(path + "\0").CopyTo(data, 0x400);
        Put(data, 0x300, 37); Put(data, 0x304, 338370); Put(data, 0x308, 0x07DE0018);
        Put(data, 0xB10, loadActive ? 1u : 0);
        var segments = new (uint Address, int Size, byte[] Bytes)[] {
            (State, state.Length, state), (Stub, code.Length, code), (Scratch, 4096, new byte[4096]),
            (Data, data.Length, data), (Continue, 4096, continuation.Finish()) };
        var expected = new List<(uint, uint)> {
            (State, busy ? 1u : 0), (State + 4, full ? (uint)UefaSaveProbePatch.Capacity : logged ? 1u : 0),
            (State + 8, qualifies && (busy || full) ? 1u : 0), (State + 12, active ? 1u : 0),
            (State + 16, logged && active ? nativeReturn : 0), (State + 20, logged && active && nativeReturn == 0 ? 4u : 0),
            (Scratch, nativeReturn), (Scratch + 8, 0x88776655), (Scratch + 12, 0x11223344),
            (Scratch + 20, 0x55556666), (Scratch + 24, 0x33334444), (Scratch + 28, 0x77778888)
        };
        if(callback)expected.AddRange(new[]{(Scratch+80,Data+0x400),(Scratch+84,Data+0x100),(Scratch+88,nativeReturn)});
        if (logged)
        {
            uint e = State + UefaSaveProbePatch.HeaderSize;
            expected.AddRange(new[] { (e, 5u), (e + 8, 0u), (e + 12, 0u), (e + 16, nativeReturn == 0 ? 4u : 0),
                (e + 20, 37u), (e + 24, Data + 0x100), (e + 28, Data + 0x400), (e + 32, nativeReturn),
                (e + 36, 0u), (e + 40, 338370u), (e + 44, 0x07DE0018u),
                (e + UefaSaveProbePatch.SourceLengthOffset, (uint)mode.Length),
                (e + UefaSaveProbePatch.TargetLengthOffset, (uint)Math.Min(path.Length, UefaSaveProbePatch.MaxPathCharacters)),
                (e + UefaSaveProbePatch.SourceTextOffset, BitConverter.ToUInt32(Encoding.Unicode.GetBytes(mode))),
                (e + UefaSaveProbePatch.TargetTextOffset, BitConverter.ToUInt32(Encoding.Unicode.GetBytes(path))) });
        }
        using var writer = new BinaryWriter(new FileStream(Path.Combine(folder, "5-" + scenario + ".case"), FileMode.CreateNew));
        writer.Write(0x55454641); writer.Write(segments.Length);
        foreach (var (address, size, bytes) in segments)
        { writer.Write(address); writer.Write(size); writer.Write(bytes.Length); writer.Write(bytes); }
        writer.Write(Entry); writer.Write(5); writer.Write(expected.Count);
        foreach (var (address, value) in expected) { writer.Write(address); writer.Write(value); }
    }
    private static void Put(byte[] bytes, int offset, uint value) => BitConverter.GetBytes(value).CopyTo(bytes, offset);
}
