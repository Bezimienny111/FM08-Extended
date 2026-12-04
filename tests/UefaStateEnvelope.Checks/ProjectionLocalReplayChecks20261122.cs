using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class ProjectionLocalReplayChecks20261122
{
    public static int Main(string[] args)
    {
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var frozen=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,
            manifest.RootElement.GetProperty("RulesSha256").GetString()!);
        var state=UefaDomainCodec.Decode(frozen,UefaDomainCodec.ReadStoredWorld(frozen));
        string before=JsonSerializer.Serialize(state);int checks=0;
        void Refuse(Action action){try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Corrupt retained history accepted");}
        UefaCoefficientProjectionReceipts.ValidateState(state);checks++;
        var plans=state.Seeding.AnnualAccessPlans!;
        var plan=plans.Single(p=>p.Extra?.TryGetValue(UefaCoefficientProjectionReceipts.InitialKey,out var x)==true
            &&x.Deserialize<UefaNativeCoefficientProjectionImage.Receipt>()!.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.ClosureExact);
        var receipt=plan.Extra![UefaCoefficientProjectionReceipts.InitialKey].Deserialize<UefaNativeCoefficientProjectionImage.Receipt>()!;
        var extra=new Dictionary<string,JsonElement>(plan.Extra){
            [UefaCoefficientProjectionReceipts.InitialKey]=JsonSerializer.SerializeToElement(receipt with{ClosureSha256=new string('a',64)})};
        var badPlan=state with{Seeding=state.Seeding with{AnnualAccessPlans=plans.Select(p=>p.Season==plan.Season?p with{Extra=extra}:p).ToArray()}};
        // Accounting already validated this season before the annual plan:
        // its different closure hash must STILL be rejected on the reused path.
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(badPlan));
        var missing=new Dictionary<string,JsonElement>(state.Accounting.Extra!);
        missing.Remove(UefaCoefficientSeasonAccounting.ClosureKey);
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(state with{Accounting=state.Accounting with{Extra=missing}}));
        var missingNative=new Dictionary<string,JsonElement>(state.Accounting.Extra!);
        missingNative.Remove(UefaCoefficientProjectionReceipts.ClosedKey);
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(state with{Accounting=state.Accounting with{Extra=missingNative}}));
        UefaCoefficientProjectionReceipts.ValidateState(state);checks++;
        if(JsonSerializer.Serialize(state)!=before)throw new Exception("Validation mutated its input graph");checks++;
        var report=new{Status="PASS_AUTHENTIC_L_LOCAL_REPLAY_AND_CORRUPT_SECOND_REFERENCE_GUARDS",Checks=checks,
            Save=Path.GetFullPath(args[0]),SingleCallOnly=true,NoCrossCallTrust=true,NativeWrites=false,Payments=false};
        File.WriteAllText(args[2],JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(report));return 0;
    }
}
