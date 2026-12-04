using System;
using System.IO;
using System.Linq;
using FmLauncher;

internal static class PrivateBootstrapCases
{
    internal static void Run(string game, Action<bool, string> check)
    {
        byte[] image = File.ReadAllBytes(game);
        int pe = BitConverter.ToInt32(image, 0x3C), optional = pe + 24;
        uint baseAddress = BitConverter.ToUInt32(image, optional + 28);
        int count = BitConverter.ToUInt16(image, pe + 6), sections = optional + BitConverter.ToUInt16(image, pe + 20);
        byte[] Read(uint va, int bytes)
        {
            uint rva = va - baseAddress;
            for (int i = 0; i < count; i++) {
                int at = sections + i * 40; uint start = BitConverter.ToUInt32(image, at + 12), size = BitConverter.ToUInt32(image, at + 16);
                if (rva >= start && rva - start + bytes <= size)
                    return image.AsSpan(checked((int)(BitConverter.ToUInt32(image, at + 20) + rva - start)), bytes).ToArray();
            }
            throw new InvalidDataException("Unmapped bootstrap address");
        }
        check(baseAddress + BitConverter.ToUInt32(image, optional + 16) == UefaPrivateBootstrapPatch.Entry
            && Read(UefaPrivateBootstrapPatch.Entry, 7).SequenceEqual(UefaPrivateBootstrapPatch.Original),
            "bootstrap entry and seven replayable push bytes match the actual pinned PE");
        foreach (uint iat in new[] { UefaPrivateBootstrapPatch.LoadLibraryWIat, UefaPrivateBootstrapPatch.GetProcAddressIat,
            UefaPrivateBootstrapPatch.SleepIat, UefaPrivateBootstrapPatch.LastErrorIat })
            check(Read(iat, 4).Length == 4, "bootstrap IAT slot mapped in the pinned PE " + iat.ToString("X"));
        const uint codeAddress = 0x20000000, stateAddress = 0x21000000;
        byte[] code = UefaPrivateBootstrapPatch.Build(codeAddress, stateAddress, 0x22000000, 0x22001000, 0x22002000);
        check(code.AsSpan(0, 3).SequenceEqual(new byte[] { 0x9C,0x60,0xFC })
            && code.AsSpan(code.Length - 12, 7).SequenceEqual(UefaPrivateBootstrapPatch.Original),
            "bootstrap emits register/flag preservation and exact native entry replay");
        check(unchecked(codeAddress + (uint)code.Length + (uint)BitConverter.ToInt32(code, code.Length - 4))
            == UefaPrivateBootstrapPatch.Entry + 7, "bootstrap continuation returns immediately after original pushes");
        byte[] jump = UefaPrivateBootstrapPatch.EntryJump(codeAddress);
        check(jump.Length == 7 && jump[0] == 0xE9 && jump[5] == 0x90 && jump[6] == 0x90
            && unchecked(UefaPrivateBootstrapPatch.Entry + 5 + (uint)BitConverter.ToInt32(jump, 1)) == codeAddress,
            "private entry jump uses a complete seven-byte instruction boundary");
    }
}
