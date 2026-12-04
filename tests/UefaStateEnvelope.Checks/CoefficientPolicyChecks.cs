using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class CoefficientPolicyChecks
{
    private static readonly List<string> Passed=new();
    private static void Check(bool value,string label){if(!value)throw new Exception(label);Passed.Add(label);}
    private static void Reject(Action action,string label){try{action();}catch(InvalidDataException){Passed.Add(label);return;}throw new Exception("accepted: "+label);}
    private static UefaCoefficientPolicy TrustedMutation(string text){byte[] b=Encoding.UTF8.GetBytes(text);return UefaCoefficientPolicy.Load(b,Convert.ToHexString(SHA256.HashData(b)));}
    private static bool Award(UefaCoefficientPolicy.Answer answer,double points,params UefaCoefficientPolicy.Target[] targets)=>
        answer.Status==UefaCoefficientPolicy.Availability.KnownRule&&answer.Operations.Length==targets.Length
        &&answer.Operations.All(o=>o.Points==points)&&answer.Operations.Select(o=>o.Recipient).SequenceEqual(targets);
    public static int Main(string[] args)
    {
        byte[] data=File.ReadAllBytes(args[0]);string text=Encoding.UTF8.GetString(data);var p=UefaCoefficientPolicy.LoadPinned(data);
        Check(p.RuleCount==177&&p.NationHistory==10&&p.ClubRing==10&&p.SumYears.SequenceEqual(new[]{5,10})
            &&p.RankingSumYears==5&&p.ClubFloorFactor==0.2,"all177 pinned coefficient entries and six normalization settings load");
        var both=new[]{UefaCoefficientPolicy.Target.Nation,UefaCoefficientPolicy.Target.Club};
        var nation=new[]{UefaCoefficientPolicy.Target.Nation};var club=new[]{UefaCoefficientPolicy.Target.Club};
        Check(Award(p.MatchScore(p.LeaguePhase(1301394),2,2),1,both)
            &&Award(p.MatchScore(p.LeaguePhase(1301394),3,2),2,both)
            &&p.MatchScore(p.LeaguePhase(1301394),1,2).Status==UefaCoefficientPolicy.Availability.KnownNoAward,
            "actual score includingET sets win/draw/loss; level penalty-decided leg remains draw");
        Check(p.MatchScore(p.LeaguePhase(1301394),null,0).Status==UefaCoefficientPolicy.Availability.Unavailable,
            "missing score does not become default0-0 draw");
        foreach(int uid in new[]{1301394,1301396,99000001}){
            var stage=p.LeaguePhase(uid);Check(stage.SourceStage==(uid==1301396?3:2),"source LP stage is explicit per competition");
            Check(Award(p.Match(stage,UefaCoefficientPolicy.Outcome.Win),2,both)
                &&Award(p.Match(stage,UefaCoefficientPolicy.Outcome.Draw),1,both),"league match win/draw credit nation and club");
            Check(p.Match(stage,UefaCoefficientPolicy.Outcome.Loss).Status==UefaCoefficientPolicy.Availability.KnownNoAward
                &&p.Match(stage,UefaCoefficientPolicy.Outcome.Unknown).Status==UefaCoefficientPolicy.Availability.Unavailable,
                "known loss is distinct from unknown result");
            for(int position=0;position<36;position++){
                double expected=uid==1301394?(position<24?12-position*0.25:6):uid==1301396?Math.Max(0,6-position*0.25):
                    position<=8?4-position*0.25:Math.Max(0,2-(position-8)*0.125);
                var answer=p.Position(stage,position);
                Check(Award(answer,expected,both)&&answer.Operations.All(o=>o.PositionIndex==position
                    &&o.Once==UefaCoefficientPolicy.OnceScope.ClubStageCompletion),"all36 pinned LP position bonuses exact, including explicit zeros");
            }
            Check(p.Position(stage,-1).Status==UefaCoefficientPolicy.Availability.Unavailable
                &&p.Position(stage,36).Status==UefaCoefficientPolicy.Availability.Unavailable,"LP bounds do not invent zero bonus");
            var playoff=p.Round(uid,2000547676);
            Check(Award(p.Match(playoff,UefaCoefficientPolicy.Outcome.Win),2,nation)
                &&Award(p.Match(playoff,UefaCoefficientPolicy.Outcome.Draw),1,nation),"league-phase playoff gives match points only to nation");
            Check(p.RoundBonus(playoff).Status==UefaCoefficientPolicy.Availability.KnownNoAward,"extra playoff has no invented round bonus");
            foreach(int name in new[]{2000223074,17,18,20}){
                var address=p.Round(uid,name);double expected=uid==1301394?1.5:uid==1301396?1:0.5;
                var bonus=p.RoundBonus(address);
                Check(Award(bonus,expected,both)&&bonus.Operations.All(o=>o.Once==UefaCoefficientPolicy.OnceScope.ClubCompetitionRound),
                    "R16/QF/SF/final round-entry bonus has per-club-comp-round once scope");
                Check(Award(p.Match(address,UefaCoefficientPolicy.Outcome.Win),2,both),"proper knockout match points credit both targets");
            }
        }
        Check(p.Round(31051584,1009)==p.Round(99000001,1009),"source Conference31million UID maps only to canonical99000001");
        for(int i=0;i<4;i++){
            var a=p.Stage(99000001,0,1009+i);
            Check(Award(p.Match(a,UefaCoefficientPolicy.Outcome.Win),1,nation)
                &&Award(p.Match(a,UefaCoefficientPolicy.Outcome.Draw),0.5,nation),"Conference qualifying match points nation-only");
            Check(Award(p.QualifyingExit(a),1+i*0.5,club),"Conference main qualifying exit club-only exact tier");
        }
        for(int i=0;i<3;i++)Check(Award(p.QualifyingExit(p.Stage(99000001,1,1003+i)),1.5+i*0.5,club),"Conference alternate qualifying path exit club-only");
        Check(p.QualifyingExit(p.Stage(1301394,0,1000)).Status==UefaCoefficientPolicy.Availability.KnownNoAward,"CL qualifying has no invented club exit award");
        Check(p.Match(new(1301394,6,null),UefaCoefficientPolicy.Outcome.Win).Status==UefaCoefficientPolicy.Availability.Unavailable,
            "modern FM08 stage6 is not assumed to be a source coefficient stage");
        Reject(()=>p.Round(1301394,6),"unknown native round6 never falls back to league phase");
        Reject(()=>p.Stage(1301394,0),"knockout stage requires explicit valid native round mapping");
        Reject(()=>p.Stage(1301394,2,17),"league phase cannot impersonate native knockout name");
        var op=p.Position(p.LeaguePhase(99000001),9).Operations[0];
        Check(op.PointsMilli==1875&&op.RuleKey==p.Position(p.LeaguePhase(99000001),9).Operations[0].RuleKey
            &&op.RuleKey.Contains(p.SourceSha256,StringComparison.Ordinal),"fractional Conference bonus and deterministic source-bound rule key");
        Check(p.Position(p.LeaguePhase(99000001),9).Operations[0].RuleKey!=p.Position(p.LeaguePhase(99000001),9).Operations[1].RuleKey,
            "nation and club operations have distinct recipient rule keys");

        // Independent full source-line inventory: every pinned coeff line must
        // be queryable with its own explicit record-stage and target/value.
        int record=0,checkedLines=0;var rounds=new Dictionary<(int,int),List<int>>();int currentStage=-1;
        foreach(string line in text.Split('\n')){string[] t=line.Trim().Split((char[]?)null,StringSplitOptions.RemoveEmptyEntries);
            if(t.Length==0)continue;if(t[0]=="comp"){record=UefaCoefficientPolicy.CanonicalCompetition(int.Parse(t[2]));currentStage=-1;}
            else if(t[0]=="stage"){currentStage=int.Parse(t[1]);rounds[(record,currentStage)]=new();}
            else if(t.Length>=4&&t[0]=="round"&&t[2]=="name")rounds[(record,currentStage)].Add(int.Parse(t[3]));
        }
        foreach(string line in text.Split('\n')){string[] t=line.Trim().Split((char[]?)null,StringSplitOptions.RemoveEmptyEntries);
            if(t.Length==0)continue;if(t[0]=="comp"){record=UefaCoefficientPolicy.CanonicalCompetition(int.Parse(t[2]));continue;}
            if(t[0]!="coeff")continue;int st=int.Parse(t[1]);bool match=t[2] is "win" or "draw";
            double value=double.Parse(t[match?3:4],System.Globalization.CultureInfo.InvariantCulture);
            var targets=t[match?4:5] switch{"nation"=>nation,"club"=>club,_=>both};
            int? name=match?t.Length>5&&t[5].StartsWith("round=",StringComparison.Ordinal)?int.Parse(t[5][6..]):
                st==p.LeaguePhase(record).SourceStage?null:rounds[(record,st)][0]:t[2]=="position"?null:int.Parse(t[3]);
            var address=p.Stage(record,st,name);
            var answer=match?p.Match(address,t[2]=="win"?UefaCoefficientPolicy.Outcome.Win:UefaCoefficientPolicy.Outcome.Draw):
                t[2]=="position"?p.Position(address,int.Parse(t[3])):t[2]=="round"?p.RoundBonus(address):p.QualifyingExit(address);
            Check(Award(answer,value,targets)&&answer.Operations.All(o=>o.RuleKey.Length<=128
                &&o.PointsMilli==(long)(value*1000)),"pinned populated source coeff line matches numeric query and parent rule-key bound");checkedLines++;
        }
        Check(checkedLines==177,"no populated source coefficient line silently skipped");
        Reject(()=>UefaCoefficientPolicy.Load(data,new string('0',64)),"wrong source pin refuses before policy publication");
        Reject(()=>TrustedMutation(text.Replace("coeff 0 win 1.0 nation status=named","coeff 0 win 1.0 nation status=unknown",StringComparison.Ordinal)),"populated unknown coefficient status refuses, never zero");
        Reject(()=>TrustedMutation(text.Replace("coeff 0 win 1.0 nation status=named","coeff 0 win 1.0 nation status=named status=decoded",StringComparison.Ordinal)),"ambiguous statuses refuse");
        Reject(()=>TrustedMutation(text.Replace("coeff 0 win 1.0 nation status=named","coeff 0 win 1.0 nation status=named unsupported=1",StringComparison.Ordinal)),"unsupported populated metadata refuses");
        Reject(()=>TrustedMutation(text.Replace("coeff 0 win 1.0 nation","coeff 0 type_9 1.0 nation",StringComparison.Ordinal)),"unimplemented populated type coefficient refuses");
        Reject(()=>TrustedMutation(text.Replace("coeff 2 position 35 6.0 both status=named src=dbc:CRps/41","",StringComparison.Ordinal)),"missing explicit LPposition does not become implicit zero");
        Reject(()=>TrustedMutation(text.Replace("round 0 name 1006","round 0 name 17",StringComparison.Ordinal)),"native round shared by conflicting stages refuses");
        var equalAmbiguous=TrustedMutation(text.Replace("round 0 name 1006","round 0 name 1000",StringComparison.Ordinal));
        Reject(()=>equalAmbiguous.Round(1301394,1000),"even equal ambiguous round rules require caller's explicit stage");
        Check(Award(equalAmbiguous.Match(equalAmbiguous.Stage(1301394,1,1000),UefaCoefficientPolicy.Outcome.Win),1,nation),"explicit source stage resolves equal-rule round ambiguity");
        Reject(()=>TrustedMutation(text.Replace("coeff_rule club_floor 0.2 association","coeff_rule club_floor 1.2 association",StringComparison.Ordinal)),"association floor factor beyond1 refuses");
        Reject(()=>TrustedMutation(text.Replace("coeff_rule sums 5 10","coeff_rule sums 5 11",StringComparison.Ordinal)),"sum longer than retained history refuses");
        Reject(()=>TrustedMutation(text.Replace("coeff_rule club_season_store x 1000.0 div 1000.0 trunc","coeff_rule club_season_store x 1000.0 mystery",StringComparison.Ordinal)),"unsupported normalization token is not silently ignored");
        Reject(()=>TrustedMutation(text.Replace("coeff 0 draw 0.5 nation","coeff 0 draw NaN nation",StringComparison.Ordinal)),"nonfinite coefficient refuses");
        Reject(()=>TrustedMutation(text+"\ncoeff_unimplemented populated\n"),"unknown populated coefficient directive refuses");
        Check(p.NationSeasonValue(81,9)==9&&p.NationSeasonValue(0,0)==0,"known nation season normalization points divided by played clubs");
        Reject(()=>p.NationSeasonValue(double.NaN,9),"unknown season points are not zero");
        Reject(()=>p.NationSeasonValue(1,-1),"unknown played-club denominator is not zero");
        float[] hist=Enumerable.Range(1,10).Select(i=>(float)i).ToArray();
        Check(p.SumNationHistory(hist,5)==40&&p.SumNationHistory(hist,10)==55,"oldest-first nation history sums only configured last5/10");
        var appended=p.AppendNationSeason(hist,81,9);
        Check(appended.Length==10&&appended[0]==2&&appended[^1]==9,"pure rollover value appends FLOATseason and retains10");
        Check(p.SumNationHistory(new[]{16777216f,1f,1f,1f,1f},5)==16777216f,"history accumulation retains reference FLOAT32 addition order");
        Check(p.StoreClubSeason(1.9999)==1999&&p.StoreClubSeason(1.875)==1875,"club season storage explicit FLOATargument then times1000 truncation");
        var floor=p.ApplyClubFloor(1,50);Check(floor.Points==10&&floor.StoredMilli==10000&&floor.FloorApplied,"club association20percent floor pure value");
        var noFloor=p.ApplyClubFloor(20,50);Check(noFloor.Points==20&&!noFloor.FloorApplied,"higher club value remains above association floor");
        Reject(()=>p.StoreClubSeason(-1),"negative club season points refuse");
        Console.WriteLine("PASS "+Passed.Count+" pure coefficient policy checks; no native calls or mutable store");
        if(args.Length>1){using var output=new FileStream(args[1],FileMode.CreateNew);JsonSerializer.Serialize(output,new{Status="PASS",Checks=Passed.Count,Passed,Rules=177,SourceSha256=p.SourceSha256,NativeCalls=false,AccountingWrites=false});}
        return 0;
    }
}
