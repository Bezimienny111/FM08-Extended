using System;
using System.IO;
using System.Text;

public partial class FM08_Database_Editor {
 // Source serialization fields only; StoredKind does not establish runtime type/first TEAM.
 public sealed class WorkbenchTeamTail {
  public int FamilyIndex,FamilyOffset,StoredKindOffset,TailStart;
  public byte StoredKind,FullNameFlag,ShortNameFlag;
  public byte[] References,Prefix,Flags;
  public string FullName,ShortName;
 }
 static readonly UnicodeEncoding WorkbenchTeamUnicode=new UnicodeEncoding(false,false,true);
 static byte[] WorkbenchTailBytes(BinaryReader r,int length) {
  if(length<0||length>r.BaseStream.Length-r.BaseStream.Position)throw new InvalidDataException("TEAM tail field outside record");
  byte[] value=r.ReadBytes(length);if(value.Length!=length)throw new InvalidDataException("Truncated TEAM tail");return value;
 }
 static string WorkbenchTailText(BinaryReader r) {
  int length=r.ReadInt32();if(length<0||length>8192)throw new InvalidDataException("TEAM override length outside supported range");
  string value=WorkbenchTeamUnicode.GetString(WorkbenchTailBytes(r,checked(length*2)));
  if(length!=0&&r.ReadUInt16()!=0)throw new InvalidDataException("TEAM override has no terminator");return value;
 }
 static void WorkbenchTailWriteText(BinaryWriter w,string value) {
  w.Write(value.Length);w.Write(WorkbenchTeamUnicode.GetBytes(value));if(value.Length!=0)w.Write((ushort)0);
 }
 public static WorkbenchTeamTail DecodeWorkbenchTeamTail(byte[] raw) {
  if(raw==null||raw.Length<40||raw.Length>40000)throw new InvalidDataException("TEAM tail size outside supported range");
  var t=new WorkbenchTeamTail();
  using(var stream=new MemoryStream(raw,false))using(var reader=new BinaryReader(stream)) {
   int count=reader.ReadByte();t.References=WorkbenchTailBytes(reader,count*4);t.Prefix=WorkbenchTailBytes(reader,21);
   t.StoredKindOffset=checked((int)stream.Position);t.StoredKind=reader.ReadByte();t.Flags=WorkbenchTailBytes(reader,3);
   if(t.Flags[0]!=0||t.Flags[1]!=0)throw new InvalidDataException("Unsupported TEAM tail flags");
   t.FamilyOffset=checked((int)stream.Position);t.FamilyIndex=reader.ReadInt32();
   if(t.FamilyIndex<0)throw new InvalidDataException("Negative TEAM FAMILY index");
   t.FullName=WorkbenchTailText(reader);t.FullNameFlag=reader.ReadByte();t.ShortName=WorkbenchTailText(reader);t.ShortNameFlag=reader.ReadByte();
   if(stream.Position!=stream.Length)throw new InvalidDataException("Unread TEAM tail bytes");
  }
  using(var stream=new MemoryStream())using(var w=new BinaryWriter(stream)) {
   w.Write((byte)(t.References.Length/4));w.Write(t.References);w.Write(t.Prefix);w.Write(t.StoredKind);w.Write(t.Flags);w.Write(t.FamilyIndex);
   WorkbenchTailWriteText(w,t.FullName);w.Write(t.FullNameFlag);WorkbenchTailWriteText(w,t.ShortName);w.Write(t.ShortNameFlag);w.Flush();
   byte[] inverse=stream.ToArray();if(inverse.Length!=raw.Length)throw new InvalidDataException("TEAM tail inverse size differs");
   for(int i=0;i<raw.Length;i++)if(raw[i]!=inverse[i])throw new InvalidDataException("TEAM tail whole-byte inverse differs");
  }
  return t;
 }
 static WorkbenchTeamTail ReadWorkbenchTeamTail(byte[] server,NativeClubDivisionRecord record) {
  if(server==null||record==null||record.Start<8||record.Start>server.Length-65||record.Footer>server.Length-8
     ||record.Footer<=record.Start||server[record.Start]!=10||BitConverter.ToInt32(server,record.Start-8)!=record.ClubIndex-1
     ||BitConverter.ToInt32(server,record.Footer)!=record.ClubIndex||BitConverter.ToInt32(server,record.Footer+4)<=0)
   throw new InvalidDataException("TEAM record identity/boundary differs");
  int roster=checked(record.Start+63+4*server[record.Start+62]);
  if(roster!=record.RosterOffset||roster>record.Footer-2)throw new InvalidDataException("TEAM roster boundary differs");
  int begin=checked(roster+2+4*BitConverter.ToUInt16(server,roster));
  if(begin>record.Footer)throw new InvalidDataException("TEAM roster crosses tail");
  byte[] raw=new byte[record.Footer-begin];Buffer.BlockCopy(server,begin,raw,0,raw.Length);
  var parsed=DecodeWorkbenchTeamTail(raw);parsed.TailStart=begin;return parsed;
 }
}
