using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Reusable authenticated, read-only export. Expected sporting/financial bytes
// come from an explicit passive pre-save capture, never a letter-specific guess.
internal static class ModernSaveReadback20261122
{
    public static int Main(string[] args)
    {
        if(args.Length!=4)throw new ArgumentException("save manifest actual-capture new-output-directory");
        string output=Path.GetFullPath(args[3]);
        if(Directory.Exists(output)||File.Exists(output))throw new IOException("Output must be new");
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        string saveSha=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(args[0]))).ToLowerInvariant();
        string companion=Path.Combine(Path.GetDirectoryName(Path.GetFullPath(args[0]))!,".fm08-uefa",saveSha+".uefa");
        if(!File.Exists(companion))companion=Path.ChangeExtension(Path.GetFullPath(args[0]),".uefa");
        var frozen=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,
            manifest.RootElement.GetProperty("RulesSha256").GetString()!);
        byte[] stored=File.ReadAllBytes(companion);
        uint envelopeVersion=BitConverter.ToUInt32(stored,56+8);
        if(envelopeVersion is not (1 or 2))throw new InvalidDataException("Unexpected authenticated envelope version");
        var state=UefaDomainCodec.Decode(frozen,UefaDomainCodec.ReadStoredWorld(frozen));
        var image=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        var full=image.Full.Bytes;
        byte[] Actual(string name)=>File.ReadAllBytes(Path.Combine(args[2],name+".bin"));
        byte[] cards=full.AsSpan(24+11700,21624).ToArray();
        if(image.Full.Annual is not { } annual||!annual.Bytes.SequenceEqual(Actual("qualifying"))
            ||!image.Finance.Bytes.SequenceEqual(Actual("finance"))||!cards.SequenceEqual(Actual("cards")))
            throw new InvalidDataException("Authenticated save differs from actual finance/qualifiers/card ledger");
        using var actual=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(args[2],"RESULT.json")));
        uint savedDate=state.Runs.NativeCheckpoint!.NativeSaveDate??throw new InvalidDataException("Native save date missing");
        if(savedDate!=actual.RootElement.GetProperty("PackedDate").GetUInt32())
            throw new InvalidDataException("Save date does not match the explicit passive capture");
        int[] count=Enumerable.Range(0,3).Select(c=>BitConverter.ToInt32(cards,c*7208)).ToArray();
        uint[] flags=Enumerable.Range(0,3).Select(c=>BitConverter.ToUInt32(full,UefaNativeFullImage.PlansOffset+c*1104+1044)).ToArray();
        Directory.CreateDirectory(output);
        File.WriteAllBytes(Path.Combine(output,"full.bin"),full);
        File.WriteAllBytes(Path.Combine(output,"finance.bin"),image.Finance.Bytes);
        File.WriteAllBytes(Path.Combine(output,"qualifying.bin"),annual.Bytes);
        File.WriteAllBytes(Path.Combine(output,"cards.bin"),cards);
        var report=new{Status="AUTHENTICATED_MODERN_SAVE_FINANCE_QUALIFIERS_CARDS_EXACT_TO_PASSIVE_CAPTURE",
            Save=Path.GetFullPath(args[0]),SaveSha256=saveSha,Companion=companion,
            EnvelopeVersion=envelopeVersion,StoredCompanionBytes=stored.Length,
            LogicalSectionBytes=frozen.Sections.Sum(p=>(long)p.Value.Length),
            image.Season,image.Epoch,image.Watermark,NativeSaveDate=savedDate,CardCounts=count,PlanFlags=flags,
            FinancialYears=image.Finance.Years.Select(y=>new{y.Season,y.Credits,y.Events}).ToArray(),
            RetainedDomesticTables=UefaDomesticTableRetention.Read(state,frozen.CareerId).Tables,
            ActualCapture=Path.GetFullPath(args[2]),RemoteWrites=false,RemoteCalls=false};
        string json=JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true});
        File.WriteAllText(Path.Combine(output,"RESULT.json"),json);Console.WriteLine(json);return 0;
    }
}
