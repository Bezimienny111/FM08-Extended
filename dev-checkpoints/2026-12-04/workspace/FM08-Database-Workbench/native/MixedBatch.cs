using System;
using System.IO;
using System.Linq;
using System.Collections;
using System.Collections.Generic;
using System.Web.Script.Serialization;
using System.Security.Cryptography;

public partial class FM08_Database_Editor {
 sealed class MBAction {
  public Dictionary<string,object> Row;public string Op;public int Uid,Person,Owner,Payload,ContractLen,OwnerTeam,TargetTeam,OwnerTargetTeam,Ca,Pa;
  public PersonDetails P;public DateTime When;public NativeLoanWriteRequest Loan;
 }
 sealed class MBEdit {public int At,Remove;public byte[] Add;}
 static bool MBTransferLoan(string op) {return op=="transfer-loan"||op=="loan-return-transfer-loan";}
 static bool MBNewLoan(string op) {return op=="loan"||MBTransferLoan(op)||op=="loan-return-loan";}
 static bool MBTransfers(string op) {return op=="transfer"||MBTransferLoan(op)||op=="loan-return-transfer";}
 static bool MBReleases(string op) {return op=="release"||op=="loan-return-release";}
 static bool MBReturns(string op) {return op=="loan-return"||op=="loan-return-transfer"||op=="loan-return-release"||op=="loan-return-transfer-loan"||op=="loan-return-loan";}
 static DateTime MBDate(object value) {
  var date=DateTime.ParseExact(Convert.ToString(value),"yyyy-MM-dd",System.Globalization.CultureInfo.InvariantCulture);
  if(date.Year<1900||date.Year>2100)throw new InvalidDataException("Invalid FM snapshot date");return date;
 }
 static PlayerRecord MBPlayer(MBAction a) {return new PlayerRecord{Id=a.Uid,PersonOffset=a.P.PersonOffset,ClubIdOffset=a.Owner,ClubId=a.OwnerTeam,
  NationIdOffset=a.P.NationIdOffset,FirstNameIdOffset=a.P.FirstNameIdOffset,LastNameIdOffset=a.P.LastNameIdOffset,CommonNameIdOffset=a.P.CommonNameIdOffset,
  BirthDateOffset=a.P.BirthDateOffset,CA=a.P.CA,PA=a.P.PA,WeeklyWage=a.P.WeeklyWage,ContractExpires=a.P.ContractExpires,SquadNumber=a.P.SquadNumber};}
 static byte[] MBHashEdits(byte[] original,List<MBEdit> edits) {
  using(var hash=SHA256.Create()) {
   int from=0;
   foreach(var e in edits.OrderBy(e=>e.At)) {
    if(e.At<from||e.At+e.Remove>original.Length)throw new InvalidDataException("Overlapping/out-of-range planned edits");
    hash.TransformBlock(original,from,e.At-from,original,from);
    hash.TransformBlock(e.Add,0,e.Add.Length,e.Add,0);from=e.At+e.Remove;
   }
   hash.TransformBlock(original,from,original.Length-from,original,from);hash.TransformFinalBlock(new byte[0],0,0);return hash.Hash;
  }
 }
 static byte[] MBServerOutsideRelations(byte[] server,int count,bool retirement=false) {
  var spans=ParseNativeClubDivisions(server,count).Values.Select(t=>Tuple.Create(t.RosterOffset,2+4*BitConverter.ToUInt16(server,t.RosterOffset))).ToList();
  int loans=FindNativeLoanTable(server,count);spans.Add(Tuple.Create(loans,4+32*BitConverter.ToInt32(server,loans)));
  if(retirement) {
   int at=FindRetirementTable(server);if(at<0)throw new InvalidDataException("Missing retirement table");
   spans.Add(Tuple.Create(at+12,5+18*BitConverter.ToInt32(server,at+12)));
   int future;var rows=ReadOnlyFuture.Parse(server,count,new HashSet<int>(ParseNativeClubDivisions(server,count).Keys),out future);
   spans.Add(Tuple.Create(future,4+35*rows.Count));
  }
  using(var hash=SHA256.Create()) {
   int from=0;
   foreach(var s in spans.OrderBy(s=>s.Item1)) {
    if(s.Item1<from||s.Item1+s.Item2>server.Length)throw new InvalidDataException("Overlapping SERVER relation spans");
    hash.TransformBlock(server,from,s.Item1-from,server,from);from=s.Item1+s.Item2;
   }
   hash.TransformBlock(server,from,server.Length-from,server,from);hash.TransformFinalBlock(new byte[0],0,0);return hash.Hash;
  }
 }
 static byte[] MBDropRetiredFutures(byte[] server,int count,HashSet<int> persons) {
  int header;var rows=ReadOnlyFuture.Parse(server,count,new HashSet<int>(ParseNativeClubDivisions(server,count).Keys),out header);
  var keep=rows.Where(r=>!persons.Contains(r.PersonIndex)).ToArray();if(keep.Length==rows.Count)return server;
  var data=new byte[4+35*keep.Length];BitConverter.GetBytes(keep.Length).CopyTo(data,0);
  for(int i=0;i<keep.Length;++i){Buffer.BlockCopy(server,keep[i].Offset,data,4+35*i,35);BitConverter.GetBytes(i).CopyTo(data,4+35*i+27);}
  return ApplyNativeBulkEdits(server,new List<NativeBulkEdit>{new NativeBulkEdit{Offset=header,Removed=4+35*rows.Count,Added=data}});
 }
 static Dictionary<string,int> MBRetirementSpans(byte[] server,int count) {
  int at=FindRetirementTable(server);if(at<0)throw new InvalidDataException("Missing retirement span");
  int n=BitConverter.ToInt32(server,at+12);var seen=new HashSet<int>();
  for(int i=0;i<n;++i){int row=at+17+18*i,uid=BitConverter.ToInt32(server,row);if(uid==0||uid< -1||(uid>0&&!seen.Add(uid))||BitConverter.ToInt32(server,row+9)!=i)throw new InvalidDataException("Duplicate retirement UID or row identity");}
  int future;var rows=ReadOnlyFuture.Parse(server,count,new HashSet<int>(ParseNativeClubDivisions(server,count).Keys),out future);
  return new Dictionary<string,int>{{"RetirementStart",at},{"RetirementCount",n},{"FutureStart",future},{"FutureCount",rows.Count}};
 }
 public static void WorkbenchMixedFixture(string planFile) {
  WorkbenchMixedFixturePlan(ReadWorkbenchFixturePlan(planFile));
 }
 public static void WorkbenchMixedFixturePlan(Dictionary<string,object> plan) {
  var json=new JavaScriptSerializer();json.MaxJsonLength=32*1024*1024;
  if(Convert.ToString(plan["purpose"])!="TECHNICAL_FIXTURE_NOT_FOR_RELEASE"||Convert.ToString(plan["operation"])!="mixed")throw new InvalidDataException("Explicit mixed technical fixture required");
  string source=Convert.ToString(plan["source"]),output=Convert.ToString(plan["native_output"]);
  if(Directory.Exists(output)||File.Exists(output)||Path.GetFullPath(output).StartsWith(Path.GetFullPath(source)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("Expected new mixed output outside source");
  byte[] people=DecompressFile(Path.Combine(source,"people_db.dat")),server=DecompressFile(Path.Combine(source,"server_db.dat"));
  int count=BitConverter.ToInt32(people,0);var teams=ParseNativeClubDivisions(server,count);
  var sourceRows=((ArrayList)plan["actions"]).Cast<object>().Select(NBDict).ToArray();
  bool hasDestinations=sourceRows.Any(r=>TGFields(Convert.ToString(r["operation"])).Length!=0);
  byte[] client=hasDestinations?DecompressFile(Path.Combine(source,"client_db.dat")):null;
  int checkedDestinations=TGValidateDestinations(plan,server,client,teams,sourceRows);
  var byUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(server,t.Footer+4),t=>t.ClubIndex);
  var details=WorkbenchDetails(people,server);var loans=ParseNativeLoans(server,count).ToLookup(l=>l.PersonIndex);
  int futureHeader;var futures=ReadOnlyFuture.Parse(server,count,new HashSet<int>(teams.Keys),out futureHeader).ToLookup(f=>f.PersonIndex);
  var retired=ParseRetirements(server);var actions=new List<MBAction>();var uids=new HashSet<int>();var ids=new HashSet<string>();
  var clubActions=new List<Dictionary<string,object>>();var clubUids=new HashSet<int>();
  var managerActions=new List<Dictionary<string,object>>();
  foreach(Dictionary<string,object> row in (ArrayList)plan["actions"]) {
   int uid=Convert.ToInt32(row["uid"]);string op=Convert.ToString(row["operation"]),id=Convert.ToString(row["action_id"]);
   if(op=="manager") {
    if(string.IsNullOrWhiteSpace(id)||!ids.Add(id)||uid<=0)throw new InvalidDataException("Invalid manager action identity");
    managerActions.Add(row);continue;
   }
   if(op=="club-name") {
    if(string.IsNullOrWhiteSpace(id)||!ids.Add(id)||!clubUids.Add(uid)||!byUid.ContainsKey(uid))throw new InvalidDataException("Invalid/duplicate club-name action");
    MBDate(row["effective_date_fm"]);clubActions.Add(row);continue;
   }
   if(!new[]{"transfer","release","loan","loan-update","loan-return","ability","names","retirement","transfer-loan","loan-return-transfer","loan-return-release","loan-return-transfer-loan","loan-return-loan"}.Contains(op)||string.IsNullOrWhiteSpace(id)||!ids.Add(id)||!uids.Add(uid)||!details.ContainsKey(uid))throw new InvalidDataException("Unverified/duplicate mixed action identity");
   if(op=="loan-return-loan"){
    var required=new HashSet<string>(new[]{"action_id","operation","depends_on","uid","expected_owner_uid","target_uid","loan_record_uid","start_date_fm","end_date_fm","can_recall","squad_number","wage_contribution","fee_to_buy_raw","expected_loan_record_index","expected_loan_uid","return_date_fm"});
    if(!required.SetEquals(row.Keys)||!(row["uid"] is int)||!(row["expected_owner_uid"] is int)||!(row["expected_loan_record_index"] is int)||!(row["expected_loan_uid"] is int))throw new InvalidDataException("Exact typed return-new-loan fields required");
   }
   var p=details[uid];int start=p.PersonOffset-15,person=BitConverter.ToInt32(people,start);
   int footer=FindNativeBytes(people,BitConverter.GetBytes(person).Concat(BitConverter.GetBytes(uid)).ToArray(),start+19,Math.Min(4096,people.Length-start-19));
   if(start<16||person<0||person>=count||people[start+4]!=2||p.UniqueId!=uid||footer<=start+19)throw new InvalidDataException("Mixed typed PLAYER identity differs");
   if(op=="names") {MBDate(row["effective_date_fm"]);actions.Add(new MBAction{Row=row,Op=op,Uid=uid,Person=person,P=p});continue;}
   if(op=="ability") {
    int ca=Convert.ToInt32(row["ca"]),pa=Convert.ToInt32(row["pa"]);
    if(p.CA!=Convert.ToInt32(row["expected_ca"])||p.PA!=Convert.ToInt32(row["expected_pa"])
      ||BitConverter.ToInt16(people,p.PersonOffset-4)!=p.CA||BitConverter.ToInt16(people,p.PersonOffset-2)!=p.PA
      ||ca<0||ca>200||pa<-10||pa>200||(pa>0&&pa<ca))throw new InvalidDataException("Mixed CA/PA pre-state or range differs");
    MBDate(row["effective_date_fm"]);
    actions.Add(new MBAction{Row=row,Op=op,Uid=uid,Person=person,P=p,Ca=ca,Pa=pa});continue;
   }
   int ownerUid=Convert.ToInt32(row["expected_owner_uid"]);
   if(op=="retirement") {
    string expected=row["expected_retirement_date_fm"]==null?null:Convert.ToString(row["expected_retirement_date_fm"]);
    string actual=retired.ContainsKey(uid)?retired[uid].ToString("yyyy-MM-dd"):null;
    if(expected!=actual)throw new InvalidDataException("Mixed expected retirement date differs");
    var when=MBDate(row["effective_date_fm"]);
    if(ownerUid==-1) {
     int free=FindNativeFreePlayerClubOffset(people,start,footer,p.NationIdOffset);
     if(free<start+19||free>footer-28||FindNativePersonClubOffset(people,start,footer,person,p.NationIdOffset,p.ClubIdOffset)>0)throw new InvalidDataException("Mixed retirement free PLAYER differs");
     actions.Add(new MBAction{Row=row,Op=op,Uid=uid,Person=person,P=p,Owner=-1,OwnerTeam=-1,When=when});continue;
    }
   }
   if(!byUid.ContainsKey(ownerUid)||(retired.ContainsKey(uid)&&op!="retirement"))throw new InvalidDataException("Mixed owner/retirement requires review");
   int owner=FindNativePersonClubOffset(people,start,footer,person,p.NationIdOffset,p.ClubIdOffset);
   if(owner<=start||people[owner+27]!=1||BitConverter.ToInt32(people,owner)!=byUid[ownerUid])throw new InvalidDataException("Mixed expected owner differs");
   int payload=GetNativeClubContractOffset(people,owner+28,footer,person),length=GetNativeContractLength(people,owner+28,footer,person);
   if(payload<0||length<=0)throw new InvalidDataException("Unsupported mixed contract");
   int target=-1;
   if(row.ContainsKey("target_uid")) {
    int targetUid=Convert.ToInt32(row["target_uid"]);
    if((targetUid==ownerUid&&!MBTransferLoan(op))||!byUid.ContainsKey(targetUid))throw new InvalidDataException("Invalid mixed target TEAM");target=byUid[targetUid];
   }
   int ownerTarget=target;
   if(MBTransferLoan(op)){
    int newOwner=Convert.ToInt32(row["owner_target_uid"]);
    if(newOwner==ownerUid||!byUid.ContainsKey(newOwner)||byUid[newOwner]==target)throw new InvalidDataException("Invalid compound owner/borrower TEAMs");
    ownerTarget=byUid[newOwner];
   }
   actions.Add(new MBAction{Row=row,Op=op,Uid=uid,Person=person,P=p,Owner=owner,Payload=payload,ContractLen=length,OwnerTeam=byUid[ownerUid],TargetTeam=target,OwnerTargetTeam=ownerTarget});
  }
  if(actions.Count+clubActions.Count+managerActions.Count==0)throw new InvalidDataException("Empty mixed batch");
  var managerPersons=new HashSet<int>(managerActions.SelectMany(a=>new[]{Convert.ToInt32(a["uid"]),Convert.ToInt32(a["expected_target_manager_uid"])}).Where(uid=>uid>0));
  if(managerPersons.Any(uid=>uids.Contains(uid)))throw new InvalidDataException("Manager and PLAYER share PERSON identity; chronological composition requires review");
  // Plan on original source coordinates. Apply after player helpers, rebinding
  // typed manager frames after variable PERSON/TEAM edits without rereading files.
  var managerBefore=managerActions.Count==0?null:WBPrepareManagerBuffers(people,server,managerActions);
  var relationActions=actions.Where(a=>a.Op!="ability"&&a.Op!="names"&&a.OwnerTeam>=0).ToList();
  var families=relationActions.Count==0?new Dictionary<int,int>():ResolveNativeClubContractReferences(server,count,relationActions.Select(a=>a.OwnerTeam).Concat(actions.Where(a=>MBTransfers(a.Op)).Select(a=>a.OwnerTargetTeam)).Distinct());
  var membership=actions.ToDictionary(a=>a.Person,a=>new List<int>());
  foreach(var t in teams.Values)for(int i=0;i<BitConverter.ToUInt16(server,t.RosterOffset);i++) {
   int person=BitConverter.ToInt32(server,t.RosterOffset+2+4*i);if(membership.ContainsKey(person))membership[person].Add(t.ClubIndex);
  }
  foreach(var a in actions.Where(a=>a.Op=="retirement"&&a.OwnerTeam==-1))if(membership[a.Person].Count!=0)throw new InvalidDataException("Retirement free PLAYER has unexplained roster");
  bool hasNames=actions.Any(a=>a.Op=="names");
  if(hasNames!=plan.ContainsKey("name_plan"))throw new InvalidDataException("NAME actions require own bound plan");
  bool hasClubs=clubActions.Count!=0;
  if(hasClubs!=plan.ContainsKey("club_name_plan"))throw new InvalidDataException("Club names require own source-bound patch");
  if(client==null&&(actions.Any(a=>MBNewLoan(a.Op))||hasNames||hasClubs))client=DecompressFile(Path.Combine(source,"client_db.dat"));var newIds=new HashSet<int>();
  var nameBatch=hasNames?WBPrepareNameBatch(people,server,client,actions.Where(a=>a.Op=="names").ToList(),NBDict(plan["name_plan"])):null;
  var clubBatch=hasClubs?WBPrepareClubNames(server,client,count,clubActions,NBDict(plan["club_name_plan"])):null;
  foreach(var a in relationActions) {
   if(BitConverter.ToInt32(people,a.Payload+31)!=families[a.OwnerTeam]||membership[a.Person].Count!=1||membership[a.Person][0]!=a.OwnerTeam)throw new InvalidDataException("Mixed FAMILY/roster pre-state requires review");
   var existing=loans[a.Person].ToArray();var row=a.Row;
   if(a.Op=="retirement"){a.When=MBDate(row["effective_date_fm"]);continue;}
   if(MBTransfers(a.Op)||MBReleases(a.Op)) {
    if((!MBReturns(a.Op)&&existing.Length!=0)||futures[a.Person].Any())throw new InvalidDataException("Mixed transfer/release has unresolved loan/future");
    a.When=MBDate(row["effective_date_fm"]);
    if((MBTransfers(a.Op))&&(!a.P.ContractExpires.HasValue||a.When>a.P.ContractExpires.Value))throw new InvalidDataException("Mixed transfer needs valid existing contract");
   }
   if(MBReturns(a.Op)) {
    if(a.Op=="loan-return-loan")a.When=MBDate(row["start_date_fm"]);
    var returned=MBDate(row[a.Op=="loan-return"?"effective_date_fm":"return_date_fm"]);
    if(a.Op=="loan-return")a.When=returned;
    if(existing.Length!=1||existing[0].RecordIndex!=Convert.ToInt32(row["expected_loan_record_index"])||existing[0].UniqueId!=Convert.ToInt32(row["expected_loan_uid"])||returned<existing[0].StartDate||returned>a.When)throw new InvalidDataException("Mixed return identity/date differs");
   }
   if(MBNewLoan(a.Op)||a.Op=="loan-update") {
    int recordUid,recordIndex=-1;
    if(a.Op=="loan-update") {
     recordUid=Convert.ToInt32(row["expected_loan_uid"]);recordIndex=Convert.ToInt32(row["expected_loan_record_index"]);
     if(existing.Length!=1||existing[0].RecordIndex!=recordIndex||existing[0].UniqueId!=recordUid)throw new InvalidDataException("Mixed existing loan identity differs");
    } else {
     recordUid=Convert.ToInt32(row["loan_record_uid"]);
     if(existing.Length!=(MBReturns(a.Op)?1:0)||recordUid<1800000000||recordUid>=2100000000||!newIds.Add(recordUid)||new NativeStaffIdPool(recordUid,recordUid+1,people,server,client).Allocate(1)!=recordUid)throw new InvalidDataException("Mixed new loan UID collision/pre-state");
    }
    var from=MBDate(row["start_date_fm"]);var until=MBDate(row["end_date_fm"]);
    if((MBTransferLoan(a.Op)&&a.When>from)||from>until||!a.P.ContractExpires.HasValue||until>a.P.ContractExpires.Value||futures[a.Person].Any(f=>from<=f.Date&&f.Date<=until))throw new InvalidDataException("Mixed loan dates overlap owner change/expiry");
    if(!(row["can_recall"] is bool)||!(row["squad_number"] is int)||!(row["wage_contribution"] is int)||!(row["fee_to_buy_raw"] is int))throw new InvalidDataException("Explicit typed loan terms required");
    a.Loan=new NativeLoanWriteRequest{PersonIndex=a.Person,ClubId=a.TargetTeam,UniqueId=recordUid,ExpectedRecordIndex=recordIndex,StartDate=from,EndDate=until,
     CanBeRecalled=Convert.ToBoolean(row["can_recall"]),SquadNumber=Convert.ToByte(row["squad_number"]),WageContribution=Convert.ToByte(row["wage_contribution"]),FeeToBuyRaw=Convert.ToInt32(row["fee_to_buy_raw"])};
   }
  }
  bool hasRetirement=actions.Any(a=>a.Op=="retirement");
  var retirementBefore=hasRetirement?MBRetirementSpans(server,count):null;
  var edits=new List<MBEdit>();
  if(managerBefore!=null)edits.AddRange(managerBefore.PeopleEdits.Select(e=>new MBEdit{At=e.Offset,Remove=e.Removed,Add=e.Added}));
  if(nameBatch!=null)edits.AddRange(nameBatch.People);
  foreach(var a in actions.Where(a=>a.Op=="ability")) {
   edits.Add(new MBEdit{At=a.P.PersonOffset-4,Remove=2,Add=BitConverter.GetBytes((short)a.Ca)});
   edits.Add(new MBEdit{At=a.P.PersonOffset-2,Remove=2,Add=BitConverter.GetBytes((short)a.Pa)});
  }
  foreach(var a in actions.Where(a=>MBTransfers(a.Op))) {
   edits.Add(new MBEdit{At=a.Owner,Remove=4,Add=BitConverter.GetBytes(a.OwnerTargetTeam)});
   edits.Add(new MBEdit{At=a.Owner+5,Remove=4,Add=BitConverter.GetBytes((ushort)(a.When.DayOfYear-1)).Concat(BitConverter.GetBytes((ushort)a.When.Year)).ToArray()});
   edits.Add(new MBEdit{At=a.Payload+31,Remove=4,Add=BitConverter.GetBytes(families[a.OwnerTargetTeam])});
  }
  foreach(var a in actions.Where(a=>MBReleases(a.Op)||(a.Op=="retirement"&&a.OwnerTeam>=0))) {
   var prefix=new byte[28];Buffer.BlockCopy(people,a.Owner,prefix,0,28);BitConverter.GetBytes(-1).CopyTo(prefix,0);
   prefix[5]=prefix[6]=0;BitConverter.GetBytes((ushort)1900).CopyTo(prefix,7);prefix[27]=0;
   edits.Add(new MBEdit{At=a.Owner,Remove=28+a.ContractLen,Add=prefix});
  }
  byte[] expectedPeople=MBHashEdits(people,edits);
  if(nameBatch!=null||clubBatch!=null) {
   var se=new List<NativeBulkEdit>();var ce=new List<NativeBulkEdit>();
   if(nameBatch!=null){se.AddRange(nameBatch.Server);ce.AddRange(nameBatch.Client);}
   if(clubBatch!=null){se.AddRange(clubBatch.Server);ce.AddRange(clubBatch.Client);}
   byte[] expectedNameServer=MBHashEdits(server,se.Select(e=>new MBEdit{At=e.Offset,Remove=e.Removed,Add=e.Added}).ToList());
   byte[] expectedNameClient=MBHashEdits(client,ce.Select(e=>new MBEdit{At=e.Offset,Remove=e.Removed,Add=e.Added}).ToList());
   server=ApplyNativeBulkEdits(server,se);client=ApplyNativeBulkEdits(client,ce);
   using(var hash=SHA256.Create())if(!hash.ComputeHash(server).SequenceEqual(expectedNameServer)||!hash.ComputeHash(client).SequenceEqual(expectedNameClient))throw new InvalidDataException("NAME changes outside exact planned table edits");
   WBReadNames(server,client);
   if(nameBatch!=null)people=ApplyNativeBulkEdits(people,nameBatch.People.Select(e=>new NativeBulkEdit{Offset=e.At,Removed=e.Remove,Added=e.Add}).ToList());
  }
  byte[] expectedServer=MBServerOutsideRelations(server,count,hasRetirement);
  var abilities=edits.Where(e=>e.Remove==2).Select(e=>new NativeBulkEdit{Offset=e.At,Removed=e.Remove,Added=e.Add}).ToList();
  if(abilities.Count!=0)people=ApplyNativeBulkEdits(people,abilities);
  var transfers=new List<PlayerRecord>();
  foreach(var a in actions.Where(a=>MBTransfers(a.Op))) {
   var p=MBPlayer(a);p.Club="WORKBENCH_MIXED_"+a.OwnerTargetTeam;ClubsRev[p.Club]=a.OwnerTargetTeam;p.ClubAssignmentPending=true;transfers.Add(p);
  }
  if(transfers.Count!=0)SyncClubAssignmentsBulk(ref people,ref server,transfers);
  foreach(var a in actions.Where(a=>MBTransfers(a.Op))) {
   BitConverter.GetBytes((ushort)(a.When.DayOfYear-1)).CopyTo(people,a.Owner+5);BitConverter.GetBytes((ushort)a.When.Year).CopyTo(people,a.Owner+7);
  }
  var loanChanges=actions.Where(a=>a.Loan!=null).Select(a=>a.Loan).ToList();
  var returns=new HashSet<int>(actions.Where(a=>MBReturns(a.Op)).Select(a=>a.Person));
  if(returns.Count!=0){
   var removedIndices=loans.SelectMany(g=>g).Where(l=>returns.Contains(l.PersonIndex)).Select(l=>l.RecordIndex).ToArray();
   server=RemoveNativeLoans(server,count,returns);
   foreach(var change in loanChanges.Where(l=>l.ExpectedRecordIndex>=0)){
    int originalIndex=change.ExpectedRecordIndex;change.ExpectedRecordIndex-=removedIndices.Count(i=>i<originalIndex);
   }
  }
  if(loanChanges.Count!=0)server=ApplyNativeLoans(server,count,loanChanges);
  var retireActions=actions.Where(a=>a.Op=="retirement").ToList();
  var retirePersons=new HashSet<int>(retireActions.Select(a=>a.Person));
  if(retireActions.Count!=0){server=RemoveNativeLoans(server,count,retirePersons);server=MBDropRetiredFutures(server,count,retirePersons);}
  var releases=actions.Where(a=>MBReleases(a.Op)||(a.Op=="retirement"&&a.OwnerTeam>=0)).ToList();
  if(releases.Count!=0)ReleaseNativePlayersBulk(ref people,ref server,releases.Select(MBPlayer).ToList(),new HashSet<int>(releases.Select(a=>a.Uid)));
  if(retireActions.Count!=0)server=SyncRetirements(server,retireActions.Select(a=>new PlayerRecord{Id=a.Uid,RetirementDate=a.When}).ToList());
  if(!MBServerOutsideRelations(server,count,hasRetirement).SequenceEqual(expectedServer))throw new InvalidDataException("Mixed SERVER changed outside scoped relation tables");
  if(managerBefore!=null){
   var rebound=WBPrepareManagerBuffers(people,server,managerActions);
   if(rebound.PersonCount!=managerBefore.PersonCount||rebound.ConfidenceRemoved!=managerBefore.ConfidenceRemoved)throw new InvalidDataException("Mixed manager source rebind differs");
   var assigned=WBApplyManagerBuffers(people,server,rebound);people=assigned.People;server=assigned.Server;
  }
  using(var hash=SHA256.Create())if(!hash.ComputeHash(people).SequenceEqual(expectedPeople))throw new InvalidDataException("Mixed PEOPLE differs from exact composed PLAYER/manager edits");
  if(nameBatch!=null&&nameBatch.Pool!=null)nameBatch.Pool.Verify(people,server,client);
  Directory.CreateDirectory(output);
  if(hasRetirement)using(var w=new StreamWriter(new FileStream(Path.Combine(output,"retirement-spans.json"),FileMode.CreateNew)))w.Write(json.Serialize(new{Before=retirementBefore,After=MBRetirementSpans(server,count)}));
  if(hasNames) {
   var after=WBReadNames(server,client);
   using(var w=new StreamWriter(new FileStream(Path.Combine(output,"names-after.json"),FileMode.CreateNew)))w.Write(json.Serialize(after.Select(t=>new{t.Kind,t.Start,t.End,t.ClientStart,Count=t.Rows.Count,t.Sha256})));
  }
  var outputs=new Dictionary<string,byte[]>{{"people_db.dat",people},{"server_db.dat",server}};
  if(hasNames||hasClubs)outputs.Add("client_db.dat",client);
  foreach(var item in outputs) {
   using(var stream=new FileStream(Path.Combine(output,item.Key),FileMode.CreateNew)) {var bytes=CompressFile(item.Value,GetFileHeader(Path.Combine(source,item.Key)));stream.Write(bytes,0,bytes.Length);}
   if(!DecompressFile(Path.Combine(output,item.Key)).SequenceEqual(item.Value))throw new InvalidDataException("Mixed compressed readback differs");
  }
  if(hasClubs)using(var stream=new FileStream(Path.Combine(output,"lang_db.dat"),FileMode.CreateNew)){stream.Write(clubBatch.Language,0,clubBatch.Language.Length);}
  using(var w=new StreamWriter(new FileStream(Path.Combine(output,"native-result.json"),FileMode.CreateNew)))w.Write(json.Serialize(new{Status="PASS_TECHNICAL_MIXED_BUFFER_CHECKS",Rows=actions.Count+clubActions.Count+managerActions.Count,ClubNameRows=clubActions.Count,ManagerRows=managerActions.Count,SourceDestinationRows=checkedDestinations,ManagerConfidenceRemoved=managerBefore==null?0:managerBefore.ConfidenceRemoved,InputPeopleReads=1,InputServerReads=1,InputClientReads=client==null?0:1,PeopleWrites=1,ServerWrites=1,ClientWrites=hasNames||hasClubs?1:0,LanguageWrites=hasClubs?1:0,ExactPeopleDelta=true,ServerOutsideNamesRostersLoans=true,IndependentReadback="REQUIRED",SI="PENDING",Career="PENDING"}));
 }
}

public partial class FM08_Database_Editor {
 // File-source checks only. Existing owner/roster state is validated separately;
 // a new nonfirst/unknown destination requires review, never a parent replacement.
 sealed class TGCursor {
  internal byte[] Data;internal int At,End;
  internal TGCursor(byte[] data,int at,int end){Data=data;At=at;End=end;if(at<0||end>data.Length||at>end)throw new InvalidDataException("Source TEAM cursor range");}
  internal byte[] Take(int n){if(n<0||At>End-n)throw new InvalidDataException("Source TEAM field range");var b=new byte[n];Buffer.BlockCopy(Data,At,b,0,n);At+=n;return b;}
  internal byte Byte(){return Take(1)[0];}internal int Int(){return BitConverter.ToInt32(Take(4),0);}internal ushort Short(){return BitConverter.ToUInt16(Take(2),0);}
  internal int Count(){int n=Byte();if(n>127)throw new InvalidDataException("Source CLUB signed count");return n;}
  internal string Text(){int n=Int();if(n<0||n>8192)throw new InvalidDataException("Source CLUB string length");string s=new System.Text.UnicodeEncoding(false,false,true).GetString(Take(n*2));if(n>0&&Short()!=0)throw new InvalidDataException("Source CLUB string terminator");return s;}
 }
 sealed class TGFamily {internal int Uid,Country,Block,Footer;internal ushort Founded;internal string Nick1,Nick2;}
 static int TGInt(object value){if(!(value is int))throw new InvalidDataException("Source TEAM integer type");return (int)value;}
 static int TGI(Dictionary<string,object> row,string key){return TGInt(row[key]);}
 static string[][] TGFields(string op) {
  if(op=="transfer"||op=="loan-return-transfer")return new[]{new[]{"target_uid","CONTRACT_OWNER_TARGET"}};
  if(op=="loan"||op=="loan-update"||op=="loan-return-loan")return new[]{new[]{"target_uid","BORROWER_TEAM_TARGET"}};
  if(MBTransferLoan(op))return new[]{new[]{"target_uid","BORROWER_TEAM_TARGET"},new[]{"owner_target_uid","CONTRACT_OWNER_TARGET"}};
  if(op=="manager")return new[]{new[]{"target_uid","MANAGER_TEAM_TARGET"}};return new string[0][];
 }
 static List<Dictionary<string,object>> TGRequests(Dictionary<string,object>[] actions) {
  var rows=new List<Dictionary<string,object>>();
  foreach(var action in actions)foreach(var field in TGFields(Convert.ToString(action["operation"]))) {
   int uid=TGI(action,field[0]);if(uid<=0)throw new InvalidDataException("Source TEAM destination UID");
   rows.Add(new Dictionary<string,object>{{"action_id",action["action_id"]},{"field",field[0]},{"role",field[1]},{"team_uid",uid}});
  }
  return rows;
 }
 static TGFamily[] TGReadClientFamilies(byte[] client,int count) {
  var candidates=new List<TGFamily[]>();
  for(int at=0;at<=client.Length-4;at++)if(BitConverter.ToInt32(client,at)==count)try {
   var c=new TGCursor(client,at+4,client.Length);var families=new TGFamily[count];var uids=new HashSet<int>();
   for(int i=0;i<count;i++) {
    if(c.Byte()!=0)throw new InvalidDataException("Source CLIENT CLUB tag");var f=new TGFamily();f.Country=c.Int();c.Byte();f.Nick1=c.Text();c.Byte();f.Nick2=c.Text();c.Take(2);f.Founded=c.Short();c.Take(7);
    f.Block=c.At;c.Text();c.Text();c.Take(c.Byte()*11);f.Footer=c.At;
    if(c.Int()!=i)throw new InvalidDataException("Sequential source CLIENT CLUB index");f.Uid=c.Int();if(f.Uid<=0||!uids.Add(f.Uid))throw new InvalidDataException("Unique source CLIENT CLUB UID");families[i]=f;
   }
   candidates.Add(families);
  }catch(Exception e){if(!(e is InvalidDataException)&&!(e is System.Text.DecoderFallbackException)&&!(e is OverflowException))throw;}
  if(candidates.Count!=1)throw new InvalidDataException("Unique complete typed source CLIENT CLUB table required");return candidates[0];
 }
 static int TGFind(byte[] data,byte[] block,int from,int end) {
  for(int at=from;at<=end-block.Length;at++) {
   bool same=true;for(int i=0;i<block.Length;i++)if(data[at+i]!=block[i]){same=false;break;}if(same)return at;
  }
  return -1;
 }
 static int[] TGReadSuffix(byte[] data,int start,int end) {
  var c=new TGCursor(data,start,end);using(var stream=new MemoryStream())using(var w=new BinaryWriter(stream)) {
   int n=c.Count();w.Write((byte)n);var indices=new int[n];for(int i=0;i<n;i++){indices[i]=c.Int();if(indices[i]<0)throw new InvalidDataException("Negative source TEAM list index");w.Write(indices[i]);}
   if(indices.Distinct().Count()!=n)throw new InvalidDataException("Duplicate source TEAM list index");
   n=c.Count();w.Write((byte)n);w.Write(c.Take(n*8));n=c.Short();if(n>32767)throw new InvalidDataException("Source CLUB ushort count");w.Write((ushort)n);w.Write(c.Take(n*14));
   w.Write(c.Take(17));n=c.Count();w.Write((byte)n);w.Write(c.Take(n*20));w.Flush();
   byte[] inverse=stream.ToArray();if(c.At!=end||inverse.Length!=end-start)throw new InvalidDataException("Whole source CLUB suffix inverse");
   for(int i=0;i<inverse.Length;i++)if(inverse[i]!=data[start+i])throw new InvalidDataException("Source CLUB suffix inverse bytes");return indices;
  }
 }
 static int TGValidateDestinations(Dictionary<string,object> plan,byte[] server,byte[] client,Dictionary<int,NativeClubDivisionRecord> teams,Dictionary<string,object>[] actions) {
  var requested=TGRequests(actions);
  if(requested.Count==0){if(plan.ContainsKey("source_team_plan"))throw new InvalidDataException("Source TEAM evidence without destinations");return 0;}
  if(client==null||!plan.ContainsKey("source_team_plan"))throw new InvalidDataException("Current source TEAM destination evidence required");
  var root=NBDict(plan["source_team_plan"]);
  if(TGI(root,"schema")!=1||Convert.ToString(root["policy"])!="SOURCE_FIRST_TEAM_DESTINATIONS_REVIEW_NONFIRST_V1")throw new InvalidDataException("Source TEAM destination policy");
  var declared=((ArrayList)root["references"]).Cast<object>().Select(NBDict).ToArray();
  if(declared.Length!=requested.Count)throw new InvalidDataException("Complete source destination references required");
  var frame=NBDict(root["family_table"]);var rows=((ArrayList)frame["rows"]).Cast<object>().Select(NBDict).ToArray();
  int count=rows.Length,start=TGI(frame,"count_offset"),endOffset=TGI(frame,"end_offset"),teamStart=teams.Values.Min(t=>t.Start);
  if(count<1||count>250000||start<0||start>server.Length-4||endOffset<=start+4||endOffset>teamStart||BitConverter.ToInt32(server,start)!=count)throw new InvalidDataException("Source CLUB table boundaries/count");
  var family=TGReadClientFamilies(client,count);int cursor=start+4;
  var tails=teams.ToDictionary(p=>p.Key,p=>ReadWorkbenchTeamTail(server,p.Value));var seen=new HashSet<int>();var first=new Dictionary<int,int>();var unknownFamilies=new HashSet<int>();
  for(int i=0;i<count;i++) {
   var row=rows[i];var f=family[i];int end=TGI(row,"RecordFooter"),list=TGI(row,"ListOffset");
   if(TGI(row,"ClubIndex")!=i||TGI(row,"ClubUid")!=f.Uid||TGI(row,"RecordStart")!=cursor||end<cursor||end>server.Length-8||end+8>endOffset||BitConverter.ToInt32(server,end)!=i||BitConverter.ToInt32(server,end+4)!=f.Uid)throw new InvalidDataException("Chained source SERVER CLUB identity");
   var c=new TGCursor(server,cursor,end);if(c.Byte()!=0||c.Int()!=f.Country)throw new InvalidDataException("Source CLUB country prefix");c.Byte();string a=c.Text();c.Byte();string b=c.Text();c.Take(2);ushort founded=c.Short();c.Take(4);
   if(a!=f.Nick1||b!=f.Nick2||founded!=f.Founded)throw new InvalidDataException("Source CLIENT/SERVER CLUB prefix");
   var block=new byte[f.Footer-f.Block];Buffer.BlockCopy(client,f.Block,block,0,block.Length);
   if(list<c.At+block.Length||list>end)throw new InvalidDataException("Source CLUB list extent");
   int found=TGFind(server,block,c.At,end),matches=0;int[] indices=null;
   while(found>=0) {
    try {var parsed=TGReadSuffix(server,found+block.Length,end);matches++;if(found+block.Length==list)indices=parsed;}
    catch(InvalidDataException){}
    found=TGFind(server,block,found+1,end);
   }
   if(matches!=1||indices==null)throw new InvalidDataException("Unique complete source CLUB suffix required");
   if(indices.Length>0)first.Add(i,indices[0]);
   foreach(int index in indices) {
    if(!seen.Add(index))throw new InvalidDataException("Source TEAM in multiple CLUB lists");
    if(!tails.ContainsKey(index))unknownFamilies.Add(i);
    if(tails.ContainsKey(index)&&tails[index].FamilyIndex!=i)throw new InvalidDataException("Reciprocal source TEAM/CLUB reference");
   }
   cursor=end+8;
  }
  if(cursor!=endOffset||teams.Keys.Any(k=>!seen.Contains(k)))throw new InvalidDataException("Complete source CLUB/TEAM coverage");
  var byUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(server,t.Footer+4));
  for(int i=0;i<requested.Count;i++) {
   var expected=requested[i];var r=declared[i];int uid=TGI(expected,"team_uid");
   if(new[]{"action_id","field","role"}.Any(k=>Convert.ToString(expected[k])!=Convert.ToString(r[k]))||TGI(r,"team_uid")!=uid||!byUid.ContainsKey(uid))throw new InvalidDataException("Source destination action identity");
   var team=byUid[uid];var t=tails[team.ClubIndex];int f=t.FamilyIndex;
   if(f<0||f>=family.Length||TGI(r,"team_index")!=team.ClubIndex||TGI(r,"family_index")!=f||TGI(r,"club_uid")!=family[f].Uid)throw new InvalidDataException("Source destination TEAM/CLUB binding");
   if(unknownFamilies.Contains(f)||!first.ContainsKey(f)||first[f]!=team.ClubIndex||t.StoredKind!=0)throw new InvalidDataException("New nonfirst,nonzero or unresolved source destination requires review");
  }
  return requested.Count;
 }
}
