using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using FmLauncher;

internal static class UefaQualificationChecks
{
    internal static void Run(Action<bool,string> check,string referenceText)
    {
        void Reject(Action action,string name) {
            bool rejected=false;
            try { action(); } catch(InvalidDataException) { rejected=true; }
            check(rejected,name);
        }
        // These are SOURCE fixtures, not a selected FM08 access policy. The
        // FM08 association allocator must supply post-titleholder-rebalance sizes.
        foreach(var shape in new[]{new UefaQualifyingShape(42,10,24,106),new(43,11,24,106),new(44,10,24,106)}) {
            var plan=UefaQualificationPlan.Build(shape);
            var pending=plan.Nodes.ToDictionary(n=>n.Key);
            int nextUid=1;
            var entries=plan.Nodes.ToDictionary(n=>n.Key,n=>Enumerable.Range(nextUid,n.NewEntries).ToList());
            // Supply UNIQUE synthetic direct entrants across every round.
            foreach(var node in plan.Nodes) {
                entries[node.Key]=Enumerable.Range(nextUid,node.NewEntries).ToList(); nextUid+=node.NewEntries;
            }
            int[] draw=Enumerable.Range(0,plan.ExtraConferenceQ3Losers).Reverse().ToArray();
            var eliminated=new HashSet<int>(); int processed=0;
            while(pending.Values.Any(n=>n.Key.Round!=UefaQualifyingRound.LeaguePhase)) {
                var ready=pending.Values.Where(n=>n.Key.Round!=UefaQualifyingRound.LeaguePhase
                    &&!plan.Feeds.Any(f=>f.Target==n.Key&&pending.ContainsKey(f.Source))).ToArray();
                check(ready.Length>0,"qualifying dependency graph advances "+shape);
                foreach(var node in ready) {
                    int[] field=entries[node.Key].ToArray();
                    check(field.Length==node.Teams&&field.Distinct().Count()==node.Teams,"native round seats balanced "+node.Key);
                    // Alternate upset/favourite outcomes. Input order shuffled;
                    // frozen tie IDs, not enumeration order, select extra byes.
                    var outcomes=Enumerable.Range(0,field.Length/2).Select(t=>
                        new UefaQualifyingTieOutcome(t,field[2*t],field[2*t+1],field[2*t+(t%2)])).Reverse().ToArray();
                    var resolved=plan.Resolve(node.Key,field,outcomes,draw);
                    foreach(var delivered in resolved.Deliveries)entries[delivered.Target].Add(delivered.TeamUid);
                    foreach(int uid in resolved.EliminatedTeamUids)
                        check(eliminated.Add(uid),"club eliminated only once "+uid);
                    pending.Remove(node.Key); processed++;
                }
            }
            int[] phase=entries.Where(p=>p.Key.Round==UefaQualifyingRound.LeaguePhase).SelectMany(p=>p.Value).ToArray();
            check(processed==19&&pending.Count==3,"all19 qualifying rounds completed "+shape);
            check(pending.Values.All(n=>entries[n.Key].Count==36),"all three league phases contain36 "+shape);
            check(phase.Length==108&&phase.Distinct().Count()==108,"no cross-cup duplicate qualifier "+shape);
            check(!phase.Any(eliminated.Contains)&&eliminated.Count+phase.Length==plan.TotalInitialClubs,
                "every initial club reaches a phase or explicit elimination "+shape);
            check(plan.TotalInitialClubs==shape.ChampionsPathClubs+shape.LeaguePathClubs
                +shape.EuropaEarlyClubs+shape.ConferenceEarlyClubs+55,"all direct-entry windows counted "+shape);
            check(Enumerable.Range(0,shape.ChampionsPathClubs-28).Count(t=>
                plan.ConferenceTargetForClQ1Loser(t,draw).Round==UefaQualifyingRound.Q3)==16-(shape.ChampionsPathClubs-28),
                "frozen extra draw routes the exact number of byes "+shape);
        }
        var baseline=UefaQualificationPlan.Build(new(42,10,24,106));
        var q1=new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Champions,UefaQualifyingRound.Q1);
        int[] entrants=Enumerable.Range(100,28).ToArray();
        var ties=Enumerable.Range(0,14).Select(t=>new UefaQualifyingTieOutcome(t,100+2*t,101+2*t,100+2*t)).ToArray();
        var reversed=baseline.Resolve(q1,entrants,ties.Reverse().ToArray(),new[]{1,12});
        check(reversed.Deliveries.Count(d=>d.Target.Round==UefaQualifyingRound.Q3)==2
            &&reversed.Deliveries.Any(d=>d.Target.Round==UefaQualifyingRound.Q3&&d.TeamUid==103)
            &&reversed.Deliveries.Any(d=>d.Target.Round==UefaQualifyingRound.Q3&&d.TeamUid==125),
            "CL Q1 losing clubs follow frozen tie IDs rather than coefficient/order");
        Reject(()=>baseline.Resolve(q1,entrants,ties[..13],new[]{1,12}),"incomplete qualifying round refused");
        Reject(()=>baseline.Resolve(q1,entrants,ties.Select((t,i)=>i==0?t with {Winner=9999}:t).ToArray(),new[]{1,12}),
            "foreign qualifying winner refused");
        Reject(()=>baseline.Resolve(q1,entrants,ties.Select((t,i)=>i==1?t with {Tie=0}:t).ToArray(),new[]{1,12}),
            "duplicate qualifying tie refused");
        Reject(()=>baseline.Resolve(q1,entrants,ties.Select((t,i)=>i==1?t with {TeamA=100,Winner=100}:t).ToArray(),new[]{1,12}),
            "duplicate entrant across qualifying ties refused");
        Reject(()=>baseline.Resolve(q1,entrants.Select((t,i)=>i==0?999:t).ToArray(),ties,new[]{1,12}),
            "tie club outside verified entrants refused");
        Reject(()=>baseline.Resolve(q1,entrants,ties,new[]{1,1}),"duplicate extra-draw tie refused");
        Reject(()=>baseline.Resolve(q1,entrants,ties,new[]{1,14}),"out-of-range extra-draw tie refused");
        Reject(()=>baseline.Resolve(q1,entrants,ties,Array.Empty<int>()),"missing extra draw refused");
        Reject(()=>UefaQualificationPlan.Build(new(42,10,0,106)),"negative round shape refused");
        Reject(()=>UefaQualificationPlan.Build(new(42,10,24,999)),"unsupported round shape refused");
        Reject(()=>UefaQualificationPlan.Build(new(45,10,24,106)),"unsupported CL extra-draw shape refused");
        check(UefaQualificationPlan.CompetitionUid(UefaQualifyingCup.Conference)==99000001,
            "Conference identity retained instead of FM07 UID");
        UefaQualifyingKey Phase(UefaQualifyingCup cup)=>new(cup,UefaQualifyingPath.Main,UefaQualifyingRound.LeaguePhase);
        var domesticSeats=new[]{new UefaDomesticSeat(Phase(UefaQualifyingCup.Champions)),
            new(Phase(UefaQualifyingCup.Champions)),new(Phase(UefaQualifyingCup.Europa)),
            new(Phase(UefaQualifyingCup.Europa)),new(Phase(UefaQualifyingCup.Conference))};
        int[] table={11,12,13,14,15,16};
        var eligible=table.Append(99).ToHashSet(); var none=new HashSet<int>();
        UefaDomesticSelection Pick(int? cup,int? leagueCup,IReadOnlySet<int>? used=null,UefaDomesticSeat[]? seats=null)=>
            UefaDomesticQualification.Select(table,seats??domesticSeats,eligible,used??none,cup,leagueCup);
        check(Pick(15,16).Picks.Select(p=>p.TeamUid).SequenceEqual(new[]{11,12,15,13,16}),
            "domestic cup winner gets best EL place; league cup last; other places by league");
        check(Pick(11,null).Picks.Select(p=>p.TeamUid).SequenceEqual(new[]{11,12,13,14,15}),
            "cup winner already in CL passes vacated EL place down league table");
        check(Pick(99,null).Picks.Select(p=>p.TeamUid).SequenceEqual(new[]{11,12,99,13,14}),
            "eligible lower-division cup winner qualifies without appearing in top-league table");
        check(Pick(15,15).Picks.Select(p=>p.TeamUid).SequenceEqual(new[]{11,12,15,13,14}),
            "same main and league cup winner receives only one place");
        check(Pick(15,null,new HashSet<int>{11}).Picks.Select(p=>p.TeamUid).SequenceEqual(new[]{12,13,15,14,16}),
            "already qualified club is skipped without using its place twice");
        var withHolder=domesticSeats.ToArray();withHolder[0]=withHolder[0] with{ReservedTitleholderUid=16};
        check(Pick(null,null,seats:withHolder).Picks.Select(p=>p.TeamUid).SequenceEqual(new[]{16,11,12,13,14}),
            "preallocated titleholder stays reserved before league and cup picks");
        var conferenceSeats=new[]{new UefaDomesticSeat(Phase(UefaQualifyingCup.Conference)),new(Phase(UefaQualifyingCup.Conference))};
        check(Pick(15,null,seats:conferenceSeats).Picks.Select(p=>p.TeamUid).SequenceEqual(new[]{15,11}),
            "cup winner takes Conference place when access list has no EL berth");
        var shortField=UefaDomesticQualification.Select(new[]{11,12},domesticSeats,new HashSet<int>{11,12},none,null,null);
        check(shortField.Picks.Length==2&&shortField.UnfilledSeats.SequenceEqual(new[]{2,3,4}),
            "missing eligible domestic clubs become explicit vacancies rather than duplicates");
        check(UefaDomesticQualification.Select(table,domesticSeats,new HashSet<int>{11,12,13,14,15},none,99,null)
            .Picks.All(p=>p.TeamUid!=99),"ineligible or reserve cup winner cannot qualify");
        Reject(()=>UefaDomesticQualification.Select(new[]{11,11},domesticSeats,eligible,none,null,null),
            "duplicate club in completed domestic table refused");
        Reject(()=>Pick(null,null,new HashSet<int>{16},withHolder),"reserved titleholder duplicated in global allocation refused");
        Reject(()=>Pick(null,null,seats:domesticSeats.Reverse().ToArray()),"reversed domestic competition priorities refused");
        var emptyBook=new UefaSeedingBook(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),
            Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>());
        int randomCalls=0;
        var fallback=UefaDomesticQualification.GetOrCreateFallback(emptyBook,771,2008,32,
            new[]{(11,1000),(12,1000),(13,1000)},upper=>{check(upper==31,"fallback uses native31-way random draw");return randomCalls++==0?0:30;});
        check(fallback.Table.Rows.Select(r=>r.TeamUid).SequenceEqual(new[]{12,13,11})
            &&fallback.Table.Rows.Select(r=>r.FactorPercent).SequenceEqual(new[]{115,115,85}),
            "fallback applies85..115 percent and preserves native order at tied scores");
        var repeated=UefaDomesticQualification.GetOrCreateFallback(fallback.Book,771,2008,32,
            new[]{(99,10000)},_=>throw new Exception("same season must not reroll"));
        check(ReferenceEquals(repeated.Table,fallback.Table)&&randomCalls==3,
            "same country and season returns frozen fallback even if current reputations changed");
        var nextFallback=UefaDomesticQualification.GetOrCreateFallback(fallback.Book,771,2009,32,
            new[]{(11,1000)},_=>15);
        check(nextFallback.Book.DomesticFallbacks!.Length==2&&fallback.Book.DomesticFallbacks!.Length==1,
            "next season appends fallback without changing prior season");
        Reject(()=>UefaDomesticQualification.GetOrCreateFallback(fallback.Book,771,2008,33,new[]{(11,1000)},_=>15),
            "same-season fallback cannot silently change league identity");
        Reject(()=>UefaDomesticQualification.GetOrCreateFallback(emptyBook,771,2008,32,new[]{(11,1000),(11,2000)},_=>15),
            "duplicate fallback candidates refused");
        Reject(()=>UefaDomesticQualification.GetOrCreateFallback(emptyBook,771,2008,32,new[]{(11,1000)},_=>31),
            "out-of-range fallback RNG refused");

        var access=UefaAccessList.Parse(referenceText);
        var nations=Enumerable.Range(1,53).Select(i=>new UefaAssociationAccessInput(10000+i,1000000-i*1000,i*100)).ToArray();
        var nominal=access.Nominal(nations,false);
        int At(UefaAssociationAccess row,UefaQualifyingCup cup,int seed)=>row.Places
            .Where(p=>p.Cup==cup&&p.Seed==seed).Sum(p=>p.Count);
        check(At(nominal.Associations[0],UefaQualifyingCup.Champions,0)==4
            &&At(nominal.Associations[0],UefaQualifyingCup.Europa,0)==2
            &&At(nominal.Associations[0],UefaQualifyingCup.Conference,0)==1,
            "reference top-four access band gives4CL/2EL/1Conference in their own entry rounds");
        check(At(nominal.Associations[4],UefaQualifyingCup.Champions,0)==3
            &&At(nominal.Associations[4],UefaQualifyingCup.Champions,2)==1,
            "fifth association has3direct CL and1league-path Q3 entrant");
        check(At(nominal.Associations[10],UefaQualifyingCup.Champions,4)==1
            &&At(nominal.Associations[10],UefaQualifyingCup.Champions,3)==1,
            "association11 receives separate champions-playoff and league-Q2 slots");
        var domestic=access.DomesticSeats(nominal.Associations[10]);
        check(domestic[0].Entry==new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Champions,UefaQualifyingRound.Playoff)
            &&domestic[1].Entry==new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.League,UefaQualifyingRound.Q2),
            "source domestic order seats champion before league-path runner-up despite seed numbers");
        var russian=nations.ToArray();russian[1]=russian[1] with{NationUid=791};
        check(access.Nominal(russian,false).Associations[1].Rank==2
            &&At(access.Nominal(russian,false).Associations[1],UefaQualifyingCup.Champions,0)==4,
            "approved Russia policy ignores reference's no-rank and empty-row exclusions");
        var withLiechtenstein=nations.Append(new UefaAssociationAccessInput(778,0,0)).ToArray();
        var liechtenstein=access.Nominal(withLiechtenstein,false).Associations[^1];
        check(liechtenstein.Rank==0&&liechtenstein.Places.Length==1
            &&At(liechtenstein,UefaQualifyingCup.Conference,3)==1,
            "Liechtenstein no-rank exception retains its own Conference cup place");
        var epsAllocation=access.Nominal(nations,true);
        check(epsAllocation.EpsNationUids.SequenceEqual(new[]{10053,10052})
            &&At(epsAllocation.Associations[^1],UefaQualifyingCup.Champions,0)==1,
            "EPS uses previous-season performance rather than five-season rank");
        var equal=nations.Select(n=>n with{PreviousSeasonMilli=1}).ToArray();
        check(access.Nominal(equal,true).EpsNationUids.SequenceEqual(new[]{10001,10002}),
            "equal EPS scores retain frozen association order");
        var holders=new[]{new UefaTitleholder(1301394,2007,80001),new(1301396,2007,80002),new(99000001,2007,80003)};
        var holderAssociations=new Dictionary<int,int>{{80001,10001},{80002,10001},{80003,10001}};
        var withHolders=UefaAccessList.WithTitleholders(epsAllocation,2008,holders,holderAssociations);
        check(At(withHolders.Associations[0],UefaQualifyingCup.Champions,0)==6
            &&At(withHolders.Associations[0],UefaQualifyingCup.Europa,0)==3
            &&At(epsAllocation.Associations[0],UefaQualifyingCup.Champions,0)==4,
            "previous CL and EL winners add CL units; Conference winner EL unit; original allocation immutable");
        check(ReferenceEquals(UefaAccessList.WithTitleholders(withHolders,2008,holders.Reverse().ToArray(),holderAssociations),withHolders),
            "retrying titleholder reservation cannot add the same three units twice");
        Reject(()=>UefaAccessList.WithTitleholders(epsAllocation,2009,holders,holderAssociations),
            "stale European titleholders cannot reserve next-season places");
        Reject(()=>UefaAccessList.WithTitleholders(epsAllocation,2008,holders,new Dictionary<int,int>()),
            "missing titleholder association cannot be guessed from club name or nation");
        var beforeFix=withHolders.Associations;
        var fixedAccess=access.FixTotals(withHolders);
        int[][] expectedTotals={new[]{29,0,5,6,4,0,9,30,0},new[]{13,5,3,8,16},new[]{5,2,48,56}};
        check(Enumerable.Range(0,3).All((int c)=>Enumerable.Range(0,expectedTotals[c].Length).All((int s)=>
            fixedAccess.Allocation.Associations.Sum((UefaAssociationAccess a)=>At(a,(UefaQualifyingCup)c,s))
            +fixedAccess.Allocation.UnassignedPlaces.Where((UefaAccessPlace p)=>(int)p.Cup==c&&p.Seed==s).Sum((UefaAccessPlace p)=>p.Count)==expectedTotals[c][s])),
            "reference fix-up retains exact seed targets with explicit pool vacancies");
        var small=access.FixTotals(access.Nominal(nations[..2],false));
        check(small.Allocation.UnassignedPlaces.Sum(p=>p.Count)>0
            &&small.Allocation.Associations.Sum(a=>a.Places.Sum(p=>p.Count))==14,
            "short association list preserves existing units and reports vacancies instead of inventing clubs");
        var overflowing=beforeFix.ToArray();overflowing[0]=overflowing[0] with{
            Places=UefaAccessList.Add(overflowing[0].Places,UefaQualifyingCup.Conference,3,40)};
        check(access.FixTotals(epsAllocation with{Associations=overflowing}).Overflow.Any(p=>p.Cup==UefaQualifyingCup.Conference&&p.Count>0),
            "excess association units are reported rather than silently discarded");
        Reject(()=>access.Nominal(nations.Reverse().ToArray(),true),"unsorted association ranking refused");
        Reject(()=>access.Nominal(nations.Append(nations[0]).ToArray(),false),"duplicate federation refused");
        Reject(()=>UefaAccessList.Parse(referenceText.Replace("ranks 1-4 CLG=4","ranks 1-5 CLG=4",StringComparison.Ordinal)),
            "overlapping imported access bands refused");
        Reject(()=>UefaAccessList.Entry(UefaQualifyingCup.Champions,8),"unsupported CL preliminary stage never guessed");
        Reject(()=>access.FixTotals(fixedAccess.Allocation),"already fixed association allocation cannot be clipped a second time");
        check(UefaAccessList.TitleholderRule(UefaQualifyingCup.Champions,Phase(UefaQualifyingCup.Champions))==1
            &&UefaAccessList.TitleholderRule(UefaQualifyingCup.Europa,Phase(UefaQualifyingCup.Champions))==2
            &&UefaAccessList.TitleholderRule(UefaQualifyingCup.Champions,q1)==3,
            "CL and EL holders distinguish redundant direct berth from vacated CL qualifying berth");
        check(UefaAccessList.TitleholderRule(UefaQualifyingCup.Conference,Phase(UefaQualifyingCup.Champions))==5
            &&UefaAccessList.TitleholderRule(UefaQualifyingCup.Conference,Phase(UefaQualifyingCup.Europa))==5
            &&UefaAccessList.TitleholderRule(UefaQualifyingCup.Conference,UefaAccessList.Entry(UefaQualifyingCup.Europa,3))==8,
            "Conference holder retains earned CL place or upgrades own EL qualifying place under separate vacancy rules");
        check(UefaAccessList.TitleholderRule(UefaQualifyingCup.Europa,Phase(UefaQualifyingCup.Conference))==4
            &&UefaAccessList.TitleholderRule(UefaQualifyingCup.Conference,null)==0,
            "holder with weaker domestic berth vacates it; unqualified holder takes own guaranteed place");
        int[] conferenceField=Enumerable.Range(201,36).ToArray();
        var replacementEligible=conferenceField.Concat(new[]{301,302,303}).ToHashSet();
        var replacementRanks=new UefaFrozenTable(Guid.Parse("ca7b9ab6-ef2a-4aa5-9352-117001723391"),
            UefaRankingPurpose.Draw,UefaRankingEntity.Club,2008,2003,2007,
            new[]{new UefaRankingRow(1,302,50000),new(2,303,40000),new(3,301,30000)});
        var noVacancy=UefaQualificationPlan.FillConferenceVacancies(2008,conferenceField,new[]{301,302,303},
            replacementRanks,replacementEligible,none);
        check(noVacancy.Entrants.SequenceEqual(conferenceField)&&noVacancy.Replacements.Length==0,
            "full36 Conference field receives no Gibraltar wildcard or displaced winner");
        var fill=UefaQualificationPlan.FillConferenceVacancies(2008,conferenceField[..35],new[]{301,302,303},
            replacementRanks,replacementEligible,none);
        check(fill.Replacements.SequenceEqual(new[]{302})&&fill.Entrants.Length==36&&fill.UnfilledPlaces==0,
            "only real vacant Conference place takes highest frozen-coefficient final loser");
        var skipOtherCup=UefaQualificationPlan.FillConferenceVacancies(2008,conferenceField[..35],new[]{301,302,303},
            replacementRanks,replacementEligible,new HashSet<int>{302});
        check(skipOtherCup.Replacements.SequenceEqual(new[]{303}),"replacement cannot duplicate another cup's entrant");
        var noneLeft=UefaQualificationPlan.FillConferenceVacancies(2008,conferenceField[..35],Array.Empty<int>(),
            replacementRanks,replacementEligible,none);
        check(noneLeft.Entrants.Length==35&&noneLeft.UnfilledPlaces==1,
            "missing final loser remains an explicit vacancy without invented team");
        Reject(()=>UefaQualificationPlan.FillConferenceVacancies(2008,conferenceField[..35],new[]{301,301},
            replacementRanks,replacementEligible,none),"duplicate verified loser refuses vacancy fill");
        Reject(()=>UefaQualificationPlan.FillConferenceVacancies(2008,conferenceField[..35],new[]{301,302},
            replacementRanks with{CalculationSeason=2007},replacementEligible,none),"stale coefficient season refuses vacancy fill");
    }
}
