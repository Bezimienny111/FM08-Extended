using System;
using System.Collections.Generic;
using System.Reflection;
class ExportNameChecks {
 static int checks;
 static void Check(bool value) {checks++;if(!value)throw new Exception("Export NAME check failed: "+checks);}
 static object[] Read(MethodInfo method,byte[] people,int offset,Dictionary<int,string> names,bool valid,string expected) {
  object[] args={people,offset,names,"STALE_HEURISTIC_VALUE"};
  Check((bool)method.Invoke(null,args)==valid);Check((string)args[3]==expected);return args;
 }
 static int Main(string[] args) {try {
  var assembly=Assembly.LoadFrom(args[0]);
  var method=assembly.GetType("ReadOnlyPlayers").GetMethod("ExportName",BindingFlags.Static|BindingFlags.NonPublic);
  var names=new Dictionary<int,string>{{0,"Kevin"},{1,"\u0141ukasz"}};
  byte[] people=new byte[16];BitConverter.GetBytes(1).CopyTo(people,4);
  Read(method,people,4,names,true,"Kevin");
  BitConverter.GetBytes(2).CopyTo(people,4);Read(method,people,4,names,true,"\u0141ukasz");
  foreach(int invalid in new[]{-1,0,3,int.MaxValue,int.MinValue}) {
   BitConverter.GetBytes(invalid).CopyTo(people,4);Read(method,people,4,names,false,"");
  }
  foreach(int invalid in new[]{-1,0,13,int.MaxValue})Read(method,people,invalid,names,false,"");
  BitConverter.GetBytes(1).CopyTo(people,12);Read(method,people,12,names,true,"Kevin");
  // Reordering a valid table changes its actual reference; missing refs never acquire a guessed name.
  BitConverter.GetBytes(-1).CopyTo(people,4);Read(method,people,4,new Dictionary<int,string>{{0,"Other"},{1,"Kevin"}},false,"");
  Console.WriteLine("Export NAME checks: "+checks);return 0;
 }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;} }
}
