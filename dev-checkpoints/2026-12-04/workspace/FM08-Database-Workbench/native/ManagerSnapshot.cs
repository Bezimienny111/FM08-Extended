using System;
using System.IO;
using System.Linq;
using System.Collections;
using System.Collections.Generic;
using System.Web.Script.Serialization;

class ReadOnlyManagers {
 static int Main(string[] args){try{
  if(args.Length!=1)throw new ArgumentException("One read-only manager request required");
  FM08_Database_Editor.WorkbenchReadManagers(args[0]);return 0;
 }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
public partial class FM08_Database_Editor {
 sealed class WBConfidenceRow {public int Offset,PersonIndex,Ordinal;public string RawHex;}
 sealed class WBConfidenceTable {public int Header,Count,End;public string Sha256;public List<WBConfidenceRow> Rows;}
 static WBConfidenceTable WBManagerConfidence(byte[] server,int peopleCount,int afterTeams) {
  var matches=new List<int>();
  for(int h=afterTeams;h<=server.Length-21;h++) {
   int n=BitConverter.ToInt32(server,h);
   if(n<1||n>peopleCount||h+4L+17L*n>server.Length||server[h+4]!=0||BitConverter.ToInt32(server,h+13)!=0||BitConverter.ToInt32(server,h+17)!=-1)continue;
   bool valid=true;
   for(int i=0;valid&&i<n;i++) {
    int at=h+4+17*i,person=BitConverter.ToInt32(server,at+1);
    valid=server[at]==0&&person>=-1&&person<peopleCount&&BitConverter.ToInt32(server,at+9)==i&&BitConverter.ToInt32(server,at+13)==-1;
   }
   if(valid)matches.Add(h);
  }
  if(matches.Count!=1)throw new InvalidDataException("Missing/ambiguous complete manager-confidence table");
  int header=matches[0],count=BitConverter.ToInt32(server,header);
  var rows=new List<WBConfidenceRow>();
  for(int i=0;i<count;i++) {
   int at=header+4+17*i;
   rows.Add(new WBConfidenceRow{Offset=at,PersonIndex=BitConverter.ToInt32(server,at+1),Ordinal=i,RawHex=BitConverter.ToString(server,at,17).Replace("-","")});
  }
  return new WBConfidenceTable{Header=header,Count=count,End=header+4+17*count,Sha256=T1Hash(server,header,4+17*count),Rows=rows};
 }
 public static void WorkbenchReadManagers(string requestFile) {
  var json=new JavaScriptSerializer();json.MaxJsonLength=16*1024*1024;
  var request=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(requestFile));
  if(Convert.ToString(request["purpose"])!="READ_ONLY_MANAGER_SNAPSHOT")throw new InvalidDataException("Explicit read-only manager purpose required");
  string source=Convert.ToString(request["source"]),output=Convert.ToString(request["output"]);
  if(Directory.Exists(output)||File.Exists(output)||Path.GetFullPath(output).StartsWith(Path.GetFullPath(source)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("New manager report outside source required");
  byte[] p=DecompressFile(Path.Combine(source,"people_db.dat")),s=DecompressFile(Path.Combine(source,"server_db.dat")),c=DecompressFile(Path.Combine(source,"client_db.dat"));
  int count=BitConverter.ToInt32(p,0);var teams=ParseNativeClubDivisions(s,count);var byUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(s,t.Footer+4));
  var selected=new List<NativeClubDivisionRecord>();var seen=new HashSet<int>();
  foreach(object raw in (ArrayList)request["team_uids"]) {
   int uid=Convert.ToInt32(raw);if(!seen.Add(uid)||!byUid.ContainsKey(uid))throw new InvalidDataException("Missing/duplicate selected manager TEAM UID");selected.Add(byUid[uid]);
  }
  if(selected.Count==0)throw new InvalidDataException("Empty manager selection");
  var indices=new HashSet<int>(selected.Select(t=>BitConverter.ToInt32(s,t.Start+23)).Where(x=>x>=0));
  var frames=ReadOldHeadEmploymentFrames(p,s,c,indices,teams);var context=CreateNativeStaffReadContext(p,s,frames.Values.Select(f=>f.UID));
  var heads=new List<object>();
  foreach(var f in frames.Values.OrderBy(x=>x.Index)) {
   NativeStaffProfile profile=null;string error=null;
   try{profile=ReadNativeStaffProfileScoped(p,s,f.UID,context);}catch(InvalidDataException e){error=e.Message;}
   heads.Add(new{Uid=f.UID,PersonIndex=f.Index,PersonType=f.Kind,RecordStart=f.Start,RecordFooter=f.Footer,OwnerOffset=f.Owner,OwnerTeamIndex=f.Club,Role=f.Role,ContractBytes=f.ContractLength,
     RecordSha256=T1Hash(p,f.Start,f.Footer+8-f.Start),JoinedDateFM=T1ReadDate(p,f.Owner+5).ToString("yyyy-MM-dd"),
     Profile=profile,AttributeOffsets=profile==null?null:profile.Offsets,ProfileError=error,
     Status=profile==null?"FRAME_ONLY_PROFILE_UNSUPPORTED_REFUSE_ASSIGNMENT":"TYPED_TYPE1_PROFILE_READ_ONLY"});
  }
  var rows=new List<object>();
  foreach(var t in selected) {
   int at=t.RosterOffset+2+4*BitConverter.ToUInt16(s,t.RosterOffset);var staff=ReadStaffTeamMembers(s,t,count);
   rows.Add(new{TeamUid=BitConverter.ToInt32(s,t.Footer+4),TeamIndex=t.ClubIndex,RecordStart=t.Start,RecordFooter=t.Footer,ManagerOffset=t.Start+23,ManagerPersonIndex=BitConverter.ToInt32(s,t.Start+23),StaffOffset=at,Staff=staff});
  }
  var confidence=WBManagerConfidence(s,count,teams.Values.Max(t=>t.Footer+8));
  var confidencePeople=new HashSet<int>(confidence.Rows.Select(r=>r.PersonIndex).Where(i=>i>=0));
  var candidates=teams.Values.Where(t=>confidencePeople.Contains(BitConverter.ToInt32(s,t.Start+23)))
   .Select(t=>new{TeamUid=BitConverter.ToInt32(s,t.Footer+4),TeamIndex=t.ClubIndex,ManagerPersonIndex=BitConverter.ToInt32(s,t.Start+23)}).OrderBy(t=>t.TeamUid).ToArray();
  Directory.CreateDirectory(output);
  using(var stream=new StreamWriter(new FileStream(Path.Combine(output,"managers.json"),FileMode.CreateNew)))stream.Write(json.Serialize(new{Status="READ_ONLY_SCOPED_MANAGER_FRAMES_AND_SUPPORTED_PROFILES",Teams=rows,Heads=heads,Confidence=confidence,ConfidenceHeadCandidates=candidates,PersonHeaderCount=count,SourceMutations=0,PersonCreation=0,AllStaffCoverage=false}));
 }
}
