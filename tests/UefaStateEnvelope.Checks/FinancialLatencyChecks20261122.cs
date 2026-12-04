using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

// File-backed measurement only: no game access, publication to disk, renames,
// native calls, payments or cleanup. All outputs go to a new report directory.
internal static class FinancialLatencyChecks20261122
{
    public static int Main(string[] args)
    {
        if(args.Length!=3)throw new ArgumentException("save manifest new-output");
        string output=Path.GetFullPath(args[2]);
        if(Directory.Exists(output)||File.Exists(output))throw new IOException("New output required");
        using var md=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var snapshot=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,
            md.RootElement.GetProperty("RulesSha256").GetString()!);
        var times=new Dictionary<string,double>();
        T Measure<T>(string label,Func<T> work){var sw=Stopwatch.StartNew();T result=work();sw.Stop();
            times.Add(label,sw.Elapsed.TotalMilliseconds);Console.WriteLine(label+" "+sw.Elapsed.TotalMilliseconds);return result;}
        void Run(string label,Action work)=>Measure(label,()=>{work();return 0;});
        var world=UefaDomainCodec.ReadStoredWorld(snapshot);
        var state=Measure("DomainDecode",()=>UefaDomainCodec.Decode(snapshot,world));
        Run("CoefficientClosures",()=>UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(state));
        Run("CoefficientProjections",()=>UefaCoefficientProjectionReceipts.ValidateState(state));
        foreach(var plan in state.Seeding.AnnualAccessPlans!)
            Run("AccessPlan"+plan.Season,()=>UefaSeasonAccessPlanner.ValidateFrozen(plan,state.Seeding));
        foreach(var season in state.Seeding.QualifyingSeasons!)
            Run("Qualifying"+season.Season,()=>UefaQualifyingSeason.Validate(
                state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==season.Season),season));
        var image=Measure("World4FromCheckpoint",()=>UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state));
        Run("FinancialFacts",()=>UefaModernFinancialFacts.Validate(state,image.Full,image.Finance));
        var owned=new UefaFrozenSnapshot(snapshot);
        _=Measure("FrozenFirstFullDecode",()=>owned.Decode(world));
        var detached=Measure("FrozenRepeatedDetachedDecode",()=>owned.Decode(world));
        byte original=detached.Runs.NativeCheckpoint!.Image[^1];
        detached.Runs.NativeCheckpoint.Image[^1]^=1;
        detached.Draws.PairTables[0].SlotTeamUids[0]=-1;
        detached.Runs.World.CompetitionUids[0]=-1;
        var fresh=owned.Decode(world);
        if(fresh.Runs.NativeCheckpoint!.Image[^1]!=original||fresh.Draws.PairTables[0].SlotTeamUids[0]<=0
            ||fresh.Runs.World.CompetitionUids[0]<=0)throw new InvalidDataException("Validated bytes exposed through mutable graph");
        void Refuse(Action work){try{work();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){return;}
            throw new InvalidDataException("Invalid candidate unexpectedly accepted");}
        Refuse(()=>owned.Decode(world with{Token=world.Token+1}));
        var damaged=owned.Read();damaged.Sections[UefaDomainCodec.NativeWorld4Section][^1]^=1;
        var invalid=new UefaFrozenSnapshot(damaged);
        Refuse(()=>invalid.Decode(world));Refuse(()=>invalid.Decode(world));
        // Restoring a detached caller buffer cannot silently repair/certify the
        // private invalid instance; a separately constructed correct one works.
        damaged.Sections[UefaDomainCodec.NativeWorld4Section][^1]^=1;
        Refuse(()=>invalid.Decode(world));_=new UefaFrozenSnapshot(damaged).Decode(world);
        byte[] wire=owned.CopyEncoded();wire[^1]^=1;
        if(!owned.CopyEncoded().SequenceEqual(UefaStateEnvelope.Encode(snapshot)))
            throw new InvalidDataException("Wire cache exposed its bytes");
        if(!owned.Read().Sections.All(p=>snapshot.Sections[p.Key].AsSpan().SequenceEqual(p.Value)))
            throw new InvalidDataException("Frozen certificate changed input sections");
        var roundtrip=Measure("DomainEncode",()=>UefaDomainCodec.Encode(state,snapshot.CareerId,snapshot.RevisionId,
            snapshot.Season,snapshot.Sequence,snapshot.ExecutableSha256,snapshot.RulesSha256));
        if(!snapshot.Sections.All(p=>roundtrip.Sections[p.Key].AsSpan().SequenceEqual(p.Value)))
            throw new InvalidDataException("Actual snapshot changed on roundtrip");
        Guid epoch=Guid.NewGuid();
        var publisher=Measure("PublisherCreate",()=>new UefaStatePublisher(epoch,snapshot,world,image.Watermark));
        Run("PublisherIdentical",()=>UefaNativeCheckpointBridge.PublishWorld4(publisher,epoch,image.Epoch,
            image.Bytes,state.Runs.NativeCheckpoint!.NativeSaveDate));
        if(publisher.ReadPublished(epoch).Revision!=snapshot.RevisionId)
            throw new InvalidDataException("Identical publication changed revision");
        var stable=publisher.ReadPublished(epoch);
        Refuse(()=>publisher.PublishNativeCheckpoint(epoch,image.Watermark,image.Season,s=>s with{
            Runs=s.Runs with{World=s.Runs.World with{Token=world.Token+1}}}));
        if(publisher.ReadPublished(epoch).Revision!=stable.Revision)throw new InvalidDataException("Failed candidate changed publisher");
        Directory.CreateDirectory(output);
        var report=new{Status="FILE_BACKED_FINANCIAL_LATENCY_ROUNDTRIP_AND_IDENTICAL_PUBLICATION_PASS",
            Save=Path.GetFullPath(args[0]),TimingsMilliseconds=times,NativeAccess=false,Payments=false,
            CertificateMutationAndWrongWorldGuards=true,NewInvalidCandidateFullyValidated=true,
            Limit="One owned run including JIT; not an FM end-to-end benchmark"};
        File.WriteAllText(Path.Combine(output,"RESULT.json"),JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(report));return 0;
    }
}
