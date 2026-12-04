using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace FmLauncher;

internal enum UefaDomesticPickReason { LeaguePosition, MainCupWinner, LeagueCupWinner, ReservedTitleholder, CoefficientPromotion }
internal sealed record UefaDomesticSeat(UefaQualifyingKey Entry,int? ReservedTitleholderUid=null,int? ReservedPromotionUid=null);
internal sealed record UefaDomesticPick(int Seat,int TeamUid,UefaDomesticPickReason Reason);
internal sealed record UefaDomesticSelection(UefaDomesticPick[] Picks,int[] UnfilledSeats);

// Port of OpenFM compseed_seat_rule. The association access list/titleholder
// rebalancing must already have supplied ordered seats. This method consumes
// VERIFIED completed sporting results; it neither guesses a current table is
// final nor samples reputations, writes TEAM fields, or changes quota counts.
internal static class UefaDomesticQualification
{
    // Caller must first exhaust real completed-table/cup-history sources.
    // Candidate list is the verified eligible senior first teams in native DB
    // order. Native RNG runs only on first creation, with a checked [0,31) result.
    // Frozen output survives through the existing seeding section of .uefa.
    internal static (UefaSeedingBook Book,UefaDomesticFallbackTable Table) GetOrCreateFallback(
        UefaSeedingBook book,int nation,int season,int league,(int Uid,int Reputation)[] candidates,Func<int,int> gameRandom)
        =>GetOrCreateFallbackCore(book,nation,season,league,candidates,gameRandom,false);

    // A separate explicit mode, not a guessed top-division UID. The caller has
    // exhausted actual/retained results and supplies verified association senior
    // clubs in native DB order. Only the20 highest reputations enter the same
    // approved85..115% simulated ordering; this is a project fallback, not an
    // assertion that OpenFM's separate weighted-seat fallback is identical.
    internal static (UefaSeedingBook Book,UefaDomesticFallbackTable Table) GetOrCreateCountryFallback(
        UefaSeedingBook book,int nation,int season,(int Uid,int Reputation)[] candidates,Func<int,int> gameRandom)
        =>GetOrCreateFallbackCore(book,nation,season,0,candidates,gameRandom,true);

    private static (UefaSeedingBook Book,UefaDomesticFallbackTable Table) GetOrCreateFallbackCore(
        UefaSeedingBook book,int nation,int season,int league,(int Uid,int Reputation)[] candidates,Func<int,int> gameRandom,bool countryPool)
    {
        if(nation<=0||(countryPool?league!=0:league<=0)||season is <1900 or >2200)
            throw new InvalidDataException("Invalid fallback country, season or league");
        var previous=book.DomesticFallbacks??Array.Empty<UefaDomesticFallbackTable>();
        var matches=previous.Where(t=>t.NationUid==nation&&t.Season==season).ToArray();
        if(matches.Length>1||matches.Length==1&&(matches[0].LeagueUid!=league||matches[0].CountryPool!=countryPool))
            throw new InvalidDataException("Conflicting frozen domestic fallback");
        if(matches.Length==1)return(book,matches[0]);
        if(candidates is null||candidates.Length<1||candidates.Length>(countryPool?100000:128)||candidates.Any(c=>c.Uid<=0||c.Reputation is <0 or >10000)
            ||candidates.Select(c=>c.Uid).Distinct().Count()!=candidates.Length)
            throw new InvalidDataException("Invalid eligible fallback candidate list");
        ArgumentNullException.ThrowIfNull(gameRandom);
        if(countryPool)candidates=candidates.Select((c,index)=>(Club:c,Index:index))
            .OrderByDescending(c=>c.Club.Reputation).ThenBy(c=>c.Index).Take(20).OrderBy(c=>c.Index).Select(c=>c.Club).ToArray();
        var rows=new UefaDomesticFallbackRow[candidates.Length];
        for(int i=0;i<candidates.Length;i++) {
            int draw=gameRandom(31);
            if(draw is <0 or >=31)throw new InvalidDataException("Native fallback RNG outside requested range");
            rows[i]=new(candidates[i].Uid,Math.Max(1,candidates[i].Reputation),85+draw);
        }
        // Stable sort preserves native candidate order at equal scores, as in
        // compseed_unl_table. No club-coefficient or CA proxy is substituted.
        var table=new UefaDomesticFallbackTable(nation,season,league,
            rows.OrderByDescending(r=>r.Reputation*r.FactorPercent).ToArray()){CountryPool=countryPool};
        return(book with{DomesticFallbacks=previous.Append(table).ToArray()},table);
    }

    internal static UefaDomesticSelection Select(int[] verifiedCompletedTable,UefaDomesticSeat[] seats,
        IReadOnlySet<int> eligibleSeniorClubUids,IReadOnlySet<int> alreadyQualifiedUids,
        int? mainCupWinnerUid,int? leagueCupWinnerUid)
        =>SelectCore(verifiedCompletedTable,seats,eligibleSeniorClubUids,alreadyQualifiedUids,
            mainCupWinnerUid,leagueCupWinnerUid,false);

    // Reference mu_sim: mark a guaranteed holder seat taken but keep that
    // club eligible in the simulated league table to discover the natural
    // berth it vacates. This can intentionally show the holder twice. It is
    // NEVER final seating; Select above still consumes eligibility once.
    internal static UefaDomesticSelection SimulateForRebalancing(int[] verifiedCompletedTable,UefaDomesticSeat[] seats,
        IReadOnlySet<int> eligibleSeniorClubUids,IReadOnlySet<int> alreadyQualifiedUids,
        int? mainCupWinnerUid,int? leagueCupWinnerUid)
        =>SelectCore(verifiedCompletedTable,seats,eligibleSeniorClubUids,alreadyQualifiedUids,
            mainCupWinnerUid,leagueCupWinnerUid,true);

    private static UefaDomesticSelection SelectCore(int[] verifiedCompletedTable,UefaDomesticSeat[] seats,
        IReadOnlySet<int> eligibleSeniorClubUids,IReadOnlySet<int> alreadyQualifiedUids,
        int? mainCupWinnerUid,int? leagueCupWinnerUid,bool simulation)
    {
        ArgumentNullException.ThrowIfNull(verifiedCompletedTable); ArgumentNullException.ThrowIfNull(seats);
        ArgumentNullException.ThrowIfNull(eligibleSeniorClubUids); ArgumentNullException.ThrowIfNull(alreadyQualifiedUids);
        if(seats.Length>48 || seats.Any(s=>s is null||s.Entry is null||!Enum.IsDefined(s.Entry.Cup)
            ||!Enum.IsDefined(s.Entry.Path)||!Enum.IsDefined(s.Entry.Round)
            ||s.ReservedTitleholderUid.HasValue&&s.ReservedPromotionUid.HasValue
            ||s.ReservedTitleholderUid is <=0||s.ReservedPromotionUid is <=0)
            ||verifiedCompletedTable.Any(t=>t<=0)||verifiedCompletedTable.Distinct().Count()!=verifiedCompletedTable.Length
            ||mainCupWinnerUid is <=0||leagueCupWinnerUid is <=0)
            throw new InvalidDataException("Invalid domestic qualification inputs");
        // Seat order supplies priority *within* a competition (entry rounds).
        // Competition order must not put a weaker berth ahead of a stronger one.
        if(seats.Select(s=>(int)s.Entry.Cup).Zip(seats.Skip(1).Select(s=>(int)s.Entry.Cup)).Any(p=>p.First>p.Second))
            throw new InvalidDataException("Domestic access seats are not in competition priority order");
        var used=alreadyQualifiedUids.ToHashSet(); var assigned=new UefaDomesticPick?[seats.Length];
        bool Eligible(int uid)=>eligibleSeniorClubUids.Contains(uid)&&!used.Contains(uid);
        void Take(int seat,int uid,UefaDomesticPickReason reason) {
            if(assigned[seat] is not null||!Eligible(uid))throw new InvalidDataException("Duplicate or ineligible reserved qualifier");
            assigned[seat]=new(seat,uid,reason);used.Add(uid);
        }
        for(int i=0;i<seats.Length;i++)
            if(seats[i].ReservedTitleholderUid is int holder) {
                Take(i,holder,UefaDomesticPickReason.ReservedTitleholder);
                if(simulation)used.Remove(holder);
            }
        for(int i=0;i<seats.Length;i++)
            if(seats[i].ReservedPromotionUid is int promoted)Take(i,promoted,UefaDomesticPickReason.CoefficientPromotion);
        int next=0;
        void FromLeague(int seat) {
            while(next<verifiedCompletedTable.Length&&!Eligible(verifiedCompletedTable[next]))next++;
            if(next<verifiedCompletedTable.Length)Take(seat,verifiedCompletedTable[next++],UefaDomesticPickReason.LeaguePosition);
        }
        for(int i=0;i<seats.Length;i++)
            if(assigned[i] is null&&seats[i].Entry.Cup==UefaQualifyingCup.Champions)FromLeague(i);
        if(mainCupWinnerUid is int cupWinner&&Eligible(cupWinner)) {
            int at=Enumerable.Range(0,seats.Length).FirstOrDefault(i=>assigned[i] is null
                &&seats[i].Entry.Cup==UefaQualifyingCup.Europa,-1);
            if(at<0)at=Enumerable.Range(0,seats.Length).FirstOrDefault(i=>assigned[i] is null
                &&seats[i].Entry.Cup==UefaQualifyingCup.Conference,-1);
            if(at>=0)Take(at,cupWinner,UefaDomesticPickReason.MainCupWinner);
        }
        int last=seats.Length-1;
        if(leagueCupWinnerUid is int leagueWinner&&seats.Length>1&&assigned[last] is null&&Eligible(leagueWinner))
            Take(last,leagueWinner,UefaDomesticPickReason.LeagueCupWinner);
        for(int i=0;i<seats.Length;i++)if(assigned[i] is null)FromLeague(i);
        // Missing eligible clubs are explicit vacancies for the allocator.
        // Never duplicate an entrant or take a reserve club to fill a hole.
        return new(assigned.Where(p=>p is not null).Select(p=>p!).ToArray(),
            Enumerable.Range(0,seats.Length).Where(i=>assigned[i] is null).ToArray());
    }
}
