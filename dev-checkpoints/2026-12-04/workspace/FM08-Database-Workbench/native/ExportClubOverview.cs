using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Collections.Generic;
using System.Web.Script.Serialization;

public partial class FM08_Database_Editor {
 // Reuses the reviewed X4 ReadAll loop with the same typed validator, directly rather than via reflection.
 static Dictionary<int,NativeClubDivisionRecord> WorkbenchReadAllType10(byte[] server,int persons) {
  var result=new Dictionary<int,NativeClubDivisionRecord>();
  for(int start=8;start<server.Length-65;start++) {
   if(server[start]!=10)continue;
   int previous=BitConverter.ToInt32(server,start-8),division=BitConverter.ToInt32(server,start+7),last=BitConverter.ToInt32(server,start+11);
   if(previous<0||previous>=server.Length/71||division< -1||division>=server.Length/4||last< -1||last>=server.Length/4)continue;
   NativeClubDivisionRecord record;
   if(!TryReadNativeClubRecord(server,start,persons,out record))continue;
   if(result.ContainsKey(record.ClubIndex))throw new InvalidDataException("Duplicate full-range TEAM index");
   result.Add(record.ClubIndex,record);start=record.Footer+7;
  }
  if(result.Count==0||result.Values.Select(r=>BitConverter.ToInt32(server,r.Footer+4)).Distinct().Count()!=result.Count)throw new InvalidDataException("Missing/duplicate full-range TEAM identities");
  return result;
 }

 public static void WorkbenchExportClubOverview(string source,string output) {
  source=Path.GetFullPath(source);output=Path.GetFullPath(output);
  if(File.Exists(output)||Directory.Exists(output)||output.Equals(source,StringComparison.OrdinalIgnoreCase)||output.StartsWith(source+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("New report outside source required");
  byte[] server=DecompressFile(Path.Combine(source,"server_db.dat")),people=DecompressFile(Path.Combine(source,"people_db.dat"));
  int persons=BitConverter.ToInt32(people,0);
  var legacy=ParseNativeClubDivisions(server,persons);var all=WorkbenchReadAllType10(server,persons);
  foreach(var pair in legacy) {
   NativeClubDivisionRecord full;
   if(!all.TryGetValue(pair.Key,out full)||full.Start!=pair.Value.Start||full.Footer!=pair.Value.Footer||full.CurrentDivisionIndex!=pair.Value.CurrentDivisionIndex||full.PreviousDivisionIndex!=pair.Value.PreviousDivisionIndex)throw new InvalidDataException("Full-range scan lost/changed legacy record");
  }
  var rows=all.Values.OrderBy(r=>r.ClubIndex).Select(r=>new {
   TeamIndex=r.ClubIndex,TeamUID=BitConverter.ToInt32(server,r.Footer+4),FamilyIndexCandidate=GetNativeClubContractReference(server,r),
   ReputationRaw=BitConverter.ToInt16(server,r.Start+3),ReserveHeuristicOnly=IsNativeReserveClub(server,r),
   CurrentDivisionIndex=r.CurrentDivisionIndex,PreviousDivisionIndex=r.PreviousDivisionIndex,EuropeanCompetitionIndex=r.EuropeanCompetitionIndex,
   SecondaryDivisionIndex=BitConverter.ToInt32(server,r.Start+15),RegionalDivisionIndex=BitConverter.ToInt32(server,r.Start+47),
   RecordStart=r.Start,RecordFooter=r.Footer,RosterCount=BitConverter.ToUInt16(server,r.RosterOffset),LegacyIncluded=legacy.ContainsKey(r.ClubIndex)
  }).ToArray();
  var json=new JavaScriptSerializer { MaxJsonLength=64*1024*1024 };
  using(var stream=new StreamWriter(new FileStream(output,FileMode.CreateNew),new UTF8Encoding(false)))
   stream.WriteLine(json.Serialize(new { Status="PASS_FULL_RANGE_TYPE10_SCAN_NOT_ALL_TEAM_TYPES_OR_SENIOR_ELIGIBILITY", NativeWrites=0,LegacyCount=legacy.Count,FullType10Count=rows.Length,Rows=rows }));
  Console.WriteLine("Legacy TEAM: "+legacy.Count+"; full-range type10: "+rows.Length);
 }
}

class ReadOnlyClubs {
 static int Main(string[] args) { try {
  if(args.Length!=2)throw new ArgumentException("Expected source database and new JSON report");
  FM08_Database_Editor.WorkbenchExportClubOverview(args[0],args[1]);return 0;
 } catch(Exception e) {Console.Error.WriteLine(e.ToString());return 1;} }
}
