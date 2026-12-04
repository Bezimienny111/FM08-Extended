using System;
using System.Collections.Generic;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

internal enum UefaDomesticResultSource { CompletedCareer,RetainedCompletedCareer,FrozenReputationFallback,FrozenInitialSource }
internal sealed record UefaDomesticSeasonInput(int NationUid,int LeagueUid,int? CompletedSeason,
    UefaDomesticResultSource Source,int[] LeagueTable,int? MainCupWinner,int? LeagueCupWinner,int[] EligibleSeniorUids) : UefaExtensibleState;
internal sealed record UefaAccessVacancy(int? NationUid,UefaQualifyingCup Cup,int Seed,int Count);
internal sealed record UefaSeasonAccessResult(int Season,UefaRebalancedAccess Rebalance,
    UefaSeatedEntrant[] Entrants,UefaAccessVacancy[] Vacancies,UefaAccessOverflow[] Overflow,
    UefaRebalanceHolder[] Holders);

// Full country-selection -> holder move-ups -> final country reseating flow.
// Input adapters must first choose actual/retained completed sporting results,
// or supply the already-frozen fallback. No network, RNG, native writes, database
// copying or last-season fixed108 fallback is hidden in this planner.
internal static class UefaSeasonAccessPlanner
{
    internal const string ReviewedByeAccessRecordSha256="272d80135e2220a775c21e11a3f90f69ae16ee501451fd2ae8dbce29589937fc";
    // Freeze a COMPLETE annual plan once. Existing authenticated plan wins
    // over later table/reputation changes or retrying a load, never rerolled.
    // New immutable bytes are detached by the publisher/companion codec.
    internal static (UefaSeedingBook Book,UefaAnnualAccessPlan Plan) Freeze(UefaSeedingBook book,UefaAccessList access,
        int season,UefaAssociationAccessInput[] ranking,UefaDomesticSeasonInput[] domestic,UefaTitleholder[] winners,
        IReadOnlyDictionary<int,long> coefficientTenths,bool includeEps)
        =>FreezeCore(book,access,season,ranking,domestic,winners,coefficientTenths,includeEps,null,null,false,null);

    internal static (UefaSeedingBook Book,UefaAnnualAccessPlan Plan) FreezePrepared(UefaSeedingBook book,UefaAccessList access,
        UefaSeasonAccessResult prepared,UefaAssociationAccessInput[] ranking,UefaDomesticSeasonInput[] domestic,UefaTitleholder[] winners,
        IReadOnlyDictionary<int,long> coefficientTenths,bool includeEps,UefaQualifyingClubMetadata[] drawClubs,bool enableBye,
        Dictionary<string,JsonElement>? extra=null)
        =>FreezeCore(book,access,prepared.Season,ranking,domestic,winners,coefficientTenths,includeEps,prepared,drawClubs,enableBye,extra);

    private static (UefaSeedingBook Book,UefaAnnualAccessPlan Plan) FreezeCore(UefaSeedingBook book,UefaAccessList access,
        int season,UefaAssociationAccessInput[] ranking,UefaDomesticSeasonInput[] domestic,UefaTitleholder[] winners,
        IReadOnlyDictionary<int,long> coefficientTenths,bool includeEps,UefaSeasonAccessResult? prepared,
        UefaQualifyingClubMetadata[]? drawClubs,bool enableBye,Dictionary<string,JsonElement>? extra)
    {
        if(season is <1901 or >2200)throw new InvalidDataException("Invalid annual plan season");
        var previous=book.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>();
        var matches=previous.Where(p=>p.Season==season).ToArray();
        if(matches.Length>1)throw new InvalidDataException("Duplicate frozen annual access plan");
        if(matches.Length==1)return(book,matches[0]);
        if(book.Seated.Any(s=>s.Season==season))
            throw new InvalidDataException("Cannot replace existing season entrants with a newly calculated plan");
        var result=prepared??Plan(access,season,ranking,domestic,winners,coefficientTenths,includeEps);
        UefaAnnualAccessPlan Make(UefaSeasonAccessResult r)=>new(1,season,includeEps,ranking.ToArray(),domestic.Select(d=>d with {
            LeagueTable=d.LeagueTable.ToArray(),EligibleSeniorUids=d.EligibleSeniorUids.ToArray()}).ToArray(),
            r.Holders,r.Rebalance.Shape,r.Entrants,coefficientTenths.OrderBy(p=>p.Key)
                .Select(p=>new UefaAnnualClubScore(p.Key,p.Value)).ToArray(),r.Rebalance.Moves){Extra=extra is null?null:new(extra)};
        UefaAnnualBye[]? byes=null;
        if(drawClubs is not null)_=UefaNativeQualifyingMetadata.Encode(Make(result) with{DrawClubs=drawClubs});
        if(enableBye&&result.Vacancies.Length>0){
            if(drawClubs is null)throw new InvalidDataException("Approved early BYEs require actual initialized draw metadata");
            (result,byes)=ResolveByes(result,drawClubs,UefaFirstDrawCoefficients.ValidateFrozen(Make(result) with{DrawClubs=drawClubs}));
        }
        if(result.Vacancies.Length!=0||result.Overflow.Length!=0||result.Rebalance.UnfilledWindows.Length!=0)
            throw new InvalidDataException("Annual access still has unfilled or excess places; do not publish");
        var holders=book.Titleholders.ToList();
        foreach(var winner in winners) {
            var old=holders.SingleOrDefault(h=>h.CompetitionUid==winner.CompetitionUid&&h.Season==winner.Season);
            if(old is not null&&old.TeamUid!=winner.TeamUid)throw new InvalidDataException("Conflicting previous-season titleholder");
            if(old is null)holders.Add(winner);
        }
        var frozen=Make(result) with{Byes=byes};
        if(byes is {Length:>0}){
            if(access.SourceRecordSha256!=ReviewedByeAccessRecordSha256)throw new InvalidDataException("BYE reference access record differs from reviewed policy pin");
            frozen=frozen with{Extra=frozen.Extra is null?new():new(frozen.Extra)};
            frozen.Extra!["ByeReferenceAccessRecord"]=JsonSerializer.SerializeToElement(access.SourceRecord);
            frozen.Extra["ByeReferenceAccessRecordSha256"]=JsonSerializer.SerializeToElement(access.SourceRecordSha256);
        }
        if(drawClubs is not null)frozen=UefaNativeQualifyingMetadata.Freeze(frozen,drawClubs);
        var changed=book with{AnnualAccessPlans=previous.Append(frozen).ToArray(),
            Seated=book.Seated.Concat(frozen.Entrants).ToArray(),Titleholders=holders.ToArray()};
        ValidateFrozen(frozen,changed);
        return(changed,frozen);
    }

    internal static (UefaSeasonAccessResult Result,UefaAnnualBye[] Byes) ResolveByes(UefaSeasonAccessResult original,
        UefaQualifyingClubMetadata[] draw,UefaAssociationAccessInput[] ranking)
    {
        static void Need(bool v,string m){if(!v)throw new InvalidDataException("UEFA early BYEs: "+m);}
        Need(original.Overflow.Length==0&&original.Rebalance.UnfilledWindows.Length==0,"reference rebalancing is not otherwise closed");
        Need(draw is not null&&draw.Length==original.Entrants.Length&&draw.All(d=>d is not null&&d.NativeCoefficientPoints is float f
            &&float.IsFinite(f)&&f>=0&&d.CoefficientMilli>=0&&d.RecentSeasonMilli is not null&&d.RecentSeasonMilli.All(v=>v>=0))
            &&draw.Select(d=>d.TeamUid).Distinct().Count()==draw.Length&&draw.Select(d=>d.TeamUid).ToHashSet().SetEquals(original.Entrants.Select(e=>e.TeamUid)),"missing/unknown actual cohort draw metadata");
        var pools=original.Rebalance.Allocation.UnassignedPlaces;
        Need(original.Vacancies.All(v=>v.NationUid is null)&&original.Vacancies.Sum(v=>v.Count)==pools.Sum(p=>p.Count)
            &&pools.Select(p=>(p.Cup,p.Seed)).Distinct().Count()==pools.Length
            &&pools.All(p=>p.Count>0&&(p.Cup==UefaQualifyingCup.Champions&&p.Seed==7&&p.Count<=1
                ||p.Cup==UefaQualifyingCup.Conference&&p.Seed==3&&p.Count<=2)),"unsupported/non-association vacancy");
        var entrants=original.Entrants.ToArray();var byes=new List<UefaAnnualBye>();
        var counts=original.Rebalance.Allocation.Associations.SelectMany(a=>a.Places.Select(p=>(Key:(a.NationUid,p.Cup,p.Seed),p.Count))).ToDictionary(p=>p.Key,p=>p.Count);
        foreach(var pool in pools.OrderBy(p=>p.Cup).ThenBy(p=>p.Seed)){
            var candidates=entrants.Where(e=>e.CompetitionUid==UefaQualificationPlan.CompetitionUid(pool.Cup)&&e.Seed==pool.Seed)
                .Select(e=>draw!.Single(d=>d.TeamUid==e.TeamUid)).OrderBy(d=>d,Comparer<UefaQualifyingClubMetadata>.Create((a,b)=>UefaNativeQualifyingMetadata.Compare(a,b,ranking))).Take(pool.Count).ToArray();
            Need(candidates.Length==pool.Count,"not enough already-qualified early clubs");
            foreach(var club in candidates){
                int at=Array.FindIndex(entrants,e=>e.TeamUid==club.TeamUid);var entry=entrants[at];int to=pool.Seed-1;
                Need(counts.GetValueOrDefault((club.NationUid,pool.Cup,pool.Seed))>0,"selected club has no country entry unit");
                counts[(club.NationUid,pool.Cup,pool.Seed)]--;counts[(club.NationUid,pool.Cup,to)]=counts.GetValueOrDefault((club.NationUid,pool.Cup,to))+1;
                entrants[at]=entry with{Seed=to};byes.Add(new(pool.Cup,club.TeamUid,club.NationUid,pool.Seed,to,club.CoefficientMilli,club.RecentSeasonMilli.ToArray(),pool.Count));
            }
        }
        var allocation=original.Rebalance.Allocation with{Associations=original.Rebalance.Allocation.Associations.Select(a=>a with{
            Places=counts.Where(p=>p.Key.NationUid==a.NationUid&&p.Value>0).OrderBy(p=>p.Key.Cup).ThenBy(p=>p.Key.Seed).Select(p=>new UefaAccessPlace(p.Key.Cup,p.Key.Seed,p.Value)).ToArray()}).ToArray(),UnassignedPlaces=Array.Empty<UefaAccessPlace>()};
        int Total(UefaQualifyingCup cup,int low,int high)=>allocation.Associations.Sum(a=>a.Places.Where(p=>p.Cup==cup&&p.Seed>=low&&p.Seed<=high).Sum(p=>p.Count));
        var shape=new UefaQualifyingShape(Total(UefaQualifyingCup.Champions,4,7),Total(UefaQualifyingCup.Champions,1,3),Total(UefaQualifyingCup.Europa,3,4),Total(UefaQualifyingCup.Conference,1,3));
        var graph=UefaQualificationPlan.Build(shape);
        var nations=draw!.ToDictionary(d=>d.TeamUid,d=>d.NationUid);
        Need(entrants.Select(e=>e.TeamUid).ToHashSet().SetEquals(original.Entrants.Select(e=>e.TeamUid))&&entrants.Length==graph.TotalInitialClubs
            &&allocation.Associations.All(a=>a.Places.All(p=>entrants.Count(e=>nations[e.TeamUid]==a.NationUid
                &&e.CompetitionUid==UefaQualificationPlan.CompetitionUid(p.Cup)&&e.Seed==p.Seed)==p.Count))
            &&graph.Nodes.All(n=>entrants.Count(e=>UefaAccessList.Entry(e.CompetitionUid==1301394?UefaQualifyingCup.Champions:e.CompetitionUid==1301396?UefaQualifyingCup.Europa:UefaQualifyingCup.Conference,e.Seed)==n.Key)==n.NewEntries),"adjusted counts do not close the unchanged native graph formulas");
        return(original with{Entrants=entrants,Vacancies=Array.Empty<UefaAccessVacancy>(),Rebalance=original.Rebalance with{Allocation=allocation,Shape=shape}},byes.ToArray());
    }

    // Shared by fresh publication and .uefa decode; stronger annual invariants
    // apply only to this optional typed plan, preserving old first-test files.
    internal static void ValidateFrozen(UefaAnnualAccessPlan plan,UefaSeedingBook book)
    {
        static void Need([DoesNotReturnIf(false)] bool valid,string message){if(!valid)throw new InvalidDataException(message);}
        Need(plan is not null&&plan.Schema==1&&plan.Season is >=1901 and <=2200,"Unsupported frozen annual plan");
        Need(plan.Ranking is not null&&plan.Ranking.Length is >=1 and <=64
            &&plan.Ranking.All(r=>r is not null&&r.NationUid>0&&r.FiveSeasonMilli>=0&&r.PreviousSeasonMilli>=0)
            &&plan.Ranking.Select(r=>r.NationUid).Distinct().Count()==plan.Ranking.Length
            &&!plan.Ranking.Zip(plan.Ranking.Skip(1)).Any(p=>p.First.FiveSeasonMilli<p.Second.FiveSeasonMilli),
            "Invalid frozen annual association ranking");
        Need(plan.Domestic is not null&&plan.Domestic.Length is >=1 and <=64
            &&plan.Domestic.All(d=>d is not null&&d.NationUid>0&&d.LeagueUid>=0&&Enum.IsDefined(d.Source)
                &&d.LeagueTable is not null&&d.LeagueTable.Length<=128&&d.EligibleSeniorUids is not null
                &&d.EligibleSeniorUids.Length<=100000&&d.LeagueTable.All(t=>t>0)&&d.EligibleSeniorUids.All(t=>t>0)
                &&d.LeagueTable.Distinct().Count()==d.LeagueTable.Length
                &&d.EligibleSeniorUids.Distinct().Count()==d.EligibleSeniorUids.Length
                &&d.MainCupWinner is not <=0&&d.LeagueCupWinner is not <=0
                &&(d.Source==UefaDomesticResultSource.FrozenReputationFallback?d.LeagueUid>=0&&d.CompletedSeason is null:
                    d.CompletedSeason is >=1900&&d.CompletedSeason<plan.Season)
                &&(d.LeagueUid!=0||d.LeagueTable.Length==0||d.Source is UefaDomesticResultSource.FrozenReputationFallback or UefaDomesticResultSource.FrozenInitialSource))
            &&plan.Domestic.Select(d=>d.NationUid).Distinct().Count()==plan.Domestic.Length,
            "Invalid frozen annual domestic results");
        UefaInitialDomesticResults.ValidateFrozen(plan);
        foreach(var d in plan.Domestic.Where(d=>d.Source==UefaDomesticResultSource.FrozenReputationFallback)) {
            var fallback=(book.DomesticFallbacks??Array.Empty<UefaDomesticFallbackTable>())
                .SingleOrDefault(f=>f.NationUid==d.NationUid&&f.Season==plan.Season&&f.LeagueUid==d.LeagueUid);
            Need(fallback is not null&&fallback.CountryPool==(d.LeagueUid==0)
                &&fallback.Rows.Select(r=>r.TeamUid).SequenceEqual(d.LeagueTable),
                "Annual fallback lacks its actual frozen country/season draw");
        }
        Need(plan.Holders is not null&&plan.Holders.Length==3&&plan.Holders.All(h=>h is not null&&Enum.IsDefined(h.Title)
            &&h.TeamUid>0&&h.NationUid>0)&&plan.Holders.Select(h=>h.Title).Distinct().Count()==3
            &&plan.Holders.Select(h=>h.TeamUid).Distinct().Count()==3,"Invalid frozen annual holders");
        foreach(var holder in plan.Holders)
            Need(book.Titleholders.Any(h=>h.CompetitionUid==UefaQualificationPlan.CompetitionUid(holder.Title)
                &&h.Season==plan.Season-1&&h.TeamUid==holder.TeamUid)
                &&plan.Domestic.Any(d=>d.NationUid==holder.NationUid&&d.EligibleSeniorUids.Contains(holder.TeamUid)),
                "Annual titleholder or competition association is not frozen");
        Need(plan.Shape is not null,"Missing annual held shape");var graph=UefaQualificationPlan.Build(plan.Shape);
        Need(plan.Entrants is not null&&plan.Entrants.Length==graph.TotalInitialClubs
            &&plan.Entrants.All(e=>e is not null&&e.TeamUid>0&&e.Season==plan.Season
                &&e.CompetitionUid is 1301394 or 1301396 or 99000001)
            &&plan.Entrants.Select(e=>e.TeamUid).Distinct().Count()==plan.Entrants.Length,"Invalid annual European cohort");
        foreach(var e in plan.Entrants) {
            var cup=e.CompetitionUid==1301394?UefaQualifyingCup.Champions:e.CompetitionUid==1301396?
                UefaQualifyingCup.Europa:UefaQualifyingCup.Conference;
            _=UefaAccessList.Entry(cup,e.Seed);
            Need(plan.Domestic.Any(d=>d.EligibleSeniorUids.Contains(e.TeamUid)),"Annual entrant has no frozen senior eligibility");
        }
        foreach(var node in graph.Nodes)
            Need(plan.Entrants.Count(e=>UefaAccessList.Entry(e.CompetitionUid==1301394?UefaQualifyingCup.Champions:
                e.CompetitionUid==1301396?UefaQualifyingCup.Europa:UefaQualifyingCup.Conference,e.Seed)==node.Key)==node.NewEntries,
                "Annual entrants differ from held direct-entry windows");
        var seats=book.Seated.Where(s=>s.Season==plan.Season).OrderBy(s=>s.TeamUid).ToArray();
        Need(seats.Select(e=>(e.CompetitionUid,e.Season,e.Seed,e.TeamUid)).SequenceEqual(
            plan.Entrants.OrderBy(e=>e.TeamUid).Select(e=>(e.CompetitionUid,e.Season,e.Seed,e.TeamUid))),
            "Annual plan differs from stored season entrants");
        Need(plan.Scores is not null&&plan.Scores.Length<=100000&&plan.Scores.All(s=>s is not null&&s.TeamUid>0&&s.CoefficientTenths>=0)
            &&plan.Scores.Select(s=>s.TeamUid).Distinct().Count()==plan.Scores.Length,"Invalid frozen annual coefficient scores");
        Need(plan.Moves is not null&&plan.Moves.Length<=100000&&plan.Moves.All(m=>m is not null&&m.NationUid>0
            &&m.Rule is 1 or 2 or 3 or 4 or 5 or 8 or 9&&Enum.IsDefined(m.Cup)&&m.TeamUid is not <=0),
            "Invalid annual move-up trace");
        foreach(var move in plan.Moves){_=UefaAccessList.Entry(move.Cup,move.FromSeed);if(move.ToSeed is int to)_=UefaAccessList.Entry(move.Cup,to);}
        if(plan.DrawClubs is not null)_=UefaNativeQualifyingMetadata.Encode(plan);
        Need(plan.Byes is not null||plan.Extra is null||!plan.Extra.ContainsKey("ByeReferenceAccessRecord")
            &&!plan.Extra.ContainsKey("ByeReferenceAccessRecordSha256"),"Frozen BYE source lost its typed receipts");
        if(plan.Byes is not null){
            Need(plan.Byes.Length is >=1 and <=3&&plan.Byes.All(b=>b is not null&&b.RecentSeasonMilli is not null),"Invalid typed annual BYE receipts");
            Need(plan.DrawClubs is not null&&plan.Extra is not null&&plan.Extra.TryGetValue("ByeReferenceAccessRecord",out var record)
                &&record.ValueKind==JsonValueKind.String&&plan.Extra.TryGetValue("ByeReferenceAccessRecordSha256",out var pin)
                &&pin.ValueKind==JsonValueKind.String,"Missing frozen BYE access record/hash");
            string text=plan.Extra!["ByeReferenceAccessRecord"].GetString()!;
            Need(System.Text.Encoding.UTF8.GetByteCount(text)<=65536,"Frozen BYE access record exceeds64KiB");
            var access=UefaAccessList.Parse(text);
            Need(access.SourceRecord==text&&access.SourceRecordSha256==ReviewedByeAccessRecordSha256
                &&string.Equals(plan.Extra["ByeReferenceAccessRecordSha256"].GetString(),access.SourceRecordSha256,StringComparison.OrdinalIgnoreCase),"Frozen BYE access policy source mismatch");
            var winners=plan.Holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),plan.Season-1,h.TeamUid)).ToArray();
            var original=Plan(access,plan.Season,plan.Ranking,plan.Domestic,winners,plan.Scores.ToDictionary(s=>s.TeamUid,s=>s.CoefficientTenths),plan.IncludeEps);
            var replay=ResolveByes(original,plan.DrawClubs!,UefaFirstDrawCoefficients.ValidateFrozen(plan));
            bool Same<T>(T a,T b)=>JsonSerializer.Serialize(a)==JsonSerializer.Serialize(b);
            Need(replay.Result.Vacancies.Length==0&&replay.Result.Overflow.Length==0&&replay.Result.Rebalance.UnfilledWindows.Length==0
                &&replay.Result.Rebalance.Shape==plan.Shape&&Same(replay.Byes,plan.Byes)&&Same(original.Holders,plan.Holders)
                &&Same(original.Rebalance.Moves,plan.Moves)&&Same(replay.Result.Entrants,plan.Entrants),"Frozen annual allocation/BYEs differ from original reference replay and actual D8 metadata");
        }
    }

    internal static UefaSeasonAccessResult Plan(UefaAccessList access,int season,UefaAssociationAccessInput[] ranking,
        UefaDomesticSeasonInput[] domestic,UefaTitleholder[] winners,IReadOnlyDictionary<int,long> coefficientTenths,
        bool includeEps)
    {
        ArgumentNullException.ThrowIfNull(access);ArgumentNullException.ThrowIfNull(coefficientTenths);
        if(season is <1901 or >2200||domestic is null||domestic.Length is <1 or >64||winners is null||winners.Length!=3
            ||winners.Any(w=>w is null)
            ||domestic.Any(d=>d is null||d.NationUid<=0||d.LeagueUid<0
                ||(d.Source==UefaDomesticResultSource.FrozenReputationFallback?d.CompletedSeason is not null:
                    d.CompletedSeason is null||d.CompletedSeason<1900||d.CompletedSeason>=season)
                ||!Enum.IsDefined(d.Source)||d.LeagueTable is null||d.EligibleSeniorUids is null
                ||d.LeagueUid==0&&d.LeagueTable.Length!=0&&d.Source is not (UefaDomesticResultSource.FrozenReputationFallback or UefaDomesticResultSource.FrozenInitialSource)
                ||d.LeagueTable.Length>128||d.LeagueTable.Any(t=>t<=0)||d.EligibleSeniorUids.Any(t=>t<=0)
                ||d.LeagueTable.Distinct().Count()!=d.LeagueTable.Length
                ||d.EligibleSeniorUids.Distinct().Count()!=d.EligibleSeniorUids.Length
                ||d.MainCupWinner is <=0||d.LeagueCupWinner is <=0)
            ||domestic.Select(d=>d.NationUid).Distinct().Count()!=domestic.Length
            ||coefficientTenths.Any(p=>p.Key<=0||p.Value<0))
            throw new InvalidDataException("Invalid frozen domestic results or coefficient units");
        var nominal=access.Nominal(ranking,includeEps);
        var countries=domestic.ToDictionary(d=>d.NationUid);
        if(nominal.Associations.Any(a=>a.Places.Length>0&&!countries.ContainsKey(a.NationUid)))
            throw new InvalidDataException("A participating association has no completed or frozen-fallback result");
        var none=new HashSet<int>();
        var preliminary=new Dictionary<int,(int Nation,UefaQualifyingKey Entry)>();
        foreach(var row in nominal.Associations) {
            if(row.Places.Length==0)continue;
            var d=countries[row.NationUid];var seats=access.OrderedSeats(row);
            var picked=UefaDomesticQualification.Select(d.LeagueTable,seats.Select(s=>s.Seat).ToArray(),
                d.EligibleSeniorUids.ToHashSet(),none,d.MainCupWinner,d.LeagueCupWinner);
            foreach(var pick in picked.Picks)
                if(!preliminary.TryAdd(pick.TeamUid,(row.NationUid,seats[pick.Seat].Seat.Entry)))
                    throw new InvalidDataException("A club belongs to two domestic association picks");
        }
        var holderAssociations=new Dictionary<int,int>();
        foreach(var winner in winners) {
            int[] nations=domestic.Where(d=>d.EligibleSeniorUids.Contains(winner.TeamUid)).Select(d=>d.NationUid).ToArray();
            if(nations.Length!=1)throw new InvalidDataException("Titleholder lacks one verified senior competition association");
            holderAssociations.Add(winner.TeamUid,nations[0]);
        }
        var augmented=UefaAccessList.WithTitleholders(nominal,season,winners,holderAssociations);
        var fixedResult=access.FixTotals(augmented);
        var contexts=winners.Select(w=> {
            var cup=w.CompetitionUid==1301394?UefaQualifyingCup.Champions:
                w.CompetitionUid==1301396?UefaQualifyingCup.Europa:UefaQualifyingCup.Conference;
            var natural=preliminary.TryGetValue(w.TeamUid,out var pick)?pick.Entry:null;
            bool via=natural is not null&&(cup==UefaQualifyingCup.Conference?
                natural.Cup==UefaQualifyingCup.Champions||natural.Cup==UefaQualifyingCup.Europa
                    &&natural.Round==UefaQualifyingRound.LeaguePhase:
                natural.Cup==UefaQualifyingCup.Champions&&natural.Round==UefaQualifyingRound.LeaguePhase);
            return new UefaRebalanceHolder(cup,w.TeamUid,holderAssociations[w.TeamUid],via);
        }).OrderBy(h=>h.Title).ToArray();

        (int Seed,UefaDomesticSeat Seat)[] Seats(UefaAssociationAccess row,UefaRebalanceHolder[] holders) {
            var seats=access.OrderedSeats(row);
            foreach(var holder in holders.Where(h=>h.NationUid==row.NationUid&&!h.ViaDomestic)) {
                var target=holder.Title==UefaQualifyingCup.Conference?UefaQualifyingCup.Europa:UefaQualifyingCup.Champions;
                int at=Array.FindIndex(seats,s=>s.Seat.ReservedTitleholderUid is null&&s.Seed==0&&s.Seat.Entry.Cup==target);
                if(at<0)throw new InvalidDataException("Guaranteed titleholder entry lost during association fix-up");
                seats[at]=(seats[at].Seed,seats[at].Seat with{ReservedTitleholderUid=holder.TeamUid});
            }
            return seats;
        }
        var rebalanced=UefaAccessRebalancer.Apply(fixedResult.Allocation,contexts,(adjusted,holders)=> {
            var simulated=new List<UefaAccessClubUnit>();
            foreach(var row in adjusted.Associations) {
                if(row.Places.Length==0)continue;
                if(!countries.TryGetValue(row.NationUid,out var d))throw new InvalidDataException("Adjusted association lacks results");
                var seats=Seats(row,holders);
                var selected=UefaDomesticQualification.SimulateForRebalancing(d.LeagueTable,seats.Select(s=>s.Seat).ToArray(),
                    d.EligibleSeniorUids.ToHashSet(),none,d.MainCupWinner,d.LeagueCupWinner);
                var picks=selected.Picks.ToDictionary(p=>p.Seat);
                for(int i=0;i<seats.Length;i++) {
                    if(seats[i].Seat.ReservedTitleholderUid.HasValue)continue;
                    int? uid=picks.TryGetValue(i,out var picked)?picked.TeamUid:null;
                    simulated.Add(new(row.NationUid,seats[i].Seat.Entry.Cup,seats[i].Seed,i,uid,
                        uid.HasValue&&coefficientTenths.TryGetValue(uid.Value,out long score)?score:null));
                }
            }
            return simulated.ToArray();
        });
        var entrants=new List<UefaSeatedEntrant>();var vacancies=new List<UefaAccessVacancy>();
        // Club-coefficient promotions select a specific club, not just a new
        // access unit for its country. Reseating the domestic cup winner first
        // would otherwise steal a non-cup winner's promoted phase place.
        var promotedUids=rebalanced.Moves.Where(m=>m.ToSeed.HasValue&&m.Rule is not (4 or 6 or 9)&&m.TeamUid.HasValue)
            .Select(m=>m.TeamUid!.Value).ToHashSet();
        foreach(var row in rebalanced.Allocation.Associations) {
            if(row.Places.Length==0)continue;
            var d=countries[row.NationUid];var seats=Seats(row,contexts);
            foreach(var promoted in rebalanced.CandidateSeats.Where(u=>u.NationUid==row.NationUid
                &&u.TeamUid.HasValue&&promotedUids.Contains(u.TeamUid.Value))) {
                int at=Array.FindIndex(seats,s=>s.Seed==promoted.Seed&&s.Seat.Entry.Cup==promoted.Cup
                    &&s.Seat.ReservedTitleholderUid is null&&s.Seat.ReservedPromotionUid is null);
                if(at<0)throw new InvalidDataException("Specific promoted club has no matching final access place");
                seats[at]=(seats[at].Seed,seats[at].Seat with{ReservedPromotionUid=promoted.TeamUid});
            }
            var selected=UefaDomesticQualification.Select(d.LeagueTable,seats.Select(s=>s.Seat).ToArray(),
                d.EligibleSeniorUids.ToHashSet(),none,d.MainCupWinner,d.LeagueCupWinner);
            foreach(var pick in selected.Picks)entrants.Add(new(UefaQualificationPlan.CompetitionUid(seats[pick.Seat].Seat.Entry.Cup),
                season,seats[pick.Seat].Seed,pick.TeamUid));
            foreach(int empty in selected.UnfilledSeats)
                vacancies.Add(new(row.NationUid,seats[empty].Seat.Entry.Cup,seats[empty].Seed,1));
        }
        if(entrants.Select(e=>e.TeamUid).Distinct().Count()!=entrants.Count)
            throw new InvalidDataException("Final European picks duplicate a club across cups or associations");
        vacancies.AddRange(rebalanced.Allocation.UnassignedPlaces.Select(p=>new UefaAccessVacancy(null,p.Cup,p.Seed,p.Count)));
        // Pool places remain explicit until the native eligible-club adapter
        // supplies a separately traced pool selection. No copied club or
        // low-reputation global fallback is silently inserted here.
        return new(season,rebalanced,entrants.ToArray(),vacancies.ToArray(),fixedResult.Overflow,contexts);
    }
}
