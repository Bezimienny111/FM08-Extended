using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Passive file-based measurement. Does not attach to FM, publish or pay.
internal static class ProfileUefaValidation20261122
{
    internal static int Main(string[] args)
    {
        var times=new List<object>();
        T Timed<T>(string name,Func<T> action){long before=GC.GetTotalAllocatedBytes(true);var sw=Stopwatch.StartNew();
            T result=action();sw.Stop();times.Add(new{Name=name,Milliseconds=sw.Elapsed.TotalMilliseconds,
                AllocatedBytes=GC.GetTotalAllocatedBytes(true)-before});return result;}
        using var m=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var frozen=Timed("AuthenticateMatchedSave",()=>UefaCompanionStore.LoadMatchedSave(args[0],
            UefaPrivateProcessOwner.GameSha256,m.RootElement.GetProperty("RulesSha256").GetString()!));
        var world=Timed("ReadStoredWorld",()=>UefaDomainCodec.ReadStoredWorld(frozen));
        var state=Timed("DecodeStoredDomain",()=>UefaDomainCodec.Decode(frozen,world));
        var image=Timed("ReadStoredWorld4",()=>UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state));
        foreach(var plan in state.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()){
            _=Timed("ValidateFrozenAccess"+plan.Season,()=>{UefaSeasonAccessPlanner.ValidateFrozen(plan,state.Seeding);return true;});
            _=Timed("ValidateFirstDrawSource"+plan.Season,()=>UefaFirstDrawCoefficients.ValidateFrozen(plan));
            _=Timed("EncodeQualifyingMetadata"+plan.Season,()=>UefaNativeQualifyingMetadata.Encode(plan));
            var run=(state.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>()).SingleOrDefault(s=>s.Season==plan.Season);
            if(run is not null&&image.Full.Annual is { } annual&&annual.State.Season==plan.Season)
                _=Timed("ReadCurrentQualifyingImage"+plan.Season,()=>UefaNativeQualifyingImage.Read(annual.Bytes,plan,run));
        }
        foreach(var run in state.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>())
            _=Timed("ValidateQualifying"+run.Season,()=>{UefaQualifyingSeason.Validate(state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==run.Season),run);return true;});
        _=Timed("ValidateClosuresFromReceipt",()=>{UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(state);return true;});
        _=Timed("ValidateProjectionReceipts",()=>{UefaCoefficientProjectionReceipts.ValidateState(state);return true;});
        _=Timed("ValidateWorld4Projection",()=>{UefaNativeWorld4Image.ValidateProjection(state);return true;});
        Guid epoch=Guid.NewGuid();
        var publisher=Timed("CreateActualJPublisher",()=>new UefaStatePublisher(epoch,frozen,world,image.Watermark));
        Guid revision=publisher.FreezeAtCheckpoint(epoch,image.Watermark).Revision;
        _=Timed("PublishActualJIdenticalCheckpoint",()=>{publisher.PublishNativeCheckpoint(epoch,image.Watermark,image.Season,s=>s);return true;});
        if(publisher.FreezeAtCheckpoint(epoch,image.Watermark).Revision!=revision)throw new InvalidDataException("No-op unexpectedly changed revision");
        int guardChecks=1;
        uint savedDate=state.Runs.NativeCheckpoint!.NativeSaveDate??throw new InvalidDataException("J save date missing");
        _=Timed("PublishActualJLaterDateSameWatermark",()=>{
            publisher.PublishNativeCheckpoint(epoch,image.Watermark,image.Season,s=>s with{Runs=s.Runs with{
                NativeCheckpoint=s.Runs.NativeCheckpoint! with{NativeSaveDate=savedDate+1}}});return true;});
        var later=publisher.FreezeAtCheckpoint(epoch,image.Watermark);
        if(later.Revision==revision)throw new InvalidDataException("Later save date did not publish");guardChecks++;
        bool refused=false;
        try{publisher.PublishNativeCheckpoint(epoch,image.Watermark,image.Season,s=>s with{Runs=s.Runs with{
            NativeCheckpoint=s.Runs.NativeCheckpoint! with{NativeSaveDate=savedDate}}});}catch(InvalidOperationException){refused=true;}
        if(!refused||publisher.FreezeAtCheckpoint(epoch,image.Watermark).Revision!=later.Revision)
            throw new InvalidDataException("Backwards date guard or failure atomicity regressed");guardChecks++;
        byte[] finance=File.ReadAllBytes(args[2]),full=File.ReadAllBytes(args[3]);
        var parsedFinance=Timed("ReadActualTwoYearFinance2",()=>UefaNativeFinance2Image.Read(finance));
        var parsedFull=Timed("ReadActual2008FullUsingRetainedJPlan",()=>UefaNativeFullImage.Read(full,state.Seeding,true));
        // Repeat the same validated immutable source once to expose warm-path
        // work; no domain receipt is created and no validated result is reused.
        _=Timed("RepeatReadActual2008Full",()=>UefaNativeFullImage.Read(full,state.Seeding,true));
        var report=new{Scope="OWNED_PASSIVE_FILE_PROFILE_NOT_GAME_TICK",Save=Path.GetFullPath(args[0]),
            SaveSha256=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(args[0]))).ToLowerInvariant(),
            StoredSeason=image.Season,ActualFinanceYears=parsedFinance.Years.Length,ActualFullSeason=parsedFull.Season,
            Timings=times,GuardChecks=guardChecks,ProcessPeakBytes=Process.GetCurrentProcess().PeakWorkingSet64,RemoteWrites=false,Credits=false};
        string json=JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true});
        File.WriteAllText(args[4],json);Console.WriteLine(json);return 0;
    }
}
