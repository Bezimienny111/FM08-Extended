using System;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.Diagnostics.CodeAnalysis;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace FmLauncher;

// VALUE policy port of the pinned OpenFM compcoef source/data only. No FM07
// offsets, calls, hooks, mutable global side tables or Accounting writes.
internal sealed class UefaCoefficientPolicy
{
    internal const string PinnedDataSha256="1ba073b8e9505aae8ce4df6a2e57a3f15525b46d9f1ea8b02f0f132773c4e42b";
    internal const string FrozenRecordsSha256="bffc39393cebd6c5f9cf11253cf00ac9349096c3c6748313afcbdc885312bc9a";
    internal enum Outcome { Unknown,Win,Draw,Loss }
    internal enum Target { Nation,Club }
    internal enum Availability { KnownRule,KnownNoAward,Unavailable }
    internal enum RuleKind { Win,Draw,Round,Position,QualifyingExit }
    internal enum OnceScope { Match,ClubCompetitionRound,ClubStageCompletion }
    // Source-stage index belongs to the selected data RECORD. It is NEVER a
    // modern FM08 stage index. Parent supplies the explicit semantic binding.
    internal readonly record struct StageAddress(int CompetitionUid,int SourceStage,int? NativeRoundName);
    internal sealed record Operation(string RuleKey,int CompetitionUid,int SourceStage,int? NativeRoundName,
        RuleKind Kind,Target Recipient,double Points,OnceScope Once,int? PositionIndex)
    {
        internal long PointsMilli=>checked((long)(Points*1000.0));
    }
    internal sealed record Answer(Availability Status,ImmutableArray<Operation> Operations,string Reason);
    internal sealed record ClubValue(float Points,int StoredMilli,bool FloorApplied);
    private sealed record Rule(int Stage,RuleKind Kind,int? Key,double Points,int Targets,int SourceLine);
    private sealed class Competition
    {
        internal readonly Dictionary<int,string> Stages=new();
        internal readonly Dictionary<int,List<int>> Rounds=new();
        internal readonly List<Rule> Rules=new();
        internal int League;
    }
    private sealed class Record(string name,int uid)
    {
        internal string Name=name;internal int Uid=uid;internal int CurrentStage=-1;
        internal readonly List<(string[] Tokens,int Line)> Lines=new();
    }
    private readonly Dictionary<int,Competition> comps;
    private byte[] frozenRecords=Array.Empty<byte>();
    internal string SourceSha256 { get; }
    internal int NationHistory { get; }
    internal int ClubRing { get; }
    internal int RankingSumYears=>SumYears[0];
    internal ImmutableArray<int> SumYears { get; }
    internal double ClubFloorFactor { get; }
    internal int RuleCount=>comps.Values.Sum(c=>c.Rules.Count);

    private UefaCoefficientPolicy(Dictionary<int,Competition> values,string sha,int history,int ring,int[] sums,double floor)
    {comps=values;SourceSha256=sha;NationHistory=history;ClubRing=ring;SumYears=sums.ToImmutableArray();ClubFloorFactor=floor;}
    private static void Need([DoesNotReturnIf(false)] bool value,string message)
    {if(!value)throw new InvalidDataException("UEFA coefficient policy: "+message);}
    internal static int CanonicalCompetition(int uid)=>uid==31051584?99000001:uid;
    private static bool Supported(int uid)=>uid is 1301394 or 1301396 or 99000001;
    private static int Int(string value)
    {Need(int.TryParse(value,NumberStyles.AllowLeadingSign,CultureInfo.InvariantCulture,out int n),"invalid integer "+value);return n;}
    private static double Number(string value)
    {Need(double.TryParse(value,NumberStyles.AllowDecimalPoint|NumberStyles.AllowLeadingSign,CultureInfo.InvariantCulture,out double n)
        &&double.IsFinite(n)&&n>=0&&n<=1000000000,"invalid nonnegative finite number "+value);return n;}
    private static bool Meta(string t)=>t.StartsWith("status=",StringComparison.Ordinal)||t.StartsWith("src=",StringComparison.Ordinal)||t.StartsWith("note=",StringComparison.Ordinal);
    private static string[] Body(string[] tokens,bool status)
    {
        int first=Array.FindIndex(tokens,Meta);if(first<0)first=tokens.Length;
        Need(tokens.Skip(first).All(Meta),"populated rule token after metadata");
        var tags=tokens.Skip(first).Select(t=>t[..t.IndexOf('=')]).ToArray();
        Need(tags.Distinct().Count()==tags.Length,"duplicate/ambiguous metadata");
        var statuses=tokens.Skip(first).Where(t=>t.StartsWith("status=",StringComparison.Ordinal)).ToArray();
        Need(!status||(statuses.Length==1&&statuses[0] is "status=named" or "status=decoded"),"unsupported or missing coefficient status");
        if(statuses.Length!=0)Need(statuses[0] is "status=named" or "status=decoded","untrusted stage/round status");
        return tokens.Take(first).ToArray();
    }
    private static string[] Tokens(string text)
    {
        var values=new List<string>();var b=new StringBuilder();bool quoted=false,escape=false;
        foreach(char ch in text){
            if(escape){b.Append(ch);escape=false;continue;}
            if(quoted&&ch=='\\'){escape=true;b.Append(ch);continue;}
            if(ch=='"'){quoted=!quoted;b.Append(ch);continue;}
            if(!quoted&&char.IsWhiteSpace(ch)){if(b.Length>0){values.Add(b.ToString());b.Clear();}}else b.Append(ch);
        }
        Need(!quoted&&!escape,"unterminated quoted token");if(b.Length>0)values.Add(b.ToString());return values.ToArray();
    }

    internal static UefaCoefficientPolicy LoadPinned(byte[] data)=>Load(data,PinnedDataSha256);
    // Only the reviewed settings/rules and their explicit stage/name grammar.
    // The compact pin independently authenticates the original full-file rule
    // identity. No caller-supplied SHA can declare an alternative trusted policy.
    internal byte[] ExportFrozen()
    {
        Need(SourceSha256==PinnedDataSha256&&Hash(frozenRecords)==FrozenRecordsSha256,"policy has no reviewed frozen records");
        return frozenRecords.ToArray();
    }
    internal static UefaCoefficientPolicy FromFrozen(byte[] records)
    {
        Need(records is {Length:>0 and <=65536}&&Hash(records)==FrozenRecordsSha256,"frozen coefficient record pin mismatch");
        var p=Load(records,FrozenRecordsSha256);
        return new(p.comps,PinnedDataSha256,p.NationHistory,p.ClubRing,p.SumYears.ToArray(),p.ClubFloorFactor){frozenRecords=records.ToArray()};
    }
    private static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    private static byte[] ExtractFrozen(string text)
    {
        var lines=new List<string>();bool keep=false,access=false;
        foreach(string raw in text.Split('\n')){
            string value=raw.Trim();if(value.Length==0||value.StartsWith('#'))continue;var t=Tokens(value);
            if(t[0]=="comp"){
                int uid=t.Length>=3?Int(t[2]):-1;access=uid==0&&t[1]=="eur_access";
                keep=access||uid is 1301394 or 1301396 or 31051584;
                if(keep)lines.Add(value);continue;
            }
            if(t[0]=="end"){keep=false;access=false;continue;}
            if(keep&&(access?t[0]=="coeff_rule":t[0] is "stage" or "coeff"||t[0]=="round"&&t.Length>2&&t[2]=="name"))lines.Add(value);
        }
        return Encoding.UTF8.GetBytes(string.Join("\n",lines)+"\n");
    }
    internal static UefaCoefficientPolicy Load(byte[] data,string expectedSha256)
    {
        Need(data is {Length:>0 and <=4_000_000},"data size");
        string sha=Convert.ToHexString(SHA256.HashData(data)).ToLowerInvariant();
        Need(expectedSha256 is {Length:64}&&expectedSha256.All(Uri.IsHexDigit)
            &&sha.Equals(expectedSha256,StringComparison.OrdinalIgnoreCase),"source pin mismatch");
        string text=new UTF8Encoding(false,true).GetString(data);var records=new List<Record>();Record? current=null;int line=0;
        foreach(string raw in text.Split('\n')){
            line++;string value=raw.Trim();if(value.Length==0||value.StartsWith('#'))continue;
            Need(value.Length<=65536,"oversize line");string[] t=Tokens(value);if(t.Length==0)continue;
            Need(!t[0].StartsWith("coeff",StringComparison.Ordinal)||t[0] is "coeff" or "coeff_rule","unsupported populated coefficient directive");
            if(t[0]=="comp"){
                Need(t.Length>=3,"malformed comp record");current=new(t[1],CanonicalCompetition(Int(t[2])));records.Add(current);continue;
            }
            if(t[0]=="end"){current=null;continue;}
            if(t[0] is "coeff" or "coeff_rule")Need(current is not null,"orphan populated coefficient line");
            if(current is not null)current.Lines.Add((t,line));
        }
        var access=records.Where(r=>r.Uid==0&&r.Name=="eur_access").ToArray();Need(access.Length==1,"ambiguous/missing eur_access record");
        var globals=new Dictionary<string,string[]>();
        foreach(var r in records)foreach(var row in r.Lines.Where(l=>l.Tokens[0]=="coeff_rule")){
            Need(ReferenceEquals(r,access[0]),"coeff_rule outside eur_access");var b=Body(row.Tokens,true);
            Need(b.Length>=3&&globals.TryAdd(b[1],b),"ambiguous coefficient setting");
        }
        Need(globals.Count==6&&new[]{"season_value","nation_history","sums","club_ring","club_floor","club_season_store"}.All(globals.ContainsKey),"unsupported/missing coefficient settings");
        string[] G(string name)=>globals[name];
        Need(G("season_value").SequenceEqual(new[]{"coeff_rule","season_value","points/clubs"}),"season normalization form");
        Need(G("nation_history").Length==3&&G("club_ring").Length==3,"history/ring form");
        int history=Int(G("nation_history")[2]),ring=Int(G("club_ring")[2]);
        Need(history is >=1 and <=64&&ring is >=1 and <=64,"history/ring bounds");
        Need(G("sums").Length>=3,"history sums form");int[] sums=G("sums").Skip(2).Select(Int).ToArray();
        Need(sums.All(n=>n>=1&&n<=history)&&sums.Distinct().Count()==sums.Length,"history sum bounds/duplicates");
        Need(G("club_floor").Length==4&&G("club_floor")[3]=="association","floor target/form");
        double floor=Number(G("club_floor")[2]);Need(floor<=1,"floor bound");
        Need(G("club_season_store").SequenceEqual(new[]{"coeff_rule","club_season_store","x","1000.0","div","1000.0","trunc"}),"unsupported club season normalization");
        var comps=new Dictionary<int,Competition>();
        foreach(var record in records.Where(r=>r.Lines.Any(l=>l.Tokens[0]=="coeff"))){
            Need(Supported(record.Uid)&&!comps.ContainsKey(record.Uid),"unknown/ambiguous populated competition record");
            var c=new Competition();
            foreach(var row in record.Lines){var t=row.Tokens;
                if(t[0]=="stage"){
                    var b=Body(t,false);Need(b.Length==4,"stage grammar");int st=Int(b[1]);
                    Need(st is >=0 and <8&&b[2] is "knockout" or "league_phase"&&Int(b[3])>=-1&&c.Stages.TryAdd(st,b[2]),"unsupported/duplicate source stage");
                    c.Rounds[st]=new();record.CurrentStage=st;
                }else if(t[0]=="round"&&t.Length>=3&&t[2]=="name"){
                    var b=Body(t,true);Need(b.Length==4&&record.CurrentStage>=0,"round-name grammar/stage");
                    var names=c.Rounds[record.CurrentStage];int index=Int(b[1]),name=Int(b[3]);
                    Need(c.Stages[record.CurrentStage]=="knockout"&&index==names.Count&&index<16&&name>0&&!names.Contains(name),"round names must be unique/in order/bounded");names.Add(name);
                }else if(t[0]=="coeff"){
                    var b=Body(t,true);Need(b.Length>=5,"coefficient grammar");int st=Int(b[1]);
                    RuleKind kind=b[2] switch{"win"=>RuleKind.Win,"draw"=>RuleKind.Draw,"round"=>RuleKind.Round,"position"=>RuleKind.Position,"qual_exit"=>RuleKind.QualifyingExit,_=>throw new InvalidDataException("UEFA coefficient policy: unsupported populated coefficient kind "+b[2])};
                    bool match=kind is RuleKind.Win or RuleKind.Draw;
                    Need(match?b.Length is 5 or 6:b.Length==6,"coefficient arity");
                    int? key=match?(b.Length==5?null:b[5].StartsWith("round=",StringComparison.Ordinal)?Int(b[5][6..]):throw new InvalidDataException("UEFA coefficient policy: unsupported match qualifier")):Int(b[3]);
                    double points=Number(b[match?3:4]);int targets=b[match?4:5] switch{"nation"=>1,"club"=>2,"both"=>3,_=>0};
                    Need(st is >=0 and <8&&targets!=0&&!c.Rules.Any(r=>r.Stage==st&&r.Kind==kind&&r.Key==key),"coefficient target/stage/duplicate");
                    c.Rules.Add(new(st,kind,key,points,targets,row.Line));
                }
            }
            Need(c.Stages.Values.Count(v=>v=="league_phase")==1,"source must have one explicit league phase");
            c.League=c.Stages.Single(p=>p.Value=="league_phase").Key;
            foreach(var r in c.Rules){
                Need(c.Stages.ContainsKey(r.Stage),"rule references missing stage");
                if(r.Kind==RuleKind.Position)Need(r.Stage==c.League&&r.Key is >=0 and <36,"position rule stage/bounds");
                else if(r.Key is int name)Need(c.Stages[r.Stage]=="knockout"&&c.Rounds[r.Stage].Contains(name),"rule references unknown/non-knockout round");
            }
            Need(Enumerable.Range(0,36).All(p=>c.Rules.Any(r=>r.Kind==RuleKind.Position&&r.Stage==c.League&&r.Key==p)),"incomplete league-phase position policy");
            foreach(int name in c.Rounds.Values.SelectMany(n=>n).Distinct()){
                int[] stages=c.Rounds.Where(p=>p.Value.Contains(name)).Select(p=>p.Key).ToArray();
                foreach(var kind in new[]{RuleKind.Win,RuleKind.Draw,RuleKind.Round}){
                    var chosen=stages.Select(st=>Pick(c,st,kind,name)).ToArray();
                    Need(chosen.All(r=>Same(r,chosen[0])),"ambiguous round name with different source coefficient entries");
                }
            }
            comps.Add(record.Uid,c);
        }
        Need(comps.Count==3&&new[]{1301394,1301396,99000001}.All(comps.ContainsKey),"missing three-cup coefficient policy");
        return new(comps,sha,history,ring,sums,floor){frozenRecords=ExtractFrozen(text)};
    }

    private static bool Same(Rule? a,Rule? b)=>a is null?b is null:b is not null&&a.Points==b.Points&&a.Targets==b.Targets;
    private static Rule? Pick(Competition c,int stage,RuleKind kind,int? name)=>
        c.Rules.SingleOrDefault(r=>r.Stage==stage&&r.Kind==kind&&r.Key==name)
        ??(kind is RuleKind.Win or RuleKind.Draw?c.Rules.SingleOrDefault(r=>r.Stage==stage&&r.Kind==kind&&r.Key is null):null);
    internal StageAddress Stage(int competitionUid,int sourceStage,int? nativeRoundName=null)
    {
        var value=new StageAddress(CanonicalCompetition(competitionUid),sourceStage,nativeRoundName);
        Need(Valid(value),"explicit source-stage/round binding is unavailable");return value;
    }
    internal StageAddress LeaguePhase(int uid){uid=CanonicalCompetition(uid);Need(comps.TryGetValue(uid,out var c),"unknown competition");return Stage(uid,c.League);}
    internal StageAddress Round(int uid,int nativeRoundName)
    {
        uid=CanonicalCompetition(uid);Need(comps.TryGetValue(uid,out var c),"unknown competition");
        var matches=c.Rounds.Where(p=>p.Value.Contains(nativeRoundName)).ToArray();
        Need(matches.Length==1,"unknown/ambiguous native round; provide explicit source stage");return Stage(uid,matches[0].Key,nativeRoundName);
    }
    private bool Valid(StageAddress a)=>comps.TryGetValue(a.CompetitionUid,out var c)&&c.Stages.TryGetValue(a.SourceStage,out string? kind)
        &&(kind=="league_phase"?a.NativeRoundName is null:a.NativeRoundName is int name&&c.Rounds[a.SourceStage].Contains(name));
    private static Answer Unavailable(string reason)=>new(Availability.Unavailable,ImmutableArray<Operation>.Empty,reason);
    private Answer Query(StageAddress a,RuleKind kind,int? key,bool required)
    {
        if(!Valid(a))return Unavailable("unverified source-stage/round binding");
        var c=comps[a.CompetitionUid];Rule? rule=Pick(c,a.SourceStage,kind,key);
        if(rule is null)return new(required?Availability.Unavailable:Availability.KnownNoAward,ImmutableArray<Operation>.Empty,"no source rule for this verified event");
        var ops=ImmutableArray.CreateBuilder<Operation>();
        var scope=kind is RuleKind.Win or RuleKind.Draw?OnceScope.Match:kind==RuleKind.Round?OnceScope.ClubCompetitionRound:OnceScope.ClubStageCompletion;
        string eventPart=kind==RuleKind.Round?"round/"+key:"stage/"+a.SourceStage+"/"+kind.ToString().ToLowerInvariant()+"/"+(key?.ToString(CultureInfo.InvariantCulture)??"plain");
        foreach(var recipient in new[]{Target.Nation,Target.Club})if((rule.Targets&(recipient==Target.Nation?1:2))!=0)
            ops.Add(new("coef-v1/"+SourceSha256+"/"+a.CompetitionUid+"/"+eventPart+"/"+recipient.ToString().ToLowerInvariant(),
                a.CompetitionUid,a.SourceStage,a.NativeRoundName,kind,recipient,rule.Points,scope,kind==RuleKind.Position?key:null));
        return new(Availability.KnownRule,ops.ToImmutable(),"named/decoded pinned source rule");
    }
    internal Answer Match(StageAddress a,Outcome result)=>!Valid(a)?Unavailable("unverified source-stage/round binding"):
        result==Outcome.Loss?new(Availability.KnownNoAward,ImmutableArray<Operation>.Empty,"known match loss"):
        result is Outcome.Win or Outcome.Draw?Query(a,result==Outcome.Win?RuleKind.Win:RuleKind.Draw,a.NativeRoundName,true):Unavailable("unknown match result");
    // Actual match goals, including extra time. Penalty-shootout/tie winner is
    // deliberately not an input: a level scoring leg earns draw points.
    internal Answer MatchScore(StageAddress a,int? teamGoals,int? opponentGoals)=>
        teamGoals is not (>=0 and <=127)||opponentGoals is not (>=0 and <=127)
        ?Unavailable("actual match score unavailable/outside native signed-byte range"):
        Match(a,teamGoals>opponentGoals?Outcome.Win:teamGoals<opponentGoals?Outcome.Loss:Outcome.Draw);
    internal Answer RoundBonus(StageAddress a)=>Query(a,RuleKind.Round,a.NativeRoundName,false);
    internal Answer Position(StageAddress a,int zeroBasedPosition)=>!Valid(a)||a.NativeRoundName is not null||comps[a.CompetitionUid].League!=a.SourceStage||zeroBasedPosition is <0 or >35
        ?Unavailable("position requires exact league phase and rank0..35"):Query(a,RuleKind.Position,zeroBasedPosition,true);
    internal Answer QualifyingExit(StageAddress a)=>a.NativeRoundName is null?Unavailable("qualifying exit requires verified losing round"):Query(a,RuleKind.QualifyingExit,a.NativeRoundName,false);

    internal double NationSeasonValue(double knownPoints,int knownPlayedClubs)
    {Need(double.IsFinite(knownPoints)&&knownPoints>=0&&knownPoints<=1000000000&&knownPlayedClubs is >=0 and <=1024,"known season numerator/denominator bounds");return knownPlayedClubs==0?0:knownPoints/knownPlayedClubs;}
    internal float SumNationHistory(IEnumerable<float> oldestFirst,int sumYears)
    {
        var values=oldestFirst.ToArray();Need(values.Length<=NationHistory&&values.All(v=>float.IsFinite(v)&&v>=0)&&SumYears.Contains(sumYears),"known nation history/sum bounds");
        float total=0;foreach(float v in values.Skip(Math.Max(0,values.Length-sumYears)))total+=v;Need(float.IsFinite(total),"history sum overflow");return total;
    }
    internal ImmutableArray<float> AppendNationSeason(IEnumerable<float> oldestFirst,double knownPoints,int knownPlayedClubs)
    {
        var values=oldestFirst.ToArray();_=SumNationHistory(values,RankingSumYears);
        return values.Append((float)NationSeasonValue(knownPoints,knownPlayedClubs)).TakeLast(NationHistory).ToImmutableArray();
    }
    internal int StoreClubSeason(double knownPoints)
    {Need(double.IsFinite(knownPoints)&&knownPoints>=0&&knownPoints<=int.MaxValue/1000.0,"known club season storage bounds");return checked((int)((double)(float)knownPoints*1000.0));}
    internal ClubValue ApplyClubFloor(float knownClubSum,float knownAssociationSum)
    {
        Need(float.IsFinite(knownClubSum)&&knownClubSum>=0&&float.IsFinite(knownAssociationSum)&&knownAssociationSum>=0,"known club/association sums");
        float floor=(float)(ClubFloorFactor*(double)knownAssociationSum),value=Math.Max(knownClubSum,floor);
        Need(value<=int.MaxValue/1000.0,"club normalized storage overflow");return new(value,checked((int)((double)value*1000.0)),floor>knownClubSum);
    }
}
