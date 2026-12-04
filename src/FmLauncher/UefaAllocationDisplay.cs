using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace FmLauncher;

// A display-only projection of an ALREADY FROZEN allocation. It does not select
// teams, forecast places, read native pointers or change qualification records.
// Build once per authenticated state revision/explicit display season, not per
// cell paint. The UI must discard the view when its career/load binding changes.
internal sealed record UefaAllocationPlaceCounts(int Direct,int Qualifying)
{
    internal int Total=>checked(Direct+Qualifying);
}
internal sealed record UefaAllocationDisplayEntry(int TeamUid,int CompetitionUid,
    UefaQualifyingKey Entry);
internal sealed record UefaAllocationDisplayHolder(UefaQualifyingCup WonCup,
    int TeamUid,bool ViaDomestic,UefaQualifyingKey AllocatedEntry);
internal sealed record UefaAllocationDisplayEps(int NationUid,int PreviousSeasonRank,
    long PreviousSeasonMilli,int AccessRank,int ExtraChampionsLeaguePlaces);
internal sealed record UefaAllocationDisplayAssociation(int NationUid,
    UefaAllocationPlaceCounts Champions,UefaAllocationPlaceCounts Europa,
    UefaAllocationPlaceCounts Conference,IReadOnlyList<UefaAllocationDisplayEntry> Entries,
    IReadOnlyList<UefaAllocationDisplayHolder> Holders,IReadOnlyList<UefaAccessMove> Moves,
    IReadOnlyList<UefaAnnualBye> Byes,UefaDomesticResultSource DomesticSource)
{
    internal int Total=>checked(Champions.Total+Europa.Total+Conference.Total);
}
internal sealed record UefaAllocationDisplayView(int Season,
    IReadOnlyList<UefaAllocationDisplayAssociation> Associations)
{
    internal int Total=>Associations.Sum(a=>a.Total);
}

internal static class UefaAllocationDisplay
{
    // Summary explanation only, using the SAME reviewed access policy and the
    // already frozen season input. This does not recompute/select entrants.
    // A rank-based access place and an EPS place are different reasons.
    internal static IReadOnlyList<UefaAllocationDisplayEps> ExplainEps(
        UefaSeedingBook book,int displaySeason,UefaAccessList access)
    {
        ArgumentNullException.ThrowIfNull(access);
        if(access.SourceRecordSha256!=UefaSeasonAccessPlanner.ReviewedByeAccessRecordSha256)
            throw new InvalidDataException("EPS explanation requires the reviewed access policy");
        var actual=Create(book,displaySeason);
        var plan=book.AnnualAccessPlans!.Single(p=>p.Season==displaySeason);
        var nominal=access.Nominal(plan.Ranking,plan.IncludeEps);
        return Array.AsReadOnly(nominal.EpsNationUids.Select((uid,index)=>{
            var allocation=actual.Associations.Single(a=>a.NationUid==uid);
            if(allocation.Champions.Total<1)
                throw new InvalidDataException("Frozen EPS recipient has no actual Champions League entry");
            return new UefaAllocationDisplayEps(uid,index+1,
                plan.Ranking.Single(n=>n.NationUid==uid).PreviousSeasonMilli,
                nominal.Associations.Single(n=>n.NationUid==uid).Rank,1);
        }).ToArray());
    }
    internal static UefaAllocationDisplayView Create(UefaSeedingBook book,int displaySeason)
    {
        ArgumentNullException.ThrowIfNull(book);
        var plans=(book.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>())
            .Where(p=>p.Season==displaySeason).ToArray();
        // No closest/latest/next-season substitute: an absent actual allocation
        // must be shown as unavailable, never as a zero count or prediction.
        if(plans.Length!=1)throw new InvalidDataException("Actual UEFA allocation for the requested season is unavailable or ambiguous");
        var plan=plans[0];
        UefaSeasonAccessPlanner.ValidateFrozen(plan,book);
        if(plan.DrawClubs is null)throw new InvalidDataException("Actual UEFA allocation lacks frozen club associations");
        var nations=plan.DrawClubs.ToDictionary(c=>c.TeamUid,c=>c.NationUid);
        var entrantByUid=plan.Entrants.ToDictionary(e=>e.TeamUid);
        var countries=plan.Ranking.Select(r=>r.NationUid).ToHashSet();
        if(plan.Entrants.Any(e=>!nations.TryGetValue(e.TeamUid,out int n)||!countries.Contains(n)))
            throw new InvalidDataException("Actual UEFA entrant has no allocated association");
        static UefaAllocationDisplayEntry Entry(UefaSeatedEntrant e)
        {
            var cup=e.CompetitionUid switch {
                1301394=>UefaQualifyingCup.Champions,
                1301396=>UefaQualifyingCup.Europa,
                99000001=>UefaQualifyingCup.Conference,
                _=>throw new InvalidDataException("Unknown allocated UEFA competition")
            };
            // Seed0 is direct for CL/EL but Q4 for Conference. Use the same
            // typed route mapping as the sporting planner, not a UI heuristic.
            return new(e.TeamUid,e.CompetitionUid,UefaAccessList.Entry(cup,e.Seed));
        }
        var rows=plan.Ranking.Select(rank=>{
            var entries=plan.Entrants.Where(e=>nations[e.TeamUid]==rank.NationUid)
                .Select(Entry).OrderBy(e=>e.CompetitionUid).ThenBy(e=>e.TeamUid).ToArray();
            UefaAllocationPlaceCounts Counts(UefaQualifyingCup cup)=>new(
                entries.Count(e=>e.Entry.Cup==cup&&e.Entry.Round==UefaQualifyingRound.LeaguePhase),
                entries.Count(e=>e.Entry.Cup==cup&&e.Entry.Round!=UefaQualifyingRound.LeaguePhase));
            var holders=plan.Holders.Where(h=>h.NationUid==rank.NationUid).Select(h=>{
                if(!entrantByUid.TryGetValue(h.TeamUid,out var assigned)||nations[h.TeamUid]!=rank.NationUid)
                    throw new InvalidDataException("Actual titleholder is absent from its association allocation");
                return new UefaAllocationDisplayHolder(h.Title,h.TeamUid,h.ViaDomestic,Entry(assigned).Entry);
            }).ToArray();
            return new UefaAllocationDisplayAssociation(rank.NationUid,
                Counts(UefaQualifyingCup.Champions),Counts(UefaQualifyingCup.Europa),Counts(UefaQualifyingCup.Conference),
                Array.AsReadOnly(entries),Array.AsReadOnly(holders),
                Array.AsReadOnly(plan.Moves.Where(m=>m.NationUid==rank.NationUid).Select(m=>m with{}).ToArray()),
                Array.AsReadOnly((plan.Byes??Array.Empty<UefaAnnualBye>()).Where(b=>b.NationUid==rank.NationUid)
                    .Select(b=>b with{RecentSeasonMilli=b.RecentSeasonMilli.ToArray()}).ToArray()),
                plan.Domestic.Single(d=>d.NationUid==rank.NationUid).Source);
        }).ToArray();
        if(rows.Sum(r=>r.Total)!=plan.Entrants.Length||rows.Sum(r=>r.Entries.Count)!=plan.Entrants.Length)
            throw new InvalidDataException("Actual UEFA display counts do not close the frozen field");
        return new(displaySeason,Array.AsReadOnly(rows));
    }
}
