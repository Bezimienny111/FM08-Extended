using System;
using System.Collections.Generic;
using System.IO;
using FmLauncher;

internal static class UefaSaveBarrierCases
{
    private const uint State = 0x11000000, Stub = 0x10100000, MainCode = 0x10102000, Sleep = 0x10103000;
    private const uint Scratch = 0x10200000, Context = 0x10300000, Continuation = 0x10400000;
    private const uint Capture = 0x10104000, PrepareProbe = 0x10104100;
    public static void Main(string[] args)
    {
        Directory.CreateDirectory(args[0]);
        foreach (string name in new[] { "approved", "late-approved", "rejected", "invalid-decision", "stale-ack",
            "stale-then-approved", "no-host-timeout", "disabled", "other-receiver", "busy", "exhausted", "wrong-phase", "load-active",
            "capture-approved", "capture-classic", "capture-failed" })
            Write(args[0], name);
    }
    private static void Put(byte[] bytes, int offset, uint value) => BitConverter.GetBytes(value).CopyTo(bytes, offset);
    private static void Write(string folder, string scenario)
    {
        var main = new NativeCode(MainCode);
        void Imm(byte op, uint value) { main.Emit(op); main.Dword(value); }
        main.Emit(0x9C, 0x60, 0x89, 0x25); main.Dword(Scratch + 0xA0);
        main.Emit(0x64, 0xA1); main.Dword(0); main.Emit(0xA3); main.Dword(Scratch + 0xA4);
        Imm(0xB8, 0x11223344); Imm(0xB9, scenario == "other-receiver" ? Context + 0x100 : Context);
        Imm(0xBA, 0x88776655); Imm(0xBB, 0x12345678); Imm(0xBD, 0x55556666);
        Imm(0xBE, 0x33334444); Imm(0xBF, 0x77778888);
        Imm(0x68, 0x246); main.Emit(0x9D);
        Imm(0x68, 0x55667788); Imm(0x68, 0xAABBCCDD); main.Call(Stub);
        for (int reg = 0; reg < 8; reg++)
        { main.Emit(0x89, (byte)(5 | reg << 3)); main.Dword(Scratch + (uint)reg * 4); }
        main.Emit(0x9C, 0x8F, 0x05); main.Dword(Scratch + 32);
        main.Emit(0x61, 0x9D, 0x31, 0xC0, 0xC3);
        var continuation = new NativeCode(Continuation);
        continuation.Emit(0xC7, 0x05); continuation.Dword(Scratch + 64); continuation.Dword(1);
        continuation.Emit(0x8D, 0x64, 0x24, 4, 0xC2, 8, 0); // discard displaced push-1, preserve flags, ret8.
        var sleep = new NativeCode(Sleep);
        void Set(int offset, uint value) { sleep.Emit(0xC7, 0x05); sleep.Dword(State + (uint)offset); sleep.Dword(value); }
        sleep.Emit(0xFF, 0x05); sleep.Dword(Scratch + 128);
        uint ackAt = scenario == "late-approved" ? UefaSaveBarrierPatch.MaximumPolls - 1 : 1u;
        if (scenario != "no-host-timeout")
        {
            sleep.Emit(0x81, 0x3D); sleep.Dword(Scratch + 128); sleep.Dword(ackAt);
            sleep.Branch(0x85, "not_first");
            Set(UefaSaveBarrierPatch.AckDecision, scenario == "rejected" ? 2u : scenario == "invalid-decision" ? 77u : 1u);
            sleep.Emit(0xA1); sleep.Dword(State + UefaSaveBarrierPatch.Request);
            if (scenario is "stale-ack" or "stale-then-approved") sleep.Emit(0x48);
            sleep.Emit(0xA3); sleep.Dword(State + UefaSaveBarrierPatch.AckRequest);
            sleep.Mark("not_first");
            if (scenario == "stale-then-approved")
            {
                sleep.Emit(0x83, 0x3D); sleep.Dword(Scratch + 128); sleep.Emit(2); sleep.Branch(0x85, "done");
                sleep.Emit(0xA1); sleep.Dword(State + UefaSaveBarrierPatch.Request);
                sleep.Emit(0xA3); sleep.Dword(State + UefaSaveBarrierPatch.AckRequest);
            }
        }
        sleep.Mark("done"); sleep.Emit(0xC2, 4, 0);
        byte[] state = new byte[UefaSaveBarrierPatch.Size], context = new byte[4096];
        Put(state, 0, scenario == "disabled" ? 0u : 1u); Put(state, 4, scenario == "busy" ? 1u : 0);
        Put(state, 8, scenario == "exhausted" ? uint.MaxValue : 41);
        Put(state, UefaSaveBarrierPatch.EventLow, 0x12345678); Put(state, UefaSaveBarrierPatch.EventHigh, 2);
        Put(context, 0x300, scenario == "wrong-phase" ? 37u : 0);
        Put(context, 0x304, 338370); Put(context, 0x308, 0x07D700B4); Put(context, 0x32C, 8);
        Put(context, 0x330, scenario == "load-active" ? 1u : 0);
        bool captured = scenario.StartsWith("capture-", StringComparison.Ordinal);
        byte[] probe = UefaSaveBarrierPatch.BuildWithReadAddresses(Stub, State, Sleep, Context,
            Context + 0x300, Context + 0x304, Context + 0x308, Context + 0x320,
            captured ? Capture : 0, captured ? PrepareProbe : 0);
        var site = UefaSaveProbePatch.Site(1);
        if (probe[^5] != 0xE9 || unchecked(Stub + (uint)probe.Length + BitConverter.ToUInt32(probe, probe.Length - 4))
            != (captured ? PrepareProbe : site.Address + site.Original.Length))
            throw new Exception("Unexpected native continuation");
        if (!captured) Put(probe, probe.Length - 4, unchecked(Continuation - Stub - (uint)probe.Length));
        byte[] code = new byte[20480]; probe.CopyTo(code, 0); main.Finish().CopyTo(code, 0x2000); sleep.Finish().CopyTo(code, 0x3000);
        if (captured) {
            var capture = new NativeCode(Capture);
            capture.Emit(0xFF, 0x05); capture.Dword(Scratch + 140);
            capture.Emit(0xC7, 0x05); capture.Dword(State + UefaSaveBarrierPatch.EventLow); capture.Dword(0x900);
            capture.Emit(0xC7, 0x05); capture.Dword(State + UefaSaveBarrierPatch.EventHigh); capture.Dword(0);
            capture.Emit(0xB8); capture.Dword(scenario == "capture-classic" ? 2u : scenario == "capture-failed" ? 0u : 1u); capture.Emit(0xC3);
            capture.Finish().CopyTo(code, 0x4000);
            var prepare = new NativeCode(PrepareProbe);
            prepare.Emit(0x9C, 0xFF, 0x05); prepare.Dword(Scratch + 144); prepare.Emit(0x9D);
            prepare.Emit(site.Original); prepare.Jump(Continuation); prepare.Finish().CopyTo(code, 0x4100);
        }
        var segments = new (uint Address, int Size, byte[] Data)[] { (State, 4096, state), (Stub, 20480, code),
            (Scratch, 4096, new byte[4096]), (Context, 4096, context), (Continuation, 4096, continuation.Finish()) };
        bool bypass = scenario is "disabled" or "other-receiver" or "capture-classic";
        bool approve = scenario is "approved" or "late-approved" or "stale-then-approved" or "capture-approved";
        bool entered = !bypass && scenario is not ("wrong-phase" or "load-active" or "busy" or "exhausted" or "capture-failed");
        uint status = approve ? 2u : scenario is "no-host-timeout" or "stale-ack" ? 4u : scenario == "exhausted" ? 6u : entered || scenario == "capture-failed" ? 3u : 0;
        var expected = new List<(uint, uint)> { (Scratch + 64, bypass || approve ? 1u : 0),
            (Context + 0x44, bypass || approve ? 0u : 6u), (State + 4, scenario == "busy" ? 1u : 0), (State + 12, status),
            (State + 8, scenario == "exhausted" ? uint.MaxValue : entered ? 42u : 41u),
            (Scratch + 4, scenario == "other-receiver" ? Context + 0x100 : Context),
            (Scratch + 8, 0x88776655), (Scratch + 12, 0x12345678), (Scratch + 20, 0x55556666),
            (Scratch + 24, 0x33334444), (Scratch + 28, 0x77778888) };
        if (!bypass && !approve) expected.Add((Scratch, 0));
        if (entered) expected.AddRange(new[] { (State + 24, 338370u), (State + 28, 0x07D700B4u),
            (State + 32, 8u), (State + 48, captured ? 0x900u : 0x12345678u), (State + 52, captured ? 0u : 2u), (State + 56, Context),
            (Scratch + 128, scenario is "stale-ack" or "no-host-timeout" ? UefaSaveBarrierPatch.MaximumPolls : scenario == "late-approved" ? ackAt : scenario == "stale-then-approved" ? 2u : 1u) });
        if (captured) expected.AddRange(new[] { (Scratch + 140, 1u), (Scratch + 144, bypass || approve ? 1u : 0u) });
        using var writer = new BinaryWriter(new FileStream(Path.Combine(folder, scenario + ".case"), FileMode.CreateNew));
        writer.Write(0x55454641); writer.Write(segments.Length);
        foreach (var (address, size, data) in segments) { writer.Write(address); writer.Write(size); writer.Write(data.Length); writer.Write(data); }
        writer.Write(MainCode); writer.Write(expected.Count);
        foreach (var (address, value) in expected) { writer.Write(address); writer.Write(value); }
    }
}
