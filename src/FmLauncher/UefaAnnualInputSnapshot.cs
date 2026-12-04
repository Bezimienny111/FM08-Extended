using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;

namespace FmLauncher;

// Decodes the existing read-only observer's evidence, not a live process.
// PID/date agreement is necessary but NOT a career/epoch/token receipt. The
// caller must hold the annual boundary and compare its epoch/token before and
// after collection. Neither a JSON field nor this class authenticates a world.
internal sealed class UefaAnnualInputSnapshot
{
    internal const string ExecutableSha256="157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
    internal const string ReviewedRegistrySha256="5b9a8db52186f1f63c0077622c7313448e97ee83b4ed6526ffbbb053be86ee2e";
    internal sealed record Association(int Rank,int NationUid,uint NationPointer,float NativePoints,
        float PreviousRankingPoints,ImmutableArray<float> History)
    {
        // Explicit conversion for the integer access API; not a native stored
        // integer. Preserve the FLOAT separately, including half-milli values.
        internal long FiveSeasonMilli=>checked((long)((double)NativePoints*1000));
        internal long PreviousRankingMilli=>checked((long)((double)PreviousRankingPoints*1000));
    }
    internal sealed record VerifiedAssociationSeasonPoints(int NationUid,int Season,long PointsMilli,string SourceProofSha256);
    internal sealed record InitialAssociationHistoryReceipt(int NationUid,int Season,uint NativeFloatBits,long PointsMilli,
        DateOnly NextRollover,string SourceProofSha256)
    {
        internal const string Closed="DATED_CLOSED_HISTORY";
        internal const string Preloaded="FM08_PRELOADED_2006_07_BEFORE_FIRST_ROLLOVER";
        public int HistoryIndex {get;init;}=4;
        public string SourceKind {get;init;}=Closed;
        public DateOnly? SourceObservedDate {get;init;}
    }
    internal sealed record Competition(int Uid,uint Pointer,uint NationPointer,int? NationUid,
        bool Actual,int? Kind,int? Season,bool Completed);
    internal sealed record Coefficient(bool Existing,float? NativePoints,int? NativeMilli,
        ImmutableArray<int> OldestFirstMilli,ImmutableArray<int> RecentFirstMilli,int? RingHead,long AllocationMuTenths)
    {
        internal bool DrawReady=>Existing;
        internal string Status=>Existing?"EXISTING_NATIVE_SOURCE":"UNKNOWN_MISSING_EXISTING_BLOCK";
        internal ImmutableArray<byte> NativeCurrentBytes {get;init;}=ImmutableArray<byte>.Empty;
    }
    internal sealed record Club(int TeamUid,int ClubUid,uint TeamPointer,int NativeOrder,int? AssociationNationUid,
        int? DivisionUid,int Reputation,int TeamType,bool SeniorEligible,Coefficient Coefficient)
    {
        internal int? RawNationUid {get;init;}
        internal bool HasNoNativeAssociationOrDivision {get;init;}
    }
    internal sealed record RoleMap(int NationUid,int? LeagueUid,int? MainCupUid,int? LeagueCupUid,bool Proven);
    internal sealed record TableRow(int TeamUid,int QualificationKey);
    internal sealed record CompletedTable(int CompetitionUid,int NationUid,int Season,
        ImmutableArray<TableRow> Rows,string OriginSnapshotSha256);
    internal sealed record Podium(int CompetitionUid,int Season,int? WinnerTeamUid,int? RunnerUpTeamUid);
    internal enum DomesticSource { CompletedCareer,RetainedCompletedCareer,FrozenFallback,NeedsLeagueFallback,NeedsCountryFallback,MissingCandidates,FrozenInitialSource }
    internal sealed record FallbackCandidate(int TeamUid,int Reputation);
    internal sealed record CountryDraft(int NationUid,int LeagueUid,DomesticSource Source,int? CompletedSeason,
        ImmutableArray<int> LeagueTable,int? MainCupWinner,int? LeagueCupWinner,
        ImmutableArray<int> EligibleSeniorUids,ImmutableArray<FallbackCandidate> FallbackCandidates,
        string MainCupStatus,string LeagueCupStatus)
    {
        internal bool Ready=>Source is DomesticSource.CompletedCareer or DomesticSource.RetainedCompletedCareer or DomesticSource.FrozenFallback or DomesticSource.FrozenInitialSource;
        internal bool CountryPool=>LeagueUid==0;
        internal int Rng31FactorsNeeded=>Source is DomesticSource.NeedsLeagueFallback or DomesticSource.NeedsCountryFallback?FallbackCandidates.Length:0;
    }
    internal sealed record Preparation(int Season,ImmutableArray<CountryDraft> Countries)
    {
        internal int Rng31FactorsNeeded=>Countries.Sum(c=>c.Rng31FactorsNeeded);
        internal bool CanBuildPlannerInputs=>Countries.All(c=>c.Ready);
        internal UefaDomesticSeasonInput[] ReadPlannerInputs()
        {
            Need(CanBuildPlannerInputs,"Annual domestic inputs still need frozen fallback rows or eligible candidates");
            return Countries.Select(c=>new UefaDomesticSeasonInput(c.NationUid,c.LeagueUid,c.CompletedSeason,
                c.Source==DomesticSource.CompletedCareer?UefaDomesticResultSource.CompletedCareer:
                c.Source==DomesticSource.RetainedCompletedCareer?UefaDomesticResultSource.RetainedCompletedCareer:
                c.Source==DomesticSource.FrozenInitialSource?UefaDomesticResultSource.FrozenInitialSource:
                UefaDomesticResultSource.FrozenReputationFallback,c.LeagueTable.ToArray(),c.MainCupWinner,
                c.LeagueCupWinner,c.EligibleSeniorUids.ToArray()){
                    Extra=new Dictionary<string,JsonElement>{
                        ["MainCupHistorySource"]=JsonSerializer.SerializeToElement(c.MainCupStatus),
                        ["LeagueCupHistorySource"]=JsonSerializer.SerializeToElement(c.LeagueCupStatus)}
                }).ToArray();
        }
    }

    internal int Pid {get;}
    internal uint PackedDate {get;}
    internal DateOnly ObservedDate {get;}
    internal DateOnly? NativeNextCoefficientRollover {get;}
    internal bool NativeHistoryVectorsVerified {get;}
    internal string SnapshotSha256 {get;}
    internal string RegistrySha256 {get;}
    internal bool RequiresHeldBoundaryValidation=>true;
    internal bool ImportedTeamClassificationVerified=>false;
    internal bool NativeSingleSeasonEpsBindingVerified=>false;
    internal ImmutableArray<Association> Ranking {get;}
    internal ImmutableArray<Competition> Competitions {get;}
    internal ImmutableArray<Club> Clubs {get;}
    internal ImmutableArray<RoleMap> Roles {get;}
    internal ImmutableArray<CompletedTable> CompletedTables {get;}
    internal ImmutableArray<Podium> RetainedPodiums {get;}
    // This is the entire eligible UEFA candidate pool, not a finalized draw.
    internal ImmutableArray<int> MissingDrawCoefficientUids=>Clubs.Where(Eligible).Where(c=>!c.Coefficient.DrawReady).Select(c=>c.TeamUid).ToImmutableArray();
    private readonly ImmutableDictionary<int,Club> clubsByUid;
    private readonly ImmutableDictionary<int,Competition> competitionsByUid;
    private readonly ImmutableHashSet<int> nations;
    private readonly ImmutableDictionary<int,int> nonQualifyingCanonicalTeams;

    private UefaAnnualInputSnapshot(int pid,uint date,string snapshotHash,string registryHash,
        ImmutableArray<Association> ranking,ImmutableArray<Competition> competitions,ImmutableArray<Club> clubs,
        ImmutableArray<RoleMap> roles,ImmutableArray<CompletedTable> tables,ImmutableArray<Podium> podiums,DateOnly? nextRollover,bool historyVectorsVerified,ImmutableDictionary<int,int> excludedTeams)
    {
        Pid=pid;PackedDate=date;ObservedDate=NativeDate(date);SnapshotSha256=snapshotHash;RegistrySha256=registryHash;
        NativeNextCoefficientRollover=nextRollover;
        NativeHistoryVectorsVerified=historyVectorsVerified;
        nonQualifyingCanonicalTeams=excludedTeams;
        Ranking=ranking;Competitions=competitions;Clubs=clubs;Roles=roles;CompletedTables=tables;RetainedPodiums=podiums;
        clubsByUid=clubs.ToImmutableDictionary(c=>c.TeamUid);competitionsByUid=competitions.ToImmutableDictionary(c=>c.Uid);
        nations=ranking.Select(r=>r.NationUid).ToImmutableHashSet();
    }

    // expectedRegistrySha256 must be a reviewed caller-owned pin (the current
    // reviewed default above), never the hash of an unchecked downloaded file.
    internal static UefaAnnualInputSnapshot Read(byte[] snapshotBytes,byte[] registryBytes,int expectedPid,
        uint expectedPackedDate,string expectedRegistrySha256=ReviewedRegistrySha256)
    {
        ArgumentNullException.ThrowIfNull(snapshotBytes);ArgumentNullException.ThrowIfNull(registryBytes);
        Need(expectedPid>0,"Expected source PID required");_=NativeDate(expectedPackedDate);
        Need(snapshotBytes.Length is >0 and <=32_000_000&&registryBytes.Length is >0 and <=4_000_000,"Annual JSON size outside bounds");
        Need(Hash(registryBytes)==Pin(expectedRegistrySha256),"Role registry differs from reviewed source pin");
        try {
            using var sd=JsonDocument.Parse(snapshotBytes,new(){MaxDepth=32});using var rd=JsonDocument.Parse(registryBytes,new(){MaxDepth=32});
            NoDuplicateProperties(sd.RootElement);NoDuplicateProperties(rd.RootElement);
            var s=sd.RootElement;var r=rd.RootElement;string digest=Hash(snapshotBytes);
            Need(Text(s,"Status")=="READ_ONLY_RUNTIME_SNAPSHOT_NOT_ALLOCATION"&&!Bool(s,"RemoteWrites")&&!Bool(s,"RemoteCalls"),"Unsupported/non-read-only annual evidence");
            Need(Pin(Text(s,"ExecutableSha256"))==ExecutableSha256&&Pin(Text(r,"ExecutableSha256"))==ExecutableSha256,"Wrong FM08 executable source");
            int pid=Int(s,"Pid",1,int.MaxValue);uint date=UInt(s,"PackedDate");var observed=NativeDate(date);
            Need(pid==expectedPid&&date==expectedPackedDate&&Int(s,"Year",1900,2200)==observed.Year
                &&Int(s,"Day",0,365)==(date&65535),"Source PID/date differs from held caller observation");
            var ranks=Array(P(s,"Seeding"),"Ranking",53,53);var ranking=ImmutableArray.CreateBuilder<Association>();
            DateOnly? nextRollover=null;
            if(P(s,"Seeding").TryGetProperty("HeaderBytes",out var seedHeader)) {
                byte[] raw=Convert.FromHexString(seedHeader.GetString()??throw new InvalidDataException("Missing seed header bytes"));
                Need(raw.Length==0xA0&&BinaryPrimitives.ReadUInt32LittleEndian(raw)==0x0160E5E4,"Invalid EUR_SEEDING header evidence");
                uint packed=(uint)BinaryPrimitives.ReadUInt16LittleEndian(raw.AsSpan(0x1C,2))
                    |((uint)BinaryPrimitives.ReadUInt16LittleEndian(raw.AsSpan(0x1E,2))<<16);
                // Retain even a due/stale valid date. Only the narrow initial
                // EPS method below may decide whether it dates a closed slot.
                nextRollover=NativeDate(packed);
            }
            var nationPointers=new Dictionary<uint,int>();var nationIds=new HashSet<int>();bool historiesVerified=nextRollover is not null;
            foreach(var row in ranks) {
                int nation=Int(row,"NationUid",1,int.MaxValue);uint pointer=Pointer(row,"NationPointer");
                Need(Int(row,"Rank",1,53)==ranking.Count+1&&nationIds.Add(nation)&&nationPointers.TryAdd(pointer,nation),"Duplicate/misordered association identity");
                var history=Array(row,"History",0,32).Select(FloatValue).ToImmutableArray();
                historiesVerified&=history.Length==6&&row.TryGetProperty("HistoryVtable",out var historyVtable)
                    &&historyVtable.TryGetUInt32(out uint historyVt)&&historyVt==0x015A9FB4;
                ranking.Add(new(ranking.Count+1,nation,pointer,Float(row,"Coefficient"),Float(row,"PreviousRowCoefficient"),history));
            }
            Need(nationIds.Contains(791)&&!ranking.Zip(ranking.Skip(1)).Any(p=>p.First.NativePoints<p.Second.NativePoints),"Invalid frozen association coefficient order");
            Need(ranking.All(r=>(double)r.NativePoints*1000<=long.MaxValue&&(double)r.PreviousRankingPoints*1000<=long.MaxValue),"Association coefficient cannot fit explicit access units");
            var competitions=ImmutableArray.CreateBuilder<Competition>();var compPointers=new Dictionary<uint,int>();var compIds=new HashSet<int>();
            foreach(var row in Array(s,"Competitions",1,10000)) {
                int uid=Int(row,"Uid",1,int.MaxValue);uint pointer=Pointer(row,"Address"),nation=UInt(row,"NationPointer");
                Need(compIds.Add(uid)&&compPointers.TryAdd(pointer,uid),"Duplicate canonical COMP identity");
                var bases=Array(row,"ClassBases",1,64).Select(x=>x.GetString()).ToArray();
                bool actual=bases.Contains(".?AVACTUAL_COMP@@");uint vt=Pointer(row,"Vtable");
                Need(bases.Contains(".?AVCOMP@@")&&vt is >=0x00400000 and <0x01C04000
                    &&actual==(Text(row,"RuntimeStatus")=="RTTI_ACTUAL_COMP")
                    &&(actual||Text(row,"RuntimeStatus")=="PLAIN_DATABASE_COMP_NO_ACTUAL_TAIL_READ")
                    &&(vt==0x01598194)==!actual,"Invalid COMP class evidence/plain tail marker");
                int? kind=actual?Int(row,"Kind",0,127):null,season=null;
                if(actual){int rawSeason=Int(row,"Season",0,2200);Need(rawSeason==0||rawSeason>=1900,"Invalid nonzero native competition season");season=rawSeason==0?null:rawSeason;}
                bool completed=actual&&Int(row,"CompletedFlag",0,1)==1;
                competitions.Add(new(uid,pointer,nation,nationPointers.TryGetValue(nation,out int id)?id:null,actual,kind,season,completed));
            }
            Need(Int(P(s,"CompContainer"),"Count",1,10000)==competitions.Count,"COMP inventory/header count mismatch");
            var compMap=competitions.ToDictionary(c=>c.Uid);
            var clubs=ImmutableArray.CreateBuilder<Club>();var teamIds=new HashSet<int>();var teamPointers=new HashSet<uint>();var clubIds=new HashSet<int>();
            foreach(var row in Array(s,"ClubFirstTeams",1,100000)) {
                int uid=Int(row,"TeamUid",1,int.MaxValue),club=Int(row,"ClubUid",1,int.MaxValue);uint pointer=Pointer(row,"TeamPointer");
                Need(teamIds.Add(uid)&&teamPointers.Add(pointer)&&clubIds.Add(club),"Duplicate canonical first TEAM/CLUB");
                int type=Int(row,"TeamType",0,255);bool senior=Bool(row,"SeniorEligible");
                Need(senior==(type==0),"Native TEAM type0 eligibility marker disagrees");
                Need(Text(row,"ReputationSource")=="STATIC_C61060_CLUB_first_TEAM_plus70","Unbound club reputation source");
                int? association=NullablePositive(row,"AssociationNationUid"),division=NullablePositive(row,"DivisionUid");
                uint divisionPointer=UInt(row,"DivisionPointer");
                if(division is int div)Need(compMap.TryGetValue(div,out var c)&&c.Pointer==divisionPointer,"TEAM division is not canonical COMP");
                else Need(divisionPointer==0||!compPointers.ContainsKey(divisionPointer),"Canonical division pointer lost its UID");
                bool observedRawNation=row.TryGetProperty("RawNationUid",out _);
                int? rawNation=observedRawNation?NullablePositive(row,"RawNationUid"):null;
                if(rawNation is int raw)Need(association==(club==0x5747C2?778:raw),"Raw nation differs from actual competition-association mapping");
                clubs.Add(new(uid,club,pointer,clubs.Count,association,division,Int(row,"Reputation",0,10000),type,senior,ReadCoefficient(P(row,"Coefficient"))){
                    RawNationUid=rawNation,
                    HasNoNativeAssociationOrDivision=observedRawNation&&rawNation is null&&association is null&&divisionPointer==0
                });
            }
            Need(Int(P(s,"TeamContainer"),"Count",clubs.Count,100000)>=clubs.Count,"TEAM inventory bounds mismatch");
            var roles=ReadRoles(r,s,nationIds,nationPointers,compMap);
            var clubMap=clubs.ToDictionary(c=>c.TeamUid);var tables=ImmutableArray.CreateBuilder<CompletedTable>();
            // A complete domestic table can contain canonical secondary teams. They
            // stay in its sporting order but never join the eligible first-team pool.
            var excluded=ImmutableDictionary.CreateBuilder<int,int>();var excludedPointers=new HashSet<uint>();
            if(s.TryGetProperty("NonQualifyingCanonicalTeams",out var excludedSource)){
            Need(Text(excludedSource,"Source")=="CANONICAL_TEAM_CONTAINER_ID14_TYPE3C","Unbound canonical nonqualifying TEAM source");
            foreach(var value in Array(excludedSource,"Rows",0,100000)){
                uint pointer=Pointer(value,"TeamPointer");byte[] raw=Convert.FromHexString(Text(value,"IdentityAndTypeHex"));
                Need(raw.Length==8,"Invalid canonical TEAM identity/type byte size");
                int uid=BinaryPrimitives.ReadInt32LittleEndian(raw.AsSpan(0,4));
                Need(uid>0
                    &&!clubMap.ContainsKey(uid)&&!teamPointers.Contains(pointer)&&excludedPointers.Add(pointer),
                    $"Unbound or duplicate nonqualifying canonical TEAM {uid}");
                int type=BinaryPrimitives.ReadInt32LittleEndian(raw.AsSpan(4,4));
                Need(type is >=1 and <=255&&excluded.TryAdd(uid,type),$"Invalid or duplicate nonqualifying native TEAM type for {uid}");
            }
            }
            Need(clubs.Count+excluded.Count<=Int(P(s,"TeamContainer"),"Count",1,100000),"Canonical TEAM classifications exceed container count");
            foreach(var row in Array(s,"CompletedDomesticTables",0,10000)) {
                int uid=Int(row,"Uid",1,int.MaxValue);Need(compMap.TryGetValue(uid,out var comp)&&comp.Actual&&comp.Kind==0
                    &&comp.Completed&&comp.NationUid is not null&&comp.Season==Int(row,"Season",1900,2200)
                    &&comp.Pointer==Pointer(row,"Address")&&Text(row,"TableStatus")=="READ_ONLY_COMPLETE"
                    &&Int(row,"CompletedFlag",1,1)==1&&Int(row,"Kind",0,0)==0,"Unproven completed full domestic table");
                var tableRows=Array(row,"Rows",2,128).Select(x=>new TableRow(Int(x,"TeamUid",1,int.MaxValue),Int(x,"QualificationKey",0,sbyte.MaxValue))).ToImmutableArray();
                ValidateRows(tableRows,clubMap,excluded,$"COMP {uid}, season {comp!.Season}");
                tables.Add(new(uid,comp!.NationUid!.Value,comp.Season!.Value,tableRows,digest));
            }
            Need(tables.Select(t=>(t.CompetitionUid,t.Season)).Distinct().Count()==tables.Count,"Duplicate completed competition/season");
            var podiums=ImmutableArray.CreateBuilder<Podium>();
            foreach(var row in Array(P(s,"RetainedCompetitionResults"),"Records",0,1_000_000)) {
                int uid=Int(row,"CompetitionUid",1,int.MaxValue);Need(compMap.TryGetValue(uid,out var comp)
                    &&comp.Pointer==Pointer(row,"CompetitionPointer")&&Text(row,"Source")=="NATIVE_COMP_HISTORY_DATABASE_plus8C","Noncanonical history competition/source");
                int year=Int(row,"Season",1900,2200);int? winner=NullablePositive(row,"WinnerTeamUid"),runner=NullablePositive(row,"RunnerUpTeamUid");
                byte[] raw=Convert.FromHexString(Text(row,"RawBytes"));
                Need(raw.Length==0x3C&&BinaryPrimitives.ReadUInt32LittleEndian(raw)==0x0159579C
                    &&BinaryPrimitives.ReadUInt32LittleEndian(raw.AsSpan(0x1C,4))==comp!.Pointer
                    &&BinaryPrimitives.ReadInt16LittleEndian(raw.AsSpan(0x20,2))==year,"History record bytes/owner/year mismatch");
                void TeamPointer(int? team,int at) {
                    uint pointer=BinaryPrimitives.ReadUInt32LittleEndian(raw.AsSpan(at,4));
                    Need(team is null?pointer==0:pointer>=0x10000&&(!clubMap.TryGetValue(team.Value,out var c)||c.TeamPointer==pointer),"History TEAM UID/pointer mismatch");
                }
                TeamPointer(winner,0x24);TeamPointer(runner,0x28);podiums.Add(new(uid,year,winner,runner));
            }
            return new(pid,date,digest,Hash(registryBytes),ranking.ToImmutable(),competitions.ToImmutable(),clubs.ToImmutable(),roles,tables.ToImmutable(),podiums.ToImmutable(),nextRollover,historiesVerified,excluded.ToImmutable());
        } catch(Exception ex) when(ex is JsonException or FormatException or OverflowException or InvalidOperationException or ArgumentException) {
            throw new InvalidDataException("Malformed annual observer/role-registry evidence",ex);
        }
    }

    // Row+1C is a previous ranking coefficient, NOT established single-season
    // EPS points. History also lacks a verified season/head binding here. With
    // EPS disabled,0 is only the unused access-API field, not an observed score.
    // EPS requires separate caller-verified country/year source receipts.
    internal UefaAssociationAccessInput[] ReadRankingInputs(bool includeEps=false,int? allocationSeason=null,
        IEnumerable<VerifiedAssociationSeasonPoints>? verifiedPreviousSeasonPoints=null)
    {
        if(!includeEps)return Ranking.Select(r=>new UefaAssociationAccessInput(r.NationUid,r.FiveSeasonMilli,0)).ToArray();
        Need(allocationSeason is >=1901 and <=2200,"Explicit EPS allocation season required");
        var rows=(verifiedPreviousSeasonPoints??Enumerable.Empty<VerifiedAssociationSeasonPoints>()).ToArray();
        Need(rows.Length==53&&rows.All(r=>r is not null&&nations.Contains(r.NationUid)&&r.Season==allocationSeason-1&&r.PointsMilli>=0
            &&Pin(r.SourceProofSha256).Length==64)&&rows.Select(r=>r.NationUid).Distinct().Count()==53,
            "No verified single-season EPS country/year sources; previous ranking is not EPS");
        var byNation=rows.ToDictionary(r=>r.NationUid);
        return Ranking.Select(r=>new UefaAssociationAccessInput(r.NationUid,r.FiveSeasonMilli,byNation[r.NationUid].PointsMilli)).ToArray();
    }

    // Fresh-career bootstrap ONLY. A running modern season is closed through
    // its actual match ledger, never through the stock half-unit counter or
    // this dated prior-history slot. Season means starting year throughout.
    internal InitialAssociationHistoryReceipt[] ReadInitialHistoryEps(int allocationSeason)
    {
        Need(NativeNextCoefficientRollover is not null,"Initial EPS needs native rollover date evidence");
        var deadline=NativeNextCoefficientRollover!.Value;
        Need(deadline.Month==6&&deadline.Day==15&&ObservedDate<deadline
            &&deadline.DayNumber-ObservedDate.DayNumber<=366&&allocationSeason==deadline.Year-1,
            "Initial EPS history year is unavailable/due/stale or differs from allocation season");
        Need(NativeHistoryVectorsVerified&&Ranking.Length==53&&Ranking.All(r=>r.History.Length==6),"Initial EPS requires all53 verified exact six-FLOAT histories");
        return Ranking.Select(r=>new InitialAssociationHistoryReceipt(r.NationUid,allocationSeason-1,
            unchecked((uint)BitConverter.SingleToInt32Bits(r.History[4])),
            checked((long)((double)r.History[4]*1000)),deadline,SnapshotSha256)).ToArray();
    }
    // Fresh native bootstrap ONLY: FM08 ships six preloaded histories. At its
    // first June2007 mode0 rollover E20E20 skips committing current counters,
    // preserving slot5 before shifting it into slot4. It is not a career result.
    // Caller must additionally prove untouched initial Full4 and initial owner.
    internal InitialAssociationHistoryReceipt[] ReadInitialAllocationHistoryEps(int allocationSeason)
    {
        if(allocationSeason!=2007||NativeNextCoefficientRollover!=new DateOnly(2007,6,15))
            return ReadInitialHistoryEps(allocationSeason);
        var deadline=NativeNextCoefficientRollover.Value;
        Need(ObservedDate.Year==2006&&ObservedDate>=new DateOnly(2006,7,1)&&ObservedDate<deadline,
            "Preloaded first2007 EPS requires the native pre-rollover bootstrap window");
        Need(NativeHistoryVectorsVerified&&Ranking.Length==53&&Ranking.All(r=>r.History.Length==6
            &&r.History.Take(5).Aggregate(0f,(sum,value)=>(float)(sum+value))==r.NativePoints
            &&r.PreviousRankingPoints==r.NativePoints),
            "Preloaded first2007 EPS requires all53 verified six-FLOAT histories and matching first-five native caches");
        return Ranking.Select(r=>new InitialAssociationHistoryReceipt(r.NationUid,2006,
            unchecked((uint)BitConverter.SingleToInt32Bits(r.History[5])),
            checked((long)((double)r.History[5]*1000)),deadline,SnapshotSha256){
                HistoryIndex=5,SourceKind=InitialAssociationHistoryReceipt.Preloaded,SourceObservedDate=ObservedDate}).ToArray();
    }
    internal Dictionary<int,long> ReadAllocationMuScores()=>Clubs.Where(Eligible).ToDictionary(c=>c.TeamUid,c=>c.Coefficient.AllocationMuTenths);
    internal UefaQualifyingClubMetadata[] ReadDrawMetadata(IEnumerable<int> teamUids)
    {
        ArgumentNullException.ThrowIfNull(teamUids);var uids=teamUids.ToArray();
        Need(uids.Length<=100000&&uids.Distinct().Count()==uids.Length,"Duplicate/oversize draw metadata cohort");
        return uids.Select(uid=>{
            Need(clubsByUid.TryGetValue(uid,out var c)&&Eligible(c)&&c.Coefficient.DrawReady,"Draw coefficient source missing/uninitialized or club ineligible");
            return new UefaQualifyingClubMetadata(uid,c!.AssociationNationUid!.Value,c.Coefficient.NativeMilli!.Value,
                c.Coefficient.RecentFirstMilli.Select(x=>(long)x).ToArray()){NativeCoefficientPoints=c.Coefficient.NativePoints};
        }).ToArray();
    }

    // Full retained tables must already belong to the same authenticated career
    // in the caller's companion; the origin hash is provenance, not world proof.
    // Podium history is NEVER an alternate source of the complete league order.
    internal Preparation PrepareSeason(int season,int earliestCompletedSeason,IEnumerable<CompletedTable>? retainedFullTables=null,
        IEnumerable<UefaDomesticFallbackTable>? frozenFallbacks=null)
        =>PrepareSeasonCore(season,earliestCompletedSeason,retainedFullTables,frozenFallbacks,false);

    // ONLY the fresh-career owner may supply the independently observed common
    // UEFA COMP season here. A February start can belong to the preceding
    // starting-year season. This selects its domestic cutoff; it does not
    // simulate matches, invent their results, or derive a year from the month.
    internal Preparation PrepareInitialSeason(int authenticatedNativeSeason,int earliestCompletedSeason,
        IEnumerable<CompletedTable>? retainedFullTables=null,IEnumerable<UefaDomesticFallbackTable>? frozenFallbacks=null)
        =>PrepareSeasonCore(authenticatedNativeSeason,earliestCompletedSeason,retainedFullTables,frozenFallbacks,true);

    private Preparation PrepareSeasonCore(int season,int earliestCompletedSeason,IEnumerable<CompletedTable>? retainedFullTables,
        IEnumerable<UefaDomesticFallbackTable>? frozenFallbacks,bool initial)
    {
        Need(season is >=1901 and <=2200&&season>=ObservedDate.Year-(initial?1:0)&&season<=ObservedDate.Year+1
            &&earliestCompletedSeason>=1900&&earliestCompletedSeason<season,"Invalid explicit annual sporting-season window");
        var retained=(retainedFullTables??Enumerable.Empty<CompletedTable>()).ToArray();
        Need(retained.Length<=10000,"Too many retained full tables");
        foreach(var t in retained) {
            Need(t is not null&&competitionsByUid.TryGetValue(t.CompetitionUid,out var comp)&&comp.NationUid==t.NationUid
                &&Roles.Any(r=>r.NationUid==t.NationUid&&r.LeagueUid==t.CompetitionUid)
                &&t.Season is >=1900 and <=2200&&Pin(t.OriginSnapshotSha256).Length==64,"Invalid retained full table provenance/identity");
            ValidateRows(t.Rows,clubsByUid,nonQualifyingCanonicalTeams,$"retained COMP {t.CompetitionUid}, season {t.Season}");
        }
        var frozen=(frozenFallbacks??Enumerable.Empty<UefaDomesticFallbackTable>()).ToArray();
        Need(frozen.Length<=10000&&frozen.All(f=>f is not null),"Invalid frozen fallback list");
        var countries=ImmutableArray.CreateBuilder<CountryDraft>();
        foreach(var role in Roles) {
            var eligible=Clubs.Where(c=>Eligible(c)&&c.AssociationNationUid==role.NationUid).ToArray();
            var eligibleUids=eligible.Select(c=>c.TeamUid).ToImmutableArray();int league=role.LeagueUid??0;
            // D74EF0 -> DB37E0 labels ordinary cup history with completion's
            // game calendar year, not necessarily COMP+D8's starting season.
            // Keep a bounded raw-history window including this allocation year
            // and never read a label later than the actual observed game year.
            int lastCupHistoryYear=Math.Min(season,ObservedDate.Year);
            var (main,mainStatus)=CupWinner(role.MainCupUid,role.NationUid,earliestCompletedSeason,lastCupHistoryYear);
            var (cup,cupStatus)=CupWinner(role.LeagueCupUid,role.NationUid,earliestCompletedSeason,lastCupHistoryYear);
            var old=frozen.Where(f=>f.NationUid==role.NationUid&&f.Season==season).ToArray();
            Need(old.Length<=1,"Conflicting frozen domestic country/season");
            if(old.Length==1) {
                var f=old[0];Need(f.LeagueUid==league&&f.CountryPool==(league==0)&&f.Rows is not null&&f.Rows.Length is >=1 and <=128
                    &&f.Rows.All(x=>x is not null&&eligibleUids.Contains(x.TeamUid)&&x.Reputation is >=1 and <=10000&&x.FactorPercent is >=85 and <=115)
                    &&f.Rows.Select(x=>x.TeamUid).Distinct().Count()==f.Rows.Length
                    &&(league!=0||f.Rows.Length<=20),"Invalid frozen fallback mode/rows/eligibility");
                Need(!f.Rows.Zip(f.Rows.Skip(1)).Any(p=>(long)p.First.Reputation*p.First.FactorPercent<(long)p.Second.Reputation*p.Second.FactorPercent),"Frozen fallback score order differs");
                countries.Add(new(role.NationUid,league,DomesticSource.FrozenFallback,null,f.Rows.Select(x=>x.TeamUid).ToImmutableArray(),main,cup,eligibleUids,ImmutableArray<FallbackCandidate>.Empty,mainStatus,cupStatus));
                continue; // Never spend factors again or silently replace frozen ordering.
            }
            var current=CompletedTables.Where(t=>t.CompetitionUid==league).Select(t=>(Table:t,Source:DomesticSource.CompletedCareer));
            var choices=current.Concat(retained.Where(t=>t.CompetitionUid==league).Select(t=>(Table:t,Source:DomesticSource.RetainedCompletedCareer)))
                .Where(t=>t.Table.NationUid==role.NationUid&&t.Table.Season>=earliestCompletedSeason&&t.Table.Season<season).ToArray();
            if(choices.Length>0) {
                int year=choices.Max(t=>t.Table.Season);var latest=choices.Where(t=>t.Table.Season==year).ToArray();
                Need(latest.All(t=>t.Table.Rows.SequenceEqual(latest[0].Table.Rows)),"Conflicting latest full domestic tables");
                var selected=latest.OrderBy(t=>t.Source==DomesticSource.CompletedCareer?0:1).First();
                countries.Add(new(role.NationUid,league,selected.Source,year,selected.Table.Rows.Select(x=>x.TeamUid).ToImmutableArray(),main,cup,eligibleUids,ImmutableArray<FallbackCandidate>.Empty,mainStatus,cupStatus));
                continue;
            }
            var candidates=(league==0?eligible:eligible.Where(c=>c.DivisionUid==league).ToArray());
            if(league==0)candidates=candidates.OrderByDescending(c=>c.Reputation).ThenBy(c=>c.NativeOrder).Take(20).OrderBy(c=>c.NativeOrder).ToArray();
            Need(candidates.Length<=128,"League fallback exceeds native supported cohort");
            var source=candidates.Length==0?DomesticSource.MissingCandidates:league==0?DomesticSource.NeedsCountryFallback:DomesticSource.NeedsLeagueFallback;
            countries.Add(new(role.NationUid,league,source,null,ImmutableArray<int>.Empty,main,cup,eligibleUids,
                candidates.Select(c=>new FallbackCandidate(c.TeamUid,c.Reputation)).ToImmutableArray(),mainStatus,cupStatus));
        }
        return new(season,countries.ToImmutable());
    }

    private (int? Winner,string Status) CupWinner(int? competition,int nation,int minYear,int maxYear)
    {
        if(competition is null)return(null,"NO_PROVEN_QUALIFYING_CUP_ROLE");
        var rows=RetainedPodiums.Where(p=>p.CompetitionUid==competition&&p.Season>=minYear&&p.Season<=maxYear&&p.WinnerTeamUid is not null).ToArray();
        if(rows.Length==0)return(null,"NO_RETAINED_WINNER_IN_EXPLICIT_WINDOW");
        int year=rows.Max(p=>p.Season);var last=rows.Where(p=>p.Season==year).ToArray();
        Need(last.Select(p=>(p.WinnerTeamUid,p.RunnerUpTeamUid)).Distinct().Count()==1,"Conflicting latest retained cup results");
        int uid=last[0].WinnerTeamUid!.Value;
        if(!clubsByUid.TryGetValue(uid,out var club)||!Eligible(club)||club.AssociationNationUid!=nation)
            return(null,"RETAINED_WINNER_NOT_ELIGIBLE_ASSOCIATION_SENIOR_FIRST_TEAM");
        return(uid,"RETAINED_CUP_WINNER_"+year);
    }
    private bool Eligible(Club c)=>c.SeniorEligible&&c.AssociationNationUid is int uid&&nations.Contains(uid);

    private static ImmutableArray<RoleMap> ReadRoles(JsonElement registry,JsonElement snapshot,HashSet<int> nations,
        Dictionary<uint,int> nationPointers,Dictionary<int,Competition> competitions)
    {
        Need(Int(registry,"Associations",53,53)==53,"Role registry must cover53 ranked associations");
        var roles=ImmutableArray.CreateBuilder<RoleMap>();var seen=new HashSet<int>();
        foreach(var row in Array(registry,"Rows",53,53)) {
            int nation=Int(row,"NationUid",1,int.MaxValue);bool proven=Bool(row,"RoleMappingProven");
            Need(nations.Contains(nation)&&seen.Add(nation),"Registry association is missing/duplicate/foreign");
            var role=new RoleMap(nation,NullablePositive(row,"LeagueUid"),NullablePositive(row,"MainCupUid"),NullablePositive(row,"LeagueCupUid"),proven);
            Need(proven?role.LeagueUid is not null&&role.MainCupUid is not null:role.LeagueUid is null&&role.MainCupUid is null&&role.LeagueCupUid is null,"Unproved registry role UID");
            foreach(var pair in new[]{(role.LeagueUid,0),(role.MainCupUid,2),(role.LeagueCupUid,3)})if(pair.Item1 is int uid) {
                Need(competitions.TryGetValue(uid,out var comp)&&comp.NationUid==nation&&(!comp.Actual||comp.Kind==pair.Item2),"Registry COMP nation/kind differs from canonical current inventory");
                Need(Array(row,"Candidates",0,128).Any(c=>Int(c,"Uid",1,int.MaxValue)==uid&&Int(c,"Kind",0,127)==pair.Item2),"Registry role lacks its reviewed static source candidate");
            }
            roles.Add(role);
        }
        Need(Int(registry,"ProvenRoleMaps",34,34)==roles.Count(r=>r.Proven),"Reviewed registry coverage differs");
        var map=roles.ToDictionary(r=>r.NationUid);seen.Clear();
        foreach(var row in Array(snapshot,"DomesticRoles",53,53)) {
            int nation=Int(row,"NationUid",1,int.MaxValue);Need(seen.Add(nation),"Duplicate observed country role");
            Need(map.TryGetValue(nation,out var role),"Foreign observed country role");
            Need(nationPointers.TryGetValue(Pointer(row,"NationPointer"),out int actualNation)&&actualNation==nation,"Observed role nation pointer mismatch");
            string status=Text(row,"Status");
            if(status=="NO_EXISTING_COUNTRY_GROUP_ROLES_UNAVAILABLE")continue;
            Need(status is "EXISTING_ACTIVE_COUNTRY_GROUP" or "INACTIVE_COUNTRY_GROUP","Unknown country-group status");
            Need(Int(row,"ActiveFlag",0,1)==(status=="EXISTING_ACTIVE_COUNTRY_GROUP"?1:0),"Country-group active/status disagreement");
            bool populated=Int(P(row,"Header"),"Count",0,127)>0;
            if(!populated) {
                Need(status=="INACTIVE_COUNTRY_GROUP"&&NullablePositive(row,"LeagueUid") is null&&NullablePositive(row,"MainCupUid") is null&&NullablePositive(row,"LeagueCupUid") is null,"Empty group invents domestic roles");continue;
            }
            int? league=NullablePositive(row,"LeagueUid"),mainCup=NullablePositive(row,"MainCupUid"),leagueCup=NullablePositive(row,"LeagueCupUid");
            // A constructor in the registry does not activate an optional cup in this career.
            bool dormantLeagueCup=leagueCup is null&&role!.LeagueCupUid is int expectedCup
                &&!competitions[expectedCup].Actual&&Array(row,"LeagueCupCandidatesInNativeOrder",0,127).Length==0;
            // The native Portuguese League Cup can be active, but awards no UEFA seat.
            const int PortugueseLeagueCup = 55006606;
            bool nonQualifyingPortugueseCup=nation==788&&role!.LeagueCupUid is null&&leagueCup==PortugueseLeagueCup
                &&competitions.TryGetValue(PortugueseLeagueCup,out var domesticOnlyCup)
                &&domesticOnlyCup.Actual&&domesticOnlyCup.NationUid==nation&&domesticOnlyCup.Kind==3
                &&Array(row,"LeagueCupCandidatesInNativeOrder",0,127) is [var candidate]
                &&Integer(candidate,1,int.MaxValue)==PortugueseLeagueCup;
            Need(role!.Proven&&league==role.LeagueUid&&mainCup==role.MainCupUid
                &&(leagueCup==role.LeagueCupUid||dormantLeagueCup||nonQualifyingPortugueseCup),
                $"Live/native and reviewed static role maps disagree for nation {nation}. "
                +$"League {league}/{role.LeagueUid}, main cup {mainCup}/{role.MainCupUid}, league cup {leagueCup}/{role.LeagueCupUid} (live/reviewed)");
            if(dormantLeagueCup)map[nation]=role with { LeagueCupUid=null };
        }
        Need(seen.SetEquals(nations),"Observed domestic roles do not cover ranking");
        return roles.Select(role=>map[role.NationUid]).ToImmutableArray();
    }
    private static Coefficient ReadCoefficient(JsonElement value)
    {
        string status=Text(value,"Status");
        if(status=="MISSING_EXISTING_BLOCK_NO_CREATION")return new(false,null,null,ImmutableArray<int>.Empty,ImmutableArray<int>.Empty,null,0);
        Need(status=="EXISTING_NATIVE_SOURCE_READ","Unknown coefficient source status");
        _=Pointer(value,"Block");
        float points=Float(value,"NativeCoefficientPoints");int milli=Int(value,"NativeCoefficientMilli",0,int.MaxValue);
        var oldest=Array(value,"SeasonEntriesOldestFirstMilli",0,5).Select(x=>Integer(x,0,int.MaxValue)).ToImmutableArray();
        var recent=Array(value,"RecentSeasonMilli",0,5).Select(x=>Integer(x,0,int.MaxValue)).ToImmutableArray();
        int head=Int(value,"HistoryHead",0,4),count=Int(value,"HistoryCount",0,5);long mu=Int(value,"MuScoreTenths",0,int.MaxValue);
        Need(count==oldest.Length&&recent.SequenceEqual(oldest.Reverse())&&UInt(value,"HistoryVtable")==0x01599454&&UInt(value,"Getter")==0x00C69760,"Unsupported native coefficient ring");
        byte[] raw;try{raw=Convert.FromHexString(Text(value,"Raw"));}catch(FormatException){throw new InvalidDataException("Invalid coefficient raw bytes");}
        Need(raw.Length==0x1C&&BinaryPrimitives.ReadUInt32LittleEndian(raw.AsSpan(4,4))==0x01599454
            &&raw[12]==count&&raw[16]==head&&BinaryPrimitives.ReadInt32LittleEndian(raw.AsSpan(20,4))==milli
            &&BitConverter.Int32BitsToSingle(BinaryPrimitives.ReadInt32LittleEndian(raw))==points,"Coefficient fields differ from native block bytes");
        Need(mu==checked((long)(points*10.0f)),"Allocation mu tenths differ from explicit single precision conversion");
        return new(true,points,milli,oldest,recent,head,mu){NativeCurrentBytes=raw.AsSpan(24,2).ToArray().ToImmutableArray()};
    }
    private static void ValidateRows(ImmutableArray<TableRow> rows,IReadOnlyDictionary<int,Club> clubs,
        IReadOnlyDictionary<int,int> excluded,string context)
    {
        Need(!rows.IsDefault&&rows.Length is >=2 and <=128&&rows.All(r=>r is not null&&r.TeamUid>0
                &&(clubs.ContainsKey(r.TeamUid)||excluded.ContainsKey(r.TeamUid))&&r.QualificationKey is >=0 and <=sbyte.MaxValue)
            &&rows.Select(r=>r.TeamUid).Distinct().Count()==rows.Length
            &&rows.SequenceEqual(rows.OrderBy(r=>r.QualificationKey).ThenBy(r=>r.TeamUid)),
            $"Invalid/unsorted/noncanonical complete league rows ({context}); unbound TEAMs: "+
                string.Join(",",rows.IsDefault?Enumerable.Empty<int>():rows.Where(r=>r is not null&&!clubs.ContainsKey(r.TeamUid)&&!excluded.ContainsKey(r.TeamUid)).Select(r=>r.TeamUid)));
    }
    private static DateOnly NativeDate(uint packed)
    {
        int year=(int)(packed>>16),day=(int)(packed&65535);Need(year is >=1900 and <=2200&&day<(DateTime.IsLeapYear(year)?366:365),"Invalid native packed date");
        return new DateOnly(year,1,1).AddDays(day);
    }
    private static JsonElement P(JsonElement value,string name){Need(value.ValueKind==JsonValueKind.Object&&value.TryGetProperty(name,out _),"Missing annual JSON field: "+name);return value.GetProperty(name);}
    private static JsonElement[] Array(JsonElement value,string name,int min,int max){var a=P(value,name);Need(a.ValueKind==JsonValueKind.Array&&a.GetArrayLength()>=min&&a.GetArrayLength()<=max,"Invalid annual array: "+name);return a.EnumerateArray().ToArray();}
    private static string Text(JsonElement value,string name){var p=P(value,name);Need(p.ValueKind==JsonValueKind.String,"Expected annual text: "+name);return p.GetString()!;}
    private static bool Bool(JsonElement value,string name){var p=P(value,name);Need(p.ValueKind is JsonValueKind.True or JsonValueKind.False,"Expected annual boolean: "+name);return p.GetBoolean();}
    private static int Integer(JsonElement value,int min,int max){Need(value.ValueKind==JsonValueKind.Number&&value.TryGetInt32(out int _),"Expected annual integer");int x=value.GetInt32();Need(x>=min&&x<=max,"Annual integer outside bounds");return x;}
    private static int Int(JsonElement value,string name,int min,int max)
    {
        try{return Integer(P(value,name),min,max);}catch(InvalidDataException ex){throw new InvalidDataException("Invalid annual field "+name+" within["+min+","+max+"]",ex);}
    }
    private static uint UInt(JsonElement value,string name){var p=P(value,name);Need(p.ValueKind==JsonValueKind.Number&&p.TryGetUInt32(out uint _),"Expected annual uint: "+name);return p.GetUInt32();}
    private static uint Pointer(JsonElement value,string name){uint p=UInt(value,name);Need(p>=0x10000,"Invalid native pointer: "+name);return p;}
    private static int? NullablePositive(JsonElement value,string name){var p=P(value,name);return p.ValueKind==JsonValueKind.Null?null:Integer(p,1,int.MaxValue);}
    private static float Float(JsonElement value,string name)=>FloatValue(P(value,name));
    private static float FloatValue(JsonElement value){Need(value.ValueKind==JsonValueKind.Number,"Expected native FLOAT");double d=value.GetDouble();float f=(float)d;Need(double.IsFinite(d)&&float.IsFinite(f)&&f>=0&&d==(double)f,"Invalid or non-FLOAT native value");return f;}
    private static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    private static string Pin(string value){Need(value is not null&&value.Length==64&&value.All(Uri.IsHexDigit),"Invalid evidence SHA256 pin");return value!.ToLowerInvariant();}
    private static void NoDuplicateProperties(JsonElement value)
    {
        if(value.ValueKind==JsonValueKind.Object){var seen=new HashSet<string>(StringComparer.Ordinal);foreach(var p in value.EnumerateObject()){Need(seen.Add(p.Name),"Duplicate JSON property");NoDuplicateProperties(p.Value);}}
        else if(value.ValueKind==JsonValueKind.Array)foreach(var item in value.EnumerateArray())NoDuplicateProperties(item);
    }
    private static void Need([DoesNotReturnIf(false)] bool condition,string message){if(!condition)throw new InvalidDataException(message);}
}
