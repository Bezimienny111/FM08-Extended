using System;
using System.IO;
using System.Text;
using System.Reflection;
using System.Linq;

class NativeTeamTailChecks {
 static int checks;
 static void Need(bool ok,string reason){if(!ok)throw new Exception(reason);checks++;}
 static byte[] Tail(int kind,bool names) {
  using(var s=new MemoryStream())using(var w=new BinaryWriter(s)) {
   w.Write((byte)2);w.Write(123);w.Write(-1);w.Write(Enumerable.Repeat((byte)17,21).ToArray());w.Write((byte)kind);
   w.Write(new byte[]{0,0,19});w.Write(3);
   foreach(string value in names?new[]{"Klub \u0141\u00f3d\u017a \U0001f600 B","Klub B"}:new[]{"",""}) {
    w.Write(value.Length);w.Write(new UnicodeEncoding(false,false,true).GetBytes(value));if(value.Length!=0)w.Write((ushort)0);w.Write((byte)203);
   }
   w.Flush();return s.ToArray();
  }
 }
 static object Resolve(byte[] source,FM08_Database_Editor.NativeClubDivisionRecord row) {
  return typeof(FM08_Database_Editor).GetMethod("GetNativeClubContractReference",BindingFlags.NonPublic|BindingFlags.Static).Invoke(null,new object[]{source,row});
 }
 static void Refuse(Action action){try{action();}catch(Exception e){if(e is TargetInvocationException)e=e.InnerException;if(e is InvalidDataException||e is EndOfStreamException||e is DecoderFallbackException){checks++;return;}throw;}throw new Exception("Malformed tail accepted");}
 static int Main(){try {
  foreach(int kind in new[]{0,3,9,16,255})foreach(bool names in new[]{false,true}) {
   byte[] raw=Tail(kind,names);var tail=FM08_Database_Editor.DecodeWorkbenchTeamTail(raw);
   Need(tail.FamilyIndex==3&&tail.StoredKind==kind,"family/kind");Need(tail.FullName.Contains("Klub")==names,"optional names");
   int start=8,roster=start+63,begin=roster+2,footer=begin+raw.Length;byte[] server=new byte[footer+8];
   BitConverter.GetBytes(50).CopyTo(server,0);server[start]=10;raw.CopyTo(server,begin);BitConverter.GetBytes(51).CopyTo(server,footer);BitConverter.GetBytes(999).CopyTo(server,footer+4);
   var row=new FM08_Database_Editor.NativeClubDivisionRecord{Start=start,RosterOffset=roster,Footer=footer,ClubIndex=51};
   Need((int)Resolve(server,row)==3,"actual derived resolver");
   server[footer+4]=0;server[footer+5]=0;server[footer+6]=0;server[footer+7]=0;Refuse(()=>Resolve(server,row));
   var wrong=(byte[])raw.Clone();wrong[tail.StoredKindOffset+1]=1;Refuse(()=>FM08_Database_Editor.DecodeWorkbenchTeamTail(wrong));
   wrong=(byte[])raw.Clone();BitConverter.GetBytes(-1).CopyTo(wrong,tail.FamilyOffset);Refuse(()=>FM08_Database_Editor.DecodeWorkbenchTeamTail(wrong));
   Refuse(()=>FM08_Database_Editor.DecodeWorkbenchTeamTail(raw.Take(raw.Length-1).ToArray()));
   Refuse(()=>FM08_Database_Editor.DecodeWorkbenchTeamTail(raw.Concat(new byte[]{0}).ToArray()));
   wrong=(byte[])raw.Clone();BitConverter.GetBytes(8193).CopyTo(wrong,tail.FamilyOffset+4);Refuse(()=>FM08_Database_Editor.DecodeWorkbenchTeamTail(wrong));
   if(names){wrong=(byte[])raw.Clone();int n=BitConverter.ToInt32(raw,tail.FamilyOffset+4);wrong[tail.FamilyOffset+8+2*n]=1;Refuse(()=>FM08_Database_Editor.DecodeWorkbenchTeamTail(wrong));}
  }
  Console.WriteLine("PASS "+checks+" actual derived native TEAM tail/resolver checks; no runtime first-team claim");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
