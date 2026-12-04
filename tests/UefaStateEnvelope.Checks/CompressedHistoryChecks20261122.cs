using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// File-backed codec exercise. Reads O; only creates a new result directory.
// No process access, companion publication, renames, cleanup or payments.
internal static class CompressedHistoryChecks20261122
{
    public static int Main(string[] args)
    {
        string save=Path.GetFullPath(args[0]),manifest=args[1],output=Path.GetFullPath(args[2]);
        if(Directory.Exists(output))throw new IOException("New output required");
        Directory.CreateDirectory(output);
        using var document=JsonDocument.Parse(File.ReadAllBytes(manifest));
        string rules=document.RootElement.GetProperty("RulesSha256").GetString()!;
        var old=UefaCompanionStore.LoadMatchedSave(save,UefaPrivateProcessOwner.GameSha256,rules);
        string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b));
        string saveHash=Hash(File.ReadAllBytes(save));
        string companion=Path.Combine(Path.GetDirectoryName(save)!,".fm08-uefa",saveHash.ToLowerInvariant()+".uefa");
        byte[] original=File.ReadAllBytes(companion),legacy=original.AsSpan(56,original.Length-88).ToArray();
        var checks=new List<string>();
        void Need(bool ok,string why){if(!ok)throw new Exception(why);checks.Add(why);}
        void Refuse(Action action,string why){try{action();}catch(InvalidDataException){checks.Add(why);return;}throw new Exception("Accepted: "+why);}
        UefaStateSnapshot Read(byte[] b)=>UefaStateEnvelope.Decode(b,old.CareerId,old.ExecutableSha256,old.RulesSha256);
        void Sign(byte[] b){using var hash=IncrementalHash.CreateHash(HashAlgorithmName.SHA256);hash.AppendData(b.AsSpan(0,128));hash.AppendData(b.AsSpan(160));hash.GetHashAndReset().CopyTo(b,128);}
        Need(UefaStateEnvelope.Encode(old).SequenceEqual(legacy),"actual O V1 envelope remains byte-identical");
        var sections=old.Sections.ToDictionary(p=>p.Key,p=>p.Value.ToArray());
        // Keep actual O families intact and add an opaque extension of the same
        // order of magnitude as another annual plan. No invented sporting facts.
        sections.Add(99,old.Sections[4].ToArray());
        var large=old with{Sections=sections};
        long expanded=large.Sections.Sum(p=>16L+p.Value.Length);
        Need(expanded>UefaStateEnvelope.MaximumPayload,"owned history reproduces the old aggregate-size failure");
        var watch=Stopwatch.StartNew();byte[] packed=UefaStateEnvelope.Encode(large);watch.Stop();double packMs=watch.Elapsed.TotalMilliseconds;
        Need(BinaryPrimitives.ReadUInt32LittleEndian(packed.AsSpan(8))==2,"large history selects explicit V2");
        Need(packed.Length<=UefaStateEnvelope.HeaderSize+UefaStateEnvelope.MaximumPayload,"stored payload retains its 16 MiB bound");
        watch.Restart();var back=Read(packed);watch.Stop();double unpackMs=watch.Elapsed.TotalMilliseconds;
        foreach(var p in large.Sections)Need(back.Sections[p.Key].SequenceEqual(p.Value),"lossless section "+p.Key);
        var world=UefaDomainCodec.ReadStoredWorld(back);
        var domain=UefaDomainCodec.Decode(back,world);
        var domainRoundtrip=UefaDomainCodec.Encode(domain,back.CareerId,back.RevisionId,back.Season,
            back.Sequence,back.ExecutableSha256,back.RulesSha256);
        Need(back.Sections.All(p=>domainRoundtrip.Sections[p.Key].SequenceEqual(p.Value)),
            "complete actual O domain validation preserves all families and opaque history");
        Need(back.CareerId==old.CareerId&&back.RevisionId==old.RevisionId&&back.Sequence==old.Sequence,"identities unchanged");
        Need(UefaStateEnvelope.Encode(back).SequenceEqual(packed),"deterministic V2 re-encoding");
        var frozen=new UefaFrozenSnapshot(large);byte first=large.Sections[99][0];large.Sections[99][0]^=1;
        Need(frozen.Read().Sections[99][0]==first,"frozen state owns producer section bytes");
        var detached=frozen.Read();detached.Sections[99][0]^=1;
        Need(frozen.Read().Sections[99][0]==first,"frozen read cannot alias private sections");
        byte[] copy=frozen.CopyEncoded();copy[^1]^=1;
        Need(frozen.CopyEncoded().SequenceEqual(packed),"lazy wire cache never exposes its bytes");
        var reversed=back with{Sections=back.Sections.Reverse().ToDictionary(p=>p.Key,p=>p.Value)};
        Need(UefaStateEnvelope.Encode(reversed).SequenceEqual(packed),"section order is canonical");
        byte[] bad=packed.ToArray();bad[^1]^=1;Refuse(()=>Read(bad),"corrupt stored payload rejected");
        bad=packed[..^1];Refuse(()=>Read(bad),"truncated stored payload rejected");
        bad=packed.ToArray();BinaryPrimitives.WriteUInt32LittleEndian(bad.AsSpan(8),3);Sign(bad);Refuse(()=>Read(bad),"future schema rejected");
        int offset=160,chosen=-1;
        for(int i=0;i<back.Sections.Count;i++){
            int codec=BinaryPrimitives.ReadInt32LittleEndian(packed.AsSpan(offset+12));
            if(codec==1){chosen=offset;break;}
            offset+=16+BinaryPrimitives.ReadInt32LittleEndian(packed.AsSpan(offset+8));
        }
        Need(chosen>=160,"at least one section is actually compressed");
        foreach(int raw in new[]{-1,UefaStateEnvelope.MaximumExpandedSection+1,int.MaxValue}){
            bad=packed.ToArray();BinaryPrimitives.WriteInt32LittleEndian(bad.AsSpan(chosen+4),raw);Sign(bad);
            Refuse(()=>Read(bad),"invalid expanded length rejected: "+raw);
        }
        int originalRaw=BinaryPrimitives.ReadInt32LittleEndian(packed.AsSpan(chosen+4));
        foreach(int raw in new[]{originalRaw-1,originalRaw+1}){
            bad=packed.ToArray();BinaryPrimitives.WriteInt32LittleEndian(bad.AsSpan(chosen+4),raw);Sign(bad);
            Refuse(()=>Read(bad),"decompression must exactly fill declared section: "+raw);
        }
        bad=packed.ToArray();BinaryPrimitives.WriteInt32LittleEndian(bad.AsSpan(chosen+12),7);Sign(bad);
        Refuse(()=>Read(bad),"unknown section codec rejected");
        int stored=BinaryPrimitives.ReadInt32LittleEndian(packed.AsSpan(chosen+8)),tail=chosen+16+stored;
        bad=new byte[packed.Length+1];packed.AsSpan(0,tail).CopyTo(bad);packed.AsSpan(tail).CopyTo(bad.AsSpan(tail+1));
        BinaryPrimitives.WriteInt32LittleEndian(bad.AsSpan(chosen+8),stored+1);
        BinaryPrimitives.WriteInt32LittleEndian(bad.AsSpan(12),bad.Length-160);Sign(bad);
        Refuse(()=>Read(bad),"trailing data inside compressed section rejected");
        Refuse(()=>UefaStateEnvelope.Decode(packed,Guid.NewGuid(),old.ExecutableSha256,rules),"wrong career still rejected");
        Need(Hash(File.ReadAllBytes(save))==saveHash&&File.ReadAllBytes(companion).SequenceEqual(original),"O and its companion remain unchanged");
        var result=new{Status="PASS_OWNED_V2_COMPRESSED_HISTORY_LEGACY_O_AND_IMMUTABLE_SNAPSHOT",Checks=checks.Count,
            LegacyBytes=legacy.Length,ExpandedBytes=expanded,StoredBytes=packed.Length,PackMilliseconds=packMs,UnpackMilliseconds=unpackMs,
            SourceSave=save,NativeAccess=false,Payments=false,ChecksPassed=checks,
            Limit="Owned codec/immutability test with an opaque extension; NOT proof of third-season sporting allocation"};
        File.WriteAllBytes(Path.Combine(output,"owned-v2.bin"),packed);
        File.WriteAllText(Path.Combine(output,"RESULT.json"),JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(result));return 0;
    }
}
