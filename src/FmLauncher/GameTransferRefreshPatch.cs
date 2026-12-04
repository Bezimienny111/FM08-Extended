namespace FmLauncher;

internal static class GameTransferRefreshPatch
{
    internal const uint Address = 0x0090751C;
    internal const uint ContinueRefresh = 0x00907525;
    internal const uint ReturnOfferResult = 0x00907588;
    internal static readonly byte[] Original = [0x8B, 0x40, 0x18, 0x50, 0xB9, 0xA0, 0x35, 0x92, 0x01];

    internal static byte[] Build(uint address, byte[] original)
    {
        if (!original.AsSpan().SequenceEqual(Original))
            throw new LauncherException("UnexpectedGameMemory");
        var code = new NativeCode(address);
        // The offer result already exists. An absent current club has no offer list to refresh.
        code.Emit(0x9C, 0x85, 0xC0); // pushfd / test eax,eax
        code.Branch(0x84, "noCurrentClub");
        code.Emit(0x9D); // popfd
        code.Emit(Original);
        code.Jump(ContinueRefresh);
        code.Mark("noCurrentClub");
        code.Emit(0x9D);
        code.Jump(ReturnOfferResult);
        return code.Finish();
    }
}
