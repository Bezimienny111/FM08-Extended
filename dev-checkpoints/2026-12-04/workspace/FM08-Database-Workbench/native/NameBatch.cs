using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Collections;
using System.Collections.Generic;

public partial class FM08_Database_Editor {
 sealed class WBNameBatch {
  public List<MBEdit> People=new List<MBEdit>();
  public List<NativeBulkEdit> Server=new List<NativeBulkEdit>(),Client=new List<NativeBulkEdit>();
  public NativeStaffIdPool Pool;
 }
 static Dictionary<string,object> NBDict(object value){return (Dictionary<string,object>)value;}
 static int NBInt(Dictionary<string,object> row,string key){return Convert.ToInt32(row[key]);}
 static void NBDelta(Dictionary<int,int> delta,int index,int value) {
  if(index<0)return;if(!delta.ContainsKey(index))delta[index]=0;delta[index]+=value;
 }
 static WBNameBatch WBPrepareNameBatch(byte[] people,byte[] server,byte[] client,List<MBAction> actions,Dictionary<string,object> plan) {
  var result=new WBNameBatch();var tables=WBReadNames(server,client);string[] fields={"first_name","last_name","common_name"};
  var declared=((ArrayList)plan["tables"]).Cast<object>().Select(NBDict).ToArray();
  if(declared.Length!=3)throw new InvalidDataException("Three bound NAME tables required");
  for(int k=0;k<3;++k) {
   var d=declared[k];var t=tables[k];
   if(NBInt(d,"Kind")!=k||NBInt(d,"Start")!=t.Start||NBInt(d,"End")!=t.End||NBInt(d,"ClientStart")!=t.ClientStart||NBInt(d,"Count")!=t.Rows.Count||Convert.ToString(d["Sha256"])!=t.Sha256)
     throw new InvalidDataException("Pinned NAME table pre-state differs");
  }
  var players=((ArrayList)plan["players"]).Cast<object>().Select(NBDict).ToArray();
  if(players.Length!=actions.Count)throw new InvalidDataException("NAME selection count differs");
  var additions=((ArrayList)plan["additions"]).Cast<object>().Select(NBDict).ToArray();
  var allIds=additions.Select(a=>NBInt(a,"uid")).ToArray();
  if(allIds.Distinct().Count()!=allIds.Length||allIds.Any(x=>x<1850000000||x>=1851000000))throw new InvalidDataException("Invalid shared NAME UID allocation");
  if(allIds.Length!=0) {
   result.Pool=new NativeStaffIdPool(allIds.Min(),allIds.Max()+1,people,server,client);
   foreach(int uid in allIds.OrderBy(x=>x))if(result.Pool.Allocate(2)!=uid)throw new InvalidDataException("Shared NAME UID collision");
  }
  var delta=new[]{new Dictionary<int,int>(),new Dictionary<int,int>(),new Dictionary<int,int>()};
  var uses=new Dictionary<string,int>[3];var allocated=new Dictionary<string,int>[3];
  for(int k=0;k<3;++k) {
   uses[k]=new Dictionary<string,int>(StringComparer.Ordinal);allocated[k]=new Dictionary<string,int>(StringComparer.Ordinal);int index=tables[k].Rows.Count;
   foreach(var a in additions.Where(a=>NBInt(a,"kind")==k)) {
    string text=Convert.ToString(a["text"]);
    if(string.IsNullOrWhiteSpace(text)||text.Length>120||text.Any(char.IsControl)||tables[k].FirstByText.ContainsKey(text)||allocated[k].ContainsKey(text))throw new InvalidDataException("Invalid appended NAME text");
    allocated[k].Add(text,index++);uses[k].Add(text,0);
   }
  }
  if(additions.Any(a=>NBInt(a,"kind")<0||NBInt(a,"kind")>2))throw new InvalidDataException("Invalid NAME kind");
  for(int i=0;i<actions.Count;++i) {
   var action=actions[i];var saved=players[i];var before=NBDict(saved["Before"]);var targets=NBDict(saved["Targets"]);var expected=NBDict(action.Row["expected_names"]);
   if(NBInt(saved,"Uid")!=action.Uid||NBInt(saved,"PersonIndex")!=action.Person||NBInt(saved,"PersonStart")!=action.P.PersonOffset-15)throw new InvalidDataException("NAME player pin differs");
   int footer=NBInt(saved,"PersonFooter");
   if(footer<action.P.PersonOffset+4||footer>people.Length-8||BitConverter.ToInt32(people,footer)!=action.Person||BitConverter.ToInt32(people,footer+4)!=action.Uid)throw new InvalidDataException("NAME PLAYER footer differs");
   int[] positions={action.P.FirstNameIdOffset,action.P.LastNameIdOffset,action.P.CommonNameIdOffset};
   for(int k=0;k<3;++k) {
    int pos=positions[k],old=BitConverter.ToInt32(people,pos);WBNameRow row=null;
    if(pos<action.P.PersonOffset+4||pos>footer-4||old<-1||(old==-1&&k!=2)||old>=tables[k].Rows.Count)throw new InvalidDataException("NAME typed reference invalid");
    if(old>=0)row=tables[k].Rows[old];string value=row==null?"":row.Value;var b=NBDict(before[fields[k]]);
    if(NBInt(b,"Offset")!=pos||NBInt(b,"Index")!=old||Convert.ToString(b["Text"])!=value||Convert.ToString(expected[fields[k]])!=value||NBInt(b,"NameUid")!=(row==null?-1:row.Uid)||NBInt(b,"References")!=(row==null?0:row.References))throw new InvalidDataException("NAME expected player reference changed");
    if(!action.Row.ContainsKey(fields[k])) {if(targets.ContainsKey(fields[k]))throw new InvalidDataException("Unrequested NAME target");continue;}
    string text=Convert.ToString(action.Row[fields[k]]);
    if(text.Length>120||text.Any(char.IsControl)||(k!=2&&string.IsNullOrWhiteSpace(text)))throw new InvalidDataException("Invalid NAME text boundary");
    WBNameRow found;bool reuse=tables[k].FirstByText.TryGetValue(text,out found);
    string disposition=text==value?"KEEP_REFERENCE":k==2&&text==""?"CLEAR_COMMON":reuse?"REUSE_NAME":"NEW_NAME_REQUIRED";
    int index=disposition=="KEEP_REFERENCE"?old:disposition=="CLEAR_COMMON"?-1:reuse?found.Index:-1;
    int uid=disposition=="KEEP_REFERENCE"?(row==null?-1:row.Uid):disposition=="CLEAR_COMMON"?-1:reuse?found.Uid:-1;
    var target=NBDict(targets[fields[k]]);
    if(Convert.ToString(target["Disposition"])!=disposition||Convert.ToString(target["Text"])!=text||NBInt(target,"Index")!=index||NBInt(target,"NameUid")!=uid)throw new InvalidDataException("Bound NAME target differs");
    if(disposition=="NEW_NAME_REQUIRED") {if(!allocated[k].ContainsKey(text))throw new InvalidDataException("Missing shared NAME UID");index=allocated[k][text];uses[k][text]++;}
    if(index!=old){NBDelta(delta[k],old,-1);if(index<tables[k].Rows.Count)NBDelta(delta[k],index,1);}
    result.People.Add(new MBEdit{At=pos,Remove=4,Add=BitConverter.GetBytes(index)});
   }
  }
  for(int k=0;k<3;++k) {
   var table=tables[k];var se=new List<NativeBulkEdit>();var ce=new List<NativeBulkEdit>();
   foreach(var item in delta[k]) {
    var row=table.Rows[item.Key];int count=row.References+item.Value;
    if(count<0||count>65535)throw new InvalidDataException("NAME reference counter under/overflow");
    se.Add(new NativeBulkEdit{Offset=row.CounterOffset,Removed=2,Added=BitConverter.GetBytes((ushort)count)});
   }
   var extra=new List<byte[]>();
   foreach(var a in additions.Where(a=>NBInt(a,"kind")==k)) {
    string text=Convert.ToString(a["text"]);int count=uses[k][text];
    if(count<1||count>65535)throw new InvalidDataException("Unused/overflow shared NAME allocation");
    var row=new byte[22+2*text.Length];BitConverter.GetBytes(text.Length).CopyTo(row,1);Encoding.Unicode.GetBytes(text).CopyTo(row,5);
    new byte[]{0,0,1,0,0,255,255,255,255}.CopyTo(row,5+2*text.Length);BitConverter.GetBytes((ushort)count).CopyTo(row,7+2*text.Length);
    BitConverter.GetBytes(allocated[k][text]).CopyTo(row,row.Length-8);BitConverter.GetBytes(NBInt(a,"uid")).CopyTo(row,row.Length-4);extra.Add(row);
   }
   if(extra.Count!=0) {
    se.Add(new NativeBulkEdit{Offset=table.Start,Removed=4,Added=BitConverter.GetBytes(table.Rows.Count+extra.Count)});
    se.Add(new NativeBulkEdit{Offset=table.End,Removed=0,Added=extra.SelectMany(x=>x).ToArray()});
   }
   foreach(var edit in se)ce.Add(new NativeBulkEdit{Offset=table.ClientStart+edit.Offset-table.Start,Removed=edit.Removed,Added=edit.Added});
   result.Server.AddRange(se);result.Client.AddRange(ce);
  }
  return result;
 }
}
