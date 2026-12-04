using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace FmLauncher;

internal sealed record UefaAssociationAccessInput(int NationUid,long FiveSeasonMilli,long PreviousSeasonMilli) : UefaExtensibleState;
internal sealed record UefaAccessPlace(UefaQualifyingCup Cup,int Seed,int Count);
internal sealed record UefaAssociationAccess(int NationUid,int Rank,UefaAccessPlace[] Places);
internal sealed record UefaAccessAllocation(UefaAssociationAccess[] Associations,int[] EpsNationUids,
    UefaAccessPlace[] UnassignedPlaces)
{
    internal UefaTitleholder[]? AddedTitleholders { get; init; }
    internal bool TotalsFixed { get; init; }
    internal bool Rebalanced { get; init; }
}
internal sealed record UefaAccessOverflow(int NationUid,UefaQualifyingCup Cup,int SourceSeed,int Count);

// OpenFM3b52c1a compseed_compute/fixup and the pinned eur_access record.
// This owns *association units*, not club selection or native TEAM fields.
// Titleholder units must be added before FixTotals; club-level vacancy move-ups
// follow it, as in the reference. Neither step can be silently substituted by
// fixed first-season participants. No FM07 native offsets or function calls.
internal sealed class UefaAccessList
{
    private sealed record Band(int Low,int High,int[] Counts);
    private sealed class Special
    {
        internal bool NoRank;
        internal readonly Dictionary<int,int[]> Counts=new();
    }
    private static readonly string[][] Labels={
        new[]{"CLG","NCQ4","NCQ3","NCQ2","CHQ4","CHQ3","CHQ2","CHQ1","CHPR"},
        new[]{"UC0","UC1","UC2","UC3","UC4"},new[]{"CC0","CC1","CC2","CC3"}};
    private readonly List<Band>[] bands={new(),new(),new()};
    private readonly Dictionary<int,Special> specials=new();
    private readonly int[][] totals={Array.Empty<int>(),Array.Empty<int>(),Array.Empty<int>()};
    private int[]? clOrder;
    internal const int RussiaUid=791;
    internal string SourceRecord {get;private set;}="";
    internal string SourceRecordSha256=>Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(SourceRecord))).ToLowerInvariant();

    internal static UefaAccessList Parse(string text)
    {
        var result=new UefaAccessList(); bool inside=false,found=false;int cursor=0,start=-1,end=text.Length;
        foreach(string segment in text.Split('\n')) {
            string raw=segment;int lineStart=cursor;cursor+=segment.Length+(cursor+segment.Length<text.Length?1:0);
            string[] p=raw.Split(" status=",2,StringSplitOptions.None)[0].Trim()
                .Split((char[]?)null,StringSplitOptions.RemoveEmptyEntries);
            if(p.Length==0)continue;
            if(p[0]=="comp") {
                if(inside){end=lineStart;break;}
                if(p.Length>=3&&p[1]=="eur_access"&&p[2]=="0"){inside=found=true;start=lineStart;}
                continue;
            }
            if(!inside)continue;
            if(cursor-start>65536||Encoding.UTF8.GetByteCount(text.AsSpan(start,cursor-start))>65536)throw new InvalidDataException("UEFA access source record exceeds64KiB");
            if(p[0]=="access"&&p.Length>=4&&int.TryParse(p[1],out int uid)) {
                int c=Cup(uid);
                if(p[2]=="ranks") {
                    string[] range=p[3].Split('-');
                    if(range.Length!=2||!int.TryParse(range[0],out int low)||!int.TryParse(range[1],out int high)
                        ||low<1||high<low||high>64)throw new InvalidDataException("Invalid UEFA association band");
                    if(result.bands[c].Any(b=>low<=b.High&&high>=b.Low))
                        throw new InvalidDataException("Overlapping UEFA association bands");
                    result.bands[c].Add(new(low,high,Counts(c,p.Skip(4))));
                } else if(p[2]=="totals") {
                    if(result.totals[c].Length!=0)throw new InvalidDataException("Duplicate UEFA totals");
                    result.totals[c]=Counts(c,p.Skip(3));
                } else throw new InvalidDataException("Unknown UEFA access directive");
            } else if(p[0]=="special"&&p.Length>=4) {
                if(!int.TryParse(p[1],out int nation)||nation<=0)throw new InvalidDataException("Invalid special nation");
                if(!result.specials.TryGetValue(nation,out var special))result.specials[nation]=special=new();
                if(p[2]=="no_rank")special.NoRank=true;
                else if(p[2]=="row"&&int.TryParse(p[3],out int specialCup)) {
                    int c=Cup(specialCup);
                    if(!special.Counts.TryAdd(c,Counts(c,p.Skip(4))))throw new InvalidDataException("Duplicate special row");
                } else if(p[2]!="flag_clear")throw new InvalidDataException("Unknown special access directive");
            } else if(p.Length>=4&&p[0]=="slot"&&p[1]=="league_order"&&p[2]=="1301394") {
                if(result.clOrder is not null)throw new InvalidDataException("Duplicate CL domestic seat order");
                result.clOrder=p.Skip(3).Select(Number).ToArray();
            }
        }
        if(!found||result.bands.Any(b=>b.Count==0)||result.totals.Where((t,c)=>t.Length!=Labels[c].Length).Any()
            ||result.clOrder is null||!result.clOrder.Order().SequenceEqual(Enumerable.Range(0,9)))
            throw new InvalidDataException("Incomplete UEFA access record");
        result.SourceRecord=text.Substring(start,end-start);
        if(Encoding.UTF8.GetByteCount(result.SourceRecord)>65536)throw new InvalidDataException("UEFA access source record exceeds64KiB");
        return result;
    }

    private static int Number(string value)=>int.TryParse(value,out int n)?n:
        throw new InvalidDataException("Invalid access-list integer");
    private static int Cup(int uid)=>uid switch {1301394=>0,1301396=>1,31051584 or 99000001=>2,
        _=>throw new InvalidDataException("Unknown access-list competition")};
    private static int[] Counts(int cup,IEnumerable<string> fields)
    {
        var result=new int[Labels[cup].Length];var seen=new HashSet<int>();bool none=false;
        foreach(string field in fields) {
            if(field=="none") {if(none||seen.Count>0)throw new InvalidDataException("Ambiguous empty access row");none=true;continue;}
            string[] pair=field.Split('=');
            int at=pair.Length==2?Array.IndexOf(Labels[cup],pair[0]):-1;
            if(none||at<0||!int.TryParse(pair[1],out int count)||count<0||count>64||!seen.Add(at))
                throw new InvalidDataException("Invalid or repeated access seed");
            result[at]=count;
        }
        if(!none&&seen.Count==0)throw new InvalidDataException("Empty access seed definition");
        return result;
    }
    private static UefaAccessPlace[] Flatten(int[][] counts)=>counts.SelectMany((v,c)=>v.Select((n,s)=>
        new UefaAccessPlace((UefaQualifyingCup)c,s,n))).Where(p=>p.Count>0).ToArray();

    internal UefaAccessAllocation Nominal(UefaAssociationAccessInput[] rankedAssociations,bool includeEps)
    {
        if(rankedAssociations is null||rankedAssociations.Length is <1 or >64
            ||rankedAssociations.Any(n=>n is null||n.NationUid<=0||n.FiveSeasonMilli<0||n.PreviousSeasonMilli<0)
            ||rankedAssociations.Select(n=>n.NationUid).Distinct().Count()!=rankedAssociations.Length
            ||rankedAssociations.Zip(rankedAssociations.Skip(1)).Any(p=>p.First.FiveSeasonMilli<p.Second.FiveSeasonMilli))
            throw new InvalidDataException("Invalid or unsorted frozen association ranking");
        var rows=new List<UefaAssociationAccess>();int rank=0;
        foreach(var nation in rankedAssociations) {
            // Explicit project policy: Russia is admitted and takes its ranked
            // band. Ignore *all* of the reference's Russia special exclusions.
            Special? special=null;
            if(nation.NationUid!=RussiaUid)specials.TryGetValue(nation.NationUid,out special);
            int accessRank=special?.NoRank==true?0:++rank;
            var counts=Labels.Select(l=>new int[l.Length]).ToArray();
            for(int c=0;c<3;c++) {
                if(special is not null&&special.Counts.TryGetValue(c,out var selected))counts[c]=selected.ToArray();
                else if(accessRank>0) {
                    var band=bands[c].SingleOrDefault(b=>accessRank>=b.Low&&accessRank<=b.High);
                    if(band is not null)counts[c]=band.Counts.ToArray();
                }
            }
            rows.Add(new(nation.NationUid,accessRank,Flatten(counts)));
        }
        // Stable tie order is the already-frozen association order, matching
        // source strict-greater EPS comparison; no random or UID tiebreak here.
        int[] eps=includeEps?rankedAssociations.Select((n,i)=>(n,i)).Where(p=>rows[p.i].Rank>0)
            .OrderByDescending(p=>p.n.PreviousSeasonMilli).Take(2).Select(p=>p.n.NationUid).ToArray():Array.Empty<int>();
        return new(rows.Select(row=>eps.Contains(row.NationUid)?row with{Places=Add(row.Places,
            UefaQualifyingCup.Champions,0,1)}:row).ToArray(),eps,Array.Empty<UefaAccessPlace>());
    }

    internal static UefaAccessPlace[] Add(UefaAccessPlace[] places,UefaQualifyingCup cup,int seed,int count)
    {
        var values=places.ToDictionary(p=>(p.Cup,p.Seed),p=>p.Count);
        var key=(cup,seed);int n=checked(values.GetValueOrDefault(key)+count);
        if(!Enum.IsDefined(cup)||seed<0||seed>=Labels[(int)cup].Length||n<0||n>64)
            throw new InvalidDataException("Invalid association unit change");
        values[key]=n;
        return values.Where(p=>p.Value>0).OrderBy(p=>p.Key.Cup).ThenBy(p=>p.Key.Seed)
            .Select(p=>new UefaAccessPlace(p.Key.Cup,p.Key.Seed,p.Value)).ToArray();
    }

    // The previous completed season's three titleholders each add one unit
    // before source totals fix-up, including a temporarily held unit when the
    // club already qualifies domestically. Later rebalancing releases that
    // extra unit; it must not silently create a second place for the same club.
    // Association means the club's verified competition association, not its
    // stadium country or player nationality (e.g. Monaco is not guessed here).
    internal static UefaAccessAllocation WithTitleholders(UefaAccessAllocation input,int targetSeason,
        UefaTitleholder[] holders,IReadOnlyDictionary<int,int> verifiedClubAssociationUids)
    {
        int[] cups={1301394,1301396,99000001};
        if(targetSeason is <1901 or >2200||holders is null||holders.Length!=3
            ||!holders.Select(h=>h.CompetitionUid).Order().SequenceEqual(cups.Order())
            ||holders.Any(h=>h.Season!=targetSeason-1||h.TeamUid<=0)
            ||holders.Select(h=>h.TeamUid).Distinct().Count()!=holders.Length
            ||input.UnassignedPlaces.Length!=0)
            throw new InvalidDataException("Complete previous-season titleholders required before totals fix-up");
        if(input.AddedTitleholders is not null) {
            if(!input.AddedTitleholders.OrderBy(h=>h.CompetitionUid).SequenceEqual(holders.OrderBy(h=>h.CompetitionUid)))
                throw new InvalidDataException("Conflicting already-reserved titleholders");
            return input;
        }
        if(input.TotalsFixed)throw new InvalidDataException("Cannot add titleholder units after totals fix-up");
        var rows=input.Associations.ToArray();
        foreach(var holder in holders) {
            if(!verifiedClubAssociationUids.TryGetValue(holder.TeamUid,out int nation))
                throw new InvalidDataException("Titleholder association is not verified");
            int at=Array.FindIndex(rows,a=>a.NationUid==nation);
            if(at<0)throw new InvalidDataException("Titleholder association is absent from frozen access ranking");
            var cup=holder.CompetitionUid==99000001?UefaQualifyingCup.Europa:UefaQualifyingCup.Champions;
            rows[at]=rows[at] with{Places=Add(rows[at].Places,cup,0,1)};
        }
        return input with{Associations=rows,AddedTitleholders=holders.ToArray()};
    }

    // Source fixup re-cuts association units in seed/ranking order, retaining
    // explicit unassigned pool places. It does not invent clubs to fill them.
    // Overflow is returned explicitly; the caller cannot silently drop units.
    internal (UefaAccessAllocation Allocation,UefaAccessOverflow[] Overflow) FixTotals(UefaAccessAllocation input)
    {
        if(input is null||input.TotalsFixed||input.Associations is null||input.Associations.Length is <1 or >64
            ||input.UnassignedPlaces is null||input.UnassignedPlaces.Length!=0
            ||input.Associations.Any(a=>a is null||a.NationUid<=0||a.Rank is <0 or >64||a.Places is null
                ||a.Places.Any(p=>p is null||!Enum.IsDefined(p.Cup)||p.Seed<0||p.Seed>=Labels[(int)p.Cup].Length
                    ||p.Count is <1 or >64)||a.Places.Select(p=>(p.Cup,p.Seed)).Distinct().Count()!=a.Places.Length)
            ||input.Associations.Select(a=>a.NationUid).Distinct().Count()!=input.Associations.Length)
            throw new InvalidDataException("Invalid or already fixed association allocation");
        var counts=input.Associations.Select(_=>Labels.Select(l=>new int[l.Length]).ToArray()).ToArray();
        var pool=new List<UefaAccessPlace>();var overflow=new List<UefaAccessOverflow>();
        for(int c=0;c<3;c++) {
            var units=Enumerable.Range(0,Labels[c].Length).SelectMany(s=>input.Associations.SelectMany((a,i)=>
                Enumerable.Repeat((Owner:i,Seed:s),a.Places.Where(p=>(int)p.Cup==c&&p.Seed==s).Sum(p=>p.Count)))).ToArray();
            int at=0;
            for(int s=0;s<totals[c].Length;s++)for(int n=0;n<totals[c][s];n++) {
                if(at<units.Length)counts[units[at++].Owner][c][s]++;
                else {
                    int p=pool.FindIndex(p=>(int)p.Cup==c&&p.Seed==s);
                    if(p<0)pool.Add(new((UefaQualifyingCup)c,s,1));else pool[p]=pool[p] with{Count=pool[p].Count+1};
                }
            }
            foreach(var excess in units.Skip(at).GroupBy(u=>(u.Owner,u.Seed)))
                overflow.Add(new(input.Associations[excess.Key.Owner].NationUid,(UefaQualifyingCup)c,
                    excess.Key.Seed,excess.Count()));
        }
        return(input with{Associations=input.Associations.Select((a,i)=>a with{Places=Flatten(counts[i])}).ToArray(),
            EpsNationUids=input.EpsNationUids.ToArray(),UnassignedPlaces=pool.ToArray(),TotalsFixed=true},overflow.ToArray());
    }

    // compseed moveups rule numbers. This classifies the club's verified
    // domestic berth; it does not perform the coefficient-based move-ups yet.
    //0: own guaranteed seat,1/2: vacant CL-holder/EL-winner direct CL seat,
    //3: holder leaves CL qualifying,4: holder leaves the weaker cup,
    //5: Conference holder already reaches CL or direct EL,8: leaves EL qualifying.
    internal static int TitleholderRule(UefaQualifyingCup sourceCup,UefaQualifyingKey? naturalDomesticBerth)
    {
        if(!Enum.IsDefined(sourceCup)||naturalDomesticBerth is not null
            &&(!Enum.IsDefined(naturalDomesticBerth.Cup)||!Enum.IsDefined(naturalDomesticBerth.Path)
                ||!Enum.IsDefined(naturalDomesticBerth.Round)))
            throw new InvalidDataException("Unknown titleholder or domestic entry");
        if(naturalDomesticBerth is null)return 0;
        bool direct=naturalDomesticBerth.Round==UefaQualifyingRound.LeaguePhase;
        if(sourceCup==UefaQualifyingCup.Conference)return naturalDomesticBerth.Cup switch {
            UefaQualifyingCup.Champions=>5,UefaQualifyingCup.Europa=>direct?5:8,_=>4};
        if(naturalDomesticBerth.Cup==UefaQualifyingCup.Champions)
            return direct?(sourceCup==UefaQualifyingCup.Champions?1:2):3;
        return 4;
    }

    internal UefaDomesticSeat[] DomesticSeats(UefaAssociationAccess association)
        =>OrderedSeats(association).Select(p=>p.Seat).ToArray();

    internal (int Seed,UefaDomesticSeat Seat)[] OrderedSeats(UefaAssociationAccess association)
    {
        var output=new List<(int Seed,UefaDomesticSeat Seat)>();
        for(int c=0;c<3;c++)foreach(int seed in c==0?clOrder!:Enumerable.Range(0,Labels[c].Length)) {
            int count=association.Places.Where(p=>(int)p.Cup==c&&p.Seed==seed).Sum(p=>p.Count);
            for(int i=0;i<count;i++)output.Add((seed,new(Entry((UefaQualifyingCup)c,seed))));
        }
        return output.ToArray();
    }

    internal static UefaQualifyingKey Entry(UefaQualifyingCup cup,int seed)
    {
        const UefaQualifyingPath cp=UefaQualifyingPath.Champions,lp=UefaQualifyingPath.League,main=UefaQualifyingPath.Main;
        const UefaQualifyingRound q1=UefaQualifyingRound.Q1,q2=UefaQualifyingRound.Q2,q3=UefaQualifyingRound.Q3,
            po=UefaQualifyingRound.Playoff,phase=UefaQualifyingRound.LeaguePhase;
        (UefaQualifyingPath Path,UefaQualifyingRound Round) key=cup switch {
            UefaQualifyingCup.Champions=>seed switch {0=>(main,phase),1=>(lp,po),2=>(lp,q3),3=>(lp,q2),
                4=>(cp,po),5=>(cp,q3),6=>(cp,q2),7=>(cp,q1),_=>throw new InvalidDataException("CL preliminary unsupported")},
            UefaQualifyingCup.Europa=>seed switch {0=>(main,phase),1=>(main,po),2=>(main,q3),3=>(main,q2),
                4=>(main,q1),_=>throw new InvalidDataException("Unknown Europa seed")},
            UefaQualifyingCup.Conference=>seed switch {0=>(main,po),1=>(main,q3),2=>(main,q2),3=>(main,q1),
                _=>throw new InvalidDataException("Unknown Conference seed")},
            _=>throw new InvalidDataException("Unknown access competition")};
        return new(cup,key.Path,key.Round);
    }
}
