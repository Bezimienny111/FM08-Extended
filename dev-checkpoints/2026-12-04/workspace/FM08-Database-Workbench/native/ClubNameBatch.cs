using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Collections;
using System.Collections.Generic;

public partial class FM08_Database_Editor {
 sealed class WBClubNameBatch {
  public List<NativeBulkEdit> Server=new List<NativeBulkEdit>(),Client=new List<NativeBulkEdit>();
  public byte[] Language;
 }
 static byte[] CBHex(object value) {
  string text=Convert.ToString(value);if(text.Length%2!=0)throw new InvalidDataException("Invalid club-name hex");
  return Enumerable.Range(0,text.Length/2).Select(i=>Convert.ToByte(text.Substring(2*i,2),16)).ToArray();
 }
 static byte[] CBString(string text) {
  if(string.IsNullOrWhiteSpace(text)||text.Length>120||text.Any(char.IsControl))throw new InvalidDataException("Invalid club-name text");
  return BitConverter.GetBytes(text.Length).Concat(Encoding.Unicode.GetBytes(text)).Concat(new byte[2]).ToArray();
 }
 static WBClubNameBatch WBPrepareClubNames(byte[] server,byte[] client,int personCount,List<Dictionary<string,object>> actions,Dictionary<string,object> plan) {
  var result=new WBClubNameBatch();var teams=ParseNativeClubDivisions(server,personCount);
  var byUid=teams.Values.ToDictionary(t=>BitConverter.ToInt32(server,t.Footer+4));
  var declared=((ArrayList)plan["families"]).Cast<object>().Select(NBDict).ToArray();
  if(declared.Length!=actions.Count||NBInt(plan,"server_family_end")>teams.Values.Min(t=>t.Start))throw new InvalidDataException("Club FAMILY prefix/selection differs");
  for(int i=0;i<actions.Count;++i) {
   var a=actions[i];var f=declared[i];int uid=NBInt(a,"uid"),index=NBInt(f,"index"),cf=NBInt(f,"client_footer"),sf=NBInt(f,"server_footer");
   if(NBInt(f,"uid")!=uid||!byUid.ContainsKey(uid)||byUid[uid].ClubIndex!=NBInt(f,"team_index")||GetNativeClubContractReference(server,byUid[uid])!=index||index<=0)
      throw new InvalidDataException("Club TEAM/FAMILY UID binding differs");
   var english=(ArrayList)f["english_before"];
   if(english.Count!=2||Convert.ToString(english[0])!=Convert.ToString(a["expected_name"])||Convert.ToString(english[1])!=Convert.ToString(a["expected_short_name"]))throw new InvalidDataException("Club expected English name differs");
   foreach(var data in new[]{Tuple.Create(client,cf),Tuple.Create(server,sf)}) {
    if(data.Item2<8||data.Item2>data.Item1.Length-8||BitConverter.ToInt32(data.Item1,data.Item2)!=index||BitConverter.ToInt32(data.Item1,data.Item2+4)!=uid)
      throw new InvalidDataException("Club FAMILY typed footer differs");
   }
   var slots=((ArrayList)f["native_slots"]).Cast<object>().Select(NBDict).ToArray();
   if(slots.Length!=2||NBInt(slots[0],"column")!=0||NBInt(slots[1],"column")!=1)throw new InvalidDataException("Two club-name slots required");
   foreach(var slot in slots) {
    int column=NBInt(slot,"column"),remove=NBInt(slot,"remove"),ca=NBInt(slot,"client_at"),sa=NBInt(slot,"server_at");
    byte[] before=CBHex(slot["before_hex"]),after=CBHex(slot["after_hex"]),expected=CBString(Convert.ToString(a[column==0?"name":"short_name"]));
    if(remove!=before.Length||remove<4||!expected.SequenceEqual(after)||ca<=NBInt(f,"client_start")||sa<=NBInt(f,"server_start")||ca+remove>cf||sa+remove>sf)
      throw new InvalidDataException("Club name extent/replacement differs");
    StaffEqualRange(client,ca,before,0,remove);StaffEqualRange(server,sa,before,0,remove);
    result.Client.Add(new NativeBulkEdit{Offset=ca,Removed=remove,Added=after});result.Server.Add(new NativeBulkEdit{Offset=sa,Removed=remove,Added=after});
   }
  }
  result.Language=File.ReadAllBytes(Convert.ToString(plan["language_payload"]));
  if(result.Language.Length<170||WBNameHash(result.Language,0,result.Language.Length)!=Convert.ToString(plan["language_payload_sha256"])||result.Language[9]!=20)
    throw new InvalidDataException("Club language payload pin differs");
  return result;
 }
}
