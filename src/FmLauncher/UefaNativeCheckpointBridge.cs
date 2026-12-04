using System;
using System.IO;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

// Dates come from the trusted native calendar adapter. This immutable value
// carries no inferred matchday date, process pointer or wall-clock fallback.
internal sealed record UefaNativePhaseCalendarRecord(int CompetitionUid,int Season,
    int HomeUid,int AwayUid,DateOnly Date);

internal sealed class UefaAnnualHistoryReceipt
{
    private readonly byte[] image;
    internal int Season {get;}
    internal uint NativeEpoch {get;}
    internal uint Watermark {get;}
    internal Guid SnapshotRevision {get;}
    internal UefaAnnualHistoryReceipt(int season,uint epoch,uint watermark,Guid revision,byte[] image)
    {Season=season;NativeEpoch=epoch;Watermark=watermark;SnapshotRevision=revision;this.image=image.ToArray();}
    internal byte[] ReadImage()=>image.ToArray();
}

// Called with one complete runtime export at the native pre-save barrier,
// before the session journals and acknowledges the request. No polling log,
// guessed world or stale process observation may stand in for that export.
internal static class UefaNativeCheckpointBridge
{
    // One atomic handoff: retain the complete preceding finals, freeze the
    // actual signed slot matrix/calendar/seeds, then project the new phase.
    // Native events can already exist when this complete capture arrives.
    internal static void PublishNextPhases(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaNativePhaseCalendarRecord[] actualNativeCalendarRecords,uint? nativeSaveDate=null)
        =>PublishNextPhasesCore(publisher,runtimeEpoch,nativeEpoch,completeExport,actualNativeCalendarRecords,nativeSaveDate,null);

    internal static void PublishNextWorldPhases(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaNativePhaseCalendarRecord[] actualNativeCalendarRecords,uint? nativeSaveDate=null)
    {
        byte[] world=completeExport.ToArray();UefaNativeWorldImage.Header(world);
        PublishNextPhasesCore(publisher,runtimeEpoch,nativeEpoch,world.AsSpan(UefaNativeWorldImage.FullOffset,
            UefaNativeFullImage.ByteLength).ToArray(),actualNativeCalendarRecords,nativeSaveDate,world);
    }
    internal static void PublishNextWorld4Phases(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaNativePhaseCalendarRecord[] actualNativeCalendarRecords,uint? nativeSaveDate=null,
        UefaModernFinancialFacts.Retained[]? committedFacts=null)
    {
        byte[] world=completeExport.ToArray();UefaNativeWorld4Image.Header(world);
        PublishNextPhasesCore(publisher,runtimeEpoch,nativeEpoch,world.AsSpan(UefaNativeWorld4Image.FullOffset,
            UefaNativeFullImage.ByteLength).ToArray(),actualNativeCalendarRecords,nativeSaveDate,null,world,committedFacts);
    }
    private static void PublishNextPhasesCore(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaNativePhaseCalendarRecord[] actualNativeCalendarRecords,uint? nativeSaveDate,byte[]? financialWorld,
        byte[]? modernWorld=null,UefaModernFinancialFacts.Retained[]? committedFacts=null)
    {
        ArgumentNullException.ThrowIfNull(completeExport);
        ArgumentNullException.ThrowIfNull(actualNativeCalendarRecords);
        byte[] frame=completeExport.ToArray();var calendar=actualNativeCalendarRecords.ToArray();
        if(financialWorld is not null&&modernWorld is not null)throw new InvalidDataException("Mixed financial channels");
        bool requiredMoney=financialWorld is not null||modernWorld is not null;
        var header=UefaNativeFullImage.Header(frame);
        var facts=DetachModernFacts(committedFacts,header.Season,modernWorld is not null);
        if(header.Epoch!=nativeEpoch)throw new InvalidDataException("New phases belong to another native lifecycle");
        publisher.PublishNativeCheckpoint(runtimeEpoch,header.Watermark,header.Season,state=>{
            static void Need(bool valid,string reason){if(!valid)throw new InvalidDataException("New UEFA phases: "+reason);}
            Need(state.Runs.NativeCheckpoint is {Schema:2}&&!requiredMoney
                ||state.Runs.NativeCheckpoint is {Schema:3}&&financialWorld is not null
                ||state.Runs.NativeCheckpoint is {Schema:4}&&modernWorld is not null,"complete preceding native checkpoint in the same financial mode is required");
            var oldWorld=financialWorld is not null?UefaNativeWorldImage.FromCheckpoint(state.Runs.NativeCheckpoint!,state):null;
            var oldModern=modernWorld is not null?UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state):null;
            var old=oldModern?.Full??oldWorld?.Full??UefaNativeFullImage.FromCheckpoint(state.Runs.NativeCheckpoint!,state.Seeding);
            var image=UefaNativeFullImage.Read(frame,state.Seeding,requiredMoney);int year=image.Season;
            var financial=financialWorld is not null?UefaNativeFinanceStateImage.Read(financialWorld.AsSpan(UefaNativeWorldImage.FinanceOffset,
                UefaNativeFinanceStateImage.ByteLength).ToArray()):null;
            var modernFinance=modernWorld is not null?UefaNativeFinance2Image.Read(modernWorld.AsSpan(UefaNativeWorld4Image.FinanceOffset,
                UefaNativeFinance2Image.ByteLength).ToArray()):null;
            uint financialDelta=modernFinance?.NewEventsSince(oldModern!.Finance)??financial?.NewEventsSince(oldWorld!.Finance)??0;
            Need((image.AnnualFlags==3||requiredMoney&&image.AnnualFlags==7)
                &&image.Annual is { }&&image.Annual.State.Season==year
                &&image.Annual.State.Rounds.Length==19&&image.Annual.State.Rounds.All(r=>r.Results is not null),
                "activated phases require all completed current-year qualifiers");
            bool initial=old.InitialQualifyingPending;
            bool repeated=old.Season==year&&!initial;
            if(repeated)Need(old.LogicalSha256==image.LogicalSha256,"repeated activation changes its native frame");
            else Need((initial?year==old.Season&&old.Annual is not null&&old.Phase.Watermark==0
                    :year==old.Season+1&&old.AnnualFlags==0&&old.Phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23))
                &&old.Annual is { } annual&&annual.State.Season==year
                &&image.RetiredEvents==(ulong)old.RetiredEvents+old.Phase.Watermark+financialDelta,
                "activation must retain the immediately preceding three finals and cumulative event count");
            var first=new DateOnly(year,7,1);var last=new DateOnly(year+1,6,30);
            Need(calendar.Length==396&&calendar.All(r=>r is not null&&r.Season==year&&r.Date>=first&&r.Date<=last)
                &&calendar.Select(r=>(r.CompetitionUid,r.HomeUid,r.AwayUid)).Distinct().Count()==396,
                "calendar must contain exactly396 unique actual current-season oriented matches");
            var dates=calendar.ToDictionary(r=>(r.CompetitionUid,r.HomeUid,r.AwayUid),r=>r.Date);
            var pairTables=state.Draws.PairTables.ToList();var fixtures=state.Draws.Fixtures.ToList();
            var tables=state.Seeding.Tables.ToList();
            var currentTables=tables.Where(t=>t.Purpose==UefaRankingPurpose.Draw&&t.Entity==UefaRankingEntity.Club
                &&t.CalculationSeason==year).ToArray();
            Need(currentTables.Length==(repeated?3:0),"new draw coefficients must be absent before activation or exactly three on repeat");
            foreach(var c in image.Phase.Cups){
                var stage=new UefaStageKey(c.Uid,year,0);int cup=Array.IndexOf(image.Phase.Cups,c);
                int[] matrix=Enumerable.Range(0,c.Games).SelectMany(day=>Enumerable.Range(0,36)
                    .Select(slot=>(int)(sbyte)frame[UefaNativeFullImage.PlansOffset+cup*1104+20+day*64+slot])).ToArray();
                var expectedPairs=new UefaPairTable(stage,c.Slots.ToArray(),c.Games,matrix);
                var previousPairs=pairTables.Where(p=>p.Stage==stage).ToArray();
                Need(previousPairs.Length==(repeated?1:0),"new phase pair table is missing, duplicated or already exists before activation");
                if(repeated)Need(previousPairs[0].Matchdays==c.Games&&previousPairs[0].SlotTeamUids.SequenceEqual(c.Slots)
                    &&previousPairs[0].Opponents.SequenceEqual(matrix),"repeated activation changes the frozen slot matrix");
                else pairTables.Add(expectedPairs);
                var expected=new System.Collections.Generic.List<UefaFixtureState>();
                for(int day=0;day<c.Games;day++){
                    int match=0;
                    for(int slot=0;slot<36;slot++)if(matrix[day*36+slot]>0){
                        int home=c.Slots[slot],away=c.Slots[matrix[day*36+slot]-1];
                        Need(dates.TryGetValue((c.Uid,home,away),out var date),"native calendar omits or reverses an actual matrix pair");
                        expected.Add(new(new(stage,day,match++,1),home,away,date,null));
                    }
                    Need(match==18,"native matrix must contain18 canonical home-slot-ordered matches per round");
                }
                Need(calendar.Count(r=>r.CompetitionUid==c.Uid)==c.Games*18,"foreign calendar cup or incorrect match count");
                var previousFixtures=fixtures.Where(f=>f.Key.Stage==stage).ToArray();
                Need(previousFixtures.Length==(repeated?expected.Count:0),"new phase fixtures are incomplete or already exist before activation");
                if(repeated)foreach(var f in expected)Need(previousFixtures.Count(p=>p.Key==f.Key&&p.HomeUid==f.HomeUid
                    &&p.AwayUid==f.AwayUid&&p.Date==f.Date)==1,"repeated activation changes a fixture identity or actual date");
                else fixtures.AddRange(expected);
                var rows=c.Seeds.OrderByDescending(r=>r[9]).ThenBy(r=>r[10])
                    .Select((r,i)=>new UefaRankingRow(i+1,r[0],r[9])).ToArray();
                if(repeated)Need(currentTables.Count(t=>t.FromSeason==year-5&&t.ToSeason==year-1
                    &&t.Rows.Select(r=>(r.Rank,r.EntityUid,r.CoefficientMilli)).SequenceEqual(rows.Select(r=>(r.Rank,r.EntityUid,r.CoefficientMilli))))==1,
                    "repeated activation changes frozen native draw coefficients");
                else tables.Add(new(Guid.NewGuid(),UefaRankingPurpose.Draw,UefaRankingEntity.Club,year,year-5,year-1,rows));
            }
            // Preserve initial annual access seats exactly. Qualifiers' final
            // cross-cup earned fields are represented by their own annual book.
            var prepared=state with{Draws=state.Draws with{PairTables=pairTables.ToArray(),Fixtures=fixtures.ToArray()},
                Seeding=state.Seeding with{Tables=tables.ToArray()}};
            if(modernWorld is not null){
                foreach(var receipt in facts)prepared=UefaModernFinancialFacts.Attach(prepared,receipt);
                var nextModern=UefaNativeWorld4Image.Read(modernWorld,prepared);
                nextModern.NewFinancialEventsSince(oldModern!);
                return nextModern.ProjectFromVerifiedPrevious(prepared,oldModern,nativeSaveDate);
            }
            if(financialWorld is null)return image.Project(prepared,nativeSaveDate);
            var newWorld=UefaNativeWorldImage.Read(financialWorld,prepared);
            newWorld.NewFinancialEventsSince(oldWorld!);
            return newWorld.Project(prepared,nativeSaveDate);
        });
    }
    // This proves the exact closed annual book is retained in the current
    // immutable publisher. It does NOT claim a new disk save was written.
    // Native acknowledgement must still run at its stable game-thread gate.
    internal static UefaAnnualHistoryReceipt CreateAnnualHistoryReceipt(UefaPublishedCheckpoint checkpoint,
        UefaWorldKey world,Guid runtimeEpoch,uint nativeEpoch,byte[] completeExport)
    {
        if(checkpoint.RuntimeEpoch!=runtimeEpoch)throw new InvalidDataException("Annual history receipt belongs to another publisher lifecycle");
        var snapshot=checkpoint.Frozen.Read();var state=UefaDomainCodec.Decode(snapshot,world);
        bool financial=state.Runs.NativeCheckpoint is {Schema:3 or 4};
        var image=UefaNativeFullImage.Read(completeExport,state.Seeding,financial);
        var saved=state.Runs.NativeCheckpoint;
        var retained=saved is {Schema:4}?UefaNativeWorld4Image.FromCheckpoint(saved,state).Full:
            saved is {Schema:3}?UefaNativeWorldImage.FromCheckpoint(saved,state).Full:
            saved is {Schema:2}?UefaNativeFullImage.FromCheckpoint(saved,state.Seeding):null;
        if(image.Epoch!=nativeEpoch||image.Watermark!=checkpoint.ProcessedEvent||retained is null
            ||retained.LogicalSha256!=image.LogicalSha256)
            throw new InvalidDataException("Annual history receipt requires the exact current complete native capture");
        if((image.AnnualFlags!=3&&(!financial||image.AnnualFlags!=7))||image.Annual is not { } annual||annual.State.Season!=image.Season
            ||image.Phase.Cups.Any(c=>c.Stages!=63||c.CompletedWinners!=23))
            throw new InvalidDataException("Annual history cannot retire before all three current phase finals");
        var plan=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==annual.State.Season);
        var run=state.Seeding.QualifyingSeasons?.SingleOrDefault(s=>s.Season==plan.Season);
        if(run is null||!UefaNativeQualifyingImage.Encode(plan,run).SequenceEqual(annual.Bytes))
            throw new InvalidDataException("Closed qualifying results are not retained in the immutable history");
        // Use the actual new process epoch, not the diagnostic SourceEpoch
        // retained in an otherwise identical historical native checkpoint.
        return new(plan.Season,nativeEpoch,checked((uint)image.Watermark),snapshot.RevisionId,annual.Bytes);
    }
    // The prepared country allocation stays private until the native thread
    // commits its corresponding next-year frame. Never publish extra state
    // for unchanged native save bytes between prepare and native commit.
    internal static void PublishNextAnnual(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaSeedingBook prepared,uint? nativeSaveDate=null)
        =>PublishNextAnnualCore(publisher,runtimeEpoch,nativeEpoch,completeExport,prepared,nativeSaveDate,null,null,null);

    internal static void PublishNextWorldAnnual(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaSeedingBook prepared,uint? nativeSaveDate=null,UefaDomainState? preparedClosedState=null,
        UefaNativeCoefficientProjectionImage.Receipt? projectionReceipt=null)
    {
        byte[] world=completeExport.ToArray();UefaNativeWorldImage.Header(world);
        PublishNextAnnualCore(publisher,runtimeEpoch,nativeEpoch,world.AsSpan(UefaNativeWorldImage.FullOffset,
            UefaNativeFullImage.ByteLength).ToArray(),prepared,nativeSaveDate,world,preparedClosedState,projectionReceipt);
    }
    internal static void PublishNextWorld4Annual(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaSeedingBook prepared,uint? nativeSaveDate=null,UefaDomainState? preparedClosedState=null,
        UefaNativeCoefficientProjectionImage.Receipt? projectionReceipt=null)
    {
        byte[] world=completeExport.ToArray();UefaNativeWorld4Image.Header(world);
        PublishNextAnnualCore(publisher,runtimeEpoch,nativeEpoch,world.AsSpan(UefaNativeWorld4Image.FullOffset,
            UefaNativeFullImage.ByteLength).ToArray(),prepared,nativeSaveDate,null,preparedClosedState,projectionReceipt,world);
    }
    private static void PublishNextAnnualCore(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,UefaSeedingBook prepared,uint? nativeSaveDate,byte[]? financialWorld,UefaDomainState? preparedClosedState,
        UefaNativeCoefficientProjectionImage.Receipt? projectionReceipt,byte[]? modernWorld=null)
    {
        // Detach asynchronous source-owner aliases before the atomic publisher
        // callback. Scores/accounting never enter an unchanged old watermark.
        var closedState=preparedClosedState is null?null:UefaDomainCodec.Detach(preparedClosedState);
        if(financialWorld is not null&&modernWorld is not null)throw new InvalidDataException("Mixed financial channels");
        bool requiredMoney=financialWorld is not null||modernWorld is not null;
        var header=UefaNativeFullImage.Header(completeExport);
        if(header.Epoch!=nativeEpoch)throw new InvalidDataException("Next annual frame belongs to another native lifecycle");
        publisher.PublishNativeCheckpoint(runtimeEpoch,header.Watermark,header.Season,state=>{
            static bool Same<T>(T a,T b)=>JsonSerializer.SerializeToUtf8Bytes(a).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(b));
            static bool SameUnknown(UefaDomainState a,UefaDomainState b)=>a.UnknownSections.Count==b.UnknownSections.Count
                &&a.UnknownSections.All(p=>b.UnknownSections.TryGetValue(p.Key,out var bytes)&&p.Value.AsSpan().SequenceEqual(bytes));
            static void Keep<T>(T[] old,T[] changed){
                foreach(var item in old)if(!changed.Any(candidate=>Same(item,candidate)))
                    throw new InvalidDataException("Next annual publication would discard or rewrite frozen history");
            }
            var oldCheckpoint=state.Runs.NativeCheckpoint;
            if(oldCheckpoint is null||!(modernWorld is not null?oldCheckpoint.Schema==4:
                financialWorld is not null?oldCheckpoint.Schema==3:oldCheckpoint.Schema is 1 or 2))
                throw new InvalidDataException("Next annual publication needs its previous-year checkpoint");
            // A first-season legacy companion stays byte-compatible until a
            // real annual preparation event exists. That event may upgrade it;
            // do not force a format-only rewrite at the old watermark first.
            var oldWorld=financialWorld is not null?UefaNativeWorldImage.FromCheckpoint(oldCheckpoint,state):null;
            var oldModern=modernWorld is not null?UefaNativeWorld4Image.FromCheckpoint(oldCheckpoint,state):null;
            var oldImage=oldModern?.Full??oldWorld?.Full??(oldCheckpoint.Schema==2?UefaNativeFullImage.FromCheckpoint(oldCheckpoint,state.Seeding)
                :UefaNativeFullImage.FromLegacy(oldCheckpoint,state.Seeding));
            var image=UefaNativeFullImage.Read(completeExport,prepared,requiredMoney);
            UefaNativeWorldImage? world=null;
            UefaNativeWorld4Image? world4=null;
            if(modernWorld is not null){
                world4=UefaNativeWorld4Image.Read(modernWorld,state with{Seeding=prepared});
                if(!world4.Finance.Bytes.SequenceEqual(oldModern!.Finance.Bytes))
                    throw new InvalidDataException("Annual preparation cannot rewrite the modern financial archive");
            }
            if(financialWorld is not null){
                world=UefaNativeWorldImage.Read(financialWorld,state with{Seeding=prepared});
                if(!world.Finance.Bytes.SequenceEqual(oldWorld!.Finance.Bytes))
                    throw new InvalidDataException("Annual preparation cannot rewrite the financial archive");
            }
            if(oldImage.LogicalSha256==image.LogicalSha256){
                if(closedState is not null&&(!Same(closedState.Accounting,state.Accounting)||!Same(closedState.Draws,state.Draws)||!SameUnknown(closedState,state)))
                    throw new InvalidDataException("Repeated annual receipt changes closed results or coefficient accounting");
                var repeated=world4?.Project(state with{Seeding=prepared},nativeSaveDate)
                    ??world?.Project(state with{Seeding=prepared},nativeSaveDate)
                    ??image.Project(state with{Seeding=prepared},nativeSaveDate);
                if(!Same(repeated.Seeding,state.Seeding))throw new InvalidDataException("Repeated annual receipt changes frozen allocation or history");
                return repeated;
            }
            bool firstAnnual=oldImage.Annual is null&&oldImage.AnnualFlags==0;
            bool initial=requiredMoney&&oldImage.InitialQualifyingPending&&oldImage.Annual is null;
            var working=state;
            if(closedState is not null){
                if(!requiredMoney||initial||projectionReceipt is null||image.Watermark!=oldImage.Watermark+1)
                    throw new InvalidDataException("Coefficient closure requires the next required-World native preparation event");
                var envelope=closedState.Accounting.Extra?[UefaCoefficientSeasonAccounting.ClosureKey]
                    .Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()?.SingleOrDefault(e=>e.Receipt.Season==oldImage.Season)
                    ??throw new InvalidDataException("Prepared coefficient source-season receipt is missing");
                var policy=UefaCoefficientPolicy.FromFrozen(envelope.Receipt.FrozenPolicy);
                // A matched load preserves the authenticated saved checkpoint
                // bytes/epoch. The held annual capture belongs to the CURRENT
                // native lifecycle. Replaying against saved diagnostics would
                // invent another closure hash for identical sporting data.
                var closureSource=VerifiedClosureSource(oldImage,envelope.Receipt.SourceFull,state.Seeding,nativeEpoch);
                var expected=UefaCoefficientSeasonAccounting.BindActualArchive(state,policy,closureSource,envelope.Receipt.Archive,envelope.Receipt.PackedDate);
                var calculated=UefaCoefficientSeasonAccounting.Close(policy,expected,closureSource,envelope.Receipt.Archive,envelope.Receipt.Before);
                expected=UefaCoefficientSeasonAccounting.Update(expected,calculated,policy);
                expected=UefaCoefficientProjectionReceipts.StoreClosed(expected,projectionReceipt,policy);
                if(!Same(expected,closedState)||!SameUnknown(expected,closedState))
                    throw new InvalidDataException("Coefficient publication changes data outside its actual archived results and accounting");
                UefaCoefficientProjectionReceipts.AssertClosedCommit(closedState,projectionReceipt,
                    Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(closureSource.Bytes)).ToLowerInvariant(),
                    nativeEpoch,state.Runs.World.Token,oldImage.Season);
                UefaDomainCodec.Validate(closedState);working=closedState;
            }
            var previous=oldImage.Annual;
            if((!firstAnnual&&!initial&&((oldImage.AnnualFlags!=3&&(!requiredMoney||oldImage.AnnualFlags!=7))||previous is null))
                ||image.Annual is not { } next
                ||next.State.Season!=(initial?oldImage.Season:firstAnnual?oldImage.Season+1:previous!.State.Season+1)||image.Season!=oldImage.Season
                ||image.AnnualFlags!=(initial?4u:0u)||!initial&&oldImage.Phase.Cups.Any(c=>c.Stages!=63||c.CompletedWinners!=23)
                ||image.Phase.LogicalSha256!=oldImage.Phase.LogicalSha256
                ||image.RetiredEvents!=(ulong)oldImage.RetiredEvents+(firstAnnual||initial?0:1+previous!.Revision+2))
                throw new InvalidDataException("Next annual publication is not the acknowledged completed-year handoff");
            int year=next.State.Season;
            if(!Same(state.Seeding.Tables,prepared.Tables)||!Same(state.Seeding.HeldSizes,prepared.HeldSizes)
                ||!Same(state.Seeding.Extra,prepared.Extra))
                throw new InvalidDataException("Annual allocation cannot change frozen phase tables or unrelated metadata");
            var plans=prepared.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>();
            var oldPlans=state.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>();Keep(oldPlans,plans);
            if(plans.Any(p=>!oldPlans.Any(o=>o.Season==p.Season)&&p.Season!=year)||plans.Count(p=>p.Season==year)!=1)
                throw new InvalidDataException("Next annual allocation introduces an unrelated season");
            var oldRuns=state.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>();
            var runs=prepared.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>();Keep(oldRuns,runs);
            if(runs.Any(r=>!oldRuns.Any(o=>o.Season==r.Season)&&r.Season!=year))
                throw new InvalidDataException("Next annual allocation introduces unrelated qualifying history");
            var oldFallbacks=state.Seeding.DomesticFallbacks??Array.Empty<UefaDomesticFallbackTable>();
            var fallbacks=prepared.DomesticFallbacks??Array.Empty<UefaDomesticFallbackTable>();Keep(oldFallbacks,fallbacks);
            if(fallbacks.Any(f=>!oldFallbacks.Any(o=>o.Season==f.Season&&o.NationUid==f.NationUid)&&f.Season!=year))
                throw new InvalidDataException("Next allocation introduces an unrelated fallback season");
            Keep(state.Seeding.Seated,prepared.Seated);Keep(state.Seeding.Titleholders,prepared.Titleholders);
            if(prepared.Seated.Any(s=>!state.Seeding.Seated.Any(o=>Same(o,s))&&s.Season!=year)
                ||prepared.Titleholders.Any(h=>!state.Seeding.Titleholders.Any(o=>Same(o,h))&&h.Season!=year-1))
                throw new InvalidDataException("Next allocation introduces unrelated seats or titleholders");
            var target=plans.Single(p=>p.Season==year);
            if(requiredMoney&&target.Extra?.ContainsKey("VerifiedSingleSeasonEpsSources")==true){
                if(initial){
                    if(projectionReceipt?.ProjectionMode!=UefaNativeCoefficientProjectionImage.Mode.InitialCache20
                        ||projectionReceipt.Binding.Epoch!=nativeEpoch||projectionReceipt.Binding.OwnerToken!=state.Runs.World.Token
                        ||projectionReceipt.Binding.Season!=oldImage.Season||target.Extra?.ContainsKey("CoefficientProjectionReceipt")!=true)
                        throw new InvalidDataException("First modern allocation has no exact native initial-coefficient receipt");
                }else if(closedState is null)
                    throw new InvalidDataException("Modern annual EPS allocation omitted its native closed-season coefficient commit");
            }
            return world4?.Project(working with{Seeding=prepared},nativeSaveDate)
                ??world?.Project(working with{Seeding=prepared},nativeSaveDate)
                ??image.Project(working with{Seeding=prepared},nativeSaveDate);
        });
    }

    internal static UefaNativeFullImage VerifiedClosureSource(UefaNativeFullImage published,byte[] captured,
        UefaSeedingBook seeding,uint nativeEpoch)
    {
        var actual=UefaNativeFullImage.Read(captured,seeding,true);
        if(actual.Epoch!=nativeEpoch||actual.Season!=published.Season||actual.Watermark!=published.Watermark
            ||actual.LogicalSha256!=published.LogicalSha256)
            throw new InvalidDataException("Coefficient closure source differs from authenticated sporting state or current lifecycle");
        return actual;
    }
    // Explicit entrypoints prevent ABI2 frames reaching an old ABI1 caller.
    internal static void PublishFull(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,uint? nativeSaveDate=null)
    {
        var header=UefaNativeFullImage.Header(completeExport);
        if(header.Epoch!=nativeEpoch)throw new InvalidDataException("Full export belongs to an older native world");
        publisher.PublishNativeCheckpoint(runtimeEpoch,header.Watermark,header.Season,state=>{
            if(state.Runs.NativeCheckpoint is {Schema:3 or 4})throw new InvalidDataException("Required UEFA finances cannot be omitted by the Full2 channel");
            var image=UefaNativeFullImage.Read(completeExport,state.Seeding);
            // Preserve an authenticated old companion at equal logical state.
            // A format-only rewrite must not create a second companion for
            // identical native bytes. First actual new event can adopt schema2.
            if(state.Runs.NativeCheckpoint is {Schema:1} old&&image.Annual is null
                &&image.RetiredEvents==0&&image.AnnualFlags==0&&old.Season==image.Season
                &&old.EventWatermark==image.Watermark&&UefaNativeRuntimeImage.FromCheckpoint(old).LogicalSha256==image.Phase.LogicalSha256)
                return image.Phase.Project(state,image.Season,nativeSaveDate);
            return image.Project(state,nativeSaveDate);
        });
    }
    internal static byte[] RestoreFullImage(UefaStateSnapshot verifiedPair,UefaWorldKey verifiedWorld)
    {
        var state=UefaDomainCodec.Decode(verifiedPair,verifiedWorld);
        if(state.Runs.NativeCheckpoint is not {Schema:2} checkpoint||checkpoint.Season!=verifiedPair.Season)
            throw new InvalidDataException("Enhanced career has no full native UEFA checkpoint");
        return UefaNativeFullImage.FromCheckpoint(checkpoint,state.Seeding).Bytes.ToArray();
    }
    internal static byte[] RestoreForFullChannel(UefaStateSnapshot verifiedPair,UefaWorldKey verifiedWorld)
    {
        var state=UefaDomainCodec.Decode(verifiedPair,verifiedWorld);
        if(state.Runs.NativeCheckpoint is not { } saved||saved.Season!=verifiedPair.Season)
            throw new InvalidDataException("Enhanced career has no complete native checkpoint");
        return (saved.Schema==1?UefaNativeFullImage.FromLegacy(saved,state.Seeding)
            :UefaNativeFullImage.FromCheckpoint(saved,state.Seeding)).Bytes.ToArray();
    }
    internal static void Publish(UefaStatePublisher publisher, Guid runtimeEpoch,
        uint nativeEpoch, int season, byte[] completeExport, uint? nativeSaveDate = null)
    {
        var image = UefaNativeRuntimeImage.Read(completeExport);
        if (image.Epoch != nativeEpoch) throw new InvalidDataException("Native export belongs to an older world");
        publisher.PublishNativeCheckpoint(runtimeEpoch, image.Watermark, season, state => {
            if(state.Runs.NativeCheckpoint is {Schema:3 or 4})throw new InvalidDataException("Required UEFA finances cannot be omitted by the phase-only channel");
            return image.Project(state, season, nativeSaveDate);
        });
    }

    // Explicit opt-in World3. This is not used by the still-ABI2 process
    // controller until native export AND both load barriers are switched.
    internal static void PublishWorld(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,uint? nativeSaveDate=null)
    {
        byte[] frame=completeExport.ToArray();var header=UefaNativeWorldImage.Header(frame);
        if(header.Epoch!=nativeEpoch)throw new InvalidDataException("Financial world belongs to an older native lifecycle");
        publisher.PublishNativeCheckpoint(runtimeEpoch,header.Watermark,header.Season,state=>{
            var image=UefaNativeWorldImage.Read(frame,state);
            if(state.Runs.NativeCheckpoint is {Schema:3} saved){
                var previous=UefaNativeWorldImage.FromCheckpoint(saved,state);
                if(previous.Season!=image.Season)throw new InvalidDataException("New financial phases require the explicit calendar/history handoff");
                image.NewFinancialEventsSince(previous);
            }else if(state.Runs.NativeCheckpoint is not null||image.Watermark!=0||image.Finance.Years.Length!=0)
                throw new InvalidDataException("Financial mode starts only in a fresh untouched World3 bootstrap, never by assuming old payments absent");
            return image.Project(state,nativeSaveDate);
        });
    }
    internal static byte[] RestoreWorldImage(UefaStateSnapshot verifiedPair,UefaWorldKey verifiedWorld)
    {
        var state=UefaDomainCodec.Decode(verifiedPair,verifiedWorld);
        if(state.Runs.NativeCheckpoint is not {Schema:3} saved||saved.Season!=verifiedPair.Season)
            throw new InvalidDataException("This UEFA mode requires the complete financial World3 checkpoint");
        return UefaNativeWorldImage.FromCheckpoint(saved,state).Bytes;
    }

    // Separate policy2 path. No implicit upgrade from World3: its paid classic
    // prices must not be replayed at modern rates or lose receipt flags.
    // Native transport/owner selection remains disabled until both barriers
    // and the modern native financial owner are integrated together.
    internal static void PublishWorld4(UefaStatePublisher publisher,Guid runtimeEpoch,uint nativeEpoch,
        byte[] completeExport,uint? nativeSaveDate=null,UefaModernFinancialFacts.Retained[]? committedFacts=null)
    {
        byte[] frame=completeExport.ToArray();var header=UefaNativeWorld4Image.Header(frame);
        var facts=DetachModernFacts(committedFacts,header.Season,true);
        if(header.Epoch!=nativeEpoch)throw new InvalidDataException("Modern financial world belongs to an older lifecycle");
        publisher.PublishNativeCheckpoint(runtimeEpoch,header.Watermark,header.Season,state=>{
            var previous=state.Runs.NativeCheckpoint is {Schema:4} saved?UefaNativeWorld4Image.FromCheckpoint(saved,state):null;
            var working=state;
            foreach(var receipt in facts)working=UefaModernFinancialFacts.Attach(working,receipt);
            var image=UefaNativeWorld4Image.Read(frame,working);
            if(previous is not null){
                if(previous.Season!=image.Season)throw new InvalidDataException("New modern phases require explicit calendar/history handoff");
                image.NewFinancialEventsSince(previous);
            }else if(state.Runs.NativeCheckpoint is not null||image.Watermark!=0||image.Finance.Years.Length!=0)
                throw new InvalidDataException("Modern financial mode requires fresh untouched bootstrap; no classic receipt migration");
            return image.ProjectFromVerifiedPrevious(working,previous,nativeSaveDate);
        });
    }
    private static UefaModernFinancialFacts.Retained[] DetachModernFacts(UefaModernFinancialFacts.Retained[]? source,int season,bool modern)
    {
        var facts=source?.ToArray()??Array.Empty<UefaModernFinancialFacts.Retained>();
        if(facts.Length>10||facts.Any(r=>r is null||r.Season!=season)
            ||facts.Select(r=>(r.Kind,r.Cup)).Distinct().Count()!=facts.Length||!modern&&facts.Length!=0)
            throw new InvalidDataException("Fresh financial facts require unique current-season modern groups");
        return facts; // retained objects own immutable copies, never caller arrays.
    }
    internal static byte[] RestoreWorld4Image(UefaStateSnapshot verifiedPair,UefaWorldKey verifiedWorld)
    {
        var state=UefaDomainCodec.Decode(verifiedPair,verifiedWorld);
        if(state.Runs.NativeCheckpoint is not {Schema:4} saved||saved.Season!=verifiedPair.Season)
            throw new InvalidDataException("This UEFA mode requires the complete modern financial World4 checkpoint");
        return UefaNativeWorld4Image.FromCheckpoint(saved,state).Bytes;
    }

    // The caller MUST obtain this snapshot from UefaCompanionStore.Load for
    // the exact native save bytes. Decode then checks the verified world.
    // Return is data for native restore(expectedCurrentEpoch), not permission
    // to resume native consumers before that restore has succeeded.
    internal static byte[] RestoreImage(UefaStateSnapshot verifiedPair, UefaWorldKey verifiedWorld)
    {
        var state = UefaDomainCodec.Decode(verifiedPair, verifiedWorld);
        if (state.Runs.NativeCheckpoint is not { } checkpoint || checkpoint.Season != verifiedPair.Season)
            throw new InvalidDataException("Enhanced career has no native UEFA checkpoint for this season");
        return UefaNativeRuntimeImage.FromCheckpoint(checkpoint).Bytes.ToArray();
    }
}
