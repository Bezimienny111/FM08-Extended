using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

// One held-world provider. It owns no process handle, file, RNG, transport or
// native constructor. All native reads/calls enter through trusted owner binds.
internal sealed class UefaAnnualNativeProvider
{
    private const string InputSource="AnnualInputSourceSnapshotSha256",EpsSources="VerifiedSingleSeasonEpsSources";
    private readonly Func<uint,int,byte[]> read;
    private readonly byte[] registry;
    private readonly UefaAccessList access;
    private readonly int pid;
    private readonly string executable;
    private readonly Action<UefaAnnualOwnerContext> assertSource;
    private readonly Func<UefaAnnualOwnerContext,int> earliest;
    private readonly Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot,UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints[]> eps;
    private readonly Func<UefaAnnualOwnerContext,UefaTitleholder[]> initialHolders;
    private readonly Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot,int,int[],UefaNativeCoefficientInitImage?> initSelected;
    private readonly Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot.CompletedTable[]> retained;
    private readonly UefaFirstDrawCoefficients? firstDraw;
    private readonly UefaInitialDomesticResults? initialDomestic;

    internal UefaAnnualNativeProvider(Func<uint,int,byte[]> readMemory,byte[] reviewedRegistry,UefaAccessList access,
        int trustedPid,string trustedExecutableSha256,Action<UefaAnnualOwnerContext> assertHeldSource,
        Func<UefaAnnualOwnerContext,int> earliestCompletedSeason,
        Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot,UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints[]> verifiedEps,
        Func<UefaAnnualOwnerContext,UefaTitleholder[]> configuredInitialHolders,
        Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot,int,int[],UefaNativeCoefficientInitImage?> initializeSelected,
        Func<UefaAnnualOwnerContext,UefaAnnualInputSnapshot.CompletedTable[]>? retainedTables=null,
        UefaFirstDrawCoefficients? firstDrawCoefficients=null,UefaInitialDomesticResults? initialDomesticResults=null)
    {
        ArgumentNullException.ThrowIfNull(readMemory);ArgumentNullException.ThrowIfNull(reviewedRegistry);ArgumentNullException.ThrowIfNull(access);
        ArgumentNullException.ThrowIfNull(assertHeldSource);ArgumentNullException.ThrowIfNull(earliestCompletedSeason);ArgumentNullException.ThrowIfNull(verifiedEps);
        ArgumentNullException.ThrowIfNull(configuredInitialHolders);ArgumentNullException.ThrowIfNull(initializeSelected);
        Need(trustedPid>0&&string.Equals(trustedExecutableSha256,UefaAnnualInputSnapshot.ExecutableSha256,StringComparison.OrdinalIgnoreCase),"Trusted PID/pinned executable identity required");
        read=readMemory;registry=reviewedRegistry.ToArray();this.access=access;pid=trustedPid;executable=trustedExecutableSha256;
        assertSource=assertHeldSource;earliest=earliestCompletedSeason;eps=verifiedEps;initialHolders=configuredInitialHolders;
        initSelected=initializeSelected;retained=retainedTables??(_=>Array.Empty<UefaAnnualInputSnapshot.CompletedTable>());firstDraw=firstDrawCoefficients;initialDomestic=initialDomesticResults;
    }
    private static void Need(bool valid,string reason){if(!valid)throw new InvalidDataException("UEFA actual annual provider: "+reason);}
    private static T Clone<T>(T value)=>JsonSerializer.Deserialize<T>(JsonSerializer.SerializeToUtf8Bytes(value))
        ??throw new InvalidDataException("Cannot detach annual provider value");
    private T Guard<T>(UefaAnnualOwnerContext context,Func<T> action)
    {assertSource(context);try{return action();}finally{assertSource(context);}}

    internal UefaAnnualOwnerDraft Prepare(UefaAnnualOwnerContext context)
    {
        ArgumentNullException.ThrowIfNull(context);assertSource(context);
        var request=context.Request;int year=request.TargetYear;
        Need(year is >=1901 and <=2200&&(request.Initial?year==request.SourceYear:year==request.SourceYear+1),"Explicit native allocation year/mode mismatch");
        var book=Clone(context.State.Seeding);
        var full=UefaNativeFullImage.Read(request.ReadCaptured(),book,request.ExtendedProtocol);
        Need(full.Epoch==request.NativeEpoch&&full.Watermark==request.Events&&full.Season==request.SourceYear,"Held source frame/epoch/year differs");
        if(request.Initial)Need(full.InitialQualifyingPending&&full.AnnualFlags==4&&full.Annual is null&&full.Watermark==0,"Initial collection requires untouched native source4");
        else Need(!full.InitialQualifyingPending&&full.Phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23&&c.Winners[22]>0),"Annual collection requires actual three completed finals");
        var original=Guard(context,()=>UefaAnnualNativeInputReader.ReadSnapshot(read,registry,pid,request.PackedDate,executable));
        foreach(int uid in new[]{1301394,1301396,99000001}) {
            var comp=original.Competitions.SingleOrDefault(c=>c.Uid==uid);
            Need(comp is {Actual:true}&&comp.Season==request.SourceYear,"Actual common UEFA COMP+D8 differs from authenticated source year");
        }
        var existing=(book.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).Where(p=>p.Season==year).ToArray();
        Need(existing.Length<=1,"Duplicate frozen current-season plan");
        if(existing.Length==1) {
            UefaSeasonAccessPlanner.ValidateFrozen(existing[0],book);
            Need(existing[0].DrawClubs is not null&&existing[0].IncludeEps&&existing[0].Ranking.Length==53,"Cannot replace/resume an incomplete or non-EPS frozen annual plan");
            if(request.Initial)Need(existing[0].Extra is not null&&existing[0].Extra!.ContainsKey("InitialAssociationHistoryReceipts"),
                "Frozen initial plan lacks exact dated historical EPS receipts");
            CheckFrozenEps(existing[0]);_=UefaNativeQualifyingMetadata.Encode(existing[0]);
            assertSource(context);return new(0,factors=>{assertSource(context);Need(factors.Length==0,"Frozen plan consumes no factors");return Clone(book);});
        }
        int cutoff=Guard(context,()=>earliest(context));
        var tables=Guard(context,()=>retained(context)).ToArray();
        var initialHistory=request.Initial?Guard(context,()=>original.ReadInitialAllocationHistoryEps(year)):null;
        var seasonPoints=initialHistory is null?Guard(context,()=>eps(context,original)).ToArray():
            initialHistory.Select(r=>new UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints(r.NationUid,r.Season,r.PointsMilli,r.SourceProofSha256)).ToArray();
        var ranking=original.ReadRankingInputs(true,year,seasonPoints);
        UefaTitleholder[] holders=request.Initial?Clone(Guard(context,()=>initialHolders(context))):
            full.Phase.Cups.Select(c=>new UefaTitleholder(c.Uid,request.SourceYear,c.Winners[22])).ToArray();
        Need(holders.Length==3&&holders.All(h=>h is not null&&h.Season==year-1&&h.TeamUid>0)
            &&holders.Select(h=>h.CompetitionUid).Order().SequenceEqual(new[]{1301394,1301396,99000001}.Order())
            &&holders.Select(h=>h.TeamUid).Distinct().Count()==3,"Explicit season-bound initial holders or actual completed finals are missing");
        UefaAnnualInputSnapshot.Preparation Preparation(UefaSeedingBook current){
            if(!request.Initial)return original.PrepareSeason(year,cutoff,tables,current.DomesticFallbacks);
            var native=original.PrepareInitialSeason(request.SourceYear,cutoff,tables,current.DomesticFallbacks);
            return initialDomestic is null?native:initialDomestic.Apply(original,native);
        }
        var initial=Preparation(book);
        Need(initial.Countries.All(c=>c.Source!=UefaAnnualInputSnapshot.DomesticSource.MissingCandidates),"Domestic country has no eligible actual/fallback candidates");
        int budget=initial.Rng31FactorsNeeded;
        Need(budget<=UefaPrivateAnnualTransport.SampleCapacity,"Fallback pool exceeds native sample capacity");
        byte[]? fixedFactors=null;UefaSeasonAccessResult? preview=null;UefaDomesticSeasonInput[]? domestic=null;
        var extra=new Dictionary<string,JsonElement>();UefaSeedingBook? result=null;
        if(request.Initial&&initialDomestic is not null)
            extra[UefaInitialDomesticResults.Key]=JsonSerializer.SerializeToElement(initialDomestic.FrozenEvidence(year));
        UefaSeedingBook? Complete(byte[] factors)
        {
            assertSource(context);
            Need(factors is not null&&factors.Length==budget&&factors.All(f=>f<=30),"Exact native31 factor batch required");
            if(fixedFactors is not null)Need(fixedFactors.SequenceEqual(factors!),"Native factor batch changed while initialization was pending");
            else {
                fixedFactors=factors!.ToArray();int offset=0;
                int Random(int upper){Need(upper==31&&offset<fixedFactors.Length,"Unexpected fallback factor request");return fixedFactors[offset++];}
                foreach(var country in initial.Countries.Where(c=>c.Source is UefaAnnualInputSnapshot.DomesticSource.NeedsLeagueFallback or UefaAnnualInputSnapshot.DomesticSource.NeedsCountryFallback)) {
                    var candidates=country.FallbackCandidates.Select(c=>(c.TeamUid,c.Reputation)).ToArray();
                    book=country.CountryPool?UefaDomesticQualification.GetOrCreateCountryFallback(book,country.NationUid,year,candidates,Random).Book:
                        UefaDomesticQualification.GetOrCreateFallback(book,country.NationUid,year,country.LeagueUid,candidates,Random).Book;
                }
                Need(offset==budget,"Fallback consumed a different native factor budget");
                var ready=Preparation(book);Need(ready.CanBuildPlannerInputs&&ready.Rng31FactorsNeeded==0,"Domestic fallback remains incomplete after exact factors");
                domestic=ready.ReadPlannerInputs();preview=UefaSeasonAccessPlanner.Plan(access,year,ranking,domestic,holders,original.ReadAllocationMuScores(),true);
                Need(preview.Overflow.Length==0&&preview.Rebalance.UnfilledWindows.Length==0&&preview.Vacancies.All(v=>v.NationUid is null
                    &&(v.Cup==UefaQualifyingCup.Champions&&v.Seed==7&&v.Count<=1||v.Cup==UefaQualifyingCup.Conference&&v.Seed==3&&v.Count<=2)),"Unsupported domestic/access shortage; do not initialize coefficients");
                extra[InputSource]=JsonSerializer.SerializeToElement(original.SnapshotSha256);
                extra[EpsSources]=JsonSerializer.SerializeToElement(seasonPoints);
                if(initialHistory is not null)extra["InitialAssociationHistoryReceipts"]=JsonSerializer.SerializeToElement(initialHistory);
            }
            Need(preview is not null&&domestic is not null,"Annual allocation was refused; only a pending native initialization can be polled");
            if(result is not null){assertSource(context);return Clone(result);}
            int[] selected=preview!.Entrants.Select(e=>e.TeamUid).ToArray();
            UefaQualifyingClubMetadata[] rows;
            if(selected.All(uid=>original.Clubs.Single(c=>c.TeamUid==uid).Coefficient.Existing))rows=original.ReadDrawMetadata(selected);
            else {
                var initialized=Guard(context,()=>initSelected(context,original,year,selected.ToArray()));
                if(initialized is null)return null;
                // Rebind even an already-decoded callback result to THIS exact
                // original snapshot, target year and selected UID order.
                rows=UefaNativeCoefficientInitImage.Read(initialized.Bytes,original,year,selected).ReadMetadata();
                extra["CoefficientInitializationSourceSnapshotSha256"]=JsonSerializer.SerializeToElement(original.SnapshotSha256);
            }
            if(request.Initial&&firstDraw is not null){
                var current=firstDraw.Apply(year,rows);rows=current.Rows;extra[UefaFirstDrawCoefficients.Key]=current.Evidence;
            }
            var frozen=UefaSeasonAccessPlanner.FreezePrepared(book,access,preview,ranking,domestic!,holders,original.ReadAllocationMuScores(),true,rows,true,extra);
            book=frozen.Book;CheckFrozenEps(frozen.Plan);
            UefaSeasonAccessPlanner.ValidateFrozen(frozen.Plan,book);_=UefaNativeQualifyingMetadata.Encode(frozen.Plan);
            assertSource(context);result=Clone(book);return Clone(result);
        }
        assertSource(context);return new(budget,Complete);
    }
    private static void CheckFrozenEps(UefaAnnualAccessPlan plan)
    {
        Need(plan.IncludeEps&&plan.Ranking.Length==53&&plan.Extra is not null&&plan.Extra.TryGetValue(EpsSources,out var evidence),"Frozen plan has no verified53-country EPS provenance");
        var rows=plan.Extra![EpsSources].Deserialize<UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints[]>();
        Need(rows is {Length:53}&&rows.Select(r=>r.NationUid).Distinct().Count()==53&&rows.All(r=>r.Season==plan.Season-1&&r.PointsMilli>=0
            &&r.SourceProofSha256 is {Length:64}&&r.SourceProofSha256.All(Uri.IsHexDigit)
            &&plan.Ranking.Any(a=>a.NationUid==r.NationUid&&a.PreviousSeasonMilli==r.PointsMilli)),"Frozen EPS receipts differ from actual allocation inputs");
        if(plan.Extra.TryGetValue("InitialAssociationHistoryReceipts",out var initial)) {
            var history=initial.Deserialize<UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt[]>();
            Need(history is {Length:53}&&history.Select(h=>h.NationUid).Distinct().Count()==53&&history.All(h=>{
                float points=BitConverter.Int32BitsToSingle(unchecked((int)h.NativeFloatBits));
                bool dated=h.SourceKind==UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt.Closed
                    &&h.HistoryIndex==4&&h.NextRollover==new DateOnly(plan.Season+1,6,15);
                bool preloaded=h.SourceKind==UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt.Preloaded
                    &&h.HistoryIndex==5&&plan.Season==2007&&h.NextRollover==new DateOnly(2007,6,15)
                    &&h.SourceObservedDate is { } observed&&observed.Year==2006&&observed>=new DateOnly(2006,7,1)&&observed<h.NextRollover;
                return float.IsFinite(points)&&points>=0&&h.Season==plan.Season-1&&(dated||preloaded)
                    &&checked((long)((double)points*1000))==h.PointsMilli
                    &&rows!.Any(r=>r.NationUid==h.NationUid&&r.Season==h.Season&&r.PointsMilli==h.PointsMilli&&r.SourceProofSha256==h.SourceProofSha256);
            }),"Initial EPS exact native history receipt differs from frozen country/season inputs");
        }
    }
}
