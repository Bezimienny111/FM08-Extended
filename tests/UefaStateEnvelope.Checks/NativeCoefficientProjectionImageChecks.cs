using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class NativeCoefficientProjectionImageChecks
{
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static void W(byte[] b,int at,int v)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),v);
    private static uint Bits(float f)=>unchecked((uint)BitConverter.SingleToInt32Bits(f));
    public static int Main(string[] args)
    {
        string folder=args[0];Directory.CreateDirectory(folder);byte[] original=File.ReadAllBytes(args[1]),registry=File.ReadAllBytes(args[2]),fullBytes=File.ReadAllBytes(args[3]),archive=File.ReadAllBytes(args[4]);
        var policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(args[5]));var passed=new List<string>();
        void Check(bool okay,string label){if(!okay)throw new Exception(label);passed.Add(label);}
        void Refuse(Action action,string label){try{action();}catch(InvalidDataException){Check(true,label);return;}throw new Exception("Accepted "+label);}
        var root=JsonNode.Parse(original)!.AsObject();int pid=(int)root["Pid"]!,season=I(fullBytes,8);
        UefaAnnualInputSnapshot Decode(JsonObject json)=>UefaAnnualInputSnapshot.Read(JsonSerializer.SerializeToUtf8Bytes(json),registry,pid,(uint)json["PackedDate"]!);
        var observed=Decode(root);var id=new UefaNativeCoefficientProjectionImage.Identity(season,123,456,17,2,0x12345678fedcba98UL);
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeInitial(observed,policy,id),"old actual evidence without raw nation UID refuses explicit native projection identity");
        foreach(var c in root["ClubFirstTeams"]!.AsArray()){
            var a=c!.AsObject();a["RawNationUid"]=(int)a["ClubUid"]! ==0x5747C2?770:a["AssociationNationUid"]?.DeepClone();
        }
        var snapshot=Decode(root);var request=UefaNativeCoefficientProjectionImage.EncodeInitial(snapshot,policy,id);var full=request.CopyEncoded();
        var wrongRaw=root.DeepClone().AsObject();var rawClub=wrongRaw["ClubFirstTeams"]!.AsArray().First(c=>(int)c!["TeamUid"]! ==158)!;rawClub["RawNationUid"]=null;
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeInitial(Decode(wrongRaw),policy,id),"one missing raw-native-country in complete existing cohort refuses before publication");
        var shortRing=root.DeepClone().AsObject();var ring=shortRing["ClubFirstTeams"]!.AsArray().First(c=>(int)c!["TeamUid"]! ==158)!["Coefficient"]!;
        ring["HistoryCount"]=4;ring["SeasonEntriesOldestFirstMilli"]=new JsonArray(2700,2516,1072,1495);ring["RecentSeasonMilli"]=new JsonArray(1495,1072,2516,2700);
        var raw=Convert.FromHexString((string)ring["Raw"]!);raw[12]=4;ring["Raw"]=Convert.ToHexString(raw).ToLowerInvariant();
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeInitial(Decode(shortRing),policy,id),"existing short4-entry native block refuses instead of inventing fifth history value");
        Check(full.Length==692528&&I(full,0)==1&&I(full,4)==692528&&I(full,8)==1&&I(full,12)==season,"exact native owner header48 and request692528 ABI1");
        Check(U(full,16)==123&&U(full,20)==456&&U(full,24)==0xfedcba98&&U(full,28)==0x12345678&&U(full,32)==17&&U(full,36)==2,"owner epoch token generation serial and both operationID words preserved");
        Check(request.Clubs.Length==467&&request.Nations.Length==53,"initial selected projection scope is all467existing eligible blocks and53nations not missing-coefficient candidates");
        Check(full.AsSpan(48+request.Clubs.Length*84,688176-(48+request.Clubs.Length*84)).IndexOfAnyExcept((byte)0)<0
            &&full.AsSpan(688176+53*68).IndexOfAnyExcept((byte)0)<0,"all unused8192club and64nation row tails exactly zero");
        Check(UefaNativeCoefficientProjectionImage.ExpandCompact(request.CompactBytes,request.Sha256).SequenceEqual(full),"compact used-row receipt expands exact full packet and verifies whole request hash");
        var shortCompact=request.CompactBytes[..^1];Refuse(()=>UefaNativeCoefficientProjectionImage.ExpandCompact(shortCompact,request.Sha256),"truncated compact request refuses");
        var altered=request.CompactBytes;altered[60]^=1;Refuse(()=>UefaNativeCoefficientProjectionImage.ExpandCompact(altered,request.Sha256),"changed compact cohort row refuses whole request pin");
        full[0]=0;Check(I(request.CopyEncoded(),0)==1,"request bytes immutable against caller write");
        foreach(var nation in request.Nations){
            float sum=0;var src=snapshot.Ranking.Single(n=>n.NationUid==nation.Uid);foreach(float value in src.History.Take(5))sum=(float)(sum+value);
            Check(nation.After.CurrentBits==Bits(sum)&&nation.After.PreviousBits==Bits(sum)&&nation.Before.HistoryBits.SequenceEqual(nation.After.HistoryBits),"initial nation first5 CLOSED sum and bothcache update preserve six history nation"+nation.Uid);
        }
        var england=request.Nations.Single(n=>n.Uid==765);var wrongLast=policy.SumNationHistory(snapshot.Ranking.Single(n=>n.NationUid==765).History.Skip(1),5);
        Check(england.After.CurrentBits!=Bits(wrongLast),"FM08 first5CLOSED differs from literal FM07last5 including blank CURRENT");
        Check(request.Clubs.All(c=>c.Before.RecentMilli.SequenceEqual(c.After.RecentMilli)&&c.Before.Current.SequenceEqual(c.After.Current)),"initial projection preserves ring and both native current bytes");
        var independent=request.Clubs.Single(c=>c.TeamUid==158);Check(independent.Before.FloatBits==Bits(38.55799865722656f)&&independent.Before.NativeInt==14473,"actual independent cacheFLOAT38.557998657 andINT14473 retained exactly");
        Check(independent.Before.Current.SequenceEqual(new byte[]{6,6}),"actual current counter bytes6/6 preserved separately from caches");
        var lie=request.Clubs.Single(c=>c.ClubUid==0x5747C2);Check(lie.RawNationUid==770&&lie.AssociationUid==778,"Vaduz constructor native country770 and UEFAassociation778 kept distinct");
        var rb=new byte[40];W(rb,0,1);W(rb,4,40);W(rb,8,1);W(rb,12,123);W(rb,16,456);W(rb,20,unchecked((int)0xfedcba98));W(rb,24,0x12345678);W(rb,28,season);W(rb,32,467);W(rb,36,53);
        var receipt=UefaNativeCoefficientProjectionImage.ReadReceipt(request,rb);Check(receipt.FullRequestSha256==request.Sha256&&receipt.CompactRequest.Length==48+467*84+53*68&&receipt.TargetMathPolicy==UefaNativeCoefficientProjectionImage.TargetMath,"receipt wrapper freezes exact full request hash compact rows and explicit modern math policy");
        foreach(int offset in new[]{0,4,8,12,16,20,24,28,32,36}){var bad=rb.ToArray();bad[offset]^=1;Refuse(()=>UefaNativeCoefficientProjectionImage.ReadReceipt(request,bad),"wrong native receipt identity field refuses offset"+offset);}
        Refuse(()=>UefaNativeCoefficientProjectionImage.ReadReceipt(request,rb.Concat(new byte[]{0}).ToArray()),"native receipt must be exact40bytes");
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeInitial(snapshot,policy,id with{OperationId=0}),"missing operation identity refuses");

        // Build a purely OWNED complete season using actual club/nation IDs.
        // The original snapshot/full/collector archive are never overwritten.
        int annualAt=UefaNativeFullImage.AnnualOffset;var shape=new UefaQualifyingShape(I(fullBytes,annualAt+12),I(fullBytes,annualAt+16),I(fullBytes,annualAt+20),I(fullBytes,annualAt+24));var graph=UefaQualificationPlan.Build(shape);
        var entrants=new List<UefaSeatedEntrant>();
        for(int n=0;n<22;n++){var node=graph.Nodes[n];for(int j=0;j<node.NewEntries;j++){
            int uid=I(fullBytes,annualAt+108+(n*128+j)*4),cup=UefaQualificationPlan.CompetitionUid(node.Key.Cup);
            int seed=Enumerable.Range(0,cup==1301394?8:cup==1301396?5:4).Single(s=>UefaAccessList.Entry(node.Key.Cup,s)==node.Key);entrants.Add(new(cup,season,seed,uid));
        }}
        var sourceClubs=root["ClubFirstTeams"]!.AsArray().Select(c=>c!.AsObject()).ToDictionary(c=>(int)c["TeamUid"]!);
        var template=sourceClubs[158]["Coefficient"]!.DeepClone().AsObject();
        int controlledAdded=0,controlledBlocks=0,controlledReassociated=0;var countries=snapshot.Ranking.Select(n=>n.NationUid).ToHashSet();
        foreach(var entrant in entrants){
            if(!sourceClubs.TryGetValue(entrant.TeamUid,out var club)){
                // Native test Full has synthetic UID roster. Add explicit toy
                // records ONLY in this owned JSON fixture; no inventory claim.
                club=sourceClubs[59].DeepClone().AsObject();club["TeamUid"]=entrant.TeamUid;club["ClubUid"]=50_000_000+entrant.TeamUid;
                club["TeamPointer"]=0x70000000+controlledAdded*0x200;club["ClubPointer"]=0x71000000+controlledAdded*0x200;
                controlledAdded++;root["ClubFirstTeams"]!.AsArray().Add(club);sourceClubs.Add(entrant.TeamUid,club);
            }
            int? association=club["AssociationNationUid"]?.GetValue<int>();
            if(association is null||!countries.Contains(association.Value)||(int)club["TeamType"]! !=0){
                club["AssociationNationUid"]=765;club["RawNationUid"]=(int)club["ClubUid"]! ==0x5747C2?770:765;
                club["TeamType"]=0;club["SeniorEligible"]=true;controlledReassociated++;
            }
            if((string)club["Coefficient"]!["Status"]! =="MISSING_EXISTING_BLOCK_NO_CREATION"){
                var value=template.DeepClone().AsObject();value["Block"]=0x60000000+controlledBlocks*0x100;club["Coefficient"]=value;controlledBlocks++;
            }
        }
        root["TeamContainer"]!["Count"]=Math.Max((int)root["TeamContainer"]!["Count"]!,sourceClubs.Count);
        root["Year"]=season+1;root["Day"]=156;root["PackedDate"]=((uint)(season+1)<<16)|156u;snapshot=Decode(root);
        int Nation(int uid)=>snapshot.Clubs.Single(c=>c.TeamUid==uid).AssociationNationUid??throw new Exception("No real association");
        var ranking=snapshot.Ranking.Select(n=>new UefaAssociationAccessInput(n.NationUid,n.FiveSeasonMilli,0)).ToArray();
        var domestic=ranking.Select(n=>new UefaDomesticSeasonInput(n.NationUid,0,season-1,UefaDomesticResultSource.CompletedCareer,
            entrants.Where(e=>Nation(e.TeamUid)==n.NationUid).Select(e=>e.TeamUid).ToArray(),null,null,snapshot.Clubs.Where(c=>c.SeniorEligible&&c.AssociationNationUid==n.NationUid).Select(c=>c.TeamUid).ToArray())).ToArray();
        var holders=entrants.Take(3).Select((e,i)=>new UefaRebalanceHolder((UefaQualifyingCup)i,e.TeamUid,Nation(e.TeamUid),false)).ToArray();
        var plan=new UefaAnnualAccessPlan(1,season,true,ranking,domestic,holders,shape,entrants.ToArray(),entrants.Select(e=>new UefaAnnualClubScore(e.TeamUid,0)).ToArray(),Array.Empty<UefaAccessMove>());
        var book=new UefaSeedingBook(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),entrants.ToArray(),holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),season-1,h.TeamUid)).ToArray()){AnnualAccessPlans=new[]{plan}};
        var native=UefaNativeFullImage.Read(fullBytes,book,true);int[] starts={0,8,16,20,22};var seen=new Dictionary<(int,int),int>();
        for(int i=0;i<I(archive,12);i++){
            int at=16+i*28,cup=I(archive,at),stage=I(archive,at+8);if(stage==0)continue;var key=(cup,stage);int row=seen.GetValueOrDefault(key);seen[key]=row+1;int tie=row/(stage==5?1:2);
            int winner=stage>=6?native.Annual!.State.Rounds.Single(r=>r.NativeStage==stage&&UefaQualificationPlan.CompetitionUid(r.Key.Cup)==cup).Results!.Single(t=>t.Tie==tie).Winner:native.Phase.Cups.Single(c=>c.Uid==cup).Winners[starts[stage-1]+tie];
            W(archive,at+24,I(archive,at+12)==winner?2:512);
        }
        var world=new UefaWorldKey(456,0,2007,1,new string('A',64),new[]{1301394,1301396,99000001});
        var state=new UefaDomainState(new(world,Array.Empty<UefaStageState>()),new(Array.Empty<UefaPairTable>(),Array.Empty<UefaFixtureState>(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),book,new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()));
        state=UefaCoefficientSeasonAccounting.BindActualArchive(state,policy,native,archive,snapshot.PackedDate);var baseline=UefaCoefficientSeasonAccounting.ReadBaseline(snapshot,season);
        var closed=UefaCoefficientSeasonAccounting.Close(policy,state,native,archive,baseline);state=UefaCoefficientSeasonAccounting.Update(state,closed,policy);
        var closeRequest=UefaNativeCoefficientProjectionImage.EncodeClosure(snapshot,state,closed.ClosedSeason,id);var bytes=closeRequest.CopyEncoded();
        Check(I(bytes,8)==2&&closeRequest.Clubs.Length==baseline.ExistingClubs.Length&&closeRequest.ClosureSha256==closed.ClosedSeason.Sha256,"closure validates exact replay and encodes complete original existing-block cohort");
        Check(closeRequest.Clubs.All(c=>c.After.Current.SequenceEqual(new byte[]{0,0})&&c.Before.RecentMilli.SequenceEqual(closed.ClosedSeason.Receipt.Clubs.Single(t=>t.TeamUid==c.TeamUid).BeforeHistory.Reverse())
            &&c.After.RecentMilli.SequenceEqual(closed.ClosedSeason.Receipt.Clubs.Single(t=>t.TeamUid==c.TeamUid).TargetHistory.Reverse())),"closure before AND after oldest-first histories reverse to native recent-first and current counters clear");
        Check(closeRequest.Nations.All(n=>n.Before.HistoryBits.SequenceEqual(snapshot.Ranking.Single(r=>r.NationUid==n.Uid).History.Select(Bits))
            &&n.After.HistoryBits.SequenceEqual(closed.ClosedSeason.Receipt.Nations.Single(r=>r.NationUid==n.Uid).TargetHistorySix.Select(Bits))&&n.After.PreviousBits==n.Before.CurrentBits),"nation six histories remain OLDEST-first and target previous cache is exact prior current");
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeClosure(snapshot,state,closed.ClosedSeason,id with{Season=season+1}),"foreign closure season refuses");
        var modified=closed.ClosedSeason with{Sha256=new string('a',64)};Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeClosure(snapshot,state,modified,id),"unvalidated caller envelope identity refuses");
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeClosure(observed,state,closed.ClosedSeason,id),"stale date/hash snapshot cannot substitute actual closure beforeimage");
        var missing=state with{Draws=state.Draws with{Fixtures=state.Draws.Fixtures.Skip(1).ToArray()}};Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeClosure(snapshot,missing,closed.ClosedSeason,id),"wire cannot bypass required closure fixture coverage replay");
        Check(UefaNativeCoefficientProjectionImage.ExpandCompact(closeRequest.CompactBytes,closeRequest.Sha256).SequenceEqual(bytes),"closed compact packet restores all targets and zero tails exactly");
        W(rb,8,2);W(rb,32,closeRequest.Clubs.Length);var closeReceipt=UefaNativeCoefficientProjectionImage.ReadReceipt(closeRequest,rb);Check(closeReceipt.ClosureSha256==closed.ClosedSeason.Sha256,"closure receipt wrapper binds exact closure hash and actual cohort");
        File.WriteAllBytes(Path.Combine(folder,"OWNED_INITIAL_REQUEST.bin"),request.CopyEncoded());File.WriteAllBytes(Path.Combine(folder,"OWNED_CLOSURE_REQUEST.bin"),bytes);
        File.WriteAllText(Path.Combine(folder,"OWNED_CLOSURE_RECEIPT.json"),JsonSerializer.Serialize(closeReceipt,new JsonSerializerOptions{WriteIndented=true}));
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="PASS_PURE_OWNED_NO_NATIVE_APPLY",Checks=passed.Count,Passed=passed,ActualExistingBlocks=467,ControlledAddedClubRecords=controlledAdded,ControlledCreatedBlocks=controlledBlocks,ControlledReassociatedRecords=controlledReassociated,ClosedCohort=closeRequest.Clubs.Length,InitialFullSha256=request.Sha256,ClosureFullSha256=closeRequest.Sha256,TargetMath=UefaNativeCoefficientProjectionImage.TargetMath},new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS",Checks=passed.Count,InitialClubs=request.Clubs.Length,ClosedClubs=closeRequest.Clubs.Length}));return 0;
    }
}
