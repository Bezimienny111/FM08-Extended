using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;
internal static class ModernKReadback20261122
{
    internal static int Main(string[] args)
    {
        using var doc=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var snap=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,doc.RootElement.GetProperty("RulesSha256").GetString()!);
        var state=UefaDomainCodec.Decode(snap,UefaDomainCodec.ReadStoredWorld(snap));
        var image=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        if(image.Season!=2008||image.Full.Annual?.State.Season!=2008||image.Watermark!=1304
            ||image.Finance.Years.Length!=2||image.Finance.Years[0].Credits!=502||image.Finance.Years[1].Credits!=287)
            throw new InvalidDataException("K sporting/financial identity differs");
        if(!image.Finance.Bytes.SequenceEqual(File.ReadAllBytes(Path.Combine(args[2],"finance.bin")))
            ||!image.Full.Annual.Bytes.SequenceEqual(File.ReadAllBytes(Path.Combine(args[2],"qualifying.bin"))))
            throw new InvalidDataException("Saved K differs from actual pre-save finance or qualifying book");
        byte[] full=image.Full.Bytes;
        uint[] flags=Enumerable.Range(0,3).Select(c=>BitConverter.ToUInt32(full,UefaNativeFullImage.PlansOffset+c*1104+1044)).ToArray();
        if(!flags.SequenceEqual(new uint[]{0x1033F,0x23F,0x23F}))throw new InvalidDataException("K exception policy receipt missing");
        Directory.CreateDirectory(args[3]);
        File.WriteAllBytes(Path.Combine(args[3],"full.bin"),full);
        File.WriteAllBytes(Path.Combine(args[3],"finance.bin"),image.Finance.Bytes);
        File.WriteAllBytes(Path.Combine(args[3],"qualifying.bin"),image.Full.Annual.Bytes);
        var report=new{Status="AUTHENTICATED_K_ALL789_RECEIPTS_QUALIFIERS_AND_MINIMUM_DRAW_POLICY_EXACT",Save=Path.GetFullPath(args[0]),
            SaveSha256=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(args[0]))).ToLowerInvariant(),image.Season,image.Epoch,image.Watermark,
            OldCredits=502,NewCredits=287,Flags=flags,AllPreSaveFinanceAndQualifiersExact=true,NativeSaveDate=state.Runs.NativeCheckpoint!.NativeSaveDate};
        string json=JsonSerializer.Serialize(report);File.WriteAllText(Path.Combine(args[3],"RESULT.json"),json);Console.WriteLine(json);return 0;
    }
}
