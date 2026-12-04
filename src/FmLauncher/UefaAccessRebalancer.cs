using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace FmLauncher;

// SOURCE objects only: not native pointers, final TEAM assignments or UI rows.
// CoefficientTenths has the reference mu_score units (truncated coefficient*10).
internal sealed record UefaAccessClubUnit(int NationUid,UefaQualifyingCup Cup,int Seed,
    int DomesticOrder,int? TeamUid,long? CoefficientTenths);
internal sealed record UefaRebalanceHolder(UefaQualifyingCup Title,int TeamUid,int NationUid,bool ViaDomestic) : UefaExtensibleState;
internal sealed record UefaAccessMove(int Rule,int NationUid,int? TeamUid,UefaQualifyingCup Cup,
    int FromSeed,int? ToSeed) : UefaExtensibleState;
internal sealed record UefaEntryWindowMismatch(UefaQualifyingCup Cup,int Seed,int Expected,int Actual);
internal sealed record UefaRebalancedAccess(UefaAccessAllocation Allocation,UefaAccessClubUnit[] CandidateSeats,
    UefaAccessMove[] Moves,UefaQualifyingShape Shape,UefaEntryWindowMismatch[] UnfilledWindows);

// OpenFM3b52c1a compseed.c: mu_best/mu_fill/mu_knock/moveups.
// The callback simulates verified domestic results AFTER held-unit release;
// non-via winners reserve their own guaranteed seats and are excluded from its
// returned candidate list, exactly as mu_build/mu_sim do. Final club seating
// must be run again on the adjusted country allocation (nation_pass), rather
// than treating this simulation as the definitive list of European entrants.
internal static class UefaAccessRebalancer
{
    private sealed class Unit
    {
        internal readonly UefaAccessClubUnit Source;
        internal int Seed;
        internal bool Active=true,CupPlace;
        internal Unit(UefaAccessClubUnit source){Source=source;Seed=source.Seed;}
    }
    private static readonly int[] Cp={4,5,6,7},Lp={1,2,3},El={0,1,2,3,4},Co={0,1,2,3};

    internal static UefaRebalancedAccess Apply(UefaAccessAllocation input,UefaRebalanceHolder[] holders,
        Func<UefaAccessAllocation,UefaRebalanceHolder[],UefaAccessClubUnit[]> simulateDomestic)
    {
        if(input is null||!input.TotalsFixed||input.Rebalanced||input.AddedTitleholders is null
            ||input.AddedTitleholders.Length!=3||holders is null||holders.Length!=3
            ||holders.Any(h=>h is null||!Enum.IsDefined(h.Title)||h.TeamUid<=0||h.NationUid<=0)
            ||!holders.Select(h=>(int)h.Title).Order().SequenceEqual(new[]{0,1,2})
            ||holders.Select(h=>h.TeamUid).Distinct().Count()!=3||simulateDomestic is null)
            throw new InvalidDataException("A fresh fixed allocation and all three verified titleholders are required");
        var rows=input.Associations;
        if(rows.Length is <1 or >64||rows.Select(r=>r.NationUid).Distinct().Count()!=rows.Length)
            throw new InvalidDataException("Ambiguous association rows for rebalancing");
        var byNation=rows.Select((r,i)=>(r,i)).ToDictionary(p=>p.r.NationUid);
        var counts=rows.SelectMany(r=>r.Places.Select(p=>(Key:(r.NationUid,p.Cup,p.Seed),p.Count)))
            .ToDictionary(p=>p.Key,p=>p.Count);
        var pool=input.UnassignedPlaces.ToDictionary(p=>(p.Cup,p.Seed),p=>p.Count);
        int Total(UefaQualifyingCup cup,int seed)=>counts.Where(p=>p.Key.Cup==cup&&p.Key.Seed==seed).Sum(p=>p.Value)
            +pool.GetValueOrDefault((cup,seed));
        var targets=Enumerable.Range(0,3).SelectMany(c=>Enumerable.Range(0,c==0?8:c==1?5:4)
            .Select(s=>(Key:((UefaQualifyingCup)c,s),Count:Total((UefaQualifyingCup)c,s))))
            .ToDictionary(p=>p.Key,p=>p.Count);
        void Change(int nation,UefaQualifyingCup cup,int seed,int delta) {
            _=UefaAccessList.Entry(cup,seed);
            var key=(nation,cup,seed);int value=counts.GetValueOrDefault(key)+delta;
            if(!byNation.ContainsKey(nation)||value is <0 or >64)
                throw new InvalidDataException("Vacancy consumes a missing association place");
            counts[key]=value;
        }
        UefaAccessAllocation Allocation(bool complete)=>input with {
            Associations=rows.Select(r=>r with{Places=counts.Where(p=>p.Key.NationUid==r.NationUid&&p.Value>0)
                .OrderBy(p=>p.Key.Cup).ThenBy(p=>p.Key.Seed)
                .Select(p=>new UefaAccessPlace(p.Key.Cup,p.Key.Seed,p.Value)).ToArray()}).ToArray(),
            EpsNationUids=input.EpsNationUids.ToArray(),UnassignedPlaces=input.UnassignedPlaces.ToArray(),
            AddedTitleholders=input.AddedTitleholders.ToArray(),Rebalanced=complete};
        var orderedHolders=holders.OrderBy(h=>h.Title).ToArray();
        foreach(var h in orderedHolders) {
            int uid=UefaQualificationPlan.CompetitionUid(h.Title);
            if(!input.AddedTitleholders.Any(w=>w.CompetitionUid==uid&&w.TeamUid==h.TeamUid)
                ||!byNation.ContainsKey(h.NationUid))
                throw new InvalidDataException("Titleholder identity differs from reserved access units");
            if(h.ViaDomestic)Change(h.NationUid,h.Title==UefaQualifyingCup.Conference?
                UefaQualifyingCup.Europa:UefaQualifyingCup.Champions,0,-1);
        }
        var supplied=simulateDomestic(Allocation(false),orderedHolders.ToArray());
        if(supplied is null||supplied.Length>512||supplied.Any(s=>s is null||!byNation.ContainsKey(s.NationUid)
            ||!Enum.IsDefined(s.Cup)||s.Seed<0||s.DomesticOrder is <0 or >=48
            ||s.TeamUid is <=0||s.CoefficientTenths is <0)
            ||supplied.Select(s=>(s.NationUid,s.DomesticOrder)).Distinct().Count()!=supplied.Length
            ||supplied.Where(s=>s.TeamUid.HasValue).Select(s=>s.TeamUid).Distinct().Count()!=supplied.Count(s=>s.TeamUid.HasValue))
            throw new InvalidDataException("Invalid domestic move-up simulation");
        foreach(var unit in supplied)_=UefaAccessList.Entry(unit.Cup,unit.Seed);
        var reserved=orderedHolders.Where(h=>!h.ViaDomestic).GroupBy(h=>(h.NationUid,
            Cup:h.Title==UefaQualifyingCup.Conference?UefaQualifyingCup.Europa:UefaQualifyingCup.Champions,Seed:0))
            .ToDictionary(g=>g.Key,g=>g.Count());
        var actual=supplied.GroupBy(s=>(s.NationUid,s.Cup,s.Seed)).ToDictionary(g=>g.Key,g=>g.Count());
        foreach(var key in counts.Keys.Concat(actual.Keys).Concat(reserved.Keys).Distinct())
            if(actual.GetValueOrDefault(key)!=counts.GetValueOrDefault(key)-reserved.GetValueOrDefault(key))
                throw new InvalidDataException("Simulated candidate seats do not match released/guaranteed units");
        var units=supplied.Select(s=>new Unit(s)).ToArray();
        foreach(int nation in byNation.Keys) {
            var own=units.Where(u=>u.Source.NationUid==nation).ToArray();
            var cup=own.Where(u=>u.Source.Cup==UefaQualifyingCup.Europa).OrderBy(u=>u.Source.DomesticOrder).FirstOrDefault()
                ??own.Where(u=>u.Source.Cup==UefaQualifyingCup.Conference).OrderBy(u=>u.Source.DomesticOrder).FirstOrDefault();
            if(cup is not null)cup.CupPlace=true;
        }
        var protectedUids=holders.Select(h=>h.TeamUid).ToHashSet();
        var moves=new List<UefaAccessMove>();
        bool Top(Unit u)=>!units.Any(x=>x.Active&&x.Source.NationUid==u.Source.NationUid&&x.Source.Cup==u.Source.Cup
            &&x.Seed!=0&&!x.CupPlace&&x.Source.DomesticOrder<u.Source.DomesticOrder);
        Unit? Best(UefaQualifyingCup cup,int low,int high,int rule,int selection) {
            var eligible=units.Where(u=>u.Active&&u.Source.Cup==cup&&u.Seed>=low&&u.Seed<=high
                &&(!u.Source.TeamUid.HasValue||!protectedUids.Contains(u.Source.TeamUid.Value))
                &&((selection&2)==0||Top(u))&&((selection&4)==0||u.CupPlace||Top(u))).ToArray();
            if((selection&1)!=0&&eligible.Any(u=>u.CupPlace))eligible=eligible.Where(u=>u.CupPlace).ToArray();
            bool coefficient=rule is not (4 or 6 or 9);
            return eligible.OrderByDescending(u=>coefficient&&u.Source.TeamUid.HasValue)
                .ThenByDescending(u=>coefficient&&u.Source.TeamUid.HasValue?u.Source.CoefficientTenths??0:0)
                .ThenByDescending(u=>byNation[u.Source.NationUid].r.Rank!=0)
                .ThenBy(u=>byNation[u.Source.NationUid].i).ThenBy(u=>u.Source.DomesticOrder).FirstOrDefault();
        }
        void Move(Unit unit,int to,int rule) {
            int from=unit.Seed;Change(unit.Source.NationUid,unit.Source.Cup,from,-1);
            Change(unit.Source.NationUid,unit.Source.Cup,to,1);unit.Seed=to;
            moves.Add(new(rule,unit.Source.NationUid,unit.Source.TeamUid,unit.Source.Cup,from,to));
        }
        UefaQualifyingShape Shape()=>new(Enumerable.Range(4,4).Sum(s=>Total(UefaQualifyingCup.Champions,s)),
            Enumerable.Range(1,3).Sum(s=>Total(UefaQualifyingCup.Champions,s)),
            Total(UefaQualifyingCup.Europa,3)+Total(UefaQualifyingCup.Europa,4),
            Total(UefaQualifyingCup.Conference,1)+Total(UefaQualifyingCup.Conference,2)+Total(UefaQualifyingCup.Conference,3));
        int Selection(UefaQualifyingCup cup,int rule,int to,bool first)=>rule==4||
            (rule is 5 or 8&&cup==UefaQualifyingCup.Europa&&(first||to==3))?1:0;
        int[] Path(UefaQualifyingCup cup,int seed)=>cup==UefaQualifyingCup.Champions?(seed>=4?Cp:Lp):
            cup==UefaQualifyingCup.Europa?El:Co;
        void Fill(UefaQualifyingCup cup,int[] path,int vacancy,int rule) {
            bool first=true;
            Unit? Previous(int at) {
                for(int q=at+1;q<path.Length;q++) {
                    var selected=Best(cup,path[q],path[q],rule==2?1:rule,Selection(cup,rule,path[at],first));
                    if(selected is not null)return selected;
                }
                return null;
            }
            if(cup==UefaQualifyingCup.Conference) {
                while(vacancy+1<path.Length) {
                    var selected=Previous(vacancy);if(selected is null)return;
                    int from=selected.Seed;Move(selected,path[vacancy],rule);first=false;
                    vacancy=Array.IndexOf(path,from);
                }
                return;
            }
            for(int i=0;i+1<path.Length;i++) {
                int want=targets[(cup,path[i])];
                if(i==path.Length-2) {
                    var shape=Shape();
                    want=cup==UefaQualifyingCup.Champions?(ReferenceEquals(path,Lp)?16-shape.LeaguePathClubs:
                        52-shape.ChampionsPathClubs):44-4*(shape.LeaguePathClubs-8)-shape.EuropaEarlyClubs;
                    if(want<0)throw new InvalidDataException("Negative titleholder refill target");
                }
                while(Total(cup,path[i])<want) {
                    var selected=Previous(i);if(selected is null)break;
                    Move(selected,path[i],rule);first=false;
                }
            }
        }
        var natural=new Unit?[3];var rules=new int[3];
        for(int k=0;k<3;k++) {
            var holder=orderedHolders[k];natural[k]=units.SingleOrDefault(u=>u.Source.TeamUid==holder.TeamUid);
            if(holder.ViaDomestic) {
                var own=natural[k];
                if(own is null||own.Source.NationUid!=holder.NationUid
                    ||k<2&&(own.Source.Cup!=UefaQualifyingCup.Champions||own.Seed!=0)
                    ||k==2&&own.Source.Cup!=UefaQualifyingCup.Champions
                        &&(own.Source.Cup!=UefaQualifyingCup.Europa||own.Seed!=0))
                    throw new InvalidDataException("Via-domestic titleholder has no verified equal-or-better natural place");
                rules[k]=k==0?1:k==1?2:5;
            } else if(natural[k] is Unit own) {
                var target=k==2?UefaQualifyingCup.Europa:UefaQualifyingCup.Champions;
                rules[k]=k==2&&own.Source.Cup==target?(own.Seed>0?8:0):
                    own.Source.Cup==UefaQualifyingCup.Champions&&target==UefaQualifyingCup.Champions?(own.Seed>0?3:0):
                    own.Source.Cup>target?4:0;
            }
        }
        foreach(int rule in new[]{1,2,3,5,8,4})for(int k=0;k<3;k++) {
            if(rules[k]!=rule)continue;
            if(rule is 3 or 4 or 8) {
                var unit=natural[k]!;var cup=unit.Source.Cup;int seed=unit.Seed;
                Change(unit.Source.NationUid,cup,seed,-1);unit.Active=false;
                moves.Add(new(rule,unit.Source.NationUid,unit.Source.TeamUid,cup,seed,null));
                int[] path=Path(cup,seed);Fill(cup,path,Array.IndexOf(path,seed),rule);
            } else {
                var cup=rule==5?UefaQualifyingCup.Europa:UefaQualifyingCup.Champions;
                var unit=Best(cup,rule==1?4:1,rule==5?4:7,rule,rule==2?2:rule==5?4:0);
                if(unit is null)continue;
                int seed=unit.Seed;Move(unit,0,rule);
                int[] path=Path(cup,seed);Fill(cup,path,Array.IndexOf(path,seed),rule);
            }
        }
        var finalShape=Shape();var plan=UefaQualificationPlan.Build(finalShape);
        int Fresh(UefaQualifyingCup cup,int seed)=>plan.Nodes.Single(n=>n.Key==UefaAccessList.Entry(cup,seed)).NewEntries;
        // Source mu_knock always runs, including when no holder vacated a seat.
        while(Total(UefaQualifyingCup.Europa,3)<Fresh(UefaQualifyingCup.Europa,3)) {
            var best=Best(UefaQualifyingCup.Europa,4,4,9,1);if(best is null)break;Move(best,3,9);
        }
        while(Total(UefaQualifyingCup.Conference,3)>Fresh(UefaQualifyingCup.Conference,3)) {
            var best=Best(UefaQualifyingCup.Conference,3,3,9,1);if(best is null)break;Move(best,2,9);
        }
        while(Total(UefaQualifyingCup.Conference,1)>Fresh(UefaQualifyingCup.Conference,1)) {
            var best=Best(UefaQualifyingCup.Conference,1,1,9,1);if(best is null)break;Move(best,2,9);
        }
        var mismatches=Enumerable.Range(0,3).SelectMany(c=>Enumerable.Range(0,c==0?8:c==1?5:4)
            .Select(s=>new UefaEntryWindowMismatch((UefaQualifyingCup)c,s,Fresh((UefaQualifyingCup)c,s),Total((UefaQualifyingCup)c,s))))
            .Where(m=>m.Expected!=m.Actual).ToArray();
        return new(Allocation(true),units.Where(u=>u.Active).Select(u=>u.Source with{Seed=u.Seed}).ToArray(),
            moves.ToArray(),finalShape,mismatches);
    }
}
