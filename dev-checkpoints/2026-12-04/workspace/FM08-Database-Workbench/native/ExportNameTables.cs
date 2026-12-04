using System;
class ReadOnlyNames {
 static int Main(string[] args) {try {
  if(args.Length!=1)throw new ArgumentException("One read-only NAME request required");
  FM08_Database_Editor.WorkbenchReadNames(args[0]);return 0;
 }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
