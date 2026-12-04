using System;

namespace FmLauncher;

// Private UEFA hook builders. Not installed by GRAJ. Addresses are valid only
// for the hash-pinned FM08 executable; the eventual installer must check every
// original byte before making a fresh process runnable.
internal static class UefaCompetitionPatch
{
    internal const uint SetupTail = 0x00E1BFB0;
    internal const uint EntrantEntry = 0x00D7C8F0;
    internal const uint CompletionEntry = 0x00D7CFB0;
    internal const uint ResultEntry = 0x00D6FDC0;
    internal const uint PostMatchResultReturn = 0x00DAEDD3;
    internal static readonly byte[] SetupOriginal = { 0x5D, 0x83, 0xC4, 8, 0xC3 };
    internal static readonly byte[] EntrantOriginal = { 0x53, 0x55, 0x56, 0x57, 0x8B, 0xE9 };
    internal static readonly byte[] CompletionOriginal = { 0x83, 0xEC, 8, 0x53, 0x55, 0x56, 0x57 };
    internal static readonly byte[] ResultOriginal = { 0x83, 0xEC, 0x10, 0x53, 0x55, 0x57 };

    internal static byte[] BuildSetupTail(uint address, uint setupCallback)
    {
        Validate(address, setupCallback);
        var c = new NativeCode(address);
        c.Emit(0x9C, 0x60, 0xFC); // flags/GPRs; C callbacks require DF clear
        c.Emit(0x55);             // EBP is the collection at this exact tail
        c.Call(setupCallback);    // cdecl callback(group)
        c.Emit(0x83, 0xC4, 4, 0x61, 0x9D);
        c.Emit(SetupOriginal);    // pop EBP; discard native locals; ret
        return c.Finish();
    }

    internal static byte[] BuildEntrantTrampoline(uint address)
    {
        Validate(address, EntrantEntry);
        var c = new NativeCode(address);
        c.Emit(EntrantOriginal); // six bytes of whole instructions, no relocation
        c.Jump(EntrantEntry + (uint)EntrantOriginal.Length);
        return c.Finish();
    }

    internal static byte[] BuildEntryJump(uint site, uint callback, int size)
    {
        Validate(site, callback);
        if (size is not (5 or 6 or 7)) throw new ArgumentOutOfRangeException(nameof(size));
        var c = new NativeCode(site);
        c.Jump(callback);
        for (int i = 5; i < size; i++) c.Emit(0x90);
        return c.Finish();
    }

    internal static byte[] BuildCompletionTrampoline(uint address)
    {
        Validate(address, CompletionEntry);
        var c = new NativeCode(address);
        c.Emit(CompletionOriginal);
        c.Jump(CompletionEntry + (uint)CompletionOriginal.Length);
        return c.Finish();
    }

    internal static byte[] BuildResultTrampoline(uint address)
    {
        Validate(address, ResultEntry);
        var c = new NativeCode(address);
        c.Emit(ResultOriginal);
        c.Jump(ResultEntry + (uint)ResultOriginal.Length);
        return c.Finish();
    }

    private static void Validate(uint address, uint callback)
    {
        if (address < 0x10000 || address > uint.MaxValue - 128 || callback < 0x10000)
            throw new ArgumentOutOfRangeException(nameof(address));
    }
}
