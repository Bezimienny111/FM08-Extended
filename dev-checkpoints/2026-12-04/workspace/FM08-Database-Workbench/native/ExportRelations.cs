using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Collections.Generic;
using System.Globalization;
using System.Web.Script.Serialization;

public partial class FM08_Database_Editor {
 static StreamWriter RWriter(string folder,string name,string header) {
  var w=new StreamWriter(new FileStream(Path.Combine(folder,name),FileMode.CreateNew),new UTF8Encoding(false));w.WriteLine(header);return w;
 }
 static string RCSV(object x) {return "\""+Convert.ToString(x,CultureInfo.InvariantCulture).Replace("\"","\"\"")+"\"";}
 static void RRow(StreamWriter w,params object[] values) {w.WriteLine(string.Join(",",values.Select(RCSV)));}
 static int RFooter(byte[] p,int start,int person,int uid) {
  int found=-1;
  for(int at=start+200;at<=Math.Min(p.Length-8,start+4096);at++) {
   if(BitConverter.ToInt32(p,at)!=person||BitConverter.ToInt32(p,at+4)!=uid)continue;
   if(found>=0)return -1;found=at;
  }
  return found;
 }

 public static void ExportReadOnlyRelations(byte[] people,byte[] server,Dictionary<int,PersonDetails> persons,string output) {
  int count=BitConverter.ToInt32(people,0);
  var teams=ParseNativeClubDivisions(server,count);
  var teamFamilyReferences=new Dictionary<int,int>();
  var byFamily=new Dictionary<int,List<int>>();var membership=new Dictionary<int,List<int>>();
  using(var w=RWriter(output,"clubs.csv","TeamIndex,TeamUID,FamilyReference,ReserveHeuristicOnly,CurrentDivisionIndex,PreviousDivisionIndex,RosterCount"))
  using(var r=RWriter(output,"rosters.csv","TeamIndex,TeamUID,PersonIndex")) {
   foreach(var t in teams.Values.OrderBy(x=>x.ClubIndex)) {
    int uid=BitConverter.ToInt32(server,t.Footer+4),family=GetNativeClubContractReference(server,t);
    teamFamilyReferences.Add(t.ClubIndex,family);
    bool reserve=IsNativeReserveClub(server,t);int n=BitConverter.ToUInt16(server,t.RosterOffset);
    if(family>=0) {if(!byFamily.ContainsKey(family))byFamily[family]=new List<int>();byFamily[family].Add(uid);}
    RRow(w,t.ClubIndex,uid,family,reserve,t.CurrentDivisionIndex,t.PreviousDivisionIndex,n);
    for(int j=0;j<n;j++) {
     int person=BitConverter.ToInt32(server,t.RosterOffset+2+4*j);
     if(person<0||person>=count)throw new InvalidDataException("Roster person outside native range");
     if(!membership.ContainsKey(person))membership[person]=new List<int>();membership[person].Add(uid);
     RRow(r,t.ClubIndex,uid,person);
    }
   }
  }
  var familyIdentity=new Dictionary<int,HashSet<int>>();
  int teamStart=teams.Values.Min(t=>t.Start);
  for(int at=0;at<=teamStart-8;at++) {
   int family=BitConverter.ToInt32(server,at);
   if(!byFamily.ContainsKey(family))continue;
   int uid=BitConverter.ToInt32(server,at+4);
   if(!byFamily[family].Contains(uid)||IsInsideNativeString(server,at)||at==1138279
      ||!IsNativeClubFamilyBoundary(server,at+8,teamStart))continue;
   if(!familyIdentity.ContainsKey(family))familyIdentity[family]=new HashSet<int>();
   if(!familyIdentity[family].Add(uid))throw new InvalidDataException("Duplicate NAME-TREE/UID family identity");
  }
  var loans=ParseNativeLoans(server,count);
  using(var w=RWriter(output,"loans.csv","LoanRecordIndex,LoanRecordUID,PersonIndex,DestinationTeamIndex,DestinationTeamUID,StartDateFM,EndDateFM,OptionsRaw,SquadNumberRaw,FeeToBuyRaw,WageContributionRaw"))
   foreach(var l in loans) {
    int uid=teams.ContainsKey(l.ClubId)?BitConverter.ToInt32(server,teams[l.ClubId].Footer+4):-1;
    RRow(w,l.RecordIndex,l.UniqueId,l.PersonIndex,l.ClubId,uid,l.StartDate.ToString("yyyy-MM-dd"),l.EndDate.ToString("yyyy-MM-dd"),l.OptionsRaw,l.SquadNumberRaw,l.FeeToBuyRaw,l.WageContributionRaw);
   }
  var retirement=ParseRetirements(server);
  using(var w=RWriter(output,"retirements.csv","PersonUID,RetirementDateFM"))
   foreach(var x in retirement.OrderBy(x=>x.Key))RRow(w,x.Key,x.Value.ToString("yyyy-MM-dd"));
  string futureStatus="SUPPORTED";int futureCount=0;
  try {
   int header;var future=ReadOnlyFuture.Parse(server,count,new HashSet<int>(teams.Keys),out header);futureCount=future.Count;
   using(var w=RWriter(output,"future-transfers.csv","RecordIndex,PersonIndex,DestinationTeamIndex,DestinationTeamUID,EffectiveDateFM"))
    foreach(var f in future)RRow(w,f.RecordId,f.PersonIndex,f.ClubIndex,BitConverter.ToInt32(server,teams[f.ClubIndex].Footer+4),f.Date.ToString("yyyy-MM-dd"));
  } catch(InvalidDataException e) {futureStatus="UNSUPPORTED_REFUSE_FUTURE_EDITS: "+e.Message;}
  int owned=0,free=0,unresolved=0,multiple=0,verifiedOwnerTeams=0;
  using(var w=RWriter(output,"ownership.csv","PersonUID,PersonIndex,Status,OwnerTeamIndex,OwnerFamilyReference,OwnerTeamUIDVerified,OwnerTeamUIDCandidates,RosterTeamUIDs,ContractCount,ContractBytes,WeeklyWageRaw,ContractEndDateFM,OwnerFieldOffset,ContractPayloadOffset,PersonStartOffset,PersonFooterOffset")) {
   foreach(var p in persons.Values.OrderBy(x=>x.UniqueId)) {
    int start=p.PersonOffset-15,person=BitConverter.ToInt32(people,start),footer=RFooter(people,start,person,p.UniqueId);
    string status="UNRESOLVED";int ownerIndex=-1,family=-1,blocks=0,bytes=0,wage=0,verifiedTeam=-1,ownerAt=-1,payloadAt=-1;string expiry="",candidates="";
    if(footer>=0) {
     int owner=FindNativePersonClubOffset(people,start,footer,person,p.NationIdOffset,p.ClubIdOffset);
     int noClub=FindNativeFreePlayerClubOffset(people,start,footer,p.NationIdOffset);
     if(owner>0&&noClub>0)throw new InvalidDataException("Conflicting free/owned fields");
     if(owner>0) {
      ownerAt=owner;
      ownerIndex=BitConverter.ToInt32(people,owner);blocks=people[owner+27];bytes=GetNativeContractLength(people,owner+28,footer,person);
      int payload=GetNativeClubContractOffset(people,owner+28,footer,person);
      if(bytes>0&&payload>=0&&payload+43<=footer) {
       payloadAt=payload;
       int year=BitConverter.ToUInt16(people,payload+41),day=BitConverter.ToUInt16(people,payload+39);
       if(year<1900||year>9999||day>=(DateTime.IsLeapYear(year)?366:365))throw new InvalidDataException("Invalid contract end");
       if(year!=1900||day!=0)expiry=new DateTime(year,1,1).AddDays(day).ToString("yyyy-MM-dd");
       wage=BitConverter.ToInt32(people,payload+35);status=blocks==1?"TYPED_OWNER_ONE_CONTRACT":"REVIEW_MULTIPLE_CONTRACTS";
       // HUMAN owner is TEAM index; main CONTRACT+31 is FAMILY reference.
       family=BitConverter.ToInt32(people,payload+31);
       if(byFamily.ContainsKey(family))candidates=string.Join("|",byFamily[family]);
       if(teams.ContainsKey(ownerIndex)&&teamFamilyReferences[ownerIndex]==family) {
        int ownerUid=BitConverter.ToInt32(server,teams[ownerIndex].Footer+4);
        if(familyIdentity.ContainsKey(family)&&familyIdentity[family].Count==1&&familyIdentity[family].Contains(ownerUid)) {verifiedTeam=ownerUid;verifiedOwnerTeams++;}
       } else status="REVIEW_OWNER_CONTRACT_FAMILY_MISMATCH";
       owned++;if(blocks!=1)multiple++;
      }
     } else if(noClub>0) {status="TYPED_FREE_PLAYER";free++;}
    }
    if(status=="UNRESOLVED")unresolved++;
    RRow(w,p.UniqueId,person,status,ownerIndex,family,verifiedTeam,candidates,membership.ContainsKey(person)?string.Join("|",membership[person]):"",blocks,bytes,wage,expiry,ownerAt,payloadAt,start,footer);
   }
  }
  using(var w=new StreamWriter(new FileStream(Path.Combine(output,"relation-result.json"),FileMode.CreateNew),new UTF8Encoding(false)))
   w.Write(new JavaScriptSerializer().Serialize(new{Status="READ_ONLY_TYPED_RELATIONS_PARTIAL_AUTHORITY",Teams=teams.Count,Loans=loans.Count,Retirements=retirement.Count,TypedOwned=owned,TypedFree=free,Unresolved=unresolved,MultipleContractReviews=multiple,VerifiedOwnerTeams=verifiedOwnerTeams,FutureTransfers=futureStatus,FutureTransferCount=futureCount,FamilyToTeam="UNIQUE_TYPED_NAME_TREE_IDENTITY_OR_REVIEW",NativeWrites=0}));
 }
}
