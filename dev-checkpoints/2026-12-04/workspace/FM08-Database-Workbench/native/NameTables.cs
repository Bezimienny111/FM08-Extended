using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;

public partial class FM08_Database_Editor {
 sealed class WBNameRow {
  public int Index,Uid,Start,End,CounterOffset,References;public string Value;
 }
 sealed class WBNameTable {
  public int Kind,Start,End,ClientStart;public string Sha256;
  public Dictionary<int,string> Labels;public List<WBNameRow> Rows;
  public Dictionary<string,WBNameRow> FirstByText;
 }
 static string WBNameHash(byte[] data,int at,int count) {
  using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(data,at,count)).Replace("-","").ToLowerInvariant();
 }
 static WBNameTable[] WBReadNames(byte[] server,byte[] client) {
  var result=new List<WBNameTable>();int anchor=FindNameTableStart(server,5000000,server.Length-1000);
  for(int kind=0;kind<3;++kind) {
   if(kind>0)anchor=FindNameTableStart(server,anchor+100000,server.Length-1000);
   if(anchor<0)throw new InvalidDataException("Missing bounded native NAME table");
   int end;var labels=ParseNativeNames(server,anchor,null,null,out end);
   int start=end-4-labels.Values.Sum(x=>22+2*x.Length);
   if(start<0||end>server.Length||labels.Count==0||BitConverter.ToInt32(server,start)!=labels.Count)throw new InvalidDataException("Native NAME count/extent differs");
   int mirror=FindNativeBytes(client,NativeStaffSlice(server,start,64),0,-1);
   if(mirror<0)throw new InvalidDataException("Missing NAME CLIENT mirror");
   StaffEqualRange(server,start,client,mirror,end-start);
   var rows=new List<WBNameRow>();int at=start+4;
   var byText=new Dictionary<string,WBNameRow>(StringComparer.Ordinal);
   for(int index=0;index<labels.Count;++index) {
    string value=labels[index-1];int size=22+2*value.Length;
    if(at+size>end||BitConverter.ToInt32(server,at+1)!=value.Length||BitConverter.ToInt32(server,at+size-8)!=index)
      throw new InvalidDataException("Native NAME row length/footer differs");
    var row=new WBNameRow{Index=index,Uid=BitConverter.ToInt32(server,at+size-4),Start=at,End=at+size,
      CounterOffset=at+7+2*value.Length,References=BitConverter.ToUInt16(server,at+7+2*value.Length),Value=value};
    rows.Add(row);if(!byText.ContainsKey(value))byText.Add(value,row);at+=size;
   }
   if(at!=end)throw new InvalidDataException("Native NAME end differs");
   result.Add(new WBNameTable{Kind=kind,Start=start,End=end,ClientStart=mirror,Labels=labels,Rows=rows,FirstByText=byText,Sha256=WBNameHash(server,start,end-start)});
  }
  return result.ToArray();
 }
 public static void WorkbenchReadNames(string requestFile) {
  var json=new System.Web.Script.Serialization.JavaScriptSerializer();json.MaxJsonLength=16*1024*1024;
  var request=json.Deserialize<Dictionary<string,object>>(File.ReadAllText(requestFile));
  if(Convert.ToString(request["purpose"])!="READ_ONLY_NAME_SNAPSHOT")throw new InvalidDataException("Read-only NAME request required");
  string source=Convert.ToString(request["source"]),output=Convert.ToString(request["output"]);
  if(Directory.Exists(output)||File.Exists(output)||Path.GetFullPath(output).StartsWith(Path.GetFullPath(source)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("New name report outside source required");
  byte[] server=DecompressFile(Path.Combine(source,"server_db.dat")),client=DecompressFile(Path.Combine(source,"client_db.dat")),people=DecompressFile(Path.Combine(source,"people_db.dat"));
  var tables=WBReadNames(server,client);
  var details=ParsePersonData(people,tables[0].Labels,tables[1].Labels,tables[2].Labels,ParseClubs(server)).Values.ToDictionary(p=>p.UniqueId);
  var selected=new List<object>();var seen=new HashSet<int>();string[] fields={"first_name","last_name","common_name"};
  foreach(Dictionary<string,object> row in (System.Collections.ArrayList)request["requests"]) {
   int uid=Convert.ToInt32(row["uid"]);if(!seen.Add(uid)||!details.ContainsKey(uid))throw new InvalidDataException("Missing/duplicate existing PLAYER UID in NAME request");
   var p=details[uid];int start=p.PersonOffset-15,person=BitConverter.ToInt32(people,start);
   int footer=FindNativeBytes(people,BitConverter.GetBytes(person).Concat(BitConverter.GetBytes(uid)).ToArray(),start+19,Math.Min(4096,people.Length-start-19));
   if(start<16||people[start+4]!=2||footer<=start+19)throw new InvalidDataException("Typed NAME player identity differs");
   int[] offsets={p.FirstNameIdOffset,p.LastNameIdOffset,p.CommonNameIdOffset};var old=new Dictionary<string,object>();var target=new Dictionary<string,object>();
   for(int kind=0;kind<3;++kind) {
    int pos=offsets[kind];if(pos<start+19||pos>footer-4)throw new InvalidDataException("NAME reference offset outside typed PLAYER");
    int index=BitConverter.ToInt32(people,pos);WBNameRow before=null;
    if(index>=0){if(index>=tables[kind].Rows.Count)throw new InvalidDataException("NAME reference outside complete table");before=tables[kind].Rows[index];}
    else if(index!=-1||kind!=2)throw new InvalidDataException("Unresolved native first/last NAME reference");
    old.Add(fields[kind],new{Offset=pos,Index=index,Text=before==null?"":before.Value,NameUid=before==null?-1:before.Uid,References=before==null?0:before.References});
    if(row.ContainsKey(fields[kind])) {
     string text=Convert.ToString(row[fields[kind]]);WBNameRow found;bool reuse=tables[kind].FirstByText.TryGetValue(text,out found);
     bool keep=text==(before==null?"":before.Value),clear=kind==2&&text=="";
     target.Add(fields[kind],new{Text=text,Disposition=keep?"KEEP_REFERENCE":clear?"CLEAR_COMMON":reuse?"REUSE_NAME":"NEW_NAME_REQUIRED",
       Index=keep?index:clear?-1:reuse?found.Index:-1,NameUid=keep?(before==null?-1:before.Uid):clear?-1:reuse?found.Uid:-1});
    }
   }
   selected.Add(new{Uid=uid,PersonIndex=person,PersonStart=start,PersonFooter=footer,Before=old,Targets=target});
  }
  if(selected.Count==0)throw new InvalidDataException("Empty NAME request");
  var pool=new NativeStaffIdPool(1850000000,1851000000,people,server,client);var candidates=new List<int>();
  for(int i=0;i<256;++i)candidates.Add(pool.Allocate(2));
  Directory.CreateDirectory(output);
  using(var stream=new StreamWriter(new FileStream(Path.Combine(output,"names.json"),FileMode.CreateNew))) {
   stream.Write(json.Serialize(new{Status="PASS_NATIVE_NAME_TABLE_MIRRORS_AND_SELECTED_REFERENCES_READ_ONLY",Tables=tables.Select(t=>new{t.Kind,t.Start,t.End,t.ClientStart,Count=t.Rows.Count,t.Sha256}),Players=selected,FreeNameUidCandidates=candidates,PersonWrites=0,DatabaseWrites=0,Scope="Existing typed PLAYER and3completeNAME tables;not all PERSON types or mutation proof"}));
  }
 }
}
