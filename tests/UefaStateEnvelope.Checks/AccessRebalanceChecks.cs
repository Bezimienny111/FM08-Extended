using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class UefaAccessRebalanceChecks
{
    internal static void Run(Action<bool,string> check,string text)
    {
        var access=UefaAccessList.Parse(text);
        var nations=Enumerable.Range(1,53).Select(i=>new UefaAssociationAccessInput(10000+i,1000000-i*1000,100-i)).ToArray();
        UefaAccessAllocation Allocation(UefaRebalanceHolder[] holders) {
            var winners=holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid)).ToArray();
            var augmented=UefaAccessList.WithTitleholders(access.Nominal(nations,true),2008,winners,
                holders.ToDictionary(h=>h.TeamUid,h=>h.NationUid));
            var fixedResult=access.FixTotals(augmented);
            check(fixedResult.Overflow.Length==0,"rebalance fixture has no silently removed access units");
            return fixedResult.Allocation;
        }
        UefaAccessClubUnit[] Simulate(UefaAccessAllocation adjusted,UefaRebalanceHolder[] holders,
            (UefaQualifyingCup Cup,int Seed)[] natural) {
            var units=new List<UefaAccessClubUnit>();
            foreach(var row in adjusted.Associations) {
                var reserved=holders.Where(h=>h.NationUid==row.NationUid&&!h.ViaDomestic)
                    .GroupBy(h=>h.Title==UefaQualifyingCup.Conference?UefaQualifyingCup.Europa:UefaQualifyingCup.Champions)
                    .ToDictionary(g=>g.Key,g=>g.Count());
                int order=0;
                foreach(var cup in new[]{UefaQualifyingCup.Champions,UefaQualifyingCup.Europa,UefaQualifyingCup.Conference})
                    foreach(int seed in cup==UefaQualifyingCup.Champions?new[]{0,4,5,6,7,1,2,3}:Enumerable.Range(0,cup==UefaQualifyingCup.Europa?5:4)) {
                        int count=row.Places.Where(p=>p.Cup==cup&&p.Seed==seed).Sum(p=>p.Count);
                        for(int i=0;i<count;i++,order++) {
                            if(seed==0&&reserved.GetValueOrDefault(cup)>0){reserved[cup]--;continue;}
                            units.Add(new(row.NationUid,cup,seed,order,row.NationUid*100+order,1000));
                        }
                    }
            }
            for(int k=0;k<holders.Length;k++) {
                var holder=holders[k];var wanted=natural[k];
                int at=units.FindIndex(u=>u.NationUid==holder.NationUid&&u.Cup==wanted.Cup&&u.Seed==wanted.Seed
                    &&!holders.Any(h=>h.TeamUid==u.TeamUid));
                if(at<0)throw new Exception("Fixture lacks holder natural seat "+holder.Title+" "+wanted);
                units[at]=units[at] with{TeamUid=holder.TeamUid};
            }
            return units.ToArray();
        }
        void Reject(Action action,string label) {
            bool failed=false;try{action();}catch(InvalidDataException){failed=true;}check(failed,label);
        }
        var via=new[]{new UefaRebalanceHolder(UefaQualifyingCup.Champions,90001,10001,true),
            new(UefaQualifyingCup.Europa,90002,10001,true),new(UefaQualifyingCup.Conference,90003,10002,true)};
        var input=Allocation(via);string before=JsonSerializer.Serialize(input);
        int cpPromoted=0,lpPromoted=0,blockedRunner=0;
        var viaResult=UefaAccessRebalancer.Apply(input,via,(adjusted,holders)=> {
            var units=Simulate(adjusted,holders,new[]{(UefaQualifyingCup.Champions,0),(UefaQualifyingCup.Champions,0),
                (UefaQualifyingCup.Europa,0)});
            for(int i=0;i<units.Length;i++) {
                if(units[i].NationUid==10040&&units[i].Cup==UefaQualifyingCup.Champions&&units[i].Seed==7) {
                    units[i]=units[i] with{CoefficientTenths=90000};cpPromoted=units[i].TeamUid!.Value;
                }
                if(units[i].NationUid==10010&&units[i].Cup==UefaQualifyingCup.Champions&&units[i].Seed==3) {
                    units[i]=units[i] with{CoefficientTenths=80000};lpPromoted=units[i].TeamUid!.Value;
                }
                if(units[i].NationUid==10011&&units[i].Cup==UefaQualifyingCup.Champions&&units[i].Seed==3) {
                    units[i]=units[i] with{CoefficientTenths=120000};blockedRunner=units[i].TeamUid!.Value;
                }
            }
            return units;
        });
        check(viaResult.Moves.Any(m=>m.Rule==1&&m.TeamUid==cpPromoted&&m.ToSeed==0),
            "redundant CL-holder place promotes highest-coefficient champion rather than highest-ranked association");
        check(viaResult.Moves.Any(m=>m.Rule==2&&m.TeamUid==lpPromoted&&m.ToSeed==0)
            &&!viaResult.Moves.Any(m=>m.Rule==2&&m.TeamUid==blockedRunner&&m.ToSeed==0),
            "EL-holder vacancy accepts highest domestic non-phase club; a runner-up behind qualifying champion is excluded");
        check(viaResult.Moves.Any(m=>m.Rule==5&&m.Cup==UefaQualifyingCup.Europa&&m.ToSeed==0),
            "Conference holder already in direct EL releases an EL league-phase place");
        check(viaResult.UnfilledWindows.Length==0,"via-holder cascades leave every qualifying entry window balanced");
        check(viaResult.Allocation.Rebalanced&&before==JsonSerializer.Serialize(input),
            "rebalancing publishes new allocation without changing fixed input or held source counts");
        check(viaResult.CandidateSeats.Where(s=>s.TeamUid.HasValue).Select(s=>s.TeamUid).Distinct().Count()
            ==viaResult.CandidateSeats.Count(s=>s.TeamUid.HasValue),"move-ups neither create nor duplicate a club");
        check(!viaResult.Moves.Any(m=>m.TeamUid.HasValue&&via.Any(h=>h.TeamUid==m.TeamUid)),
            "all European titleholders protected from incidental promotion selection");
        var nonVia=new[]{new UefaRebalanceHolder(UefaQualifyingCup.Champions,91001,10011,false),
            new(UefaQualifyingCup.Europa,91002,10025,false),new(UefaQualifyingCup.Conference,91003,10008,false)};
        var weaker=UefaAccessRebalancer.Apply(Allocation(nonVia),nonVia,(a,h)=>Simulate(a,h,
            new[]{(UefaQualifyingCup.Champions,4),(UefaQualifyingCup.Europa,4),(UefaQualifyingCup.Conference,2)}));
        check(weaker.Moves.Any(m=>m.Rule==3&&m.TeamUid==91001&&m.ToSeed is null),
            "CL holder vacates its own qualifying berth when guaranteed direct phase access applies");
        check(weaker.Moves.Any(m=>m.Rule==4&&m.TeamUid==91002&&m.ToSeed is null)
            &&weaker.Moves.Any(m=>m.Rule==4&&m.TeamUid==91003&&m.ToSeed is null),
            "holders vacate earned weaker-cup places without counting the same club twice");
        check(weaker.UnfilledWindows.Length==0,"CL-qualifying and lower-cup holder vacancies cascade into balanced round sizes");
        Reject(()=>UefaAccessRebalancer.Apply(viaResult.Allocation,via,(a,h)=>Array.Empty<UefaAccessClubUnit>()),
            "same allocation cannot release titleholder units twice");
        Reject(()=>UefaAccessRebalancer.Apply(input,via,(a,h)=>Simulate(a,h,
            new[]{(UefaQualifyingCup.Champions,0),(UefaQualifyingCup.Champions,0),(UefaQualifyingCup.Europa,0)})[..^1]),
            "missing simulated domestic seat refuses before publishing adjusted allocation");
    }
}
