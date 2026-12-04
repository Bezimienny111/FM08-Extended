using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Text;
using System.Text.Json;
using System.Security.Cryptography;
using System.Collections.Generic;

internal static class ClubTeamSourceChecks {
 static int checks;
 static void Need(bool b,string why){if(!b)throw new InvalidDataException(why);checks++;}
 static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
 sealed class Cursor {
  internal readonly byte[] Data;internal int At,End;
  internal Cursor(byte[] b,int at,int end){Data=b;At=at;End=end;}
  internal byte[] Take(int n){if(n<0||At<0||At>End-n)throw new InvalidDataException("bounded suffix field");var b=Data.AsSpan(At,n).ToArray();At+=n;return b;}
  internal byte Byte()=>Take(1)[0];internal int Int()=>BitConverter.ToInt32(Take(4));internal ushort Short()=>BitConverter.ToUInt16(Take(2));
  internal string Text(){int n=Int();if(n<0||n>8192)throw new InvalidDataException("string extent");string s=new UnicodeEncoding(false,false,true).GetString(Take(n*2));if(n!=0&&Short()!=0)throw new InvalidDataException("string terminator");return s;}
  internal int Count(){int n=Byte();if(n>127)throw new InvalidDataException("signed count");return n;}
 }
 record Family(int Index,int Uid,int Country,ushort Founded,string Nick1,string Nick2,int BlockStart,int Footer);
 static int[] Suffix(byte[] source,int start,int end) {
  var c=new Cursor(source,start,end);using var stream=new MemoryStream();using var w=new BinaryWriter(stream);
  int n=c.Count();w.Write((byte)n);var teams=new int[n];for(int i=0;i<n;i++){teams[i]=c.Int();if(teams[i]<0)throw new InvalidDataException("negative TEAM");w.Write(teams[i]);}
  if(teams.Distinct().Count()!=n)throw new InvalidDataException("duplicate TEAM");
  n=c.Count();w.Write((byte)n);w.Write(c.Take(n*8));n=c.Short();if(n>32767)throw new InvalidDataException("signed ushort count");w.Write((ushort)n);w.Write(c.Take(n*14));
  w.Write(c.Take(17));n=c.Count();w.Write((byte)n);w.Write(c.Take(n*20));w.Flush();
  if(c.At!=end||!stream.ToArray().AsSpan().SequenceEqual(source.AsSpan(start,end-start)))throw new InvalidDataException("complete suffix/inverse");return teams;
 }
 static int Main(string[] args){try {
  if(args.Length!=2)throw new ArgumentException("source-list-report,new-result");using var doc=JsonDocument.Parse(File.ReadAllBytes(args[0]));var d=doc.RootElement;
  Need(d.GetProperty("status").GetString()=="SOURCE_ORDERED_CLUB_TEAM_LISTS_NOT_RUNTIME_ALLOCATION_OR_WRITE_ADMISSION","report scope");string source=d.GetProperty("source").GetString()!;
  byte[] Native(string name){byte[] b=File.ReadAllBytes(Path.Combine(source,name));Need(Hash(b)==d.GetProperty("source_files").GetProperty(name).GetProperty("sha256").GetString(),"source hash");Need(b.AsSpan(0,9).SequenceEqual(Convert.FromHexString("02017461642E770400")),"DAT header");using var input=new MemoryStream(b,9,b.Length-9);using var zip=new ZLibStream(input,CompressionMode.Decompress);using var output=new MemoryStream();var buffer=new byte[65536];int n;while((n=zip.Read(buffer))!=0){if(output.Length+n>512*1024*1024)throw new InvalidDataException("expansion bound");output.Write(buffer,0,n);}return output.ToArray();}
  byte[] client=Native("client_db.dat"),server=Native("server_db.dat");var expected=d.GetProperty("rows").EnumerateArray().ToArray();int count=expected.Length;Need(count>0,"FAMILY count");
  var candidates=new List<Family[]>();
  for(int at=0;at<=client.Length-4;at++)if(BitConverter.ToInt32(client,at)==count){try{
   var c=new Cursor(client,at+4,client.Length);var fs=new Family[count];
   for(int i=0;i<count;i++){if(c.Byte()!=0)throw new InvalidDataException("CLIENT tag");int country=c.Int();c.Byte();string a=c.Text();c.Byte();string b=c.Text();c.Take(2);ushort founded=c.Short();c.Take(7);int block=c.At;c.Text();c.Text();c.Take(c.Byte()*11);int footer=c.At;int index=c.Int(),uid=c.Int();if(index!=i||uid!=expected[i].GetProperty("ClubUid").GetInt32())throw new InvalidDataException("CLIENT identity");fs[i]=new Family(i,uid,country,founded,a,b,block,footer);}
   candidates.Add(fs);
  }catch(Exception e)when(e is InvalidDataException or DecoderFallbackException or ArgumentException){} }
  Need(candidates.Count==1,"unique complete typed CLIENT FAMILY table");var families=candidates[0];
  byte[] modelBytes=File.ReadAllBytes(d.GetProperty("model").GetString()!);Need(Hash(modelBytes)==d.GetProperty("model_sha256").GetString(),"source TEAM model hash");using var model=JsonDocument.Parse(modelBytes);var teams=model.RootElement.GetProperty("rows").EnumerateArray().ToDictionary(t=>t.GetProperty("TeamIndex").GetInt32());
  foreach(var t in teams.Values){int start=t.GetProperty("TailProof").GetProperty("FamilyFieldOffset").GetInt32(),kind=t.GetProperty("TailProof").GetProperty("StoredKindFieldOffset").GetInt32();Need(BitConverter.ToInt32(server,start)==t.GetProperty("FamilyIndex").GetInt32()&&server[kind]==t.GetProperty("StoredTeamKind").GetInt32(),"independent source FAMILY/type byte");}
  int cursor=d.GetProperty("table").GetProperty("CountOffset").GetInt32();Need(BitConverter.ToInt32(server,cursor)==count,"SERVER count");cursor+=4;var seen=new HashSet<int>();int multiple=0;
  for(int i=0;i<count;i++){var e=expected[i];var f=families[i];int end=e.GetProperty("RecordFooter").GetInt32(),list=e.GetProperty("ListOffset").GetInt32();Need(e.GetProperty("RecordStart").GetInt32()==cursor&&BitConverter.ToInt32(server,end)==i&&BitConverter.ToInt32(server,end+4)==f.Uid,"chained SERVER record");
   var c=new Cursor(server,cursor,end);Need(c.Byte()==0&&c.Int()==f.Country,"SERVER country prefix");c.Byte();string n1=c.Text();c.Byte();string n2=c.Text();c.Take(2);ushort y=c.Short();c.Take(4);Need(y==f.Founded&&n1==f.Nick1&&n2==f.Nick2,"SERVER/CLIENT prefix");
   byte[] block=client.AsSpan(f.BlockStart,f.Footer-f.BlockStart).ToArray();Need(list>=c.At+block.Length&&server.AsSpan(list-block.Length,block.Length).SequenceEqual(block),"embedded name/kit block");
   var valid=new List<int>();int search=c.At;while(search<=end-block.Length){int offset=server.AsSpan(search,end-search).IndexOf(block);if(offset<0)break;int found=search+offset;
    try{Suffix(server,found+block.Length,end);valid.Add(found+block.Length);}catch(InvalidDataException){}search=found+1;}
   Need(valid.Count==1&&valid[0]==list,"unique COMPLETE suffix, including empty embedded names");int[] slots=Suffix(server,list,end);var entries=e.GetProperty("SourceTeamSlots").EnumerateArray().ToArray();Need(slots.Length==entries.Length,"complete source TEAM list");if(slots.Length>1)multiple++;
   for(int j=0;j<slots.Length;j++){int index=slots[j];Need(seen.Add(index)&&teams.ContainsKey(index),"TEAM unique across CLUB lists");var t=teams[index];Need(t.GetProperty("FamilyIndex").GetInt32()==i&&entries[j].GetProperty("TeamIndex").GetInt32()==index&&entries[j].GetProperty("Position").GetInt32()==j&&entries[j].GetProperty("TeamUid").GetInt32()==t.GetProperty("TeamUid").GetInt32(),"ordered TEAM identity and reciprocal family");Need(entries[j].GetProperty("SerializedNativeTypeSigned").GetInt32()==(int)(sbyte)t.GetProperty("StoredTeamKind").GetInt32(),"signed serialized type");}
   Need(slots.Length==0?e.GetProperty("SourceFirstTeamUid").ValueKind==JsonValueKind.Null:e.GetProperty("SourceFirstTeamUid").GetInt32()==teams[slots[0]].GetProperty("TeamUid").GetInt32(),"first TEAM is native source slot zero");cursor=end+8;
  }
  Need(cursor==d.GetProperty("table").GetProperty("EndOffset").GetInt32()&&seen.Count==teams.Count,"full source tables retained");
  string result=JsonSerializer.Serialize(new{Status="PASS_INDEPENDENT_COMPLETE_CLUB_TEAM_SOURCE_ORDER_AND_SUFFIX_NOT_FM_RUNTIME",Checks=checks,Clubs=count,Teams=seen.Count,MultiTeamClubs=multiple,SourceListReportSha256=Hash(File.ReadAllBytes(args[0])),GameAccessed=false,DatabaseWrites=0,RuntimeFirstTeamVerified=false});using var file=new FileStream(args[1],FileMode.CreateNew);file.Write(Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
