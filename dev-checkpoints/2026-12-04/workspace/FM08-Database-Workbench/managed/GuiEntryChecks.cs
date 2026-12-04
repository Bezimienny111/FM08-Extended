using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;
internal static class GuiEntryChecks {
 static int Main(string[] args){try{
  var a=typeof(UefaPrivateProgram).Assembly;var entry=a.EntryPoint;
  if(entry?.DeclaringType?.FullName!="FmLauncher.Program"||entry.Name!="Main"
     ||!entry.IsStatic||entry.GetCustomAttributes(typeof(STAThreadAttribute),false).Length!=1
     ||!entry.GetParameters().Select(x=>x.ParameterType).SequenceEqual(new[]{typeof(string[])}))throw new InvalidDataException("Existing assembly is not the reviewed GUI entry point");
  string r=JsonSerializer.Serialize(new{Status="PASS_ACTUAL_EXISTING_GUI_ENTRYPOINT_METADATA_NOT_INVOKED",EntryPoint=entry.DeclaringType.FullName+"."+entry.Name,StaThread=true,Checks=5,MainInvoked=false,GuiOpened=false,GameStarted=false,ProcessMemoryAccess=false});
  using(var s=new FileStream(args[0],FileMode.CreateNew))s.Write(System.Text.Encoding.UTF8.GetBytes(r));Console.WriteLine(r);return 0;
 }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
