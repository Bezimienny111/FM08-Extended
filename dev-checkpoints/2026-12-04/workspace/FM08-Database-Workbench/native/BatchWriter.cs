using System;
using System.IO;
using System.Linq;
using System.Collections;
using System.Collections.Generic;
using System.Web.Script.Serialization;
using System.Security.Cryptography;

class WorkbenchBatch {
 static int Main(string[] args) {try {
  if(args.Length!=1)throw new ArgumentException("Expected one technical fixture plan");
  var p=FM08_Database_Editor.ReadWorkbenchFixturePlan(args[0]);
  if(p.ContainsKey("operation")&&Convert.ToString(p["operation"])=="manager")FM08_Database_Editor.WorkbenchManagerFixture(args[0]);
  else if(p.ContainsKey("operation")&&Convert.ToString(p["operation"])=="mixed")FM08_Database_Editor.WorkbenchMixedFixturePlan(p);
  else if(p.ContainsKey("operation")&&Convert.ToString(p["operation"])=="release")FM08_Database_Editor.WorkbenchReleaseFixture(args[0]);
  else if(p.ContainsKey("operation")&&Convert.ToString(p["operation"])!="transfer")FM08_Database_Editor.WorkbenchLoanFixture(args[0]);
  else FM08_Database_Editor.WorkbenchTransferFixture(args[0]);return 0;
 }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;} }
}

public partial class FM08_Database_Editor {
 public static Dictionary<string,object> ReadWorkbenchFixturePlan(string path) {
  const int limit=32*1024*1024;var info=new FileInfo(path);
  if(info.Length<=0||info.Length>limit)throw new InvalidDataException("Technical plan exceeds the existing32MiB operation bound");
  return new JavaScriptSerializer{MaxJsonLength=limit}.Deserialize<Dictionary<string,object>>(File.ReadAllText(path));
 }
 public static void WorkbenchReleaseFixture(string planFile) {
  var json=new JavaScriptSerializer();json.MaxJsonLength=32*1024*1024;
  var plan=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(planFile));
  if(Convert.ToString(plan["purpose"])!="TECHNICAL_FIXTURE_NOT_FOR_RELEASE"||Convert.ToString(plan["operation"])!="release")throw new InvalidDataException("Explicit technical release fixture required");
  string source=Convert.ToString(plan["source"]),output=Convert.ToString(plan["native_output"]);
  if(Directory.Exists(output)||File.Exists(output)||Path.GetFullPath(output).StartsWith(Path.GetFullPath(source)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("Expected new output outside source");
  byte[] people=DecompressFile(Path.Combine(source,"people_db.dat")),server=DecompressFile(Path.Combine(source,"server_db.dat"));
  byte[] oldPeople=(byte[])people.Clone(),oldServer=(byte[])server.Clone();int count=BitConverter.ToInt32(people,0);
  var teams=ParseNativeClubDivisions(server,count);var byUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(server,t.Footer+4));
  var details=WorkbenchDetails(people,server);var loans=ParseNativeLoans(server,count);var retired=ParseRetirements(server);int futureHeader;
  var futures=ReadOnlyFuture.Parse(server,count,new HashSet<int>(teams.Keys),out futureHeader);
  var seen=new HashSet<int>();var changes=new List<PlayerRecord>();var spans=new List<Tuple<int,int>>();
  foreach(Dictionary<string,object> a in (ArrayList)plan["actions"]) {
   int uid=Convert.ToInt32(a["uid"]),ownerUid=Convert.ToInt32(a["expected_owner_uid"]);
   if(!seen.Add(uid)||!details.ContainsKey(uid)||!byUid.ContainsKey(ownerUid)||retired.ContainsKey(uid))throw new InvalidDataException("Unverified release identity/owner");
   var p=details[uid];int start=p.PersonOffset-15,person=BitConverter.ToInt32(people,start);
   int footer=FindNativeBytes(people,BitConverter.GetBytes(person).Concat(BitConverter.GetBytes(uid)).ToArray(),start+19,Math.Min(4096,people.Length-start-19));
   int owner=FindNativePersonClubOffset(people,start,footer,person,p.NationIdOffset,p.ClubIdOffset);
   if(owner<=start||people[owner+27]!=1||BitConverter.ToInt32(people,owner)!=byUid[ownerUid].ClubIndex||loans.Any(l=>l.PersonIndex==person)||futures.Any(f=>f.PersonIndex==person))throw new InvalidDataException("Release pre-state/loan/future requires review");
   int payload=GetNativeClubContractOffset(people,owner+28,footer,person),length=GetNativeContractLength(people,owner+28,footer,person);
   var refs=ResolveNativeClubContractReferences(server,count,new[]{byUid[ownerUid].ClubIndex});
   if(payload<0||length<=0||BitConverter.ToInt32(people,payload+31)!=refs[byUid[ownerUid].ClubIndex])throw new InvalidDataException("Release contract FAMILY/length differs");
   int members=0;
   foreach(var t in teams.Values)for(int i=0;i<BitConverter.ToUInt16(server,t.RosterOffset);i++)if(BitConverter.ToInt32(server,t.RosterOffset+2+4*i)==person) {
    if(t.ClubIndex!=byUid[ownerUid].ClubIndex)throw new InvalidDataException("Release extra roster membership requires review");members++;
   }
   if(members!=1)throw new InvalidDataException("Release owner roster is not unique");
   changes.Add(new PlayerRecord{Id=uid,PersonOffset=p.PersonOffset,ClubIdOffset=owner,ClubId=byUid[ownerUid].ClubIndex});spans.Add(Tuple.Create(owner,length));
  }
  if(seen.Count==0)throw new InvalidDataException("Empty release batch");
  ReleaseNativePlayersBulk(ref people,ref server,changes,seen);
  using(var expected=new MemoryStream()) {
   int from=0;
   foreach(var span in spans.OrderBy(s=>s.Item1)) {
    int owner=span.Item1;
    if(owner<from)throw new InvalidDataException("Overlapping release spans");
    expected.Write(oldPeople,from,owner-from);var prefix=new byte[28];Buffer.BlockCopy(oldPeople,owner,prefix,0,28);
    BitConverter.GetBytes(-1).CopyTo(prefix,0);prefix[5]=prefix[6]=0;BitConverter.GetBytes((ushort)1900).CopyTo(prefix,7);prefix[27]=0;
    expected.Write(prefix,0,28);from=owner+28+span.Item2;
   }
   expected.Write(oldPeople,from,oldPeople.Length-from);
   if(!expected.ToArray().SequenceEqual(people))throw new InvalidDataException("Unexpected PEOPLE change outside release contracts");
  }
  if(!WorkbenchNonRosterHash(oldServer,count).SequenceEqual(WorkbenchNonRosterHash(server,count)))throw new InvalidDataException("Unexpected release SERVER change outside rosters");
  Directory.CreateDirectory(output);
  foreach(var item in new Dictionary<string,byte[]>{{"people_db.dat",people},{"server_db.dat",server}}) {
   using(var stream=new FileStream(Path.Combine(output,item.Key),FileMode.CreateNew)) {var bytes=CompressFile(item.Value,GetFileHeader(Path.Combine(source,item.Key)));stream.Write(bytes,0,bytes.Length);}
   if(!DecompressFile(Path.Combine(output,item.Key)).SequenceEqual(item.Value))throw new InvalidDataException("Release compressed readback differs");
  }
  using(var w=new StreamWriter(new FileStream(Path.Combine(output,"native-result.json"),FileMode.CreateNew)))w.Write(json.Serialize(new{Status="PASS_TECHNICAL_RELEASE_BUFFER_CHECKS",Rows=seen.Count,PeopleExactContractRemoval=true,PersonCountsUnchanged=true,ServerOutsideRosters=true,RetirementAdded=false,IndependentReadback="REQUIRED",SI="PENDING",Career="PENDING"}));
 }
 static Dictionary<int,PersonDetails> WorkbenchDetails(byte[] people,byte[] server) {
  int firstStart,surnameStart,commonStart;Dictionary<int,string> surnamesByPid;
  var first=ParseFirstNames(server,out firstStart,out surnameStart);
  var last=ParseSurnames(server,surnameStart,out surnamesByPid,out commonStart);
  return ParsePersonData(people,first,last,ParseCommonNames(server,commonStart),ParseClubs(server)).Values.ToDictionary(p=>p.UniqueId);
 }
 public static void WorkbenchLoanFixture(string planFile) {
  var json=new JavaScriptSerializer();json.MaxJsonLength=32*1024*1024;
  var plan=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(planFile));
  if(Convert.ToString(plan["purpose"])!="TECHNICAL_FIXTURE_NOT_FOR_RELEASE")throw new InvalidDataException("Technical fixture required");
  string operation=Convert.ToString(plan["operation"]),source=Convert.ToString(plan["source"]),output=Convert.ToString(plan["native_output"]);
  if(operation!="loan"&&operation!="loan-return"&&operation!="loan-update")throw new InvalidDataException("Unsupported loan operation");
  if(Directory.Exists(output)||File.Exists(output)||Path.GetFullPath(output).StartsWith(Path.GetFullPath(source)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("Expected new output outside source");
  byte[] people=DecompressFile(Path.Combine(source,"people_db.dat")),server=DecompressFile(Path.Combine(source,"server_db.dat"));
  var old=(byte[])server.Clone();int count=BitConverter.ToInt32(people,0);
  int header=FindNativeLoanTable(server,count);var loans=ParseNativeLoans(server,count);
  var teams=ParseNativeClubDivisions(server,count);var byUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(server,t.Footer+4));
  int futureHeader;var futures=ReadOnlyFuture.Parse(server,count,new HashSet<int>(teams.Keys),out futureHeader);
  var details=WorkbenchDetails(people,server);var retired=ParseRetirements(server);
  var seen=new HashSet<int>();var remove=new HashSet<int>();var changes=new List<NativeLoanWriteRequest>();
  var reserved=new HashSet<int>();
  foreach(Dictionary<string,object> a in (ArrayList)plan["actions"]) {
   int uid=Convert.ToInt32(a["uid"]),ownerUid=Convert.ToInt32(a["expected_owner_uid"]);
   if(!seen.Add(uid)||!details.ContainsKey(uid)||!byUid.ContainsKey(ownerUid)||retired.ContainsKey(uid))throw new InvalidDataException("Unverified player/owner identity");
   var p=details[uid];int start=p.PersonOffset-15,person=BitConverter.ToInt32(people,start);
   int footer=FindNativeBytes(people,BitConverter.GetBytes(person).Concat(BitConverter.GetBytes(uid)).ToArray(),start+19,Math.Min(4096,people.Length-start-19));
   int owner=FindNativePersonClubOffset(people,start,footer,person,p.NationIdOffset,p.ClubIdOffset);
   if(owner<=start||people[owner+27]!=1||BitConverter.ToInt32(people,owner)!=byUid[ownerUid].ClubIndex)throw new InvalidDataException("Expected loan owner differs");
   int payload=GetNativeClubContractOffset(people,owner+28,footer,person);
   var ownerRef=ResolveNativeClubContractReferences(server,count,new[]{byUid[ownerUid].ClubIndex});
   if(payload<0||BitConverter.ToInt32(people,payload+31)!=ownerRef[byUid[ownerUid].ClubIndex])throw new InvalidDataException("Loan contract FAMILY differs from owner TEAM");
   var rosterTeams=teams.Values.Where(t=>Enumerable.Range(0,BitConverter.ToUInt16(server,t.RosterOffset)).Any(i=>BitConverter.ToInt32(server,t.RosterOffset+2+4*i)==person)).ToArray();
   if(rosterTeams.Length!=1||rosterTeams[0].ClubIndex!=byUid[ownerUid].ClubIndex)throw new InvalidDataException("Loan roster layout requires review");
   var existing=loans.Where(l=>l.PersonIndex==person).ToArray();
   if(operation=="loan-return") {
    if(existing.Length!=1||existing[0].RecordIndex!=Convert.ToInt32(a["expected_loan_record_index"])||existing[0].UniqueId!=Convert.ToInt32(a["expected_loan_uid"]))throw new InvalidDataException("Expected single loan identity differs");
    remove.Add(person);
   } else {
    int targetUid=Convert.ToInt32(a["target_uid"]),recordUid,expectedRow=-1;
    if(targetUid==ownerUid||!byUid.ContainsKey(targetUid))throw new InvalidDataException("Invalid loan destination");
    if(operation=="loan-update") {
     recordUid=Convert.ToInt32(a["expected_loan_uid"]);expectedRow=Convert.ToInt32(a["expected_loan_record_index"]);
     if(existing.Length!=1||existing[0].RecordIndex!=expectedRow||existing[0].UniqueId!=recordUid)throw new InvalidDataException("Expected update loan identity differs");
    } else {
     recordUid=Convert.ToInt32(a["loan_record_uid"]);
     if(existing.Length!=0||!reserved.Add(recordUid)||recordUid<1800000000||recordUid>=2100000000)throw new InvalidDataException("Existing loan or invalid new record UID");
     var pool=new NativeStaffIdPool(recordUid,recordUid+1,people,server,DecompressFile(Path.Combine(source,"client_db.dat")));
     if(pool.Allocate(1)!=recordUid)throw new InvalidDataException("Loan record UID collision");
    }
    DateTime from=DateTime.ParseExact(Convert.ToString(a["start_date_fm"]),"yyyy-MM-dd",System.Globalization.CultureInfo.InvariantCulture);
    DateTime until=DateTime.ParseExact(Convert.ToString(a["end_date_fm"]),"yyyy-MM-dd",System.Globalization.CultureInfo.InvariantCulture);
    if(!p.ContractExpires.HasValue||until>p.ContractExpires.Value)throw new InvalidDataException("Loan exceeds owner contract");
    if(futures.Any(f=>f.PersonIndex==person&&from<=f.Date&&f.Date<=until))throw new InvalidDataException("Loan overlaps future owner transfer");
    changes.Add(new NativeLoanWriteRequest{PersonIndex=person,ClubId=byUid[targetUid].ClubIndex,UniqueId=recordUid,ExpectedRecordIndex=expectedRow,StartDate=from,EndDate=until,
      CanBeRecalled=Convert.ToBoolean(a["can_recall"]),SquadNumber=Convert.ToByte(a["squad_number"]),WageContribution=Convert.ToByte(a["wage_contribution"]),FeeToBuyRaw=Convert.ToInt32(a["fee_to_buy_raw"])});
   }
  }
  if(seen.Count==0)throw new InvalidDataException("Empty loan action batch");
  server=operation=="loan-return"?RemoveNativeLoans(server,count,remove):ApplyNativeLoans(server,count,changes);
  int newHeader=FindNativeLoanTable(server,count),oldCount=BitConverter.ToInt32(old,header),newCount=BitConverter.ToInt32(server,newHeader);
  if(header!=newHeader||!old.Take(header).SequenceEqual(server.Take(header))||!old.Skip(header+4+oldCount*32).SequenceEqual(server.Skip(header+4+newCount*32)))throw new InvalidDataException("Unexpected SERVER changes outside loan table");
  Directory.CreateDirectory(output);
  foreach(var item in new Dictionary<string,byte[]>{{"people_db.dat",people},{"server_db.dat",server}}) {
   using(var stream=new FileStream(Path.Combine(output,item.Key),FileMode.CreateNew)) {byte[] bytes=CompressFile(item.Value,GetFileHeader(Path.Combine(source,item.Key)));stream.Write(bytes,0,bytes.Length);}
   if(!DecompressFile(Path.Combine(output,item.Key)).SequenceEqual(item.Value))throw new InvalidDataException("Compressed readback differs");
  }
  using(var w=new StreamWriter(new FileStream(Path.Combine(output,"native-result.json"),FileMode.CreateNew)))
   w.Write(json.Serialize(new{Status="PASS_TECHNICAL_LOAN_TABLE_BUFFER_CHECKS",Operation=operation,Rows=seen.Count,PeopleUntouched=true,ServerOutsideLoanTable=true,OldLoanCount=oldCount,NewLoanCount=newCount,IndependentReadback="REQUIRED",SI="PENDING",Career="PENDING"}));
 }
 static byte[] WorkbenchNonRosterHash(byte[] server,int count) {
  using(var sha=SHA256.Create()) {
   int from=0;
   foreach(var t in ParseNativeClubDivisions(server,count).Values.OrderBy(x=>x.RosterOffset)) {
    int size=2+4*BitConverter.ToUInt16(server,t.RosterOffset);
    if(t.RosterOffset<from)throw new InvalidDataException("Overlapping native roster ranges");
    sha.TransformBlock(server,from,t.RosterOffset-from,server,from);from=t.RosterOffset+size;
   }
   sha.TransformBlock(server,from,server.Length-from,server,from);sha.TransformFinalBlock(new byte[0],0,0);return sha.Hash;
  }
 }
 public static void WorkbenchTransferFixture(string planFile) {
  var json=new JavaScriptSerializer();json.MaxJsonLength=32*1024*1024;
  var plan=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(planFile));
  if(Convert.ToString(plan["purpose"])!="TECHNICAL_FIXTURE_NOT_FOR_RELEASE")throw new InvalidDataException("Only explicit technical fixtures admitted in this prototype");
  string source=Convert.ToString(plan["source"]),output=Convert.ToString(plan["native_output"]);
  if(Directory.Exists(output)||File.Exists(output)||Path.GetFullPath(output).StartsWith(Path.GetFullPath(source)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("Native output must be new and outside source");
  byte[] people=DecompressFile(Path.Combine(source,"people_db.dat")),server=DecompressFile(Path.Combine(source,"server_db.dat"));
  byte[] oldPeople=(byte[])people.Clone(),oldServer=(byte[])server.Clone();
  int count=BitConverter.ToInt32(people,0);var teams=ParseNativeClubDivisions(server,count);
  var teamUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(server,t.Footer+4),t=>t.ClubIndex);
  var loans=ParseNativeLoans(server,count);int futureHeader;
  var futures=ReadOnlyFuture.Parse(server,count,new HashSet<int>(teams.Keys),out futureHeader);
  var retirement=ParseRetirements(server);
  int firstStart,surnameStart;var first=ParseFirstNames(server,out firstStart,out surnameStart);
  Dictionary<int,string> surnamesByPid;int commonStart;
  var last=ParseSurnames(server,surnameStart,out surnamesByPid,out commonStart);
  var common=ParseCommonNames(server,commonStart);
  var details=ParsePersonData(people,first,last,common,ParseClubs(server)).Values.ToDictionary(p=>p.UniqueId);
  var changes=new List<PlayerRecord>();var expected=new List<Tuple<PersonDetails,int,int,DateTime>>();var seen=new HashSet<int>();
  foreach(Dictionary<string,object> row in (ArrayList)plan["actions"]) {
   int uid=Convert.ToInt32(row["uid"]),oldUid=Convert.ToInt32(row["expected_owner_uid"]),targetUid=Convert.ToInt32(row["target_uid"]);
   DateTime date=DateTime.ParseExact(Convert.ToString(row["effective_date_fm"]),"yyyy-MM-dd",System.Globalization.CultureInfo.InvariantCulture);
   if(date.Year<1900||date.Year>2100)throw new InvalidDataException("Unsupported effective FM year");
   if(!seen.Add(uid)||!details.ContainsKey(uid)||!teamUid.ContainsKey(oldUid)||!teamUid.ContainsKey(targetUid)||oldUid==targetUid)throw new InvalidDataException("Invalid batch UID/team identity");
   var p=details[uid];int start=p.PersonOffset-15,person=BitConverter.ToInt32(people,start);
   byte[] marker=BitConverter.GetBytes(person).Concat(BitConverter.GetBytes(uid)).ToArray();
   int footer=FindNativeBytes(people,marker,start+19,Math.Min(4096,people.Length-start-19));
   int owner=FindNativePersonClubOffset(people,start,footer,person,p.NationIdOffset,p.ClubIdOffset);
   if(owner<=start||people[owner+27]!=1||BitConverter.ToInt32(people,owner)!=teamUid[oldUid]
      ||loans.Any(l=>l.PersonIndex==person)||futures.Any(f=>f.PersonIndex==person)
      ||retirement.ContainsKey(uid))throw new InvalidDataException("Pre-state/loan/future/retirement requires review");
   int payload=GetNativeClubContractOffset(people,owner+28,footer,person);
   var refs=ResolveNativeClubContractReferences(server,count,new[]{teamUid[oldUid],teamUid[targetUid]});
   if(payload<0||BitConverter.ToInt32(people,payload+31)!=refs[teamUid[oldUid]])throw new InvalidDataException("Contract family pre-state differs");
   string label="WORKBENCH_TARGET_"+targetUid;ClubsRev[label]=teamUid[targetUid];
   changes.Add(new PlayerRecord{Id=uid,PersonOffset=p.PersonOffset,ClubIdOffset=owner,ClubId=teamUid[oldUid],Club=label,ClubAssignmentPending=true,
    NationIdOffset=p.NationIdOffset,FirstNameIdOffset=p.FirstNameIdOffset,LastNameIdOffset=p.LastNameIdOffset,CommonNameIdOffset=p.CommonNameIdOffset,
    BirthDateOffset=p.BirthDateOffset,CA=p.CA,PA=p.PA,WeeklyWage=p.WeeklyWage,ContractExpires=p.ContractExpires,SquadNumber=p.SquadNumber});
   expected.Add(Tuple.Create(p,owner,payload,date));
  }
  if(changes.Count==0)throw new InvalidDataException("Empty batch");
  SyncClubAssignmentsBulk(ref people,ref server,changes);
  for(int i=0;i<changes.Count;i++) {
   var p=expected[i];int owner=p.Item2,payload=p.Item3;
   BitConverter.GetBytes((ushort)(p.Item4.DayOfYear-1)).CopyTo(people,owner+5);BitConverter.GetBytes((ushort)p.Item4.Year).CopyTo(people,owner+7);
  }
  var inverse=(byte[])people.Clone();
  for(int i=0;i<changes.Count;i++) {
   var p=expected[i];int owner=p.Item2,payload=p.Item3;
   // Only HUMAN team/join date and CONTRACT family may differ in fixed-length transfer.
   foreach(var span in new[]{Tuple.Create(owner,4),Tuple.Create(owner+5,4),Tuple.Create(payload+31,4)})
    Buffer.BlockCopy(oldPeople,span.Item1,inverse,span.Item1,span.Item2);
  }
  if(people.Length!=oldPeople.Length||!inverse.SequenceEqual(oldPeople)||!people.Take(16).SequenceEqual(oldPeople.Take(16)))throw new InvalidDataException("Unexpected PEOPLE change outside approved fields");
  if(!WorkbenchNonRosterHash(oldServer,count).SequenceEqual(WorkbenchNonRosterHash(server,count)))throw new InvalidDataException("Unexpected SERVER changes outside roster ranges");
  Directory.CreateDirectory(output);
  foreach(var item in new Dictionary<string,byte[]>{{"people_db.dat",people},{"server_db.dat",server}}) {
   string target=Path.Combine(output,item.Key);
   using(var stream=new FileStream(target,FileMode.CreateNew)) {byte[] compressed=CompressFile(item.Value,GetFileHeader(Path.Combine(source,item.Key)));stream.Write(compressed,0,compressed.Length);}
   if(!DecompressFile(target).SequenceEqual(item.Value))throw new InvalidDataException("Compressed readback differs");
  }
  using(var stream=new StreamWriter(new FileStream(Path.Combine(output,"native-result.json"),FileMode.CreateNew)))
   stream.Write(json.Serialize(new{Status="PASS_TECHNICAL_TRANSFER_BUFFER_CHECKS",Rows=changes.Count,PeopleInverse=true,PersonCountsUnchanged=true,ServerOutsideRostersHash=true,SourceRosterReadback="INDEPENDENT_EXPORT_REQUIRED",SI="PENDING",Career="PENDING"}));
 }
}
