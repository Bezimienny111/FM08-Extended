using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.Security.Cryptography;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class CoefficientProjectionReceiptsChecks
{
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static void W(byte[] b,int at,int v)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),v);
    private static uint Bits(float f)=>unchecked((uint)BitConverter.SingleToInt32Bits(f));
    public static int Main(string[] args)
    {
        string folder=args[0];Directory.CreateDirectory(folder);byte[] original=File.ReadAllBytes(args[1]),registry=File.ReadAllBytes(args[2]),fullBytes=File.ReadAllBytes(args[3]),archive=File.ReadAllBytes(args[4]);
        // OWNED pointer-free fixture rebase only; never alters source files or FM.
        W(fullBytes,UefaNativeFullImage.PhaseOffset+80,123);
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

        // Real retained bootstrap53 FLOAT rows, with explicitly OWNED older club
        // inventory only: CAPTURE has no club dataset. No process/remote access.
        if(args.Length>6){
            var capture=JsonNode.Parse(File.ReadAllBytes(args[6]))!.AsObject();var bootstrap=root.DeepClone().AsObject();
            int bootPid=capture["Pid"]!.GetValue<int>();uint bootDate=capture["PackedDate"]!.GetValue<uint>();
            bootstrap["Pid"]=bootPid;bootstrap["PackedDate"]=bootDate;bootstrap["Year"]=(int)(bootDate>>16);bootstrap["Day"]=(int)(bootDate&65535);
            bootstrap["Seeding"]=capture["Seeding"]!.DeepClone();
            // Native pointers are career-local. Keep the old owned COMP records
            // but rebind their NATION relation by exact UID to the captured rows.
            var oldPointers=root["Seeding"]!["Ranking"]!.AsArray().ToDictionary(n=>n!["NationPointer"]!.GetValue<uint>(),n=>n!["NationUid"]!.GetValue<int>());
            var bootPointers=capture["Seeding"]!["Ranking"]!.AsArray().ToDictionary(n=>n!["NationUid"]!.GetValue<int>(),n=>n!["NationPointer"]!.GetValue<uint>());
            foreach(var role in bootstrap["DomesticRoles"]!.AsArray())role!["NationPointer"]=bootPointers[role["NationUid"]!.GetValue<int>()];
            foreach(var comp in bootstrap["Competitions"]!.AsArray()){
                uint pointer=comp!["NationPointer"]!.GetValue<uint>();if(oldPointers.TryGetValue(pointer,out int nation))comp["NationPointer"]=bootPointers[nation];
            }

            byte[] bootSource=JsonSerializer.SerializeToUtf8Bytes(bootstrap);
            if(args.Length>7){bootSource=File.ReadAllBytes(args[7]);bootstrap=JsonNode.Parse(bootSource)!.AsObject();bootPid=bootstrap["Pid"]!.GetValue<int>();bootDate=bootstrap["PackedDate"]!.GetValue<uint>();}
            var fresh=UefaAnnualInputSnapshot.Read(bootSource,registry,bootPid,bootDate);
            var bootEps=fresh.ReadInitialAllocationHistoryEps(2007);
            Check(fresh.ObservedDate==new DateOnly(2006,8,1)&&fresh.NativeNextCoefficientRollover==new DateOnly(2007,6,15),"actual first-init capture date2006August1 and deadline2007June15 bind bootstrap path");
            Check(bootEps.Length==53&&bootEps.All(r=>r.HistoryIndex==5&&r.Season==2006&&r.SourceKind==UefaAnnualInputSnapshot.InitialAssociationHistoryReceipt.Preloaded
                &&r.SourceObservedDate==fresh.ObservedDate&&r.SourceProofSha256==fresh.SnapshotSha256),"actual bootstrap53 sixth F32s persist explicit NATIVE_PRELOADED EPS season2006 provenance");
            var actualRows=capture["Seeding"]!["Ranking"]!.AsArray();
            Check(bootEps.All(e=>e.NativeFloatBits==Bits(actualRows.Single(n=>n!["NationUid"]!.GetValue<int>()==e.NationUid)!["History"]![5]!.GetValue<float>())),"all53 actual sixth FLOATbits reproduced exactly without milli substitution");
            Check(bootEps.Single(e=>e.NationUid==765).PointsMilli==16625,"actual bootstrap England slot5 is16.625 not closedslot4 or running counters");
            Check(actualRows.Any(n=>n!["CurrentPointsHalfUnits"]!.GetValue<int>()!=0&&n["CurrentClubCount"]!.GetValue<int>()==0)&&bootEps.Length==53,"uninitialized nonzero native halfword/count0 does not invent current-season EPS or block verified preload");
            Refuse(()=>fresh.ReadInitialHistoryEps(2007),"ordinary history method remains strict for special bootstrap2007");
            Refuse(()=>UefaCoefficientSeasonAccounting.ReadBaseline(fresh,2007),"Accounting baseline still uses ordinary method and cannot reinterpret bootstrap as played season");
            var bootRequest=UefaNativeCoefficientProjectionImage.EncodeInitial(fresh,policy,id with{Season=2007});
            int expectedBootClubs=fresh.Clubs.Count(c=>c.SeniorEligible&&c.Coefficient.Existing&&c.AssociationNationUid is int n&&fresh.Ranking.Any(r=>r.NationUid==n));
            Check(bootRequest.Binding.Season==2007&&bootRequest.Nations.Length==53&&bootRequest.Clubs.Length==expectedBootClubs&&expectedBootClubs>0,"bootstrap EncodeInitial reaches complete actualexistingclub53nation request2007 before any native projection");
            Console.WriteLine(JsonSerializer.Serialize(new{BootstrapProjection="PASS",Pid=bootPid,Clubs=bootRequest.Clubs.Length,Nations=bootRequest.Nations.Length,SnapshotSha256=fresh.SnapshotSha256,ActualFullSnapshot=args.Length>7}));
            foreach(var n in bootRequest.Nations){float sum=0;foreach(uint bits in n.Before.HistoryBits.Take(5))sum=(float)(sum+BitConverter.Int32BitsToSingle(unchecked((int)bits)));
                Check(n.After.CurrentBits==Bits(sum)&&n.After.PreviousBits==Bits(sum)&&n.After.HistoryBits.SequenceEqual(n.Before.HistoryBits),"bootstrap projection first5 cache/history exact nation"+n.Uid);}
            Check(bootRequest.Clubs.All(c=>c.Before.Current.SequenceEqual(c.After.Current)&&c.Before.RecentMilli.SequenceEqual(c.After.RecentMilli)),"bootstrap mode1 changes cache only and never pushes club histories or current counters");
            var bootNative=new byte[40];W(bootNative,0,1);W(bootNative,4,40);W(bootNative,8,1);W(bootNative,12,123);W(bootNative,16,456);W(bootNative,20,unchecked((int)id.OperationId));W(bootNative,24,(int)(id.OperationId>>32));W(bootNative,28,2007);W(bootNative,32,bootRequest.Clubs.Length);W(bootNative,36,53);
            var bootReceipt=UefaNativeCoefficientProjectionImage.ReadReceipt(bootRequest,bootNative);
            var savedBoot=JsonSerializer.Deserialize<UefaNativeCoefficientProjectionImage.Receipt>(JsonSerializer.SerializeToUtf8Bytes(bootReceipt))!;
            Check(UefaCoefficientProjectionReceipts.ValidateStored(savedBoot,policy).CopyEncoded().SequenceEqual(bootRequest.CopyEncoded()),"bootstrap2007 constructed native40 wrapper survives saved receipt JSON and full math/hash replay");
            var persisted=JsonSerializer.SerializeToElement(new Dictionary<string,JsonElement>{[UefaCoefficientProjectionReceipts.InitialKey]=JsonSerializer.SerializeToElement(savedBoot),[UefaCoefficientProjectionReceipts.PolicyKey]=JsonSerializer.SerializeToElement(policy.ExportFrozen())});
            var roundtrip=persisted.Deserialize<Dictionary<string,JsonElement>>()!;
            Check(UefaCoefficientProjectionReceipts.ValidateStored(roundtrip[UefaCoefficientProjectionReceipts.InitialKey].Deserialize<UefaNativeCoefficientProjectionImage.Receipt>()!,roundtrip[UefaCoefficientProjectionReceipts.PolicyKey].Deserialize<byte[]>()!).Binding.Season==2007,"annual-plan receipt/policy elements preserve bootstrap2007 typed identity");
            Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeInitial(fresh,policy,id with{Season=2008}),"bootstrap guard does not authorize a later initial allocation");
            var wrong=bootstrap.DeepClone().AsObject();wrong["Seeding"]!["Ranking"]![0]!["PreviousRowCoefficient"]=0;
            var badFresh=UefaAnnualInputSnapshot.Read(JsonSerializer.SerializeToUtf8Bytes(wrong),registry,bootPid,bootDate);
            Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeInitial(badFresh,policy,id with{Season=2007}),"EncodeInitial bootstrap refuses inconsistent native previous cache");
            File.WriteAllText(Path.Combine(folder,"BOOTSTRAP_2007_RECEIPT.json"),JsonSerializer.Serialize(savedBoot));
            File.WriteAllText(Path.Combine(folder,"BOOTSTRAP_2007_EPS.json"),JsonSerializer.Serialize(bootEps));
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

        // Native40 below is CONSTRUCTED OWNED FORMAT evidence. The separate
        // x86 writer proof uses three-nation fixtures and is not recast as53.
        string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
        UefaNativeCoefficientProjectionImage.Receipt Repack(UefaNativeCoefficientProjectionImage.Receipt src,Action<byte[]> edit){
            var all=UefaNativeCoefficientProjectionImage.ExpandCompact(src.CompactRequest.ToArray(),src.FullRequestSha256);edit(all);
            int count=I(all,40),nationCount=I(all,44);var compact=all.Take(48+count*84).Concat(all.Skip(688176).Take(nationCount*68)).ToImmutableArray();
            return src with{FullRequestSha256=Hash(all),CompactRequest=compact};
        }
        var validated=UefaCoefficientProjectionReceipts.ValidateStored(receipt,policy);
        Check(validated.CopyEncoded().SequenceEqual(request.CopyEncoded()),"saved initial exact compact header48 native40 replay returns immutable complete packet");
        var detachedReceipt=JsonSerializer.Deserialize<UefaNativeCoefficientProjectionImage.Receipt>(JsonSerializer.Serialize(receipt))!;
        Check(UefaCoefficientProjectionReceipts.ValidateStored(detachedReceipt,policy.ExportFrozen()).Sha256==request.Sha256,"detached initial receipt validates frozen policy without IO");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{NativeReceiptSha256=new string('a',64)},policy),"native40 byte hash must match");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{ClubCount=receipt.ClubCount-1},policy),"typed cohort count cannot differ from header48 andnative40");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{Binding=id with{AnnualGeneration=id.AnnualGeneration+1}},policy),"typed annual generation must echo header48");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{TargetMathPolicy="guess-x87"},policy),"unrecognized target math refuses");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{SourceSnapshotSha256=new string('g',64)},policy),"invalid source digest format refuses");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{ClosureSha256=new string('a',64)},policy),"initial cannot claim closure");
        var reserved=Repack(receipt,b=>b[48+20+10]=1);Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(reserved,policy),"rehashed populated club reserved byte refuses");
        var badMath=Repack(receipt,b=>W(b,48+52+4,I(b,48+52+4)+1));Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(badMath,policy),"rehashed incorrect initial nativeINT target fails math replay");
        var wrongFive=Repack(receipt,b=>{W(b,688176+36+24,unchecked((int)Bits(wrongLast)));W(b,688176+36+28,unchecked((int)Bits(wrongLast)));});
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(wrongFive,policy),"rehashed last5includingCURRENT target rejected in favor of first5CLOSED");
        var duplicateClub=Repack(receipt,b=>W(b,48+84,I(b,48)));Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(duplicateClub,policy),"rehashed duplicate native club identity refuses");
        var nan=Repack(receipt,b=>W(b,48+20,0x7FC00000));Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(nan,policy),"rehashed nonfinite before scalar refuses");
        var negative=Repack(receipt,b=>W(b,48+20+12,-1));Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(negative,policy),"negative native history refuses");
        var current=Repack(receipt,b=>b[48+52+8]^=1);Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(current,policy),"initial cannot clear or change actual current bytes");
        var badReceipt=receipt.NativeReceipt.ToArray();badReceipt[16]^=1;Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{NativeReceipt=badReceipt.ToImmutableArray(),NativeReceiptSha256=Hash(badReceipt)},policy),"rehashed native40 foreign token still refuses exact echo");
        var fullTail=request.CopyEncoded();fullTail[48+request.Clubs.Length*84]=1;
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt with{FullRequestSha256=Hash(fullTail)},policy),"compact restore must reconstruct zero unused native rows");
        var wrongFrozen=policy.ExportFrozen();wrongFrozen[0]^=1;Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(receipt,wrongFrozen),"saved frozen policy pin is mandatory");
        Check(UefaCoefficientProjectionReceipts.ValidateStored(closeReceipt,policy,closed.ClosedSeason).Sha256==closeRequest.Sha256,"closed receipt exact typed targets match validated closure envelope");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(closeReceipt,policy),"closed native receipt cannot validate without required math envelope");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(closeReceipt with{SourceSnapshotSha256=new string('b',64)},policy,closed.ClosedSeason),"closed source snapshot must equal exact baseline snapshot pin");
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(closeReceipt with{ClosureSha256=new string('c',64)},policy,closed.ClosedSeason),"closed native confirmation requires exact closure content hash");
        var badClosed=Repack(closeReceipt,b=>W(b,48+52+4,I(b,48+52+4)+1));Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(badClosed,policy,closed.ClosedSeason),"rehashed wrong exact closure target refuses");
        var wrongOrder=Repack(closeReceipt,b=>{var first=b.AsSpan(688176,68).ToArray();b.AsSpan(688176+68,68).CopyTo(b.AsSpan(688176));first.CopyTo(b.AsSpan(688176+68));});
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(wrongOrder,policy,closed.ClosedSeason),"native nations retain exact original BEFORE pointer order");
        var wrongRecent=Repack(closeReceipt,b=>{int start=48+52+12;var history=b.AsSpan(start,20).ToArray();for(int i=0;i<5;i++)history.AsSpan(i*4,4).CopyTo(b.AsSpan(start+(4-i)*4));});
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(wrongRecent,policy,closed.ClosedSeason),"native recent history must reverse closure oldest history exactly");
        var closeCurrent=Repack(closeReceipt,b=>b[48+52+8]=1);Refuse(()=>UefaCoefficientProjectionReceipts.ValidateStored(closeCurrent,policy,closed.ClosedSeason),"closed target must clear both native current bytes");
        var cloneBytes=validated.CopyEncoded();cloneBytes[0]=0;Check(I(validated.CopyEncoded(),0)==1,"validated request bytes cannot alias mutable callers");
        var extra=state.Accounting.Extra is null?new Dictionary<string,JsonElement>():new(state.Accounting.Extra);extra["KeepMe"]=JsonSerializer.SerializeToElement(new{Note="untouched",Number=73});
        var source=state with{Accounting=state.Accounting with{Extra=extra},UnknownSections=new Dictionary<int,byte[]>{{9874,new byte[]{1,2,3}}}};
        var stored=UefaCoefficientProjectionReceipts.StoreClosed(source,closeReceipt,policy);
        Check(!source.Accounting.Extra!.ContainsKey(UefaCoefficientProjectionReceipts.ClosedKey)&&stored.Accounting.Extra!["KeepMe"].GetRawText()==source.Accounting.Extra["KeepMe"].GetRawText(),"store returns cloned state and preserves unrelated accounting keys");
        Check(!ReferenceEquals(stored.Accounting,source.Accounting)&&!ReferenceEquals(stored.UnknownSections[9874],source.UnknownSections[9874])&&stored.UnknownSections[9874].SequenceEqual(source.UnknownSections[9874]),"store detaches arrays and unknown sections with exact bytes");
        UefaCoefficientProjectionReceipts.ValidateState(stored);Check(true,"stored mode2 fully replays actual closure scores and ledger");
        UefaCoefficientProjectionReceipts.AssertClosedCommit(stored,closeReceipt,closed.ClosedSeason.Receipt.SourceFullSha256,id.Epoch,id.OwnerToken,season);Check(true,"prepare commit asserts exact stored receipt source Full and owner identity");
        Refuse(()=>UefaCoefficientProjectionReceipts.AssertClosedCommit(source,closeReceipt,closed.ClosedSeason.Receipt.SourceFullSha256,id.Epoch,id.OwnerToken,season),"math closure without retained native confirmation cannot commit");
        Refuse(()=>UefaCoefficientProjectionReceipts.AssertClosedCommit(stored,closeReceipt,new string('a',64),id.Epoch,id.OwnerToken,season),"wrong current source Full hash refuses commit");
        Refuse(()=>UefaCoefficientProjectionReceipts.AssertClosedCommit(stored,closeReceipt,closed.ClosedSeason.Receipt.SourceFullSha256,id.Epoch+1,id.OwnerToken,season),"stale native epoch refuses commit");
        Refuse(()=>UefaCoefficientProjectionReceipts.AssertClosedCommit(stored,closeReceipt,closed.ClosedSeason.Receipt.SourceFullSha256,id.Epoch,id.OwnerToken+1,season),"foreign owner token refuses commit");
        Check(JsonSerializer.Serialize(stored)==JsonSerializer.Serialize(UefaCoefficientProjectionReceipts.StoreClosed(stored,closeReceipt,policy)),"same season exact repeated receipt idempotent no duplicate");
        var newIdentity=id with{OperationId=id.OperationId+1};var newRequest=new UefaNativeCoefficientProjectionImage.Request(closeRequest.ProjectionMode,newIdentity,closeRequest.SourceSnapshotSha256,closeRequest.ClosureSha256,closeRequest.Clubs,closeRequest.Nations);
        var newNative=closeReceipt.NativeReceipt.ToArray();W(newNative,20,unchecked((int)newIdentity.OperationId));W(newNative,24,(int)(newIdentity.OperationId>>32));var conflict=UefaNativeCoefficientProjectionImage.ReadReceipt(newRequest,newNative);
        Refuse(()=>UefaCoefficientProjectionReceipts.StoreClosed(stored,conflict,policy),"same money/targets but rewritten operation identity cannot replace retained receipt");
        var brokenState=stored with{Draws=stored.Draws with{Fixtures=stored.Draws.Fixtures.Skip(1).ToArray()}};Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(brokenState),"retained native40 never bypasses full actual score coverage replay");
        var duplicates=stored.Accounting.Extra!.ToDictionary(p=>p.Key,p=>p.Value);duplicates[UefaCoefficientProjectionReceipts.ClosedKey]=JsonSerializer.SerializeToElement(new[]{closeReceipt,closeReceipt});
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(stored with{Accounting=stored.Accounting with{Extra=duplicates}}),"duplicate stored season refuses");
        var missingClosure=stored.Accounting.Extra!.ToDictionary(p=>p.Key,p=>p.Value);missingClosure.Remove(UefaCoefficientSeasonAccounting.ClosureKey);
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(stored with{Accounting=stored.Accounting with{Extra=missingClosure}}),"stored closed native confirmation cannot lose required math envelope");
        var noReceipts=source with{Accounting=source.Accounting with{Extra=null}};UefaCoefficientProjectionReceipts.ValidateState(noReceipts);Check(true,"legacy absence remains allowed for publication caller to gate separately");
        var initialExtras=new Dictionary<string,JsonElement>{{UefaCoefficientProjectionReceipts.InitialKey,JsonSerializer.SerializeToElement(receipt)},{UefaCoefficientProjectionReceipts.PolicyKey,JsonSerializer.SerializeToElement(policy.ExportFrozen())}};
        var initialState=source with{Seeding=source.Seeding with{AnnualAccessPlans=new[]{plan with{Extra=initialExtras}}}};UefaCoefficientProjectionReceipts.ValidateState(initialState);Check(true,"initial annual receipt plus compact frozen policy validates without closed receipt store");
        var missingInitialPolicy=new Dictionary<string,JsonElement>{{UefaCoefficientProjectionReceipts.InitialKey,JsonSerializer.SerializeToElement(receipt)}};
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(initialState with{Seeding=initialState.Seeding with{AnnualAccessPlans=new[]{plan with{Extra=missingInitialPolicy}}}}),"unpaired initial native receipt/policy refuses");
        var unknownReceipt=JsonNode.Parse(JsonSerializer.Serialize(receipt))!.AsObject();unknownReceipt["Unreviewed"]=1;
        var unknownExtras=new Dictionary<string,JsonElement>(initialExtras){{"KeepInitial",JsonSerializer.SerializeToElement(9)}};unknownExtras[UefaCoefficientProjectionReceipts.InitialKey]=JsonSerializer.SerializeToElement(unknownReceipt);
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(initialState with{Seeding=initialState.Seeding with{AnnualAccessPlans=new[]{plan with{Extra=unknownExtras}}}}),"populated unknown saved receipt fields refuse");
        var targetExtras=new Dictionary<string,JsonElement>{{UefaCoefficientProjectionReceipts.InitialKey,JsonSerializer.SerializeToElement(closeReceipt)},{UefaCoefficientProjectionReceipts.PolicyKey,JsonSerializer.SerializeToElement(policy.ExportFrozen())}};
        var targetPlan=plan with{Season=season+1,Extra=targetExtras};var pendingTarget=source with{Seeding=source.Seeding with{AnnualAccessPlans=new[]{plan,targetPlan}}};
        Refuse(()=>UefaCoefficientProjectionReceipts.ValidateState(pendingTarget),"target plan cannot publish ordinary receipt without accounting confirmation");
        var withTarget=UefaCoefficientProjectionReceipts.StoreClosed(pendingTarget,closeReceipt,policy);UefaCoefficientProjectionReceipts.ValidateState(withTarget);Check(true,"atomic StoreClosed accepts matching pending target-plan receipt and retains before publication");

        // Explicit OWNED second-season translation of the pointer-free fixture;
        // not an FM season, historical result import or native execution claim.
        int secondSeason=season+1;var secondFullBytes=fullBytes.ToArray();W(secondFullBytes,8,secondSeason);
        W(secondFullBytes,UefaNativeFullImage.AnnualOffset+8,secondSeason);W(secondFullBytes,UefaNativeFullImage.ProposalOffset+4,secondSeason);
        W(secondFullBytes,UefaNativeFullImage.PhaseOffset+80,(int)id.Epoch+1);
        var secondPlan=plan with{Season=secondSeason,Entrants=plan.Entrants.Select(e=>e with{Season=secondSeason}).ToArray(),Extra=null};
        var secondBook=stored.Seeding with{AnnualAccessPlans=new[]{plan,secondPlan},Seated=stored.Seeding.Seated.Concat(secondPlan.Entrants).ToArray()};
        var secondFull=UefaNativeFullImage.Read(secondFullBytes,secondBook,true);var secondArchive=archive.ToArray();W(secondArchive,8,secondSeason);
        for(int i=0;i<I(secondArchive,12);i++){int at=16+i*28;W(secondArchive,at+4,secondSeason);uint oldDate=U(secondArchive,at+20);W(secondArchive,at+20,unchecked((int)(((oldDate>>16)+1)<<16|(oldDate&65535))));}
        uint secondDate=((uint)(secondSeason+1)<<16)|(snapshot.PackedDate&65535);
        var secondBefore=new UefaCoefficientSeasonAccounting.Baseline(Hash(System.Text.Encoding.UTF8.GetBytes("OWNED second season snapshot")),secondSeason,secondDate,
            closed.ClosedSeason.Receipt.Nations.Select(n=>new UefaCoefficientSeasonAccounting.NationBefore(n.NationUid,secondSeason-1,n.TargetHistorySix.ToArray(),n.TargetRankingBits,n.BeforeRankingBits)).ToArray(),
            closed.ClosedSeason.Receipt.Clubs.Select(c=>new UefaCoefficientSeasonAccounting.ClubBefore(c.TeamUid,c.NationUid,c.TargetHistory.ToArray(),c.TargetPointsBits,c.TargetStoredMilli)).ToArray());
        var secondActual=UefaCoefficientSeasonAccounting.BindActualArchive(stored with{Seeding=secondBook},policy,secondFull,secondArchive,secondDate);
        var secondMath=UefaCoefficientSeasonAccounting.Close(policy,secondActual,secondFull,secondArchive,secondBefore);
        var secondState=UefaCoefficientSeasonAccounting.Update(secondActual,secondMath,policy);
        var secondId=id with{Season=secondSeason,Epoch=id.Epoch+1,AnnualGeneration=id.AnnualGeneration+1,CommandSerial=id.CommandSerial+1,OperationId=id.OperationId+1};
        var secondTargets=secondMath.ClosedSeason.Receipt.Clubs.ToDictionary(c=>c.TeamUid);var secondOld=secondBefore.ExistingClubs.ToDictionary(c=>c.TeamUid);
        var secondClubs=closeRequest.Clubs.Select(c=>{var b=secondOld[c.TeamUid];var t=secondTargets[c.TeamUid];return c with{
            Before=new(b.PointsBits,b.StoredMilli,ImmutableArray.Create((byte)0,(byte)0),b.OldestFirstMilli.Reverse().ToImmutableArray()),
            After=new(t.TargetPointsBits,t.TargetStoredMilli,ImmutableArray.Create((byte)0,(byte)0),t.TargetHistory.Reverse().ToImmutableArray())};}).ToImmutableArray();
        var secondNationTargets=secondMath.ClosedSeason.Receipt.Nations.ToDictionary(n=>n.NationUid);
        var secondNations=secondBefore.Nations.Select(b=>{var t=secondNationTargets[b.NationUid];return new UefaNativeCoefficientProjectionImage.Nation(b.NationUid,
            new(b.HistorySix.Select(Bits).ToImmutableArray(),b.RankingBits,b.PreviousRankingBits),new(t.TargetHistorySix.Select(Bits).ToImmutableArray(),t.TargetRankingBits,b.RankingBits));}).ToImmutableArray();
        var secondRequest=new UefaNativeCoefficientProjectionImage.Request(UefaNativeCoefficientProjectionImage.Mode.ClosureExact,secondId,secondBefore.SnapshotSha256,secondMath.ClosedSeason.Sha256,secondClubs,secondNations);
        var secondEcho=closeReceipt.NativeReceipt.ToArray();W(secondEcho,12,(int)secondId.Epoch);W(secondEcho,20,unchecked((int)secondId.OperationId));W(secondEcho,24,(int)(secondId.OperationId>>32));W(secondEcho,28,secondSeason);
        var secondReceipt=UefaNativeCoefficientProjectionImage.ReadReceipt(secondRequest,secondEcho);var twoYears=UefaCoefficientProjectionReceipts.StoreClosed(secondState,secondReceipt,policy);
        var history=twoYears.Accounting.Extra![UefaCoefficientProjectionReceipts.ClosedKey].Deserialize<UefaNativeCoefficientProjectionImage.Receipt[]>()!;
        Check(history.Length==2&&history[0].Binding.Season==season&&history[1].Binding.Season==secondSeason&&JsonSerializer.Serialize(history[0])==JsonSerializer.Serialize(closeReceipt),"second closed receipt appends while preserving exact previous season confirmation");
        Check(twoYears.Accounting.Extra["KeepMe"].GetRawText()==stored.Accounting.Extra!["KeepMe"].GetRawText(),"second append retains unrelated accounting extension");
        UefaCoefficientProjectionReceipts.ValidateState(twoYears);Check(true,"two closed seasons replay all actual owned score archives and policies");
        Check(JsonSerializer.Serialize(UefaCoefficientProjectionReceipts.StoreClosed(twoYears,closeReceipt,policy))==JsonSerializer.Serialize(twoYears),"old exact receipt remains idempotent after later season without truncating history");
        UefaCoefficientProjectionReceipts.AssertClosedCommit(twoYears,secondReceipt,secondMath.ClosedSeason.Receipt.SourceFullSha256,secondId.Epoch,secondId.OwnerToken,secondSeason);Check(true,"second-year commit binds its own source Full epoch and native echo");
        File.WriteAllText(Path.Combine(folder,"STORED_NATIVE_PROJECTION_TWO_YEARS.json"),JsonSerializer.Serialize(twoYears));

        File.WriteAllText(Path.Combine(folder,"STORED_NATIVE_PROJECTION_STATE.json"),JsonSerializer.Serialize(stored));

        File.WriteAllBytes(Path.Combine(folder,"OWNED_INITIAL_REQUEST.bin"),request.CopyEncoded());File.WriteAllBytes(Path.Combine(folder,"OWNED_CLOSURE_REQUEST.bin"),bytes);
        File.WriteAllText(Path.Combine(folder,"OWNED_CLOSURE_RECEIPT.json"),JsonSerializer.Serialize(closeReceipt,new JsonSerializerOptions{WriteIndented=true}));
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="PASS_PURE_OWNED_SAVED_RECEIPT_CONSISTENCY_NOT_NATIVE_GAME_PROOF",Checks=passed.Count,Passed=passed,ActualExistingBlocks=467,ControlledAddedClubRecords=controlledAdded,ControlledCreatedBlocks=controlledBlocks,ControlledReassociatedRecords=controlledReassociated,ClosedCohort=closeRequest.Clubs.Length,InitialFullSha256=request.Sha256,ClosureFullSha256=closeRequest.Sha256,TargetMath=UefaNativeCoefficientProjectionImage.TargetMath},new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS",Checks=passed.Count,InitialClubs=request.Clubs.Length,ClosedClubs=closeRequest.Clubs.Length}));return 0;
    }
}
