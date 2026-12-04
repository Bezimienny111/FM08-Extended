using System;
using System.IO;
using System.Linq;
using System.Collections;
using System.Collections.Generic;
using System.Web.Script.Serialization;

public partial class FM08_Database_Editor {
 static void WBNeed(bool ok,string message){if(!ok)throw new InvalidDataException(message);}
 static byte[] WBManagerRow(byte[] p,NativeStaffRecord r){return p.Skip(r.PersonOffset).Take(r.RecordLength).ToArray();}
 static List<NativeBulkEdit> WBManagerServerEdits(byte[] server,int peopleCount,Dictionary<int,NativeClubDivisionRecord> teams,
  IList<NativeStaffAssignmentChange> changes,Dictionary<int,NativeStaffProfile> profiles,WBConfidenceTable confidence,HashSet<int> displaced) {
  var edits=new List<NativeBulkEdit>();var heads=new Dictionary<int,int>();var remove=new HashSet<int>(profiles.Values.Select(x=>x.Record.PersonIndex));
  foreach(var c in changes){heads[c.ExpectedClubIndex]=-1;heads[c.TargetClubIndex]=profiles[c.Id].Record.PersonIndex;}
  foreach(var kv in heads) {
   var team=teams[kv.Key];edits.Add(new NativeBulkEdit{Offset=team.Start+23,Removed=4,Added=BitConverter.GetBytes(kv.Value)});
   int at=team.RosterOffset+2+4*BitConverter.ToUInt16(server,team.RosterOffset);var members=ReadStaffTeamMembers(server,team,peopleCount);
   var keep=members.Where(x=>!remove.Contains(x)).ToArray();var body=new byte[1+4*keep.Length];body[0]=(byte)keep.Length;
   for(int i=0;i<keep.Length;i++)BitConverter.GetBytes(keep[i]).CopyTo(body,1+4*i);
   edits.Add(new NativeBulkEdit{Offset=at,Removed=1+4*members.Count,Added=body});
  }
  var rows=confidence.Rows.Where(x=>!displaced.Contains(x.PersonIndex)).ToArray();
  if(rows.Length!=confidence.Count){var body=new byte[4+17*rows.Length];BitConverter.GetBytes(rows.Length).CopyTo(body,0);
   for(int i=0;i<rows.Length;i++){Buffer.BlockCopy(server,rows[i].Offset,body,4+17*i,17);BitConverter.GetBytes(i).CopyTo(body,4+17*i+9);}
   edits.Add(new NativeBulkEdit{Offset=confidence.Header,Removed=confidence.End-confidence.Header,Added=body});}
  return edits;
 }
 sealed class WBManagerBufferPlan {
  public List<NativeBulkEdit> PeopleEdits,ServerEdits;
  public List<NativeStaffAssignmentChange> Changes;
  public Dictionary<int,NativeStaffProfile> Profiles;
  public HashSet<int> Displaced;
  public int PersonCount,ConfidenceCount,ConfidenceRemoved;
 }
 static WBManagerBufferPlan WBPrepareManagerBuffers(byte[] p,byte[] s,List<Dictionary<string,object>> rows) {
  int count=BitConverter.ToInt32(p,0);var teams=ParseNativeClubDivisions(s,count);var byUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(s,t.Footer+4));
  WBNeed(rows!=null&&rows.Count>0,"Empty manager request");
  var wanted=rows.SelectMany(a=>new[]{Convert.ToInt32(a["uid"]),Convert.ToInt32(a["expected_target_manager_uid"])}).Where(x=>x>0).ToList();
  var context=CreateNativeStaffReadContext(p,s,wanted);var profiles=wanted.Distinct().ToDictionary(uid=>uid,uid=>ReadNativeStaffProfileScoped(p,s,uid,context));
  var retired=ParseRetirements(s);var seen=new HashSet<int>();var usedTeams=new HashSet<int>();var keys=new HashSet<string>();var displaced=new HashSet<int>();
  var changes=new List<NativeStaffAssignmentChange>();var edits=new List<NativeBulkEdit>();var families=ResolveNativeClubContractReferences(s,count,rows.SelectMany(a=>new[]{byUid[Convert.ToInt32(a["expected_owner_uid"])].ClubIndex,byUid[Convert.ToInt32(a["target_uid"])].ClubIndex}));
  var confidence=WBManagerConfidence(s,count,teams.Values.Max(t=>t.Footer+8));
  foreach(var a in rows) {
   int uid=Convert.ToInt32(a["uid"]),origin=Convert.ToInt32(a["expected_owner_uid"]),target=Convert.ToInt32(a["target_uid"]),old=Convert.ToInt32(a["expected_target_manager_uid"]);
   string key=Convert.ToString(a["action_id"]);WBNeed(!string.IsNullOrWhiteSpace(key)&&keys.Add(key)&&seen.Add(uid)&&uid>0&&!retired.ContainsKey(uid)&&origin!=target&&usedTeams.Add(origin)&&usedTeams.Add(target),"Manager identity/retirement/shared-team action requires review");
   var r=profiles[uid].Record;var from=byUid[origin];var to=byUid[target];
   WBNeed(r.PersonTypeRaw==1&&r.ClubRoleRaw==16&&r.ClubIndex==from.ClubIndex&&BitConverter.ToInt32(s,from.Start+23)==r.PersonIndex&&r.ContractBytes==65&&r.ContractOffset==r.OwnerOffset+28&&p[r.OwnerOffset+27]==1,"Current head/type1/65-byte contract differs");
   WBNeed(BitConverter.ToInt32(p,r.ContractOffset+31)==families[from.ClubIndex]&&r.WeeklyWage==Convert.ToInt32(a["expected_weekly_wage_raw"])&&T1ReadDate(p,r.OwnerOffset+5)==MBDate(a["expected_joined_date_fm"])&&T1ReadDate(p,r.ContractOffset+39)==MBDate(a["expected_end_date_fm"]),"Expected manager contract terms/FAMILY differ");
   int prior=BitConverter.ToInt32(s,to.Start+23);
   if(old==-1)WBNeed(prior==-1&&Convert.ToString(a["displaced_action"])=="VACANT","Target head not vacant");
   else {
    WBNeed(old>0&&old!=uid&&!retired.ContainsKey(old)&&Convert.ToString(a["displaced_action"])=="RELEASE_CONTRACT","Explicit displaced manager decision required");
    var d=profiles[old].Record;WBNeed(d.PersonTypeRaw==1&&d.ClubRoleRaw==16&&d.ClubIndex==to.ClubIndex&&d.PersonIndex==prior&&d.ContractBytes==65&&d.ContractOffset==d.OwnerOffset+28&&p[d.OwnerOffset+27]==1,"Expected displaced typed manager differs");
    WBNeed(displaced.Add(d.PersonIndex)&&!rows.Any(x=>Convert.ToInt32(x["uid"])==old),"Incoming/displaced manager overlap");
    var raw=WBManagerRow(p,d);int at=d.OwnerOffset-d.PersonOffset;BitConverter.GetBytes(-1).CopyTo(raw,at);WriteStaffShortDate(raw,at+5,new DateTime(1900,1,1));raw[at+27]=0;
    edits.Add(new NativeBulkEdit{Offset=d.PersonOffset,Removed=d.RecordLength,Added=raw.Take(at+28).Concat(raw.Skip(at+28+65)).ToArray()});
   }
   var joined=MBDate(a["joined_date_fm"]);var expires=MBDate(a["end_date_fm"]);int wage=Convert.ToInt32(a["weekly_wage_raw"]);
   WBNeed(wage>=0&&expires>=joined,"Explicit new manager wage/dates invalid");
   var person=WBManagerRow(p,r);int owner=r.OwnerOffset-r.PersonOffset,contract=r.ContractOffset-r.PersonOffset;
   BitConverter.GetBytes(to.ClubIndex).CopyTo(person,owner);person[owner+4]=16;WriteStaffShortDate(person,owner+5,joined);
   BitConverter.GetBytes(families[to.ClubIndex]).CopyTo(person,contract+31);BitConverter.GetBytes(wage).CopyTo(person,contract+35);
   WriteStaffShortDate(person,contract+39,expires);WriteStaffShortDate(person,contract+54,joined);
   edits.Add(new NativeBulkEdit{Offset=r.PersonOffset,Removed=r.RecordLength,Added=person});
   changes.Add(new NativeStaffAssignmentChange{Id=uid,ExpectedClubIndex=from.ClubIndex,TargetClubIndex=to.ClubIndex,ExpectedTargetManagerUID=old,RoleRaw=16,WeeklyWage=wage,Joined=joined,Expires=expires});
  }
  var serverEdits=WBManagerServerEdits(s,count,teams,changes,profiles,confidence,displaced);
  return new WBManagerBufferPlan{PeopleEdits=edits,ServerEdits=serverEdits,Changes=changes,Profiles=profiles,
   Displaced=displaced,PersonCount=count,ConfidenceCount=confidence.Count,
   ConfidenceRemoved=confidence.Rows.Count(r=>displaced.Contains(r.PersonIndex))};
 }
 static NativeStaffAssignmentResult WBApplyManagerBuffers(byte[] p,byte[] s,WBManagerBufferPlan prepared) {
  byte[] template=p.Skip(prepared.Profiles[prepared.Changes[0].Id].Record.ContractOffset).Take(65).ToArray();
  var expectedP=MBHashEdits(p,prepared.PeopleEdits.Select(e=>new MBEdit{At=e.Offset,Remove=e.Removed,Add=e.Added}).ToList());
  var serverEdits=prepared.ServerEdits;
  var expectedS=MBHashEdits(s,serverEdits.Select(e=>new MBEdit{At=e.Offset,Remove=e.Removed,Add=e.Added}).ToList());
  var result=ApplyNativeStaffAssignments(p,s,prepared.Changes,template);
  // Rebind the full confidence table after variable TEAM staff-list edits.
  var newTeams=ParseNativeClubDivisions(result.Server,prepared.PersonCount);var actualConfidence=WBManagerConfidence(result.Server,prepared.PersonCount,newTeams.Values.Max(t=>t.Footer+8));
  var kept=actualConfidence.Rows.Where(r=>!prepared.Displaced.Contains(r.PersonIndex)).ToArray();
  if(kept.Length!=actualConfidence.Count){var body=new byte[4+17*kept.Length];BitConverter.GetBytes(kept.Length).CopyTo(body,0);
   for(int i=0;i<kept.Length;i++){Buffer.BlockCopy(result.Server,kept[i].Offset,body,4+17*i,17);BitConverter.GetBytes(i).CopyTo(body,4+17*i+9);}
   result.Server=ApplyNativeBulkEdits(result.Server,new List<NativeBulkEdit>{new NativeBulkEdit{Offset=actualConfidence.Header,Removed=actualConfidence.End-actualConfidence.Header,Added=body}});}
  using(var hash=System.Security.Cryptography.SHA256.Create())WBNeed(hash.ComputeHash(result.People).SequenceEqual(expectedP)&&hash.ComputeHash(result.Server).SequenceEqual(expectedS),"Manager changed bytes outside explicit PEOPLE/TEAM/confidence plan");
  return result;
 }
 public static void WorkbenchManagerFixture(string planFile) {
  var json=new JavaScriptSerializer();json.MaxJsonLength=32*1024*1024;
  var plan=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(planFile));
  WBNeed(Convert.ToString(plan["purpose"])=="TECHNICAL_FIXTURE_NOT_FOR_RELEASE"&&Convert.ToString(plan["operation"])=="manager","Explicit technical manager operation required");
  string source=Convert.ToString(plan["source"]),output=Convert.ToString(plan["native_output"]);
  WBNeed(!Directory.Exists(output)&&!File.Exists(output)&&!Path.GetFullPath(output).StartsWith(Path.GetFullPath(source)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase),"New manager output outside source required");
  byte[] p=DecompressFile(Path.Combine(source,"people_db.dat")),s=DecompressFile(Path.Combine(source,"server_db.dat"));
  var rows=((ArrayList)plan["actions"]).Cast<Dictionary<string,object>>().ToList();
  var prepared=WBPrepareManagerBuffers(p,s,rows);var result=WBApplyManagerBuffers(p,s,prepared);
  Directory.CreateDirectory(output);
  foreach(var item in new Dictionary<string,byte[]>{{"people_db.dat",result.People},{"server_db.dat",result.Server}}){
   using(var stream=new FileStream(Path.Combine(output,item.Key),FileMode.CreateNew)){var compressed=CompressFile(item.Value,GetFileHeader(Path.Combine(source,item.Key)));stream.Write(compressed,0,compressed.Length);}
   WBNeed(DecompressFile(Path.Combine(output,item.Key)).SequenceEqual(item.Value),"Manager compressed readback differs");}
  using(var w=new StreamWriter(new FileStream(Path.Combine(output,"native-result.json"),FileMode.CreateNew)))w.Write(json.Serialize(new{Status="PASS_TECHNICAL_MANAGER_WHOLE_BUFFER_INVERSE",Rows=prepared.Changes.Count,Displaced=prepared.Displaced.Count,ConfidenceRowsRemoved=prepared.ConfidenceRemoved,PersonCountUnchanged=prepared.PersonCount,NewPersons=0,IndependentReadback="REQUIRED",SI="PENDING",Career="PENDING"}));
 }
}
