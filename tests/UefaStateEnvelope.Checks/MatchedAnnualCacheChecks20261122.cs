using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Collections.Generic;
using FmLauncher;

// Actual authenticated J plus passive held native inputs. Managed projection
// construction only: NO remote calls/writes, native40 echo, or FM success claim.
internal static class MatchedAnnualCacheChecks20261122
{
    [DllImport("kernel32.dll",SetLastError=true)] static extern IntPtr OpenProcess(uint access,bool inherit,uint pid);
    [DllImport("kernel32.dll",SetLastError=true)] static extern bool ReadProcessMemory(IntPtr process,IntPtr address,byte[] buffer,nuint size,out nuint read);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
    static readonly List<string> checks=new();
    static void Check(bool value,string label){if(!value)throw new Exception(label);checks.Add(label);}
    static void Refuse(Action action,string label){try{action();}catch(InvalidDataException){checks.Add(label);return;}throw new Exception("Accepted: "+label);}
    static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    public static int Main(string[] args)
    {
        string save=args[0],manifestPath=args[1],outDir=args[3];int pid=int.Parse(args[2]);
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(manifestPath));var m=manifest.RootElement;
        var stored=UefaCompanionStore.LoadMatchedSave(save,UefaPrivateProcessOwner.GameSha256,m.GetProperty("RulesSha256").GetString()!);
        var world=UefaDomainCodec.ReadStoredWorld(stored);var state=UefaDomainCodec.Decode(stored,world);
        var image=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);var full=image.Full;
        string before=Hash(JsonSerializer.SerializeToUtf8Bytes(state));
        var policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(m.GetProperty("Annual").GetProperty("ReferenceData").GetProperty("Path").GetString()!));
        var registry=File.ReadAllBytes(m.GetProperty("Annual").GetProperty("CountryRegistry").GetProperty("Path").GetString()!);
        byte[] raw;uint packed=0;long reads=0,total=0;
        IntPtr process=OpenProcess(0x1010,false,(uint)pid);if(process==IntPtr.Zero)throw new Exception("Read-only process open failed");
        byte[] Read(uint address,int size){var bytes=new byte[size];if(!ReadProcessMemory(process,(IntPtr)(long)address,bytes,(nuint)size,out var n)||n!=(nuint)size)throw new Exception("Short passive read");reads++;total+=size;return bytes;}
        try{packed=BitConverter.ToUInt32(Read(0x01B1EE14,4));raw=UefaAnnualNativeInputReader.ReadJson(Read,pid,packed,UefaAnnualInputSnapshot.ExecutableSha256);
            Check(packed==BitConverter.ToUInt32(Read(0x01B1EE14,4)),"native date stable during bounded READ-only snapshot");}
        finally{CloseHandle(process);}
        var snapshot=UefaAnnualInputSnapshot.Read(raw,registry,pid,packed);
        var id=new UefaNativeCoefficientProjectionImage.Identity(full.Season,full.Epoch,world.Token,2,1,42);
        Check(snapshot.ObservedDate==new DateOnly(2008,7,4)&&snapshot.NativeNextCoefficientRollover==new DateOnly(2009,6,15),"actual J observed July4 after next native deadline advanced to June2009");
        Check(full.Season==2007&&full.Annual?.State.Season==2008&&full.AnnualFlags==0,"authenticated J retains old completed phases plus next2008 qualifiers");
        Check(image.Finance.Years.Single().Credits==502&&image.Finance.Years.Single().Events==513,"all502 old receipts and513 financial events retained in authenticated J");
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeInitial(snapshot,policy,id),"old initialization method reproduces actual J EPS-window rejection");
        var request=UefaNativeCoefficientProjectionImage.EncodeMatchedLoad(snapshot,policy,full,state,id);
        Check(request.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.InitialCache20&&request.Binding==id,"load-only cache request preserves native old-phase identity and mode1");
        Check(request.Nations.Length==53&&request.Clubs.Length>0,"all53 actual nations and existing native club cohort included");
        Check(request.Nations.All(n=>n.Before.HistoryBits.SequenceEqual(n.After.HistoryBits)),"all six native nation histories preserved byte-for-byte");
        Check(request.Clubs.All(c=>c.Before.Current.SequenceEqual(c.After.Current)&&c.Before.RecentMilli.SequenceEqual(c.After.RecentMilli)),"all native club histories and current counters preserved");
        Check(before==Hash(JsonSerializer.SerializeToUtf8Bytes(state)),"authenticated saved state unchanged by cache construction");
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeMatchedLoad(snapshot,policy,full,state,id with{Season=2008}),"foreign phase year rejected");
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeMatchedLoad(snapshot,policy,full,state,id with{Epoch=id.Epoch+1}),"foreign native epoch rejected");
        var extra=state.Accounting.Extra!.ToDictionary(p=>p.Key,p=>p.Value);
        extra.Remove(UefaCoefficientSeasonAccounting.ClosureKey);
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeMatchedLoad(snapshot,policy,full,state with{Accounting=state.Accounting with{Extra=extra}},id),"missing actual prior sporting closure rejected");
        extra=state.Accounting.Extra!.ToDictionary(p=>p.Key,p=>p.Value);extra.Remove(UefaCoefficientProjectionReceipts.ClosedKey);
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeMatchedLoad(snapshot,policy,full,state with{Accounting=state.Accounting with{Extra=extra}},id),"missing exact native closure confirmation rejected");
        var node=JsonNode.Parse(raw)!;byte[] header=Convert.FromHexString(node["Seeding"]!["HeaderBytes"]!.GetValue<string>());
        header[0x1E]=0xD8;header[0x1F]=0x07;node["Seeding"]!["HeaderBytes"]=Convert.ToHexString(header).ToLowerInvariant();
        var stale=UefaAnnualInputSnapshot.Read(JsonSerializer.SerializeToUtf8Bytes(node),registry,pid,packed);
        Refuse(()=>UefaNativeCoefficientProjectionImage.EncodeMatchedLoad(stale,policy,full,state,id),"due stale June2008 history deadline remains rejected");
        Directory.CreateDirectory(outDir);File.WriteAllBytes(Path.Combine(outDir,"native-input.json"),raw);
        File.WriteAllBytes(Path.Combine(outDir,"world4.bin"),image.Bytes);File.WriteAllBytes(Path.Combine(outDir,"finance.bin"),image.Finance.Bytes);
        File.WriteAllBytes(Path.Combine(outDir,"qualifying.bin"),image.Bytes.AsSpan(UefaNativeWorld4Image.FullOffset+UefaNativeFullImage.AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray());
        File.WriteAllBytes(Path.Combine(outDir,"cache-request.bin"),request.CopyEncoded());
        var result=new{Status="ACTUAL_J_AUTHENTICATED_AND_OWNED_MATCHED_CACHE_CONSTRUCTION_PASS_NOT_FM_LOAD",Checks=checks.Count,Passed=checks,
            Save=Path.GetFullPath(save),SaveSha256=Hash(File.ReadAllBytes(save)),NativeSeason=full.Season,QualifyingSeason=full.Annual!.State.Season,
            Epoch=full.Epoch,Watermark=full.Watermark,NativePid=pid,ReadCalls=reads,ReadBytes=total,RemoteWrites=0,RemoteCalls=0,
            Limit="Projection request constructed only; native load ACK/runtime retry remains pending."};
        string json=JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true});File.WriteAllText(Path.Combine(outDir,"RESULT.json"),json);Console.WriteLine(json);return 0;
    }
}
