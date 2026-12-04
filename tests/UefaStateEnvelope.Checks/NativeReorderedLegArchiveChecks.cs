using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// File-only replay of the actual held June2007 archive. No process access,
// score edits, projection, publication or writes to the save/companion.
internal static class NativeReorderedLegArchiveChecks
{
    public static int Main(string[] args)
    {
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var frozen=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,
            manifest.RootElement.GetProperty("RulesSha256").GetString()!);
        var state=UefaDomainCodec.Decode(frozen,UefaDomainCodec.ReadStoredWorld(frozen));
        var native=File.ReadAllBytes(args[2]);
        var full=UefaNativeFullImage.Read(native.AsSpan(64,64372).ToArray(),state.Seeding,true);
        byte[] archive=native.AsSpan(64436,50416).ToArray();uint date=BitConverter.ToUInt32(native,44);
        var policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(args[3]));
        var plan=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==2006);
        var facts=UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,archive,date);
        if(facts.Length!=953)throw new Exception("Actual full archive count differs");
        var bound=UefaCoefficientSeasonAccounting.BindActualArchive(state,policy,full,archive,date);
        var orders=bound.Draws.Fixtures.Where(f=>f.Extra?.ContainsKey(UefaCoefficientSeasonAccounting.NativeLegOrderKey)==true).ToArray();
        if(orders.Length!=1)throw new Exception("Expected exactly one actual native reordered pair");
        var first=orders[0];var order=first.Extra![UefaCoefficientSeasonAccounting.NativeLegOrderKey]
            .Deserialize<UefaCoefficientSeasonAccounting.NativeLegOrder>()!;
        if(first.HomeUid!=107676||first.AwayUid!=31000336||first.Key.Stage.CompetitionUid!=99000001
            ||first.Key.Stage.Stage!=6||order.FirstPlayed!=new DateOnly(2006,8,6)
            ||order.SecondPlayed!=new DateOnly(2006,8,3)
            ||order.ArchiveSha256!=Convert.ToHexString(SHA256.HashData(archive)).ToLowerInvariant())
            throw new Exception("Receipt differs from actual held calendar/archive");
        if(JsonSerializer.Serialize(bound)!=JsonSerializer.Serialize(
            UefaCoefficientSeasonAccounting.BindActualArchive(bound,policy,full,archive,date)))
            throw new Exception("Actual native replay is not idempotent");
        var detached=JsonSerializer.Deserialize<UefaDomainState>(JsonSerializer.SerializeToUtf8Bytes(bound))!;
        if(JsonSerializer.Serialize(detached)!=JsonSerializer.Serialize(
            UefaCoefficientSeasonAccounting.BindActualArchive(detached,policy,full,archive,date)))
            throw new Exception("Actual receipt did not survive detached serialization");
        File.WriteAllText(args[4],JsonSerializer.Serialize(new{
            Status="PASS_ACTUAL953_ARCHIVE_WITH_ONE_NATIVE_REORDERED_PAIR_FILE_REPLAY_NOT_FM_ANNUAL_COMMIT",
            Matches=facts.Length,NativeLegOrder=order,SaveUnchanged=true,NativeWrites=0,NativeCalls=0
        },new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine("PASS actual953 matches, one explicit reversed-play-order receipt, idempotent detached replay");
        return 0;
    }
}
