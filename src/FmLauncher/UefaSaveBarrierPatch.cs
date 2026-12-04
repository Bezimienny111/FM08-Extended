using System;

namespace FmLauncher;

// Private pre-save gate, NOT installed by GRAJ or the diagnostic observer.
// Native game adapters must maintain EventLow/High on the same execution
// stream as UEFA updates. A complete matching managed snapshot is required
// before acknowledging. No file or competition API is called by this gate.
internal static class UefaSaveBarrierPatch
{
    internal const int Size = 64;
    internal const int Enabled = 0, Lock = 4, Request = 8, Status = 12;
    internal const int AckRequest = 16, AckDecision = 20, Token = 24, Date = 28;
    internal const int Generation = 32, Thread = 36, EventLow = 40, EventHigh = 44;
    internal const int CapturedLow = 48, CapturedHigh = 52, Context = 56;
    internal const uint Waiting = 1, Approved = 2, Rejected = 3, TimedOut = 4, Exhausted = 6;
    internal const uint MaximumPolls = 1000;

    // Sleep is the *remote* stdcall function address, never a local-process
    // GetProcAddress result. Resolve and verify it before installing a gate.
    internal static byte[] Build(uint address, uint state, uint sleep, uint loadState,
        uint capture = 0, uint approvedContinuation = 0)
        => BuildWithReadAddresses(address, state, sleep, 0x01911208,
            0x01911104, 0x01911160, 0x01B1EE14, loadState, capture, approvedContinuation);

    internal static byte[] BuildWithReadAddresses(uint address, uint state, uint sleep,
        uint receiver, uint phaseAddress, uint tokenAddress, uint dateAddress, uint loadState,
        uint capture = 0, uint approvedContinuation = 0)
    {
        if (address < 0x10000 || address > uint.MaxValue - 2048 || state < 0x10000
            || state > uint.MaxValue - Size || sleep < 0x10000 || receiver < 0x10000)
            throw new ArgumentOutOfRangeException(nameof(address));
        var c = new NativeCode(address);
        void U(uint value) => c.Dword(value);
        void Set(int offset, uint value) { c.Emit(0xC7, 0x05); U(state + (uint)offset); U(value); }
        void Copy(uint from, int offset) { c.Emit(0xA1); U(from); c.Emit(0xA3); U(state + (uint)offset); }
        c.Emit(0x9C, 0x60); // Preserve all registers/flags before native prologue.
        c.Emit(0x83, 0x3D); U(state + Enabled); c.Emit(1); c.Branch(0x85, "original");
        c.Emit(0x81, 0x7C, 0x24, 24); U(receiver); c.Branch(0x85, "original");
        c.Emit(0x80, 0x3D); U(phaseAddress); c.Emit(0); c.Branch(0x85, "fail");
        if (loadState != 0)
        {
            c.Emit(0x83, 0x3D); U(loadState + 16); c.Emit(0); c.Branch(0x85, "fail");
        }
        c.Emit(0x31, 0xC0, 0xBA); U(1);
        c.Emit(0xF0, 0x0F, 0xB1, 0x15); U(state + Lock); c.Branch(0x85, "fail");
        if (capture != 0)
        {
            if (capture < 0x10000 || approvedContinuation < 0x10000)
                throw new ArgumentOutOfRangeException(nameof(capture));
            c.Emit(0xFC, 0x68); U(state); c.Call(capture); c.Emit(0x83, 0xC4, 4);
            c.Emit(0x83, 0xF8, 2); c.Branch(0x84, "classic");
            c.Emit(0x83, 0xF8, 1); c.Branch(0x84, "captured");
            Set(Status, Rejected); c.Jump("unlock_fail"); c.Mark("captured");
        }
        c.Emit(0xA1); U(state + Request); c.Emit(0x83, 0xF8, 0xFF); c.Branch(0x84, "exhausted");
        c.Emit(0x40, 0xA3); U(state + Request);
        Set(AckRequest, 0); Set(AckDecision, 0);
        Copy(tokenAddress, Token); Copy(dateAddress, Date);
        Copy(state + EventLow, CapturedLow); Copy(state + EventHigh, CapturedHigh);
        if (loadState != 0) Copy(loadState + 12, Generation); else Set(Generation, 0);
        c.Emit(0x64, 0xA1); U(0x24); c.Emit(0xA3); U(state + Thread);
        Set(Context, receiver); Set(Status, Waiting);
        c.Emit(0xBB); U(MaximumPolls);
        c.Mark("poll"); c.Emit(0xA1); U(state + AckRequest);
        c.Emit(0x3B, 0x05); U(state + Request); c.Branch(0x85, "sleep");
        c.Emit(0x83, 0x3D); U(state + AckDecision); c.Emit(1); c.Branch(0x84, "approved");
        Set(Status, Rejected); c.Jump("unlock_fail");
        c.Mark("sleep"); c.Emit(0x6A, 10); c.Call(sleep); // stdcall Sleep(10).
        c.Emit(0x4B); c.Branch(0x85, "poll");
        Set(Status, TimedOut); c.Jump("unlock_fail");
        c.Mark("exhausted"); Set(Status, Exhausted);
        c.Mark("unlock_fail"); Set(Lock, 0);
        c.Mark("fail"); c.Emit(0x61, 0x9D);
        // Verified native failure ABI: this+44=6, AL=0, TWO stack args.
        // Return before backup rename, file open or archive allocation.
        c.Emit(0xC7, 0x41, 0x44); U(6); c.Emit(0x31, 0xC0, 0xC2, 8, 0);
        c.Mark("approved"); Set(Status, Approved); Set(Lock, 0);
        if (capture != 0) { c.Jump("original"); c.Mark("classic"); Set(Lock, 0); }
        c.Mark("original"); c.Emit(0x61, 0x9D);
        if (approvedContinuation != 0) c.Jump(approvedContinuation);
        else {
            var site = UefaSaveProbePatch.Site(1);
            c.Emit(site.Original); c.Jump(site.Address + (uint)site.Original.Length);
        }
        return c.Finish();
    }
}
