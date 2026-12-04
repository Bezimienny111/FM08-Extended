using System;
using System.Collections.Generic;
using System.IO;
using FmLauncher;

internal static class UefaFileCloseProbeCases
{
    private const uint State = 0x11000000, Stub = 0x10100000, Entry = 0x10102000;
    private const uint Scratch = 0x10200000, Data = 0x10300000, Continue = 0x10400000;
    public static void Main(string[] args)
    {
        Directory.CreateDirectory(args[0]);
        foreach (int kind in new[] { 6, 7 })
        foreach (string scenario in new[] { "normal", "busy", "full", "inactive", "foreign-file", "error" })
            Write(args[0], kind, scenario);
    }
    private static void Write(string folder, int kind, string scenario)
    {
        bool busy = scenario == "busy", full = scenario == "full", active = scenario != "inactive";
        uint file = Data + 0x800, primary = scenario == "foreign-file" ? Data + 0x900 : file;
        uint nativeReturn = kind == 7 ? scenario == "error" ? uint.MaxValue : 0u : 0x11223344u;
        uint flags = scenario == "error" ? 0x22u : 2u;
        bool logged = primary == file && !busy && !full;
        uint latch = logged && scenario == "error" ? kind == 6 ? 1u : 2u : 0;
        var main = new NativeCode(Entry);
        void Imm(byte op, uint value) { main.Emit(op); main.Dword(value); }
        main.Emit(0x9C, 0x60, 0x89, 0x25); main.Dword(Scratch + 64);
        Imm(0xB8, nativeReturn); Imm(0xB9, Data); Imm(0xBA, 0x88776655);
        Imm(0xBB, 0x12345678); Imm(0xBD, 0x55556666);
        Imm(0xBE, kind == 7 ? file : 0x33334444); Imm(0xBF, kind == 7 ? nativeReturn : 0x77778888);
        if (kind == 6) Imm(0x68, file);
        else main.Emit(0x83, 0xEC, 16);
        Imm(0x68, 0x246); main.Emit(0x9D);
        if (kind == 6) main.Call(Stub); else main.Jump(Stub);
        main.Mark("done"); main.Emit(0x61, 0x9D, 0x31, 0xC0, 0xC3);
        var continuation = new NativeCode(Continue);
        for (int r = 0; r < 8; r++) { continuation.Emit(0x89, (byte)(5 | r << 3)); continuation.Dword(Scratch + (uint)r * 4); }
        continuation.Emit(0x9C, 0x8F, 5); continuation.Dword(Scratch + 32);
        if (kind == 6) continuation.Emit(0x5E, 0xC2, 4, 0);
        else { continuation.Emit(0x83, 0xC4, 16); continuation.Jump(main.At("done")); }
        byte[] probe = UefaSaveProbePatch.BuildWithReadAddresses(Stub, State, kind, Data + 0x300, Data + 0x304, Data + 0x308);
        var site = UefaSaveProbePatch.Site(kind);
        if (probe[^5] != 0xE9 || unchecked(Stub + (uint)probe.Length + BitConverter.ToUInt32(probe, probe.Length - 4)) != site.Address + site.Original.Length)
            throw new InvalidOperationException("Unexpected native return branch");
        Put(probe, probe.Length - 4, unchecked(Continue - Stub - (uint)probe.Length));
        byte[] code = new byte[16384]; probe.CopyTo(code, 0); main.Finish().CopyTo(code, 0x2000);
        byte[] state = new byte[UefaSaveProbePatch.StateSize]; Put(state, 0, busy ? 1u : 0);
        Put(state, 4, full ? (uint)UefaSaveProbePatch.Capacity : 0); Put(state, 12, active ? 1u : 0); Put(state, 16, primary);
        byte[] data = new byte[4096]; Put(data, 12, file); Put(data, 0x80C, flags);
        Put(data, 0x300, 37); Put(data, 0x304, 338370); Put(data, 0x308, 0x07DE0018);
        var segments = new (uint Address, int Size, byte[] Bytes)[] {
            (State,state.Length,state),(Stub,code.Length,code),(Scratch,4096,new byte[4096]),
            (Data,data.Length,data),(Continue,4096,continuation.Finish()) };
        var expected = new List<(uint, uint)> {
            (State,busy?1u:0),(State+4,full?(uint)UefaSaveProbePatch.Capacity:logged?1u:0),
            (State+8,primary==file&&(busy||full)?1u:0),(State+12,active?1u:0),(State+16,kind==7&&logged?0u:primary),(State+20,latch),
            (Scratch,nativeReturn),(Scratch+4,Data),(Scratch+8,0x88776655),
            (Scratch+12,0x12345678),(Scratch+20,0x55556666),(Scratch+24,file),(Scratch+28,kind==7?nativeReturn:0x77778888),
            (Data+0x80C,kind==7?0u:flags)
        };
        if (logged)
        {
            uint e=State+UefaSaveProbePatch.HeaderSize;
            expected.AddRange(new[] {(e,(uint)kind),(e+8,0u),(e+12,0u),(e+16,latch),(e+20,37u),
                (e+24,0u),(e+28,0u),(e+32,kind==6?flags:nativeReturn),(e+36,file),(e+40,338370u),
                (e+44,0x07DE0018u),(e+48,uint.MaxValue),(e+52,uint.MaxValue)});
        }
        using var writer=new BinaryWriter(new FileStream(Path.Combine(folder,kind+"-"+scenario+".case"),FileMode.CreateNew));
        writer.Write(0x55454641);writer.Write(segments.Length);
        foreach(var (address,size,bytes)in segments){writer.Write(address);writer.Write(size);writer.Write(bytes.Length);writer.Write(bytes);}
        writer.Write(Entry);writer.Write(kind);writer.Write(expected.Count);
        foreach(var (address,value)in expected){writer.Write(address);writer.Write(value);}
    }
    private static void Put(byte[] b,int offset,uint value)=>BitConverter.GetBytes(value).CopyTo(b,offset);
}
