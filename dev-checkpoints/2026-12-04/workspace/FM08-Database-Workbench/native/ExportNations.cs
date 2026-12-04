using System;
using System.IO;
using System.Reflection;
using System.Text;
using System.Linq;
using System.Web.Script.Serialization;

public sealed class WorkbenchNationReference {
 public int Index, Uid, ClientNameOffset, ClientFooterOffset, ServerFooterOffset;
 public string Name;
}

class ReadOnlyNations {
 static int Main(string[] args) { try {
  if(args.Length!=2)throw new ArgumentException("Expected source database and new JSON report");
  string source=Path.GetFullPath(args[0]),output=Path.GetFullPath(args[1]);
  if(File.Exists(output)||Directory.Exists(output)||output.Equals(source,StringComparison.OrdinalIgnoreCase)||output.StartsWith(source+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))throw new IOException("New report outside source required");
  var reader=typeof(FM08_Database_Editor).GetMethod("DecompressFile",BindingFlags.Static|BindingFlags.NonPublic);
  byte[] server=(byte[])reader.Invoke(null,new object[]{Path.Combine(source,"server_db.dat")});
  byte[] client=(byte[])reader.Invoke(null,new object[]{Path.Combine(source,"client_db.dat")});
  var rows=FM08_Database_Editor.ReadWorkbenchNationReferences(server,client);
  if(rows.Count==0||rows.Select(r=>r.Uid).Distinct().Count()!=rows.Count)throw new InvalidDataException("NATION coverage invalid");
  var json=new JavaScriptSerializer { MaxJsonLength=16*1024*1024 };
  using(var stream=new StreamWriter(new FileStream(output,FileMode.CreateNew),new UTF8Encoding(false)))
   stream.WriteLine(json.Serialize(new { Status="PASS_EXISTING_TYPED_NATION_FOOTER_AND_NAME_READER_NOT_FM", NativeWrites=0, Rows=rows }));
  Console.WriteLine("NATION rows: "+rows.Count);return 0;
 } catch(Exception e) {Console.Error.WriteLine(e.ToString());return 1;} }
}
