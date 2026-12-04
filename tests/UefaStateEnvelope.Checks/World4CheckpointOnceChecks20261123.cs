using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;
internal static class World4CheckpointOnceChecks20261123
{
 public static int Main(string[] args){
  using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[0]));string rules=manifest.RootElement.GetProperty("RulesSha256").GetString()!;
  int checks=0;var cases=new List<object>();
  void Need(bool yes,string why){if(!yes)throw new InvalidDataException(why);checks++;}
  void Refuse(Action action,string name){try{action();}catch(InvalidDataException){checks++;return;}throw new InvalidDataException("Accepted corrupt "+name);}
  foreach(string path in args.Skip(2)){
   var frozen=UefaCompanionStore.LoadMatchedSave(path,UefaPrivateProcessOwner.GameSha256,rules);
   var world=UefaDomainCodec.ReadStoredWorld(frozen);var state=UefaDomainCodec.Decode(frozen,world);var saved=state.Runs.NativeCheckpoint!;
   var actual=UefaNativeWorld4Image.FromCheckpoint(saved,state);byte[] original=saved.Image.ToArray();
   foreach(uint? date in new uint?[]{null,(1900u<<16)|364,(2007u<<16),(2008u<<16)|365,(2200u<<16)|364}){
    var read=UefaNativeWorld4Image.FromCheckpoint(saved with{NativeSaveDate=date},state);
    Need(read.Bytes.AsSpan().SequenceEqual(original),"valid date changes native bytes");
   }
   foreach(uint date in new uint[]{1899u<<16,2201u<<16,(2007u<<16)|365,(2008u<<16)|366,(2007u<<16)|65535})
    Refuse(()=>UefaNativeWorld4Image.FromCheckpoint(saved with{NativeSaveDate=date},state),"invalid date "+date);
   Refuse(()=>UefaNativeWorld4Image.FromCheckpoint(saved with{Schema=3},state),"schema");
   Refuse(()=>UefaNativeWorld4Image.FromCheckpoint(saved with{Sha256=new string('0',64)},state),"digest");
   Refuse(()=>UefaNativeWorld4Image.FromCheckpoint(saved with{Season=saved.Season+1},state),"season");
   Refuse(()=>UefaNativeWorld4Image.FromCheckpoint(saved with{SourceEpoch=saved.SourceEpoch+1},state),"epoch");
   Refuse(()=>UefaNativeWorld4Image.FromCheckpoint(saved with{EventWatermark=saved.EventWatermark+1},state),"watermark");
   for(int cup=0;cup<3;cup++){
    byte[] bad=original.ToArray();int at=UefaNativeWorld4Image.FullOffset+UefaNativeFullImage.ProposalOffset+8+cup*36*16+4;
    int nation=BinaryPrimitives.ReadInt32LittleEndian(bad.AsSpan(at,4));BinaryPrimitives.WriteInt32LittleEndian(bad.AsSpan(at,4),nation+1);
    var forged=saved with{Image=bad,Sha256=Convert.ToHexString(SHA256.HashData(bad)).ToLowerInvariant()};
    Refuse(()=>UefaNativeWorld4Image.FromCheckpoint(forged,state),"nested cup metadata "+cup);
   }
   Need(saved.Image.AsSpan().SequenceEqual(original),"caller image mutated");
   var encoded=UefaDomainCodec.Encode(state,frozen.CareerId,frozen.RevisionId,frozen.Season,frozen.Sequence,frozen.ExecutableSha256,frozen.RulesSha256);
   var restored=UefaDomainCodec.Decode(encoded,world);
   Need(restored.Runs.NativeCheckpoint!.Image.AsSpan().SequenceEqual(original),"save roundtrip native bytes");
   Need(JsonSerializer.SerializeToUtf8Bytes(restored.Accounting).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(state.Accounting)),"accounting roundtrip");
   Need(JsonSerializer.SerializeToUtf8Bytes(restored.Seeding).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(state.Seeding)),"seeding roundtrip");
   _=UefaNativeWorld4Image.FromCheckpoint(saved,state);
   long alloc=GC.GetAllocatedBytesForCurrentThread();var sw=Stopwatch.StartNew();
   for(int i=0;i<3;i++)_=UefaNativeWorld4Image.FromCheckpoint(saved,state);
   sw.Stop();alloc=GC.GetAllocatedBytesForCurrentThread()-alloc;
   cases.Add(new{Save=Path.GetFullPath(path),saved.Season,Credits=actual.Finance.Years.Sum(y=>y.Credits),AllBytesAndRoundtripsExact=true,InvalidDateSchemaHashIdentityAndThreeCupMutationsRefused=true,ThreeReadsMilliseconds=sw.Elapsed.TotalMilliseconds,ThreeReadsAllocatedBytes=alloc});
  }
  var report=new{Status="PASS_WORLD4_CHECKPOINT_DATE_IMAGE_IDENTITY_AND_SAVE_GUARDS_NOT_FM",Checks=checks,Cases=cases,RemoteWrites=0,RemoteCalls=0};
  string json=JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true});File.WriteAllText(args[1],json);Console.WriteLine(json);return 0;
 }
}
