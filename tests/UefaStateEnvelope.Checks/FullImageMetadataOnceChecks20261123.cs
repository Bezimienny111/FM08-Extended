using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;
internal static class FullImageMetadataOnceChecks20261123
{
 public static int Main(string[] args){
  int checks=0; var cases=new List<object>();
  void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
  void Refuse(Action f,string name){try{f();}catch(InvalidDataException){checks++;return;}throw new InvalidDataException("Accepted corrupt "+name);}
  using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[0]));string rules=manifest.RootElement.GetProperty("RulesSha256").GetString()!;
  foreach(string save in args.Skip(2)){
   var frozen=UefaCompanionStore.LoadMatchedSave(save,UefaPrivateProcessOwner.GameSha256,rules);
   var world=UefaDomainCodec.ReadStoredWorld(frozen);var state=UefaDomainCodec.Decode(frozen,world);
   var image=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);byte[] raw=image.Full.Bytes.ToArray();
   Need(UefaNativeFullImage.Read(raw,state.Seeding,true).Bytes.AsSpan().SequenceEqual(raw),"Full image bytes changed");
   var encoded=UefaDomainCodec.Encode(state,frozen.CareerId,frozen.RevisionId,frozen.Season,frozen.Sequence,frozen.ExecutableSha256,frozen.RulesSha256);
   var restored=UefaDomainCodec.Decode(encoded,world);
   Need(restored.Runs.NativeCheckpoint!.Image.AsSpan().SequenceEqual(state.Runs.NativeCheckpoint!.Image),"Native checkpoint roundtrip changed");
   Need(JsonSerializer.SerializeToUtf8Bytes(restored.Accounting).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(state.Accounting)),"Accounting/receipts changed");
   Need(JsonSerializer.SerializeToUtf8Bytes(restored.Seeding).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(state.Seeding)),"Frozen seeding changed");
   for(int cup=0;cup<3;cup++)foreach(int field in new[]{1,2,3}){
    byte[] corrupt=raw.ToArray();int at=UefaNativeFullImage.ProposalOffset+8+cup*36*16+field*4;
    int v=BinaryPrimitives.ReadInt32LittleEndian(corrupt.AsSpan(at,4));BinaryPrimitives.WriteInt32LittleEndian(corrupt.AsSpan(at,4),field==3?0:checked(v+1));
    Refuse(()=>UefaNativeFullImage.Read(corrupt,state.Seeding,true),"cup"+cup+"field"+field);
   }
   var plan=state.Seeding.AnnualAccessPlans!.Single(x=>x.Season==image.Full.Annual!.State.Season);
   Need(plan.Extra is not null&&plan.Extra.ContainsKey(UefaFirstDrawCoefficients.Key),"Expected actual frozen first-draw evidence");
   var evidence=plan.Extra![UefaFirstDrawCoefficients.Key].Deserialize<UefaFirstDrawCoefficients.Evidence>()!;
   var extra=new Dictionary<string,JsonElement>(plan.Extra){[UefaFirstDrawCoefficients.Key]=JsonSerializer.SerializeToElement(evidence with{DatasetSha256=new string('0',64)})};
   var badPlan=plan with{Extra=extra};var badBook=state.Seeding with{AnnualAccessPlans=state.Seeding.AnnualAccessPlans!.Select(x=>x.Season==plan.Season?badPlan:x).ToArray()};
   Refuse(()=>UefaNativeFullImage.Read(raw,badBook,true),"tampered full first-draw source hash");
   var rows=plan.DrawClubs!.ToArray();rows[^1]=rows[^1] with{NationUid=checked(rows[^1].NationUid+1)};
   badPlan=plan with{DrawClubs=rows};badBook=state.Seeding with{AnnualAccessPlans=state.Seeding.AnnualAccessPlans!.Select(x=>x.Season==plan.Season?badPlan:x).ToArray()};
   Refuse(()=>UefaNativeFullImage.Read(raw,badBook,true),"tampered last metadata club");
   cases.Add(new{Save=Path.GetFullPath(save),Season=image.Season,NativeBytes=state.Runs.NativeCheckpoint.Image.Length,ThreeCupMalformedFieldsRejected=9,SourceHashAndLastClubRejected=true,AccountingAndSeedingRoundtripExact=true});
  }
  var report=new{Status="PASS_METADATA_ONCE_FULL_IMAGE_GUARDS_AND_ACTUAL_SAVE_ROUNDTRIPS_NOT_FM",Checks=checks,Cases=cases,RemoteCalls=0,RemoteWrites=0};
  string json=JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true});File.WriteAllText(args[1],json);Console.WriteLine(json);return 0;
 }
}
