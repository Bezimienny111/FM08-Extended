using System;

namespace FmLauncher;

// Diagnostic only. Publishes observations to our own remote memory; never calls
// a file API or changes save paths, return values, or competition state.
internal static class UefaSaveProbePatch
{
    internal const int HeaderSize = 24; // lock/count/drops/active/FILE*/error flags
    internal const int MaxPathCharacters = 1024;
    internal const int SourceLengthOffset = 48, TargetLengthOffset = 52;
    internal const int SourceTextOffset = 56, TargetTextOffset = SourceTextOffset + MaxPathCharacters * 2;
    internal const int EntrySize = TargetTextOffset + MaxPathCharacters * 2;
    // Room for more than300 complete save lifecycles; a one-season holiday
    // with weekly autosaves must not exhaust the private observation stream.
    internal const int Capacity = 2048;
    internal const int StateSize = HeaderSize + EntrySize * Capacity;
    internal static (uint Address, byte[] Original) Site(int kind) => kind switch {
        1 => (0x00F9F450, new byte[] { 0x6A, 0xFF, 0x64, 0xA1, 0, 0, 0, 0 }),
        2 => (0x00F9F230, new byte[] { 0x6A, 0xFF, 0x68, 0xD8, 0x19, 0x1E, 0x01 }),
        // Kind 3 is retired: that virtual call deletes a native Backup file,
        // rather than publishing the save. Never install or replay that call.
        // Close observation also covers a new save with no backup publication.
        4 => (0x00F9F270, new byte[] { 0x8A, 0x44, 0x24, 0x1C, 0x84, 0xC0 }),
        // After _wfopen returned; filename/mode still on the native stack.
        // Replay only ADD/LEA, never the file-open call itself.
        5 => (0x01094196, new byte[] { 0x83, 0xC4, 8, 0x8D, 0x4C, 0x24, 4 }),
        // CRT close worker, covering direct closes as well as engine wrappers.
        6 => (0x0112F6D6, new byte[] { 0x56, 0x8B, 0x74, 0x24, 8 }),
        7 => (0x0112F719, new byte[] { 0x83, 0x66, 0x0C, 0, 0x8B, 0xC7 }),
        _ => throw new ArgumentOutOfRangeException(nameof(kind))
    };

    internal static byte[] Build(uint address, uint state, int kind, uint loadState = 0,uint afterObservation = 0)
        => BuildWithReadAddresses(address, state, kind, 0x01911104, 0x01911160, 0x01B1EE14, loadState,afterObservation);

    // Only the isolated fixture substitutes its own read-only global storage;
    // the runtime entry above always uses the pinned executable addresses.
    internal static byte[] BuildWithReadAddresses(uint address, uint state, int kind,
        uint phaseAddress, uint careerAddress, uint dateAddress, uint loadState = 0,uint afterObservation = 0)
    {
        if (address < 0x10000 || address > uint.MaxValue - 2048
            || state < 0x10000 || state > uint.MaxValue - StateSize)
            throw new ArgumentOutOfRangeException(nameof(address));
        if(afterObservation!=0&&(kind!=5||afterObservation<0x10000))throw new ArgumentOutOfRangeException(nameof(afterObservation));
        var site = Site(kind);
        var code = new NativeCode(address);
        void U(uint value) => code.Dword(value);
        void Put(int offset, uint value) { code.Emit(0xC7, 0x47, (byte)offset); U(value); }
        void StoreEax(int offset) => code.Emit(0x89, 0x47, (byte)offset);
        void CopyString(int reference, int lengthOffset, int textOffset, string label)
        {
            // Capture while the native LOCKED_STRING is alive. The observer
            // must never dereference these transient references after return.
            Put(lengthOffset, uint.MaxValue);
            code.Emit(0x8B, 0x47, (byte)reference, 0x3D); U(0x10000);
            code.Branch(0x82, label + "_done");
            code.Emit(0xB9); U(MaxPathCharacters);
            code.Emit(0x80, 0x38, 1); code.Branch(0x85, label + "_start");
            code.Emit(0x8B, 0x08, 0xC1, 0xE9, 8, 0x81, 0xF9); U(MaxPathCharacters);
            code.Branch(0x87, label + "_done"); code.Emit(0x83, 0xC0, 4);
            code.Mark(label + "_start"); code.Emit(0x31, 0xF6);
            code.Mark(label + "_loop"); code.Emit(0x39, 0xCE); code.Branch(0x83, label + "_finish");
            code.Emit(0x0F, 0xB7, 0x1C, 0x70, 0x85, 0xDB); code.Branch(0x84, label + "_finish");
            code.Emit(0x66, 0x89, 0x9C, 0x77); U((uint)textOffset);
            code.Emit(0x46); code.Jump(label + "_loop");
            code.Mark(label + "_finish"); code.Emit(0x89, 0x77, (byte)lengthOffset);
            code.Mark(label + "_done");
        }
        code.Emit(0x9C, 0x60); // PUSHFD/PUSHAD: original stack +36, ECX +24, ESI +4.
        if (kind is 1 or 4)
        { code.Emit(0xC7, 0x05); U(state + 12); U(kind == 1 ? 1u : 0u); }
        if (kind == 1)
        { code.Emit(0xC7, 0x05); U(state + 16); U(0); code.Emit(0xC7, 0x05); U(state + 20); U(0); }
        if (kind >= 5)
        {
            if (kind == 5)
            {
                code.Emit(0x83, 0x3D); U(state + 12); code.Emit(1);
                if (loadState == 0) code.Branch(0x85, "restore");
                code.Emit(0xBB); U(0x77); // expected first mode character: w
                if (loadState != 0)
                {
                    code.Branch(0x84, "open_mode_ready");
                    code.Emit(0x83, 0x3D); U(loadState + 16); code.Emit(0);
                    code.Branch(0x84, "restore"); code.Emit(0xBB); U(0x72); // r during active load
                    code.Mark("open_mode_ready");
                }
                // Only writes of .fm files, not the many settings/skin opens
                // that occur while a full native save is in progress.
                code.Emit(0x8B, 0x44, 0x24, 40, 0x3D); U(0x10000); code.Branch(0x82, "restore");
                code.Emit(0x0F, 0xB7, 0x10, 0x83, 0xCA, 0x20, 0x39, 0xDA); code.Branch(0x85, "restore");
                code.Emit(0x8B, 0x44, 0x24, 36, 0x3D); U(0x10000); code.Branch(0x82, "restore");
                code.Emit(0x31, 0xC9); code.Mark("path_scan");
                code.Emit(0x81, 0xF9); U(MaxPathCharacters); code.Branch(0x83, "restore");
                code.Emit(0x0F, 0xB7, 0x14, 0x48, 0x85, 0xD2); code.Branch(0x84, "path_end");
                code.Emit(0x41); code.Jump("path_scan"); code.Mark("path_end");
                code.Emit(0x83, 0xF9, 3); code.Branch(0x82, "restore");
                code.Emit(0x66, 0x83, 0x7C, 0x48, 0xFA, 0x2E); code.Branch(0x85, "restore");
                code.Emit(0x0F, 0xB7, 0x54, 0x48, 0xFC, 0x83, 0xCA, 0x20, 0x83, 0xFA, 0x66); code.Branch(0x85, "restore");
                code.Emit(0x0F, 0xB7, 0x54, 0x48, 0xFE, 0x83, 0xCA, 0x20, 0x83, 0xFA, 0x6D); code.Branch(0x85, "restore");
            }
            else
            {
                // Match the FILE* seen opening this save, not unrelated closes.
                // May close after the archive releases its own reference.
                if (kind == 6) code.Emit(0x8B, 0x44, 0x24, 40);
                else code.Emit(0x8B, 0x44, 0x24, 4);
                code.Emit(0x85, 0xC0); code.Branch(0x84, "restore");
                code.Emit(0x3B, 0x05); U(state + 16); code.Branch(0x85, "restore");
            }
        }
        code.Emit(0xB8); U(1);
        code.Emit(0xF0, 0x87, 0x05); U(state);
        code.Emit(0x85, 0xC0); code.Branch(0x85, "contended");
        code.Emit(0xA1); U(state + 4);
        code.Emit(0x3D); U(Capacity); code.Branch(0x83, "full");
        code.Emit(0x69, 0xC0); U(EntrySize); code.Emit(0xBF); U(state + HeaderSize);
        code.Emit(0x01, 0xC7);
        Put(0, (uint)kind);
        code.Emit(0x64, 0xA1); U(0x24); StoreEax(4); // current thread ID
        if (kind >= 4) Put(8, 0);
        else { code.Emit(0x8B, 0x44, 0x24, 36); StoreEax(8); }
        if (kind >= 5) Put(12, 0);
        else
        {
            code.Emit(0x8B, 0x54, 0x24, kind is 4 or 7 ? (byte)4 : (byte)24);
            code.Emit(0x89, 0x57, 12); // finalizer/prepare receiver
        }
        if (kind is 2 or 4) { code.Emit(0x0F, 0xB6, 0x44, 0x24, kind == 4 ? (byte)64 : (byte)40); StoreEax(16); }
        else Put(16, uint.MaxValue);
        code.Emit(0x0F, 0xB6, 0x05); U(phaseAddress); StoreEax(20);
        if (kind == 5)
        {
            code.Emit(0x8B, 0x44, 0x24, 40); StoreEax(24); // wchar_t* mode
            code.Emit(0x8B, 0x44, 0x24, 36); StoreEax(28); // wchar_t* path
            code.Emit(0x8B, 0x44, 0x24, 28); StoreEax(32); // returned FILE*
            Put(36, 0);
            if (loadState != 0)
            {
                code.Emit(0x83, 0x3D); U(state + 12); code.Emit(1);
                code.Branch(0x84, "write_open_status");
                Put(16, 0); code.Jump("open_status_done");
                code.Mark("write_open_status");
            }
            code.Emit(0x85, 0xC0); code.Branch(0x85, "open_success");
            code.Emit(0xF0, 0x83, 0x0D); U(state + 20); code.Emit(4); code.Jump("io_status");
            code.Mark("open_success");
            code.Emit(0x83, 0x3D); U(state + 16); code.Emit(0); code.Branch(0x84, "first_open");
            code.Emit(0xF0, 0x83, 0x0D); U(state + 20); code.Emit(8); code.Jump("io_status");
            code.Mark("first_open"); code.Emit(0xA3); U(state + 16);
            code.Mark("io_status"); code.Emit(0xA1); U(state + 20); StoreEax(16);
            if (loadState != 0) code.Mark("open_status_done");
        }
        else if (kind is 6 or 7)
        {
            Put(24, 0); Put(28, 0);
            code.Emit(0xA1); U(state + 16); StoreEax(36);
            if (kind == 6)
            {
                code.Emit(0x8B, 0x40, 12); StoreEax(32); // CRT FILE->_flag before fclose
                code.Emit(0xA9); U(0x20); code.Branch(0x84, "io_status");
                code.Emit(0xF0, 0x83, 0x0D); U(state + 20); code.Emit(1);
            }
            else
            {
                code.Emit(0x8B, 0x04, 0x24); StoreEax(32); // CRT result in EDI, before MOV EAX,EDI
                code.Emit(0x85, 0xC0); code.Branch(0x84, "io_status");
                code.Emit(0xF0, 0x83, 0x0D); U(state + 20); code.Emit(2);
            }
            code.Mark("io_status"); code.Emit(0xA1); U(state + 20); StoreEax(16);
            if (kind == 7)
            {
                // The CRT can immediately reuse this FILE slot for settings.
                code.Emit(0xC7, 0x05); U(state + 16); U(0);
            }
        }
        else
        {
            if (kind == 1) Put(24, 0);
            else { code.Emit(0x8B, 0x42, 0x7C); StoreEax(24); }
            // +30 is the filename; +80 and the prepare argument are a
            // namespace identifier, not a LOCKED_STRING.
            code.Emit(0x8B, 0x42, 0x30); StoreEax(28);
            if (kind == 4) { code.Emit(0x8B, 0x42, 0x44); StoreEax(32); }
            else Put(32, uint.MaxValue);
            code.Emit(0x8B, 0x82); U(0x88); StoreEax(36);
        }
        code.Emit(0xA1); U(careerAddress); StoreEax(40);
        code.Emit(0xA1); U(dateAddress); StoreEax(44);
        CopyString(24, SourceLengthOffset, SourceTextOffset, "source_string");
        CopyString(28, TargetLengthOffset, TargetTextOffset, "target_string");
        code.Emit(0xFF, 0x05); U(state + 4);
        code.Jump("unlock");
        code.Mark("full"); code.Emit(0xF0, 0xFF, 0x05); U(state + 8);
        code.Mark("unlock"); code.Emit(0xC7, 0x05); U(state); U(0);
        code.Jump("restore");
        code.Mark("contended"); code.Emit(0xF0, 0xFF, 0x05); U(state + 8);
        code.Mark("restore"); code.Emit(0x61, 0x9D);
        if(afterObservation!=0)
        {
            // Also runs when save-only observation filtered this read out.
            // Capture actual wfopen arguments BEFORE ADD ESP,8 changes them.
            code.Emit(0x9C,0x60,0xFC,0x8B,0x74,0x24,36,0x8B,0x7C,0x24,40,0x8B,0x44,0x24,28);
            code.Emit(0x50,0x57,0x56);code.Call(afterObservation);code.Emit(0x83,0xC4,12,0x61,0x9D);
        }
        code.Emit(site.Original);
        code.Jump(site.Address + (uint)site.Original.Length);
        return code.Finish();
    }

    internal static byte[] EntryJump(uint target, int kind)
    {
        var site = Site(kind);
        var code = new NativeCode(site.Address); code.Jump(target);
        var bytes = new byte[site.Original.Length];
        Array.Fill(bytes, (byte)0x90);
        code.Finish().CopyTo(bytes, 0);
        return bytes;
    }
}
