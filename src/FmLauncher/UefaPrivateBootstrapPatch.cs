using System;
using System.Text;

namespace FmLauncher;

// Optional EXE-entry bootstrap for the native gameplay modules. Owner must
// hash-pin FM and the DLL, use a fresh suspended process and preflight all bytes.
// LoadLibrary runs on the normal initial thread AFTER the Windows loader, not
// in a remote thread while the process loader may still be initializing.
internal static class UefaPrivateBootstrapPatch
{
    internal const uint Entry = 0x01130153;
    internal static readonly byte[] Original = { 0x6A,0x60,0x68,0x28,0x8D,0x6B,0x01 };
    internal const uint LoadLibraryWIat = 0x0121A150, GetProcAddressIat = 0x0121A154;
    internal const uint SleepIat = 0x0121A134, LastErrorIat = 0x0121A158;
    internal const int StateSize = 32;
    internal const int Status = 0, Module = 4, InstallResult = 8, LastError = 12, Continue = 16;

    internal const int IntakeModule = 20, IntakeInstallResult = 24;

    internal static uint Arm(string modulePath, string exportName, byte[] seed, string? intakePath,
        Func<int, uint> allocate, Action<uint, byte[]> write, Action<uint, int, uint> protect,
        Action<uint, int> flush, Action<uint, byte[], byte[]> install)
    {
        if (seed.Length is not (0 or 8256)) throw new ArgumentException("Invalid native startup seed.", nameof(seed));
        uint state = allocate(StateSize);
        write(state, new byte[StateSize]);
        byte[] pathBytes = Encoding.Unicode.GetBytes(modulePath + "\0");
        byte[] nameBytes = Encoding.ASCII.GetBytes(exportName + "\0");
        byte[] intakePathBytes = intakePath is null ? [] : Encoding.Unicode.GetBytes(intakePath + "\0");
        byte[] intakeNameBytes = intakePath is null ? [] : Encoding.ASCII.GetBytes(NewgenNativeModule.InstallExport + "\0");
        int length = checked(pathBytes.Length + nameBytes.Length + seed.Length + intakePathBytes.Length + intakeNameBytes.Length);
        uint data = allocate(checked(length + 16));
        uint cursor = data;
        uint Store(byte[] bytes)
        {
            if (bytes.Length == 0) return 0;
            uint at = cursor;
            write(at, bytes);
            cursor = checked(cursor + (uint)bytes.Length);
            return at;
        }
        uint path = Store(pathBytes), name = Store(nameBytes), seedAddress = Store(seed);
        uint secondaryPath = Store(intakePathBytes), secondaryName = Store(intakeNameBytes);
        protect(data, length, 0x02);
        uint code = allocate(4096);
        byte[] patch = Build(code, state, path, name, seedAddress, secondaryPath, secondaryName);
        write(code, patch);
        protect(code, patch.Length, 0x20);
        flush(code, patch.Length);
        install(Entry, Original, EntryJump(code));
        return state;
    }

    // A nonzero seed selects the existing two-argument UEFA initializer.
    // A zero seed selects a no-argument initializer. An optional separate
    // intake module can be started before UEFA with a single entry trampoline.
    // Success waits for Continue=1, so the owner can install save/load gates and
    // establish its monitor BEFORE the first FM entry instruction executes.
    internal static byte[] Build(uint address, uint state, uint dllPath, uint installName, uint seed,
        uint intakePath = 0, uint intakeInstallName = 0)
    {
        foreach (uint pointer in new[] { address, state, dllPath, installName })
            Validate(pointer);
        if (seed != 0) Validate(seed);
        bool hasAdditionalIntake = intakePath != 0 || intakeInstallName != 0;
        if (hasAdditionalIntake)
        {
            if (seed == 0 || intakePath == dllPath)
                throw new ArgumentException("The separate intake module requires a distinct UEFA primary module.");
            Validate(intakePath);
            Validate(intakeInstallName);
        }

        static void Validate(uint pointer)
        {
            if (pointer < 0x10000 || pointer > uint.MaxValue - 4096)
                throw new ArgumentOutOfRangeException(nameof(pointer));
        }
        var c = new NativeCode(address);
        void Store(int offset) { c.Emit(0xA3); c.Dword(state + (uint)offset); }
        void Set(int offset, uint value) { c.Emit(0xC7,0x05); c.Dword(state + (uint)offset); c.Dword(value); }
        void Push(uint value) { c.Emit(0x68); c.Dword(value); }
        void Iat(uint slot) { c.Emit(0xFF,0x15); c.Dword(slot); }
        void Install(uint path, uint name, uint seedAddress, int module, int result, string prefix)
        {
            Push(path); Iat(LoadLibraryWIat); Store(module);
            c.Emit(0x85,0xC0); c.Branch(0x84,prefix + "loadFailed");
            Push(name); c.Emit(0x50); Iat(GetProcAddressIat);
            c.Emit(0x85,0xC0); c.Branch(0x84,prefix + "exportFailed");
            if (seedAddress != 0) { Push(8256); Push(seedAddress); }
            c.Emit(0xFF,0xD0);
            if (seedAddress != 0) c.Emit(0x83,0xC4,8);
            Store(result);
            c.Emit(0x83,0xF8,1); c.Branch(0x85,prefix + "installFailed");
        }
        void Failures(string prefix, int firstStatus)
        {
            c.Mark(prefix + "loadFailed"); Set(Status,unchecked((uint)firstStatus)); c.Jump("windowsError");
            c.Mark(prefix + "exportFailed"); Set(Status,unchecked((uint)(firstStatus - 1))); c.Jump("windowsError");
            c.Mark(prefix + "installFailed"); Set(Status,unchecked((uint)(firstStatus - 2))); c.Jump("failedWait");
        }

        c.Emit(0x9C,0x60,0xFC);
        if (hasAdditionalIntake)
            Install(intakePath, intakeInstallName, 0, IntakeModule, IntakeInstallResult, "intake");
        Install(dllPath, installName, seed, Module, InstallResult, "");
        Set(Status,1);
        c.Mark("waitOwner");
        c.Emit(0x83,0x3D); c.Dword(state + Continue); c.Emit(1); c.Branch(0x84,"resume");
        c.Emit(0x6A,10); Iat(SleepIat); c.Jump("waitOwner");
        Failures("", -101);
        if (hasAdditionalIntake) Failures("intake", -111);
        c.Mark("windowsError"); Iat(LastErrorIat); Store(LastError);
        // Fail closed. No execution through partially installed hooks, silent
        // classic fallback, ExitProcess or automatic termination of FM.
        c.Mark("failedWait"); c.Emit(0x6A,50); Iat(SleepIat); c.Jump("failedWait");
        c.Mark("resume"); c.Emit(0x61,0x9D); c.Emit(Original);
        c.Jump(Entry + (uint)Original.Length);
        return c.Finish();
    }

    internal static byte[] EntryJump(uint target)
        => UefaCompetitionPatch.BuildEntryJump(Entry, target, Original.Length);
}
