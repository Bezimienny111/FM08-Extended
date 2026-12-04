using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Reflection;
using System.Collections.Generic;
using System.Globalization;
using System.Web.Script.Serialization;

// Entry invokes parser functions only. No editor instance or writer is invoked.
class ReadOnlyPlayers {
 static string Csv(object value) { return "\""+Convert.ToString(value,CultureInfo.InvariantCulture).Replace("\"","\"\"")+"\""; }
 static object Call(string name,params object[] args) {
  return typeof(FM08_Database_Editor).GetMethod(name,BindingFlags.Static|BindingFlags.NonPublic).Invoke(null,args);
 }
 static bool ExportName(byte[] people,int offset,Dictionary<int,string> names,out string value) {
  value="";
  if(offset<=0||offset>people.Length-4)return false;
  string found;
  if(!names.TryGetValue(BitConverter.ToInt32(people,offset)-1,out found))return false;
  value=found;return true;
 }
 static int Main(string[] args) {try {
  if(args.Length!=2)throw new ArgumentException("Expected source-db new-output-directory");
  string source=Path.GetFullPath(args[0]),output=Path.GetFullPath(args[1]);
  if(Directory.Exists(output)||File.Exists(output)||output.StartsWith(source+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("Output must be new and outside source");
  byte[] server=(byte[])Call("DecompressFile",Path.Combine(source,"server_db.dat"));
  byte[] people=(byte[])Call("DecompressFile",Path.Combine(source,"people_db.dat"));
  var clubs=(Dictionary<int,string>)Call("ParseClubs",server);
  object[] fa={server,0,0};
  var first=(Dictionary<int,string>)Call("ParseFirstNames",fa);
  object[] la={server,(int)fa[2],null,0};
  var last=(Dictionary<int,string>)Call("ParseSurnames",la);
  var common=(Dictionary<int,string>)Call("ParseCommonNames",server,(int)la[3]);
  var persons=(Dictionary<int,FM08_Database_Editor.PersonDetails>)Call("ParsePersonData",people,first,last,common,clubs);
  if(persons.Count==0||persons.Values.Any(x=>x.UniqueId<=0)||persons.Values.Select(x=>x.UniqueId).Distinct().Count()!=persons.Count)
   throw new InvalidDataException("Empty or duplicate parsed player identities");
  int total=BitConverter.ToInt32(people,0);
  int unresolvedNames=0;
  var confirmedNames=new HashSet<int>();
  foreach(var pair in persons) {
   int start=pair.Value.PersonOffset-15;
   if(start<0||start+19>people.Length||BitConverter.ToInt32(people,start)<0||BitConverter.ToInt32(people,start)>=total
      ||people[start+4]!=2||BitConverter.ToInt32(people,start+15)!=pair.Key)
    throw new InvalidDataException("Typed player identity prefix differs");
   // Parser decorates LastName for GUI. Recover independent native NAME refs.
   var p=pair.Value;string rawFirst,rawLast;
   bool hasFirst=ExportName(people,p.FirstNameIdOffset,first,out rawFirst);
   bool hasLast=ExportName(people,p.LastNameIdOffset,last,out rawLast);
   // A legacy fallback may interpret another field as a NAME index after SI sorting.
   p.FirstName=rawFirst;p.LastName=rawLast;
   if(!hasFirst||!hasLast)unresolvedNames++;
   else confirmedNames.Add(pair.Key);
  }
  Directory.CreateDirectory(output);
  using(var writer=new StreamWriter(new FileStream(Path.Combine(output,"players.csv"),FileMode.CreateNew),new UTF8Encoding(false))) {
   writer.WriteLine("UID,PlayerIndex,PersonIndex,FirstName,LastName,CommonName,BirthDateFM,CA,PA,ClubIndexCandidate,NameStatus,RelationStatus");
   foreach(var pair in persons.OrderBy(x=>x.Value.UniqueId)) {
    var p=pair.Value;
    writer.WriteLine(string.Join(",",new object[]{p.UniqueId,pair.Key,BitConverter.ToInt32(people,p.PersonOffset-15),p.FirstName,p.LastName,p.CommonName,p.BirthDate.HasValue?p.BirthDate.Value.ToString("yyyy-MM-dd"):"",p.CA,p.PA,p.ClubId,confirmedNames.Contains(pair.Key)?"NATIVE_FIRST_LAST_REFS":"REVIEW_MISSING_NAME_REFS","PARSER_CANDIDATE_NOT_WRITE_AUTHORITY"}.Select(Csv)));
   }
  }
  using(var writer=new StreamWriter(new FileStream(Path.Combine(output,"native-result.json"),FileMode.CreateNew),new UTF8Encoding(false)))
   writer.Write(new JavaScriptSerializer().Serialize(new{Status="PASS_TYPED_PLAYER_PREFIX_EXPORT",Players=persons.Count,NamesWithoutBothReferences=unresolvedNames,AllPersonHeaderCount=total,StaffIncluded=false,FullCoverageProved=false,DatabaseWrites=0,BuildPlayerListUsed=false}));
  ExportReadOnlyRelationsBridge(people,server,persons,output);
  Console.WriteLine("Parsed player identities: "+persons.Count);return 0;
 }catch(Exception error){Console.Error.WriteLine(error.GetBaseException());return 1;} }
 static void ExportReadOnlyRelationsBridge(byte[] p,byte[] s,Dictionary<int,FM08_Database_Editor.PersonDetails> people,string output) {
  FM08_Database_Editor.ExportReadOnlyRelations(p,s,people,output);
 }
}
