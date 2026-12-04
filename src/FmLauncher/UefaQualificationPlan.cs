using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace FmLauncher;

// Semantic round identities, NOT FM08 native stage indexes. The prototype's
// native stage0 remains the league phase until a qualified-stage host replaces it.
internal enum UefaQualifyingCup { Champions, Europa, Conference }
internal enum UefaQualifyingPath { Champions, League, Main }
internal enum UefaQualifyingRound { Q1, Q2, Q3, Playoff, LeaguePhase }
internal sealed record UefaQualifyingKey(UefaQualifyingCup Cup, UefaQualifyingPath Path,
    UefaQualifyingRound Round);
internal sealed record UefaQualifyingNode(UefaQualifyingKey Key, int Teams, int NewEntries);
internal sealed record UefaQualifyingFeed(UefaQualifyingKey Source, bool TakeLoser,
    UefaQualifyingKey Target, int Teams);
internal sealed record UefaQualifyingShape(int ChampionsPathClubs, int LeaguePathClubs,
    int EuropaEarlyClubs, int ConferenceEarlyClubs) : UefaExtensibleState;
internal sealed record UefaQualifyingTieOutcome(int Tie, int TeamA, int TeamB, int Winner) : UefaExtensibleState;
internal sealed record UefaQualifyingDelivery(UefaQualifyingKey Target, int TeamUid);
internal sealed record UefaQualifyingResolution(UefaQualifyingDelivery[] Deliveries, int[] EliminatedTeamUids);
internal sealed record UefaConferenceVacancyFill(int[] Entrants,int[] Replacements,int UnfilledPlaces);

// Source port: OpenFM2007 3b52c1a, compseed_shape_table and docs/ops/uefa_access.md.
// This is the post-rebalancing shape, not an association allocator or draw.
// NewEntries EXCLUDES transfers from another path/cup. Every source outcome
// must be routed exactly once or explicitly eliminated. No guessed club UIDs.
internal sealed class UefaQualificationPlan
{
    internal const int ConferenceUid = 99000001;
    internal const string RulesVersion = "OPENFM_NO_PRELIM_SHAPE_V1";
    internal IReadOnlyList<UefaQualifyingNode> Nodes { get; }
    internal IReadOnlyList<UefaQualifyingFeed> Feeds { get; }
    internal int ExtraConferenceQ3Losers { get; }
    internal int TotalInitialClubs => Nodes.Sum(n => n.NewEntries);

    private UefaQualificationPlan(UefaQualifyingNode[] nodes, UefaQualifyingFeed[] feeds, int extra)
    { Nodes = Array.AsReadOnly(nodes); Feeds = Array.AsReadOnly(feeds); ExtraConferenceQ3Losers = extra; Validate(); }

    internal static int CompetitionUid(UefaQualifyingCup cup) => cup switch {
        UefaQualifyingCup.Champions => 1301394,
        UefaQualifyingCup.Europa => 1301396,
        UefaQualifyingCup.Conference => ConferenceUid,
        _ => throw new InvalidDataException("Unknown UEFA competition")
    };

    // User clarification18Nov: no automatic35+1 wildcard. Only an ACTUAL
    // vacant Conference phase place may go to a verified final-round loser,
    // by the season's frozen UEFA club order. Never evict a qualified winner,
    // reroll a coefficient tie, borrow another cup's club or create club37.
    internal static UefaConferenceVacancyFill FillConferenceVacancies(int season,int[] actualPhaseEntrants,
        int[] verifiedFinalRoundLosers,UefaFrozenTable frozenClubOrder,
        IReadOnlySet<int> eligibleSeniorUids,IReadOnlySet<int> qualifiedInOtherCups)
    {
        if(season is <1900 or >2200||actualPhaseEntrants is null||actualPhaseEntrants.Length>36
            ||actualPhaseEntrants.Any(t=>t<=0||!eligibleSeniorUids.Contains(t)||qualifiedInOtherCups.Contains(t))
            ||actualPhaseEntrants.Distinct().Count()!=actualPhaseEntrants.Length)
            throw new InvalidDataException("Invalid actual Conference field");
        if(actualPhaseEntrants.Length==36)return new(actualPhaseEntrants.ToArray(),Array.Empty<int>(),0);
        if(verifiedFinalRoundLosers is null||verifiedFinalRoundLosers.Any(t=>t<=0)
            ||verifiedFinalRoundLosers.Distinct().Count()!=verifiedFinalRoundLosers.Length
            ||verifiedFinalRoundLosers.Any(actualPhaseEntrants.Contains)
            ||frozenClubOrder is null||frozenClubOrder.Entity!=UefaRankingEntity.Club
            ||frozenClubOrder.Purpose!=UefaRankingPurpose.Draw||frozenClubOrder.CalculationSeason!=season
            ||frozenClubOrder.Rows is null||frozenClubOrder.Rows.Any(r=>r is null||r.EntityUid<=0||r.CoefficientMilli<0)
            ||!frozenClubOrder.Rows.Select(r=>r.Rank).SequenceEqual(Enumerable.Range(1,frozenClubOrder.Rows.Length))
            ||frozenClubOrder.Rows.Select(r=>r.EntityUid).Distinct().Count()!=frozenClubOrder.Rows.Length
            ||frozenClubOrder.Rows.Zip(frozenClubOrder.Rows.Skip(1)).Any(p=>p.First.CoefficientMilli<p.Second.CoefficientMilli))
            throw new InvalidDataException("Unverified Conference losers or frozen coefficient order");
        var losers=verifiedFinalRoundLosers.Where(t=>eligibleSeniorUids.Contains(t)&&!qualifiedInOtherCups.Contains(t)).ToHashSet();
        if(losers.Any(t=>!frozenClubOrder.Rows.Any(r=>r.EntityUid==t)))
            throw new InvalidDataException("Conference replacement coefficient missing from frozen order");
        int[] replacements=frozenClubOrder.Rows.Where(r=>losers.Contains(r.EntityUid))
            .Take(36-actualPhaseEntrants.Length).Select(r=>r.EntityUid).ToArray();
        int[] entrants=actualPhaseEntrants.Concat(replacements).ToArray();
        return new(entrants,replacements,36-entrants.Length);
    }

    internal static UefaQualificationPlan Build(UefaQualifyingShape shape)
    {
        // Bounds before arithmetic; unsupported shapes fail rather than resizing
        // another round, dropping clubs, or silently assigning a default field.
        int n=shape.ChampionsPathClubs, m=shape.LeaguePathClubs;
        int k=shape.EuropaEarlyClubs, j=shape.ConferenceEarlyClubs;
        if (n is < 36 or > 44 || m is < 8 or > 16 || k is < 0 or > 256 || j is < 0 or > 512)
            throw new InvalidDataException("UEFA qualifying shape outside supported no-preliminary range");
        int l=m-8, c=n-28, e1=k-22+2*l, q2n=164+4*l-2*e1-j;
        var nodes=new List<UefaQualifyingNode>(); var feeds=new List<UefaQualifyingFeed>();
        UefaQualifyingKey Cl(UefaQualifyingPath p,UefaQualifyingRound r)=>new(UefaQualifyingCup.Champions,p,r);
        UefaQualifyingKey El(UefaQualifyingPath p,UefaQualifyingRound r)=>new(UefaQualifyingCup.Europa,p,r);
        UefaQualifyingKey Co(UefaQualifyingPath p,UefaQualifyingRound r)=>new(UefaQualifyingCup.Conference,p,r);
        const UefaQualifyingPath cp=UefaQualifyingPath.Champions, lp=UefaQualifyingPath.League, main=UefaQualifyingPath.Main;
        const UefaQualifyingRound q1=UefaQualifyingRound.Q1,q2=UefaQualifyingRound.Q2,q3=UefaQualifyingRound.Q3;
        const UefaQualifyingRound po=UefaQualifyingRound.Playoff, phase=UefaQualifyingRound.LeaguePhase;
        void Node(UefaQualifyingKey key,int teams,int fresh)=>nodes.Add(new(key,teams,fresh));
        void Feed(UefaQualifyingKey source,bool loser,UefaQualifyingKey target,int count)
        { if(count<0)throw new InvalidDataException("Negative qualifying flow"); if(count>0)feeds.Add(new(source,loser,target,count)); }
        void Win(UefaQualifyingKey source,UefaQualifyingKey target,int count)=>Feed(source,false,target,count);
        void Lose(UefaQualifyingKey source,UefaQualifyingKey target,int count)=>Feed(source,true,target,count);

        Node(Cl(cp,q1),2*c,2*c); Node(Cl(cp,q2),24,52-n);
        Node(Cl(cp,q3),12,0); Node(Cl(cp,po),10,4);
        Node(Cl(lp,q2),2*m-16,2*m-16); Node(Cl(lp,q3),8,16-m); Node(Cl(lp,po),4,0);
        Node(El(main,q1),2*e1,2*e1); Node(El(main,q2),22-2*l,44-4*l-k);
        Node(El(main,q3),14,3); Node(El(cp,q3),12,0); Node(El(main,po),24,5);
        Node(Co(main,q1),j-q2n,j-q2n); Node(Co(main,q2),82+2*l,q2n);
        Node(Co(main,q3),52,0); Node(Co(main,po),38,5);
        Node(Co(cp,q2),2*c-16,0); Node(Co(cp,q3),8,0); Node(Co(cp,po),10,0);
        Node(Cl(main,phase),36,29); Node(El(main,phase),36,13); Node(Co(main,phase),36,0);

        Win(Cl(cp,q1),Cl(cp,q2),c); Win(Cl(cp,q2),Cl(cp,q3),12);
        Win(Cl(cp,q3),Cl(cp,po),6); Win(Cl(cp,po),Cl(main,phase),5);
        Win(Cl(lp,q2),Cl(lp,q3),l); Win(Cl(lp,q3),Cl(lp,po),4); Win(Cl(lp,po),Cl(main,phase),2);
        Lose(Cl(cp,q1),Co(cp,q2),2*c-16); Lose(Cl(cp,q1),Co(cp,q3),16-c);
        Lose(Cl(cp,q2),El(cp,q3),12); Lose(Cl(cp,q3),El(main,po),6);
        Lose(Cl(cp,po),El(main,phase),5); Lose(Cl(lp,q2),El(main,q3),l);
        Lose(Cl(lp,q3),El(main,phase),4); Lose(Cl(lp,po),El(main,phase),2);
        Win(El(main,q1),El(main,q2),e1); Win(El(main,q2),El(main,q3),11-l);
        Win(El(main,q3),El(main,po),7); Win(El(cp,q3),El(main,po),6);
        Win(El(main,po),El(main,phase),12);
        Lose(El(main,q1),Co(main,q2),e1); Lose(El(main,q2),Co(main,q3),11-l);
        Lose(El(main,q3),Co(main,po),7); Lose(El(cp,q3),Co(cp,po),6);
        Lose(El(main,po),Co(main,phase),12);
        Win(Co(main,q1),Co(main,q2),(j-q2n)/2); Win(Co(main,q2),Co(main,q3),41+l);
        Win(Co(main,q3),Co(main,po),26); Win(Co(main,po),Co(main,phase),19);
        Win(Co(cp,q2),Co(cp,q3),c-8); Win(Co(cp,q3),Co(cp,po),4); Win(Co(cp,po),Co(main,phase),5);
        return new(nodes.ToArray(),feeds.ToArray(),16-c);
    }

    private void Validate()
    {
        var byKey=Nodes.ToDictionary(n=>n.Key);
        if(byKey.Count!=22)throw new InvalidDataException("Incomplete qualifying graph");
        foreach(var node in Nodes) {
            bool phase=node.Key.Round==UefaQualifyingRound.LeaguePhase;
            if(node.Teams<0 || (!phase && node.Teams%2!=0) || node.NewEntries<0 || node.NewEntries>node.Teams)
                throw new InvalidDataException("Invalid round size or direct-entry count: "+node.Key);
            int incoming=Feeds.Where(f=>f.Target==node.Key).Sum(f=>f.Teams);
            if(node.NewEntries+incoming!=node.Teams)
                throw new InvalidDataException("Qualifying incoming seats do not balance: "+node.Key);
            int wins=Feeds.Where(f=>f.Source==node.Key&&!f.TakeLoser).Sum(f=>f.Teams);
            int losses=Feeds.Where(f=>f.Source==node.Key&&f.TakeLoser).Sum(f=>f.Teams);
            if(phase ? wins!=0||losses!=0 : wins!=node.Teams/2
                || losses!=(node.Key.Cup==UefaQualifyingCup.Conference?0:node.Teams/2))
                throw new InvalidDataException("Qualifying outcome lost or duplicated: "+node.Key);
        }
        if(Feeds.Any(f=>!byKey.ContainsKey(f.Source)||!byKey.ContainsKey(f.Target)||f.Teams<=0)
            || Feeds.Select(f=>(f.Source,f.TakeLoser,f.Target)).Distinct().Count()!=Feeds.Count)
            throw new InvalidDataException("Foreign or duplicate qualifying feed");
        // Acyclic dependency order is needed when later draws use unresolved ties.
        var pending=Nodes.Select(n=>n.Key).ToHashSet();
        while(pending.Count>0) {
            var ready=pending.Where(k=>!Feeds.Any(f=>f.Target==k&&pending.Contains(f.Source))).ToArray();
            if(ready.Length==0)throw new InvalidDataException("Cyclic qualifying dependencies");
            foreach(var key in ready)pending.Remove(key);
        }
    }

    // At the CL CP Q1 draw an extra RANDOM draw selects ties whose LOSERS
    // bypass Conference CP Q2. The caller supplies the frozen draw result;
    // no reroll, coefficient shortcut, or RNG is hidden inside this method.
    internal UefaQualifyingKey ConferenceTargetForClQ1Loser(int tie,int[] frozenExtraDraw)
    {
        var source=new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Champions,UefaQualifyingRound.Q1);
        int ties=Nodes.Single(n=>n.Key==source).Teams/2;
        if(tie<0||tie>=ties || frozenExtraDraw is null || frozenExtraDraw.Length!=ExtraConferenceQ3Losers
            || frozenExtraDraw.Any(t=>t<0||t>=ties)||frozenExtraDraw.Distinct().Count()!=frozenExtraDraw.Length)
            throw new InvalidDataException("Invalid frozen CL Q1 extra draw");
        return new(UefaQualifyingCup.Conference,UefaQualifyingPath.Champions,
            frozenExtraDraw.Contains(tie)?UefaQualifyingRound.Q3:UefaQualifyingRound.Q2);
    }

    // Outcomes are supplied by the native tie winner, including ET/penalties;
    // never infer a winner from a partial score or recalculate away goals here.
    // Resolve only after the WHOLE round is complete, with an independently
    // verified entrant list. Nothing is mutated if any tie or UID is invalid.
    internal UefaQualifyingResolution Resolve(UefaQualifyingKey source,int[] expectedEntrants,
        UefaQualifyingTieOutcome[] results,int[] frozenExtraDraw)
    {
        var node=Nodes.SingleOrDefault(n=>n.Key==source);
        if(node is null || source.Round==UefaQualifyingRound.LeaguePhase || expectedEntrants is null
            || results is null || expectedEntrants.Length!=node.Teams
            || expectedEntrants.Any(t=>t<=0)||expectedEntrants.Distinct().Count()!=node.Teams
            || results.Length!=node.Teams/2 || results.Any(t=>t is null))
            throw new InvalidDataException("Unknown, incomplete or invalid qualifying round");
        var ties=results.OrderBy(t=>t.Tie).ToArray();
        if(!ties.Select(t=>t.Tie).SequenceEqual(Enumerable.Range(0,node.Teams/2))
            || ties.Any(t=>t.Winner!=t.TeamA&&t.Winner!=t.TeamB)
            || ties.SelectMany(t=>new[]{t.TeamA,t.TeamB}).Distinct().Count()!=node.Teams
            || !ties.SelectMany(t=>new[]{t.TeamA,t.TeamB}).ToHashSet().SetEquals(expectedEntrants))
            throw new InvalidDataException("Foreign, duplicate or undecided qualifying tie");
        var deliveries=new List<UefaQualifyingDelivery>(); var eliminated=new List<int>();
        bool split=source.Cup==UefaQualifyingCup.Champions&&source.Path==UefaQualifyingPath.Champions
            &&source.Round==UefaQualifyingRound.Q1;
        foreach(var tie in ties) {
            foreach(bool loser in new[]{false,true}) {
                int uid=loser?(tie.Winner==tie.TeamA?tie.TeamB:tie.TeamA):tie.Winner;
                if(loser&&split) { deliveries.Add(new(ConferenceTargetForClQ1Loser(tie.Tie,frozenExtraDraw),uid)); continue; }
                var outgoing=Feeds.Where(f=>f.Source==source&&f.TakeLoser==loser).ToArray();
                if(outgoing.Length==0)eliminated.Add(uid);
                else if(outgoing.Length==1)deliveries.Add(new(outgoing[0].Target,uid));
                else throw new InvalidDataException("Unresolved qualifying routing split");
            }
        }
        foreach(var feed in Feeds.Where(f=>f.Source==source))
            if(deliveries.Count(d=>d.Target==feed.Target)!=feed.Teams)
                throw new InvalidDataException("Qualifying delivery count does not match held shape");
        if(deliveries.Count+eliminated.Count!=node.Teams)
            throw new InvalidDataException("Qualifying club disappeared from routing");
        return new(deliveries.ToArray(),eliminated.ToArray());
    }
}

// Saved annual qualifying progression. Native draws/results enter only at the
// explicit bound round; feeds are derived once from frozen outcomes, not added
// repeatedly to mutable lists when a callback or loaded save is observed again.
internal static class UefaQualifyingSeason
{
    internal static UefaQualifyingSeasonState Begin(UefaAnnualAccessPlan annual,bool forecast=false)
    {
        var graph=UefaQualificationPlan.Build(annual.Shape);
        var next=new Dictionary<UefaQualifyingCup,int>();
        var rounds=graph.Nodes.Where(n=>n.Key.Round!=UefaQualifyingRound.LeaguePhase).Select(n=> {
            int stage=next.TryGetValue(n.Key.Cup,out int previous)?previous:6;next[n.Key.Cup]=stage+1;
            return new UefaQualifyingRoundState(n.Key,stage,n.Teams==0?Array.Empty<int>():null,
                n.Teams==0?Array.Empty<UefaQualifyingTieOutcome>():null);
        }).ToArray();
        var run=new UefaQualifyingSeasonState(forecast?2:1,annual.Season,rounds,null);
        Validate(annual,run);return run;
    }

    internal static int[]? Field(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,UefaQualifyingKey target)
    {
        Validate(annual,run);
        return FieldCore(annual,run,UefaQualificationPlan.Build(annual.Shape),target);
    }

    private static int[]? FieldCore(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,
        UefaQualificationPlan graph,UefaQualifyingKey target)
    {
        var node=graph.Nodes.SingleOrDefault(n=>n.Key==target)
            ??throw new InvalidDataException("Unknown qualifying target");
        var field=annual.Entrants.Where(e=>UefaAccessList.Entry(e.CompetitionUid==1301394?UefaQualifyingCup.Champions:
            e.CompetitionUid==1301396?UefaQualifyingCup.Europa:UefaQualifyingCup.Conference,e.Seed)==target)
            .Select(e=>e.TeamUid).ToList();
        foreach(var feed in graph.Feeds.Where(f=>f.Target==target)) {
            var source=run.Rounds.Single(r=>r.Key==feed.Source);
            if(source.Pairs is null||source.Results is null)return null;
            int[] pairs=PairUidsCore(annual,run,graph,source.Pairs)??throw new InvalidDataException("Completed source still has unresolved seats");
            var delivered=graph.Resolve(source.Key,pairs,source.Results,run.ClQ1ExtraDraw??Array.Empty<int>());
            field.AddRange(delivered.Deliveries.Where(d=>d.Target==target).Select(d=>d.TeamUid));
        }
        if(field.Count!=node.Teams||field.Any(t=>t<=0)||field.Distinct().Count()!=field.Count)
            throw new InvalidDataException("Qualifying field is short, excessive or duplicated");
        return field.ToArray();
    }

    internal static int[]? ForecastField(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,UefaQualifyingKey target)
    {
        Validate(annual,run);if(run.Schema!=2)throw new InvalidDataException("Legacy qualifying state has no forecast tokens");
        return ForecastCore(annual,run,UefaQualificationPlan.Build(annual.Shape),target);
    }
    private static int[]? ForecastCore(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,UefaQualificationPlan graph,UefaQualifyingKey target)
    {
        var node=graph.Nodes.SingleOrDefault(n=>n.Key==target)??throw new InvalidDataException("Unknown forecast target");
        var field=annual.Entrants.Where(e=>UefaAccessList.Entry(e.CompetitionUid==1301394?UefaQualifyingCup.Champions:
            e.CompetitionUid==1301396?UefaQualifyingCup.Europa:UefaQualifyingCup.Conference,e.Seed)==target).Select(e=>e.TeamUid).ToList();
        foreach(var feed in graph.Feeds.Where(f=>f.Target==target)){
            int source=Array.FindIndex(graph.Nodes.ToArray(),n=>n.Key==feed.Source);
            var round=run.Rounds.Single(r=>r.Key==feed.Source);if(round.Pairs is null)return null;
            var tokens=new List<int>();
            for(int tie=0;tie<graph.Nodes[source].Teams/2;tie++){
                if(source==0&&feed.TakeLoser&&graph.ConferenceTargetForClQ1Loser(tie,
                    run.ClQ1ExtraDraw??throw new InvalidDataException("Missing future routing extra draw"))!=target)continue;
                tokens.Add(-1-((source*64+tie)*2+(feed.TakeLoser?1:0)));
            }
            if(tokens.Count!=feed.Teams)throw new InvalidDataException("Forecast feed count differs from frozen held shape");
            field.AddRange(tokens);
        }
        if(field.Count!=node.Teams||field.Any(t=>t==0)||field.Distinct().Count()!=field.Count)
            throw new InvalidDataException("Short duplicated or excessive future qualifying field");
        return field.ToArray();
    }
    private static int? ResolveCore(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,UefaQualificationPlan graph,int token,int depth)
    {
        if(token>0){if(!annual.Entrants.Any(e=>e.TeamUid==token))throw new InvalidDataException("Foreign qualifying club UID");return token;}
        if(token==0||token<-(19*64*2)||depth>19)throw new InvalidDataException("Invalid source-tie token");
        int code=-token-1,source=code/128,tie=(code/2)%64;bool loser=(code&1)!=0;
        if(source>=19||tie>=graph.Nodes[source].Teams/2)throw new InvalidDataException("Source tie outside the held round");
        var round=run.Rounds.Single(r=>r.Key==graph.Nodes[source].Key);
        if(round.Pairs is null)throw new InvalidDataException("Source tie has not been drawn");
        if(round.Results is null)return null;
        var a=ResolveCore(annual,run,graph,round.Pairs[tie*2],depth+1);
        var b=ResolveCore(annual,run,graph,round.Pairs[tie*2+1],depth+1);
        int winner=round.Results[tie].Winner;
        if(a is null||b is null||a==b||(winner!=a&&winner!=b))throw new InvalidDataException("Source result does not resolve its actual pair");
        return loser?(winner==a?b:a):winner;
    }
    private static int[]? PairUidsCore(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,UefaQualificationPlan graph,int[] tokens)
    {
        if(run.Schema==1)return tokens.ToArray();
        var result=new List<int>();foreach(int token in tokens){var uid=ResolveCore(annual,run,graph,token,0);if(uid is null)return null;result.Add(uid.Value);}
        if(result.Distinct().Count()!=result.Count)throw new InvalidDataException("Resolved qualifying pair field duplicates a club");
        return result.ToArray();
    }
    internal static int[]? PairUids(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,UefaQualifyingKey key)
    {
        Validate(annual,run);var round=run.Rounds.Single(r=>r.Key==key);
        return round.Pairs is null?null:PairUidsCore(annual,run,UefaQualificationPlan.Build(annual.Shape),round.Pairs);
    }
    // Native decode builds source rounds in canonical graph order, then calls
    // full Validate before publication. No partially decoded graph escapes.
    internal static int[]? ResolvePairsForDecode(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,int[] tokens)
        =>PairUidsCore(annual,run,UefaQualificationPlan.Build(annual.Shape),tokens);
    internal static UefaQualifyingSeasonState FailDraw(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,UefaQualifyingKey key)
    {
        Validate(annual,run);var graph=UefaQualificationPlan.Build(annual.Shape);
        var round=run.Rounds.SingleOrDefault(r=>r.Key==key);
        if(run.Schema!=2||round is null||round.Pairs is not null||graph.Nodes.Single(n=>n.Key==key).Teams==0
            ||ForecastCore(annual,run,graph,key) is null)throw new InvalidDataException("Invalid failed draw identity or dependency");
        if(run.FailedDraw is not null){if(run.FailedDraw!=key)throw new InvalidDataException("Cannot replace a spent failed attempt");return run;}
        var changed=run with{FailedDraw=key};Validate(annual,changed);return changed;
    }

    internal static UefaQualifyingSeasonState Draw(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,
        UefaQualifyingKey key,int[] canonicalPairs,int[]? extraDraw=null,bool associationException=false)
    {
        Validate(annual,run);
        int at=Array.FindIndex(run.Rounds,r=>r.Key==key);
        if(at<0||canonicalPairs is null)throw new InvalidDataException("Unknown or missing qualifying draw");
        var round=run.Rounds[at];
        var graph=UefaQualificationPlan.Build(annual.Shape);
        var field=(run.Schema==2?ForecastCore(annual,run,graph,key):FieldCore(annual,run,graph,key))
            ??throw new InvalidDataException("Qualifying draw precedes its completed source rounds");
        if(canonicalPairs.Length!=field.Length||canonicalPairs.Distinct().Count()!=field.Length
            ||!canonicalPairs.ToHashSet().SetEquals(field))throw new InvalidDataException("Draw changes the qualified field");
        bool split=key==new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Champions,UefaQualifyingRound.Q1);
        if(!split&&extraDraw is not null)throw new InvalidDataException("Extra draw belongs only to CL champions Q1");
        int[]? extra=split?extraDraw??throw new InvalidDataException("Missing CL Q1 frozen extra draw"):run.ClQ1ExtraDraw;
        if(round.Pairs is not null) {
            if(!round.Pairs.SequenceEqual(canonicalPairs)||round.AssociationException!=associationException
                ||split&&!(run.ClQ1ExtraDraw??Array.Empty<int>()).SequenceEqual(extra!))
                throw new InvalidDataException("Cannot redraw an existing qualifying round");
            return run;
        }
        if(run.FailedDraw is not null)throw new InvalidDataException("Cannot retry draws after a spent failed attempt");
        var rounds=run.Rounds.ToArray();rounds[at]=round with{Pairs=canonicalPairs.ToArray(),AssociationException=associationException};
        var changed=run with{Rounds=rounds,ClQ1ExtraDraw=extra?.ToArray()};Validate(annual,changed);return changed;
    }

    // The input winners are the complete output of the checked native adapter,
    // already matched to this exact pair order (including ET/penalty decisions).
    internal static UefaQualifyingSeasonState Complete(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run,
        UefaQualifyingKey key,int nativeSeason,int expectedNativeStage,int[] winners)
    {
        Validate(annual,run);int at=Array.FindIndex(run.Rounds,r=>r.Key==key);
        if(at<0||winners is null)throw new InvalidDataException("Unknown or missing native qualifying result");
        var round=run.Rounds[at];
        if(nativeSeason!=run.Season||round.NativeStage!=expectedNativeStage||round.Pairs is null||winners.Length*2!=round.Pairs.Length)
            throw new InvalidDataException("Native qualifying result has wrong stage, draw or size");
        var actual=PairUidsCore(annual,run,UefaQualificationPlan.Build(annual.Shape),round.Pairs)
            ??throw new InvalidDataException("Qualifying result precedes actual source participants");
        var results=winners.Select((winner,i)=>new UefaQualifyingTieOutcome(i,actual[i*2],actual[i*2+1],winner)).ToArray();
        if(round.Results is not null) {
            if(!round.Results.Select(t=>(t.Tie,Math.Min(t.TeamA,t.TeamB),Math.Max(t.TeamA,t.TeamB),t.Winner)).SequenceEqual(
                results.Select(t=>(t.Tie,Math.Min(t.TeamA,t.TeamB),Math.Max(t.TeamA,t.TeamB),t.Winner))))
                throw new InvalidDataException("Native qualifying winner changed after completion");
            return run;
        }
        var rounds=run.Rounds.ToArray();rounds[at]=round with{Results=results};
        var changed=run with{Rounds=rounds};Validate(annual,changed);return changed;
    }

    internal static void Validate(UefaAnnualAccessPlan annual,UefaQualifyingSeasonState run)
    {
        if(run is null||(run.Schema!=1&&run.Schema!=2)||run.Season!=annual.Season||run.Rounds is null
            ||run.Rounds.Length!=19||run.Rounds.Any(r=>r is null||r.Key is null))
            throw new InvalidDataException("Invalid saved qualifying season");
        var graph=UefaQualificationPlan.Build(annual.Shape);var nodes=graph.Nodes.Where(n=>n.Key.Round!=UefaQualifyingRound.LeaguePhase).ToArray();
        if(run.Schema==1&&(run.FailedDraw is not null||run.Rounds.Any(r=>r.AssociationException)))
            throw new InvalidDataException("Legacy qualifying state cannot claim future draw metadata");
        if(run.Rounds.Select(r=>r.Key).Distinct().Count()!=19||nodes.Any(n=>!run.Rounds.Any(r=>r.Key==n.Key)))
            throw new InvalidDataException("Missing or duplicate qualifying round identity");
        foreach(var cup in Enum.GetValues<UefaQualifyingCup>()) {
            var expected=nodes.Where(n=>n.Key.Cup==cup).Select((n,i)=>(n.Key,Stage:6+i));
            if(expected.Any(e=>run.Rounds.Single(r=>r.Key==e.Key).NativeStage!=e.Stage))
                throw new InvalidDataException("Qualifying native-stage binding changed");
        }
        var split=run.Rounds.Single(r=>r.Key==new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Champions,UefaQualifyingRound.Q1));
        if(split.Pairs is not null) {
            _=graph.ConferenceTargetForClQ1Loser(0,run.ClQ1ExtraDraw??throw new InvalidDataException("Missing CL Q1 extra draw"));
        } else if(run.ClQ1ExtraDraw is not null)throw new InvalidDataException("Extra draw exists before its qualifying draw");
        foreach(var round in run.Rounds) {
            var node=nodes.Single(n=>n.Key==round.Key);
            if(round.AssociationException&&(run.Schema!=2||round.Pairs is null||node.Teams==0||round.Key.Cup==UefaQualifyingCup.Champions))
                throw new InvalidDataException("Invalid qualifying country exception marker");
            if(round.Results is not null&&round.Pairs is null)throw new InvalidDataException("Results precede qualifying draw");
            if(round.Pairs is null) {
                if(node.Teams==0)throw new InvalidDataException("Empty qualifying round must be resolved without scheduling a match");
                continue;
            }
            if(round.Pairs.Length!=node.Teams||round.Pairs.Any(t=>run.Schema==2?t==0:t<=0)||round.Pairs.Distinct().Count()!=node.Teams)
                throw new InvalidDataException("Invalid saved qualifying pairs");
            var field=run.Schema==2?ForecastCore(annual,run,graph,round.Key):FieldCore(annual,run,graph,round.Key);
            if(field is null||!round.Pairs.ToHashSet().SetEquals(field))throw new InvalidDataException("Draw lacks its qualified source field");
            if(round.Results is null)continue;
            var actual=PairUidsCore(annual,run,graph,round.Pairs)
                ??throw new InvalidDataException("Saved result precedes actual source identities");
            if(round.Results.Length!=node.Teams/2||round.Results.Any(t=>t is null)
                ||!round.Results.Select(t=>t.Tie).SequenceEqual(Enumerable.Range(0,node.Teams/2)))
                throw new InvalidDataException("Invalid saved qualifying results");
            for(int i=0;i<round.Results.Length;i++) {
                var t=round.Results[i];int a=actual[i*2],b=actual[i*2+1];
                if(!((t.TeamA==a&&t.TeamB==b)||(t.TeamA==b&&t.TeamB==a)))
                    throw new InvalidDataException("Native winner refers to a different frozen tie");
            }
            _=graph.Resolve(round.Key,actual,round.Results,run.ClQ1ExtraDraw??Array.Empty<int>());
        }
        if(run.FailedDraw is { } failed){
            var round=run.Rounds.SingleOrDefault(r=>r.Key==failed);
            if(run.Schema!=2||round is null||round.Pairs is not null||nodes.Single(n=>n.Key==failed).Teams==0
                ||ForecastCore(annual,run,graph,failed) is null)throw new InvalidDataException("Failed attempt lacks its original ready source field");
        }
    }
}
