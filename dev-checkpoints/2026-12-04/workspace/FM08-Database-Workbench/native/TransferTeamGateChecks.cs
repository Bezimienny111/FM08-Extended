using System;
using System.IO;
using System.Text;
using System.Reflection;
using System.Collections;
using System.Collections.Generic;
using System.Linq;

class NativeTransferTeamGateChecks {
 static int checks;
 static object Call(string method,params object[] args){return typeof(FM08_Database_Editor).GetMethod(method,BindingFlags.NonPublic|BindingFlags.Static).Invoke(null,args);}
 static void Need(bool b,string why){if(!b)throw new Exception(why);checks++;}
 static void Refuse(Action action){try{action();}catch(Exception e){if(e is TargetInvocationException)e=e.InnerException;if(e is InvalidDataException||e is DecoderFallbackException){checks++;return;}throw;}throw new Exception("Unproved source destination accepted");}
 static void Text(BinaryWriter w,string s){w.Write(s.Length);w.Write(Encoding.Unicode.GetBytes(s));if(s.Length>0)w.Write((ushort)0);}
 static void Prefix(BinaryWriter w,bool client){w.Write((byte)0);w.Write(5);w.Write((byte)0);Text(w,"Nick");w.Write((byte)0);Text(w,"");w.Write(new byte[2]);w.Write((ushort)1900);w.Write(new byte[client?7:4]);}
 static void Names(BinaryWriter w){Text(w,"Club \u0141\U0001f600");Text(w,"C");w.Write((byte)0);}
 static byte[] Tail(int kind){using(var s=new MemoryStream())using(var w=new BinaryWriter(s)){w.Write((byte)0);w.Write(new byte[21]);w.Write((byte)kind);w.Write(new byte[3]);w.Write(0);w.Write(0);w.Write((byte)0);w.Write(0);w.Write((byte)0);w.Flush();return s.ToArray();}}
 static byte[] Suffix(int[] indices){using(var s=new MemoryStream())using(var w=new BinaryWriter(s)){w.Write((byte)indices.Length);foreach(int i in indices)w.Write(i);w.Write((byte)1);w.Write(new byte[8]);w.Write((ushort)1);w.Write(new byte[14]);w.Write(new byte[17]);w.Write((byte)1);w.Write(new byte[20]);w.Flush();return s.ToArray();}}
 sealed class Fixture {
  internal byte[] Client,Server;internal Dictionary<string,object> Plan,Reference,Family;
  internal Dictionary<string,object>[] Actions;internal Dictionary<int,FM08_Database_Editor.NativeClubDivisionRecord> Teams;
 }
 static Fixture Make(int secondKind=3,bool unknown=false) {
  var f=new Fixture();using(var s=new MemoryStream())using(var w=new BinaryWriter(s)){w.Write(1);Prefix(w,true);Names(w);w.Write(0);w.Write(90);w.Flush();f.Client=s.ToArray();}
  f.Teams=new Dictionary<int,FM08_Database_Editor.NativeClubDivisionRecord>();int list,footer,end;
  using(var s=new MemoryStream())using(var w=new BinaryWriter(s)) {
   w.Write(1);Prefix(w,false);Names(w);list=(int)s.Position;w.Write(Suffix(unknown?new[]{1,2,99}:new[]{1,2}));footer=(int)s.Position;w.Write(0);w.Write(90);end=(int)s.Position;
   for(int index=1;index<=2;index++){int start=(int)s.Position;var header=new byte[63];header[0]=10;w.Write(header);int roster=(int)s.Position;w.Write((ushort)0);w.Write(Tail(index==1?0:secondKind));int stop=(int)s.Position;w.Write(index);w.Write(index==1?200:100);f.Teams.Add(index,new FM08_Database_Editor.NativeClubDivisionRecord{ClubIndex=index,Start=start,Footer=stop,RosterOffset=roster});}
   w.Flush();f.Server=s.ToArray();
  }
  f.Family=new Dictionary<string,object>{{"ClubIndex",0},{"ClubUid",90},{"RecordStart",4},{"RecordFooter",footer},{"ListOffset",list}};
  f.Reference=new Dictionary<string,object>{{"action_id","a"},{"field","target_uid"},{"role","CONTRACT_OWNER_TARGET"},{"team_uid",200},{"club_uid",90},{"team_index",1},{"family_index",0}};
  var frame=new Dictionary<string,object>{{"count_offset",0},{"end_offset",end},{"rows",new ArrayList{f.Family}}};
  var source=new Dictionary<string,object>{{"schema",1},{"policy","SOURCE_FIRST_TEAM_DESTINATIONS_REVIEW_NONFIRST_V1"},{"references",new ArrayList{f.Reference}},{"family_table",frame}};
  f.Plan=new Dictionary<string,object>{{"source_team_plan",source}};f.Actions=new[]{new Dictionary<string,object>{{"action_id","a"},{"operation","transfer"},{"target_uid",200}}};return f;
 }
 static int Validate(Fixture f){return (int)Call("TGValidateDestinations",f.Plan,f.Server,f.Client,f.Teams,f.Actions);}
 static int Main(){try {
  var f=Make();Need(Validate(f)==1,"separate CLUB90 and firstTEAM200 accepted from actual slot");
  var client=(Array)Call("TGReadClientFamilies",f.Client,1);Need(client.Length==1,"whole typed client family");
  Refuse(()=>Call("TGReadClientFamilies",f.Client.Concat(f.Client).ToArray(),1));
  foreach(var indices in new[]{new int[0],new[]{7},new[]{7,3}}){byte[] b=Suffix(indices);Need(((int[])Call("TGReadSuffix",b,0,b.Length)).SequenceEqual(indices),"recorded source order");Refuse(()=>Call("TGReadSuffix",b,0,b.Length-1));Refuse(()=>Call("TGReadSuffix",b.Concat(new byte[]{0}).ToArray(),0,b.Length+1));}
  var dup=Suffix(new[]{7,7});Refuse(()=>Call("TGReadSuffix",dup,0,dup.Length));var neg=Suffix(new[]{-1});Refuse(()=>Call("TGReadSuffix",neg,0,neg.Length));
  foreach(object value in new object[]{true,"1",(long)1})Refuse(()=>Call("TGInt",value));
  foreach(int kind in new[]{0,3}){f=Make(kind);f.Actions[0]["target_uid"]=100;f.Reference["team_uid"]=100;f.Reference["team_index"]=2;Refuse(()=>Validate(f));}
  f=Make(3,true);Refuse(()=>Validate(f));
  f=Make();f.Plan.Remove("source_team_plan");Refuse(()=>Validate(f));
  f=Make();f.Reference["club_uid"]=200;Refuse(()=>Validate(f));
  f=Make();f.Reference["role"]="BORROWER_TEAM_TARGET";Refuse(()=>Validate(f));
  f=Make();f.Family["ListOffset"]=(int)f.Family["ListOffset"]+1;Refuse(()=>Validate(f));
  f=Make();f.Family["ClubUid"]=200;Refuse(()=>Validate(f));
  f=Make();f.Actions=new[]{new Dictionary<string,object>{{"action_id","free"},{"operation","release"}}};Refuse(()=>Validate(f));f.Plan.Clear();Need(Validate(f)==0,"no invented destination for release");
  Console.WriteLine("PASS "+checks+" actual compiled native source destination checks; no game or runtime eligibility claim");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
