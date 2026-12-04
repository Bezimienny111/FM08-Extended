using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class AutoSaveNameChecks20261126
{
    internal static int Main(string[] args)
    {
        string evidence=Path.GetFullPath(args[0]),output=Path.GetFullPath(args[1]);
        if(Directory.Exists(output))throw new IOException("Fresh test directory required");
        Directory.CreateDirectory(output);
        using var document=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(evidence,"RESULT.json")));
        var root=document.RootElement;
        using var pending=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(evidence,"prepared.pending")));
        var request=JsonSerializer.Deserialize<UefaSaveRequest>(pending.RootElement.GetProperty("Request"))!;
        byte[] literal=Convert.FromHexString(root.GetProperty("SaveNameBytes").GetString()!);
        var regions=new Dictionary<uint,byte[]>{{UefaNativeSaveText.AutoSaveLiteral,literal}};
        byte[] Read(uint address,int count)
        {
            foreach(var row in regions)
                if(address>=row.Key&&(ulong)address-row.Key+(uint)count<=(ulong)row.Value.Length)
                    return row.Value.AsSpan((int)(address-row.Key),count).ToArray();
            throw new InvalidDataException("Unmapped immutable name fixture");
        }
        var checks=new List<string>();
        void Need(bool condition,string why){if(!condition)throw new InvalidDataException(why);checks.Add(why);}
        void Refuses(Action action,string why){bool rejected=false;try{action();}catch(InvalidDataException){rejected=true;}Need(rejected,why);}
        Need(UefaNativeSaveText.ReadName(Read,UefaNativeSaveText.AutoSaveLiteral)=="auto save","actual pinned ASCII literal decoded exactly");
        const uint counted=0x20000000,wide=0x21000000;
        string unicode="Żółć 慡潴_UEFA";
        regions[counted]=BitConverter.GetBytes(((uint)unicode.Length<<8)|1u).Concat(Encoding.Unicode.GetBytes(unicode)).ToArray();
        regions[wide]=Encoding.Unicode.GetBytes(unicode+"\0");
        Need(UefaNativeSaveText.ReadName(Read,counted)==unicode,"count-prefixed Unicode names preserved");
        Need(UefaNativeSaveText.ReadName(Read,wide)==unicode,"plain wide names preserved without ANSI guessing");
        Refuses(()=>UefaNativeSaveText.ReadName(Read,0),"missing name pointer still refused");
        byte saved=literal[0];literal[0]^=1;
        Refuses(()=>UefaNativeSaveText.ReadName(Read,UefaNativeSaveText.AutoSaveLiteral),"changed pinned literal refused");literal[0]=saved;
        var events=root.GetProperty("Events").EnumerateArray().Select(row=>{
            string? Text(string key)=>row.GetProperty(key).ValueKind==JsonValueKind.Null?null:row.GetProperty(key).GetString();
            uint U(string key)=>row.GetProperty(key).GetUInt32();
            return (Event:new UefaNativeSaveEvent(row.GetProperty("Kind").GetInt32(),U("ThreadId"),U("Context"),U("Mode"),U("Phase"),
                Text("Source"),Text("Target"),U("Result"),U("ArchiveOrFile"),U("NativeToken"),U("PackedDate")),TargetReference:U("TargetReference"));
        }).ToArray();
        Need(events.Select(x=>x.Event.Kind).SequenceEqual(new[]{1,5,2,4,6,7}),"actual complete six-event native close lifecycle retained");
        var oldTracker=new UefaNativeSaveTracker(Guid.NewGuid());
        Need(events.Select(x=>oldTracker.Observe(x.Event)).All(x=>x is null)&&oldTracker.LastRejection=="Resolved native file does not match the prepared save name",
            "unchanged raw trace reproduces old filename rejection");
        var normalized=events.Select(x=>UefaNativeSaveText.NormalizeObservation(Read,x.TargetReference,x.Event)).ToArray();
        var tracker=new UefaNativeSaveTracker(request.RuntimeEpoch);
        var receipts=normalized.Select(tracker.Observe).Where(x=>x is not null).ToArray();
        Need(receipts.Length==1&&tracker.LastRejection is null,"same actual trace normalized by exact literal yields one native close receipt");
        Need(receipts[0]!.RuntimeEpoch==request.RuntimeEpoch,"replayed receipt retains the actual prepared runtime epoch");
        Need(receipts[0]!.FullPath==Path.GetFullPath(root.GetProperty("OriginalSave").GetString()!),"actual opened native absolute path unchanged");
        var unknown=UefaNativeSaveText.NormalizeObservation(Read,wide,events[0].Event);
        Need(unknown==events[0].Event,"same Unicode text at another address never reinterpreted");
        Refuses(()=>UefaNativeSaveText.NormalizeObservation(Read,UefaNativeSaveText.AutoSaveLiteral,events[0].Event with{Target="different"}),"unmatched literal observation refused");
        void RejectedMutation(Func<UefaNativeSaveEvent,UefaNativeSaveEvent> alter,int kind,string why)
        {
            var t=new UefaNativeSaveTracker(Guid.NewGuid());
            Need(normalized.Select(e=>t.Observe(e.Kind==kind?alter(e):e)).All(x=>x is null),why);
        }
        RejectedMutation(e=>e with{Target="J:/other/another.fm"},5,"different actual filename still refused");
        RejectedMutation(e=>e with{ThreadId=e.ThreadId+1},7,"wrong close thread still refused");
        RejectedMutation(e=>e with{NativeToken=e.NativeToken+1},7,"wrong world still refused");
        RejectedMutation(e=>e with{PackedDate=e.PackedDate+1},7,"wrong save date still refused");
        RejectedMutation(e=>e with{Result=1},7,"failed fclose still refused");
        RejectedMutation(e=>e with{Result=e.Result|0x20},6,"pending CRT write error still refused");
        RejectedMutation(e=>e with{ArchiveOrFile=e.ArchiveOrFile+4},6,"foreign FILE still refused");
        var partial=new UefaNativeSaveTracker(Guid.NewGuid());
        Need(normalized.Take(5).Select(partial.Observe).All(x=>x is null),"missing native close never accepted");
        Need(request.SaveName==events[0].Event.Target,"actual frozen old request retains same misdecoded literal as observer");
        Need(normalized.All(e=>e.ThreadId==request.ThreadId&&e.NativeToken==request.NativeToken&&e.PackedDate==request.PackedDate),"all actual events match frozen world/date/thread");
        byte[] envelope=pending.RootElement.GetProperty("Envelope").GetBytesFromBase64();
        var snapshot=UefaStateEnvelope.Decode(envelope,new Guid(envelope.AsSpan(32,16)),
            UefaPrivateProcessOwner.GameSha256,"be3569c66bea24488514224cc0f92f483a0670983d1c8fb5c5f7454a485813d7");
        var world=UefaDomainCodec.ReadStoredWorld(snapshot);var domain=UefaDomainCodec.Decode(snapshot,world);
        Need(world.Token==request.NativeToken&&domain.Runs.NativeCheckpoint?.NativeSaveDate==request.PackedDate
            &&domain.Runs.NativeCheckpoint.EventWatermark==request.EventWatermark,"frozen authenticated envelope matches actual native-close world/date/event975");
        File.WriteAllBytes(Path.Combine(output,"frozen-envelope.bin"),envelope);
        string source=Path.Combine(evidence,"auto-save-preserved.fm");
        string expectedHash=root.GetProperty("OriginalSaveSHA256").GetString()!;
        string target=Path.GetFullPath(args[2]);
        Need(!File.Exists(target),"recovery uses only a fresh separately named native copy");
        using(var input=new FileStream(source,FileMode.Open,FileAccess.Read,FileShare.Read))
        {
            Need(Convert.ToHexString(SHA256.HashData(input)).Equals(expectedHash,StringComparison.OrdinalIgnoreCase),"preserved native file has exact captured SHA256");
            input.Position=0;
            using var copy=new FileStream(target,FileMode.CreateNew,FileAccess.Write,FileShare.None);
            input.CopyTo(copy);copy.Flush(true);
        }
        var fingerprint=new UefaNativeFileFingerprint(expectedHash,root.GetProperty("SaveBytes").GetInt64());
        var location=UefaCompanionStore.CommitCompletedSave(target,snapshot,fingerprint);
        var loaded=UefaCompanionStore.LoadMatchedSave(target,snapshot.ExecutableSha256,snapshot.RulesSha256);
        Need(loaded.CareerId==snapshot.CareerId&&loaded.RevisionId==snapshot.RevisionId&&loaded.Sections.Count==snapshot.Sections.Count
            &&snapshot.Sections.All(p=>loaded.Sections[p.Key].SequenceEqual(p.Value)),"recovered byte-bound companion reloads every exact frozen section");
        var report=new{Status="PASS_ACTUAL_ASCII_AUTOSAVE_TRACE_GUARDS_AND_SEPARATE_RECOVERY_NOT_FM_LOAD",Checks=checks,
            Count=checks.Count,RecoveredSave=target,Companion=location,NativeReceipt=receipts[0],Request=request,
            OriginalSaveUnmodified=true,SnapshotSectionsIdentical=true,Season=snapshot.Season,SaveDate=request.PackedDate,
            FinancialYears=UefaNativeWorld4Image.FromCheckpoint(domain.Runs.NativeCheckpoint!,domain).Finance.Years.Select(x=>new{x.Season,x.Credits}),
            NoRemoteWrites=true,NoNativeCalls=true,NoFileDeletion=true,RuntimeLoad="PENDING user fresh process"};
        File.WriteAllText(Path.Combine(output,"RESULT.json"),JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine("PASS "+checks.Count+" checks; recovered "+target);return 0;
    }
}
