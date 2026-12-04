using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text;
using FmLauncher;

internal static class AnnualInputSnapshotChecks
{
    internal static void Run(Action<bool,string> check,byte[] snapshot,byte[] registry)
    {
        var json=JsonNode.Parse(snapshot)!.AsObject();int pid=json["Pid"]!.GetValue<int>();uint date=json["PackedDate"]!.GetValue<uint>();
        var view=UefaAnnualInputSnapshot.Read(snapshot,registry,pid,date);
        check(view.Ranking.Length==53&&view.Roles.Count(r=>r.Proven)==34&&view.Roles.Count(r=>!r.Proven)==19,"actual retained snapshot decodes53 associations and34/19 explicit country roles");
        check(view.Clubs.Length==4515&&view.Clubs.Count(c=>c.SeniorEligible)==4514,"actual first-team vector retains native type4 exclusion independently of list position");
        check(view.Clubs.Count(c=>c.Coefficient.Existing)==467&&view.Clubs.Count(c=>!c.Coefficient.Existing)==4048,"actual467 existing coefficient blocks and4048 unknown sources remain distinct");
        check(view.CompletedTables.Length==0&&view.RetainedPodiums.Length==830,"830 historical podium records do not become completed league tables");
        var preparation=view.PrepareSeason(2009,2008);
        check(preparation.Countries.Length==53&&!preparation.CanBuildPlannerInputs&&preparation.Rng31FactorsNeeded>0,"actual missing tables produce pending explicit fallback factors without RNG");
        void Reject(Action action,string label){try{action();}catch(InvalidDataException){check(true,label);return;}throw new Exception("Accepted "+label);}
        byte[] Changed(Action<JsonObject> mutate){var copy=json.DeepClone().AsObject();mutate(copy);return Encoding.UTF8.GetBytes(copy.ToJsonString());}
        UefaAnnualInputSnapshot Read(byte[] bytes)=>UefaAnnualInputSnapshot.Read(bytes,registry,pid,date);
        var initialEps=view.ReadInitialHistoryEps(2008);
        check(initialEps.Length==53&&initialEps.All(r=>r.Season==2007&&r.NextRollover==new DateOnly(2009,6,15)
            &&r.SourceProofSha256==view.SnapshotSha256),"dated initial53-country EPS binds the last closed starting-year2007 cycle");
        var englandEps=initialEps.Single(r=>r.NationUid==765);
        check(englandEps.PointsMilli==21437&&BitConverter.Int32BitsToSingle(unchecked((int)englandEps.NativeFloatBits))==21.4375f,
            "initial EPS keeps exact21.4375 nativeFLOAT beside explicitly truncated21437 milli");
        Reject(()=>view.ReadInitialHistoryEps(2009),"initial historical slot cannot replace current modern-season closure");
        Reject(()=>Read(Changed(s=>s["Seeding"]!.AsObject().Remove("HeaderBytes"))).ReadInitialHistoryEps(2008),"initial EPS requires dated native seeder header");
        Reject(()=>Read(Changed(s=>s["Seeding"]!["Ranking"]![0]!["HistoryVtable"]=0)).ReadInitialHistoryEps(2008),"initial EPS refuses unverified history vector");
        Reject(()=>Read(Changed(s=>{
            var seed=s["Seeding"]!;byte[] h=Convert.FromHexString(seed["HeaderBytes"]!.GetValue<string>());
            BinaryPrimitives.WriteUInt16LittleEndian(h.AsSpan(0x1E,2),2008);seed["HeaderBytes"]=Convert.ToHexString(h);
        })).ReadInitialHistoryEps(2007),"due/stale rollover cannot date initial closed history");
        {
            var feb=json.DeepClone().AsObject();uint febDate=((uint)2007<<16)|31;
            feb["PackedDate"]=febDate;feb["Year"]=2007;feb["Day"]=31;
            byte[] h=Convert.FromHexString(feb["Seeding"]!["HeaderBytes"]!.GetValue<string>());
            BinaryPrimitives.WriteUInt16LittleEndian(h.AsSpan(0x1C,2),165);
            BinaryPrimitives.WriteUInt16LittleEndian(h.AsSpan(0x1E,2),2007);feb["Seeding"]!["HeaderBytes"]=Convert.ToHexString(h);
            var early=UefaAnnualInputSnapshot.Read(Encoding.UTF8.GetBytes(feb.ToJsonString()),registry,pid,febDate);
            check(early.ReadInitialHistoryEps(2006).All(r=>r.Season==2005),"OWNED1February2007 initial season2006 uses only closed starting-year2005 history");
        }
        {
            // OWNED bootstrap shape using captured history vectors; this is
            // distinct from the ordinary dated-closed-history contract above.
            var bootstrap=json.DeepClone().AsObject();uint bootDate=((uint)2006<<16)|212;
            bootstrap["PackedDate"]=bootDate;bootstrap["Year"]=2006;bootstrap["Day"]=212;
            byte[] h=Convert.FromHexString(bootstrap["Seeding"]!["HeaderBytes"]!.GetValue<string>());
            BinaryPrimitives.WriteUInt16LittleEndian(h.AsSpan(0x1C,2),165);
            BinaryPrimitives.WriteUInt16LittleEndian(h.AsSpan(0x1E,2),2007);bootstrap["Seeding"]!["HeaderBytes"]=Convert.ToHexString(h);
            foreach(var item in bootstrap["Seeding"]!["Ranking"]!.AsArray()){
                var row=item!.AsObject();float sum=0;
                if(row["NationUid"]!.GetValue<int>()==765)row["History"]![5]=16.625f;
                for(int i=0;i<5;i++)sum=(float)(sum+row["History"]![i]!.GetValue<float>());
                row["Coefficient"]=(double)sum;row["PreviousRowCoefficient"]=(double)sum;
            }
            var ordered=bootstrap["Seeding"]!["Ranking"]!.AsArray().Select(x=>x!.DeepClone()).OrderByDescending(x=>x["Coefficient"]!.GetValue<double>()).ToArray();
            bootstrap["Seeding"]!["Ranking"]=new JsonArray(ordered);
            for(int i=0;i<ordered.Length;i++)ordered[i]["Rank"]=i+1;
            UefaAnnualInputSnapshot Boot(JsonObject b)=>UefaAnnualInputSnapshot.Read(Encoding.UTF8.GetBytes(b.ToJsonString()),registry,pid,bootDate);
            var fresh=Boot(bootstrap);var receipts=fresh.ReadInitialAllocationHistoryEps(2007);
            check(receipts.Length==53&&receipts.All(r=>r.Season==2006&&r.HistoryIndex==5
                &&r.SourceKind==UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt.Preloaded
                &&r.NextRollover==new DateOnly(2007,6,15)&&r.SourceObservedDate==new DateOnly(2006,8,1)),
                "first2007 allocation records explicit preloadedslot5 provenance rather than relabeling closedslot4");
            check(receipts.Single(r=>r.NationUid==765).PointsMilli==16625,"first2007 EPS reads exact preloaded sixth-season points");
            Reject(()=>fresh.ReadInitialHistoryEps(2007),"ordinary historical EPS guard still refuses bootstrap source-year mismatch");
            Reject(()=>fresh.ReadInitialAllocationHistoryEps(2008),"preloaded2007 does not authorize a later allocation");
            var bootstrapBadCache=bootstrap.DeepClone().AsObject();bootstrapBadCache["Seeding"]!["Ranking"]![0]!["PreviousRowCoefficient"]=0;
            Reject(()=>Boot(bootstrapBadCache).ReadInitialAllocationHistoryEps(2007),"preloaded first-year path refuses inconsistent native initial caches");
            var serialized=JsonSerializer.Deserialize<UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt[]>(JsonSerializer.SerializeToUtf8Bytes(receipts))!;
            check(serialized.SequenceEqual(receipts),"preloaded history slot/source/date survive companion JSON roundtrip");
        }
        JsonObject ClubNode(JsonObject root,int uid)=>root["ClubFirstTeams"]!.AsArray().Select(x=>x!.AsObject()).Single(x=>x["TeamUid"]!.GetValue<int>()==uid);
        JsonObject CompNode(JsonObject root,int uid)=>root["Competitions"]!.AsArray().Select(x=>x!.AsObject()).Single(x=>x["Uid"]!.GetValue<int>()==uid);
        JsonObject RoleNode(JsonObject root,int nation)=>root["DomesticRoles"]!.AsArray().Select(x=>x!.AsObject()).Single(x=>x["NationUid"]!.GetValue<int>()==nation);
        void ActiveGreeceWithoutLeagueCup(JsonObject root)
        {
            var row=RoleNode(root,772);
            row["Status"]="EXISTING_ACTIVE_COUNTRY_GROUP";
            row["ActiveFlag"]=1;
            row["Header"]=new JsonObject { ["Count"]=6 };
            row["LeagueUid"]=129650;
            row["MainCupUid"]=129649;
            row["LeagueCupUid"]=null;
            row["LeagueCupCandidatesInNativeOrder"]=new JsonArray();
        }
        var greek=Read(Changed(ActiveGreeceWithoutLeagueCup)).Roles.Single(r=>r.NationUid==772);
        check(greek.Proven&&greek.LeagueUid==129650&&greek.MainCupUid==129649&&greek.LeagueCupUid is null,
            "active Greece with a plain database-only optional cup keeps the two proven live roles");
        Reject(()=>Read(Changed(s=>{ActiveGreeceWithoutLeagueCup(s);RoleNode(s,772)["MainCupUid"]=null;})),
            "dormant optional cup never excuses a missing main cup");
        Reject(()=>Read(Changed(s=>{ActiveGreeceWithoutLeagueCup(s);RoleNode(s,772)["LeagueCupCandidatesInNativeOrder"]=new JsonArray(1802928);})),
            "dormant optional cup requires an empty live league-cup candidate list");
        Reject(()=>Read(Changed(s=>{ActiveGreeceWithoutLeagueCup(s);RoleNode(s,772)["LeagueCupUid"]=129649;})),
            "different live league cup refuses even when the reviewed cup is dormant");
        Reject(()=>UefaAnnualInputSnapshot.Read(snapshot,registry,pid+1,date),"held caller PID disagreement refuses");
        Reject(()=>UefaAnnualInputSnapshot.Read(snapshot,registry,pid,date+1),"held caller packed-date disagreement refuses");
        Reject(()=>Read(Changed(s=>s["ExecutableSha256"]=new string('0',64))),"wrong executable pin refuses");
        Reject(()=>Read(Changed(s=>s["RemoteCalls"]=true)),"observer native-call marker refuses");
        Reject(()=>Read(Changed(s=>s["RemoteWrites"]=true)),"observer process-write marker refuses");
        Reject(()=>Read(Changed(s=>s["Status"]="ALLOCATED")),"wrong evidence status refuses");
        Reject(()=>Read(Changed(s=>s["Day"]=0)),"inconsistent date aliases refuse");
        Reject(()=>Read(Changed(s=>s["Seeding"]!["Ranking"]!.AsArray().RemoveAt(0))),"missing association refuses");
        Reject(()=>Read(Changed(s=>s["Seeding"]!["Ranking"]![1]!["NationUid"]=765)),"duplicate association refuses");
        Reject(()=>Read(Changed(s=>s["Seeding"]!["Ranking"]![0]!["Rank"]=2)),"misordered rank refuses");
        Reject(()=>Read(Changed(s=>s["Seeding"]!["Ranking"]![1]!["Coefficient"]=9999)),"descending native ranking guard refuses");
        Reject(()=>Read(Changed(s=>CompNode(s,11)["NationPointer"]=CompNode(s,32)["NationPointer"]!.DeepClone())),"foreign static role competition refuses");
        Reject(()=>Read(Changed(s=>CompNode(s,11)["Kind"]=2)),"actual and static role kinds must agree");
        Reject(()=>Read(Changed(s=>CompNode(s,11)["Vtable"]=0x01598194)),"plain COMP vtable cannot claim actual tail");
        Reject(()=>Read(Changed(s=>s["Competitions"]!.AsArray().Add(s["Competitions"]![0]!.DeepClone()))),"duplicate canonical COMP refuses");
        Reject(()=>Read(Changed(s=>RoleNode(s,765)["MainCupUid"]=1301407)),"live and static role disagreement refuses");
        Reject(()=>Read(Changed(s=>RoleNode(s,771)["LeagueUid"]=22)),"empty inactive group cannot claim a role");
        Reject(()=>Read(Changed(s=>RoleNode(s,765)["ActiveFlag"]=0)),"group status/activeflag disagreement refuses");
        int excluded=view.Clubs.Single(c=>!c.SeniorEligible).TeamUid;
        Reject(()=>Read(Changed(s=>ClubNode(s,excluded)["SeniorEligible"]=true)),"first-listed nonzero TEAM type cannot become eligible");
        Reject(()=>Read(Changed(s=>ClubNode(s,600)["ReputationSource"]="RAW_UNKNOWN")),"unbound reputation cannot drive fallback");
        Reject(()=>Read(Changed(s=>ClubNode(s,600)["DivisionUid"]=32)),"division UID must match canonical pointer");
        Reject(()=>Read(Changed(s=>ClubNode(s,600)["Coefficient"]!["NativeCoefficientPoints"]=0)),"coefficient FLOAT must agree with independent raw block bytes");
        Reject(()=>Read(Changed(s=>ClubNode(s,600)["Coefficient"]!["MuScoreTenths"]=0)),"allocation mu conversion cannot silently change units");
        Reject(()=>Read(Changed(s=>ClubNode(s,600)["Coefficient"]!["RecentSeasonMilli"]![0]=1)),"recent coefficient history must reverse actual oldest-first ring");
        Reject(()=>Read(Changed(s=>ClubNode(s,600)["Coefficient"]!["HistoryHead"]=5)),"coefficient ring head outside five slots refuses");
        int unknown=view.MissingDrawCoefficientUids.First();
        check(view.Clubs.Single(c=>c.TeamUid==unknown).Coefficient.NativePoints is null
            &&view.ReadAllocationMuScores()[unknown]==0,"missing block has explicit unknown native draw fields and separate reference allocation mu0");
        Reject(()=>view.ReadDrawMetadata(new[]{unknown}),"unknown draw coefficient cannot masquerade as initialized zero");
        Reject(()=>view.ReadDrawMetadata(new[]{600,600}),"duplicate draw cohort refuses");
        var metadata=view.ReadDrawMetadata(new[]{600});var coefficient=view.Clubs.Single(c=>c.TeamUid==600).Coefficient;
        check(metadata[0].CoefficientMilli==coefficient.NativeMilli&&metadata[0].NativeCoefficientPoints==coefficient.NativePoints
            &&metadata[0].RecentSeasonMilli.SequenceEqual(coefficient.RecentFirstMilli.Select(x=>(long)x)),"draw metadata preserves native FLOAT, stored milli and latest-first history separately");
        metadata[0].RecentSeasonMilli[0]=999999;
        check(view.ReadDrawMetadata(new[]{600})[0].RecentSeasonMilli[0]!=999999,"returned draw arrays cannot mutate immutable source view");
        check(view.MissingDrawCoefficientUids.Length==3251,"3251 unknown coefficient UIDs describe all eligible UEFA candidates, not a finalized cohort");
        check(view.RequiresHeldBoundaryValidation&&!view.ImportedTeamClassificationVerified&&!view.NativeSingleSeasonEpsBindingVerified,
            "JSON parsing does not invent world binding, imported B classification or single-season EPS proof");
        var rankings=view.ReadRankingInputs();rankings[0]=rankings[0] with{FiveSeasonMilli=0};
        check(view.ReadRankingInputs()[0].FiveSeasonMilli>0&&view.ReadRankingInputs().All(r=>r.PreviousSeasonMilli==0),"detached access inputs disable unverified EPS explicitly");
        Reject(()=>view.ReadRankingInputs(true,2009),"previous five-year ranking coefficient is never accepted as single-season EPS");
        var eps=view.Ranking.Select(r=>new UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints(r.NationUid,2008,1234,view.SnapshotSha256)).ToArray();
        check(view.ReadRankingInputs(true,2009,eps).All(r=>r.PreviousSeasonMilli==1234),"separate OWNED explicit country/year EPS inputs can feed the EPS API");
        eps[0]=eps[0] with{Season=2007};Reject(()=>view.ReadRankingInputs(true,2009,eps),"wrong single-season EPS year refuses");
        var li=preparation.Countries.Single(c=>c.NationUid==778);
        check(li.CountryPool&&li.FallbackCandidates.Any(c=>c.TeamUid==5720002),"Liechtenstein foreign-league club retains its competition association in country-only fallback");
        foreach(var draft in preparation.Countries.Where(c=>c.CountryPool)) {
            var expected=view.Clubs.Where(c=>c.SeniorEligible&&c.AssociationNationUid==draft.NationUid)
                .OrderByDescending(c=>c.Reputation).ThenBy(c=>c.NativeOrder).Take(20).OrderBy(c=>c.NativeOrder).Select(c=>c.TeamUid);
            check(draft.FallbackCandidates.Select(c=>c.TeamUid).SequenceEqual(expected),"country-only cohort takes top20 reputation then restores native order nation"+draft.NationUid);
        }
        Reject(()=>preparation.ReadPlannerInputs(),"unfrozen fallback factors cannot produce ready planner inputs");
        var book=new UefaSeedingBook(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>());
        int rng=0;
        foreach(var draft in preparation.Countries) {
            var candidates=draft.FallbackCandidates.Select(c=>(c.TeamUid,c.Reputation)).ToArray();
            int Random(int upper){if(upper!=31)throw new Exception("Wrong fallback RNG bound");return rng++%upper;}
            var result=draft.CountryPool?UefaDomesticQualification.GetOrCreateCountryFallback(book,draft.NationUid,2009,candidates,Random):
                UefaDomesticQualification.GetOrCreateFallback(book,draft.NationUid,2009,draft.LeagueUid,candidates,Random);
            book=result.Book;
        }
        check(rng==647&&rng==preparation.Rng31FactorsNeeded,"exact647-factor budget matches existing domain fallback implementation across53countries");
        var frozen=view.PrepareSeason(2009,2008,frozenFallbacks:book.DomesticFallbacks);
        check(frozen.Rng31FactorsNeeded==0&&frozen.CanBuildPlannerInputs&&frozen.ReadPlannerInputs().Length==53,
            "all supplied frozen fallback rows yield53 ready inputs and zero further RNG factors");
        int[] returned=frozen.ReadPlannerInputs()[0].LeagueTable;returned[0]=999999;
        check(frozen.ReadPlannerInputs()[0].LeagueTable[0]!=999999,"returned domain league arrays cannot mutate prepared immutable inputs");
        var changedRep=Read(Changed(s=>ClubNode(s,59)["Reputation"]=9999)).PrepareSeason(2009,2008,frozenFallbacks:book.DomesticFallbacks);
        check(changedRep.Countries.SelectMany(c=>c.LeagueTable).SequenceEqual(frozen.Countries.SelectMany(c=>c.LeagueTable))&&changedRep.Rng31FactorsNeeded==0,
            "existing country/year fallback wins over later reputation changes without reroll");
        var bad=book.DomesticFallbacks!.Select(f=>f with{Rows=f.Rows.ToArray()}).ToArray();
        bad[0].Rows[0]=bad[0].Rows[0] with{FactorPercent=116};
        Reject(()=>view.PrepareSeason(2009,2008,frozenFallbacks:bad),"out-of-model frozen factor refuses");
        bad[0].Rows[0]=null!;Reject(()=>view.PrepareSeason(2009,2008,frozenFallbacks:bad),"null frozen row refuses as invalid data");
        Reject(()=>view.PrepareSeason(2009,2008,frozenFallbacks:book.DomesticFallbacks!.Append(book.DomesticFallbacks![0])),"duplicate frozen country/year refuses");
        var engHistory=json["RetainedCompetitionResults"]!["Records"]!.AsArray().Select(x=>x!.AsObject()).Single(x=>x["CompetitionUid"]!.GetValue<int>()==1301426&&x["Season"]!.GetValue<int>()==2008);
        check(preparation.Countries.Single(c=>c.NationUid==765).MainCupWinner==engHistory["WinnerTeamUid"]!.GetValue<int>(),"retained cup winner survives absent current completed table");
        var firstAnnual=view.PrepareSeason(2008,2007);
        check(firstAnnual.Countries.Single(c=>c.NationUid==765).MainCupWinner==engHistory["WinnerTeamUid"]!.GetValue<int>()
            &&firstAnnual.Countries.Single(c=>c.NationUid==765).MainCupStatus=="RETAINED_CUP_WINNER_2008",
            "first2008 allocation selects the cup completed in calendar2008 instead of older starting-year2007 label");
        var futureCup=Changed(s=>{
            var row=engHistory.DeepClone().AsObject();row["Season"]=2009;row["WinnerTeamUid"]=600;
            byte[] raw=Convert.FromHexString(row["RawBytes"]!.GetValue<string>());
            BinaryPrimitives.WriteInt16LittleEndian(raw.AsSpan(0x20,2),2009);
            BinaryPrimitives.WriteUInt32LittleEndian(raw.AsSpan(0x24,4),view.Clubs.Single(c=>c.TeamUid==600).TeamPointer);
            row["RawBytes"]=Convert.ToHexString(raw).ToLowerInvariant();s["RetainedCompetitionResults"]!["Records"]!.AsArray().Add(row);
        });
        check(Read(futureCup).PrepareSeason(2009,2008).Countries.Single(c=>c.NationUid==765).MainCupWinner==engHistory["WinnerTeamUid"]!.GetValue<int>(),
            "future-labelled2009 cup cannot replace an actual2008 winner in a December2008 source");
        var conflicting=Changed(s=>{
            var row=engHistory.DeepClone().AsObject();row["WinnerTeamUid"]=600;byte[] raw=Convert.FromHexString(row["RawBytes"]!.GetValue<string>());
            BinaryPrimitives.WriteUInt32LittleEndian(raw.AsSpan(0x24,4),view.Clubs.Single(c=>c.TeamUid==600).TeamPointer);row["RawBytes"]=Convert.ToHexString(raw).ToLowerInvariant();
            s["RetainedCompetitionResults"]!["Records"]!.AsArray().Add(row);
        });
        Reject(()=>Read(conflicting).PrepareSeason(2009,2008),"conflicting latest cup podium does not pick a convenient winner");
        byte[] completed=Changed(s=>{
            var comp=CompNode(s,11);comp["CompletedFlag"]=1;var table=comp.DeepClone().AsObject();table["TableStatus"]="READ_ONLY_COMPLETE";
            table["Rows"]=new JsonArray(preparation.Countries.Single(c=>c.NationUid==765).FallbackCandidates.Select((c,i)=>(JsonNode)new JsonObject{{"TeamUid",c.TeamUid},{"QualificationKey",i}}).ToArray());
            s["CompletedDomesticTables"]!.AsArray().Add(table);
        });
        var completedView=Read(completed);var fromCurrent=completedView.PrepareSeason(2009,2008);
        check(fromCurrent.Countries.Single(c=>c.NationUid==765).Source==UefaAnnualInputSnapshot.DomesticSource.CompletedCareer
            &&fromCurrent.Rng31FactorsNeeded==627,"OWNED complete current full table supersedes20 league fallback factors");
        var retained=view.PrepareSeason(2009,2008,completedView.CompletedTables);
        check(retained.Countries.Single(c=>c.NationUid==765).Source==UefaAnnualInputSnapshot.DomesticSource.RetainedCompletedCareer
            &&retained.Rng31FactorsNeeded==627,"caller-retained full table is preserved independently of current completion flag");
        Reject(()=>view.PrepareSeason(2009,2008,new[]{completedView.CompletedTables[0] with{CompetitionUid=1301426}}),"cup podium cannot be supplied as a retained league table role");
        var tableRows=completedView.CompletedTables[0].Rows.ToArray();(tableRows[0],tableRows[1])=(tableRows[0] with{TeamUid=tableRows[1].TeamUid},tableRows[1] with{TeamUid=tableRows[0].TeamUid});
        var contradictory=completedView.CompletedTables[0] with{Rows=tableRows.ToImmutableArray()};
        Reject(()=>view.PrepareSeason(2009,2008,completedView.CompletedTables.Append(contradictory)),"conflicting latest full tables refuse instead of table/podium mixing");
        Reject(()=>Read(Changed(s=>s["CompletedDomesticTables"]!.AsArray().Add(JsonNode.Parse(completed)!["CompletedDomesticTables"]![0]!.DeepClone()))),"completed table claim without native current completion refuses");
        byte[] duplicate=Encoding.UTF8.GetBytes(json.ToJsonString().Replace("\"Pid\":"+pid,"\"Pid\":"+pid+",\"Pid\":"+pid,StringComparison.Ordinal));
        Reject(()=>Read(duplicate),"duplicate JSON properties refuse rather than last-value wins");
        var corruptedRegistry=registry.ToArray();corruptedRegistry[^1]^=1;
        Reject(()=>UefaAnnualInputSnapshot.Read(snapshot,corruptedRegistry,pid,date),"unreviewed registry bytes fail the caller-owned pin");
        byte[] alias=snapshot.ToArray();var detached=Read(alias);Array.Fill(alias,(byte)0);
        check(detached.Clubs.Length==4515&&detached.Ranking.Length==53,"mutating caller JSON bytes cannot change decoded immutable state");
        Console.WriteLine(JsonSerializer.Serialize(new{Status="FIRST_ACTUAL_PARSE_PASS",Ranking=view.Ranking.Length,
            Clubs=view.Clubs.Length,KnownCoefficients=view.Clubs.Count(c=>c.Coefficient.Existing),
            MissingDraw=view.MissingDrawCoefficientUids.Length,Rng31FactorsNeeded=preparation.Rng31FactorsNeeded,
            DomesticSources=preparation.Countries.GroupBy(c=>c.Source).ToDictionary(g=>g.Key.ToString(),g=>g.Count())}));
    }
    private static int Main(string[] args)
    {
        if(args.Length!=2)throw new ArgumentException("Expected retained snapshot JSON and reviewed registry JSON");
        int count=0;Run((ok,label)=>{if(!ok)throw new Exception(label);count++;},File.ReadAllBytes(args[0]),File.ReadAllBytes(args[1]));
        Console.WriteLine("PASS annual input snapshot checks="+count);return 0;
    }
}
