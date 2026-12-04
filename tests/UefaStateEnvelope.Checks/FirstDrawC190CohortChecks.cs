using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text.Json;

// File-only verification against the actual private controller assembly.
// Never starts FM or calls any process/memory API.
internal static class FirstDrawC190CohortChecks
{
    static int Main(string[] a)
    {
        int checks=0;
        void Need(bool ok,string reason){if(!ok)throw new Exception(reason);++checks;}
        string Sha(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
        Need(Sha(File.ReadAllBytes(a[0]))=="c190c3e2a1c27c6f6b776a16ad52d5d1e7eea76d8ea3b0d6ee1131394270a383","wrong controller");
        var asm=Assembly.LoadFrom(Path.GetFullPath(a[0]));
        var reader=asm.GetType("FmLauncher.UefaFirstDrawCoefficients",true)!;
        var meta=asm.GetType("FmLauncher.UefaQualifyingClubMetadata",true)!;
        var ctor=reader.GetConstructors(BindingFlags.Instance|BindingFlags.Public|BindingFlags.NonPublic).Single();
        var apply=reader.GetMethod("Apply",BindingFlags.Instance|BindingFlags.NonPublic)!;
        object Read(byte[] b)=>ctor.Invoke(new object[]{b,Sha(b)});
        object Apply(object r,int season,object input)=>apply.Invoke(r,new[]{(object)season,input})!;
        string Rows(object tuple){var rows=tuple.GetType().GetField("Item1")!.GetValue(tuple)!;return JsonSerializer.Serialize(rows,rows.GetType());}
        void Reject(Action f){try{f();}catch(TargetInvocationException e)when(e.InnerException is InvalidDataException){++checks;return;}throw new Exception("invalid input accepted");}
        var beforeBytes=File.ReadAllBytes(a[3]);
        var native=JsonSerializer.Deserialize(beforeBytes,meta.MakeArrayType())!;
        string before=JsonSerializer.Serialize(native,native.GetType());
        var old=Read(File.ReadAllBytes(a[1]));Reject(()=>Apply(old,2006,native));
        var bytes=File.ReadAllBytes(a[2]);var current=Read(bytes);var first=Apply(current,2006,native);
        using var actual=JsonDocument.Parse(Rows(first));using var data=JsonDocument.Parse(bytes);
        var expected=data.RootElement.GetProperty("Seasons").EnumerateArray().Single(s=>s.GetProperty("NativeSeason").GetInt32()==2006).GetProperty("Data").GetProperty("Rows").EnumerateArray().ToDictionary(r=>r.GetProperty("TeamUid").GetInt32());
        Need(actual.RootElement.GetArrayLength()==234,"actual cohort length changed");
        foreach(var row in actual.RootElement.EnumerateArray()){
            var source=expected[row.GetProperty("TeamUid").GetInt32()];
            Need(row.GetProperty("NationUid").GetInt32()==source.GetProperty("NationUid").GetInt32()
                &&row.GetProperty("CoefficientMilli").GetInt64()==source.GetProperty("EffectiveTotalMilli").GetInt64()
                &&row.GetProperty("RecentSeasonMilli").EnumerateArray().Select(x=>x.GetInt64()).SequenceEqual(source.GetProperty("OwnRecentNewest5Milli").EnumerateArray().Select(x=>x.GetInt64())),"cohort/source mismatch");
        }
        Need(JsonSerializer.Serialize(native,native.GetType())==before,"native provenance mutated");
        var evidence=(JsonElement)first.GetType().GetField("Item2")!.GetValue(first)!;
        var frozen=evidence.GetProperty("DatasetBytes").GetBytesFromBase64();
        Need(Sha(frozen)==evidence.GetProperty("DatasetSha256").GetString(),"frozen source hash mismatch");
        Need(Rows(Apply(Read(frozen),2006,native))==Rows(first),"frozen replay differs");
        Reject(()=>Apply(current,2008,native));
        var wrong=JsonSerializer.Deserialize(before.Replace("\"NationUid\":765","\"NationUid\":1"),meta.MakeArrayType())!;
        Reject(()=>Apply(current,2006,wrong));
        Console.WriteLine("PASS "+checks+" actual c190 reader/cohort/source/replay checks; file-only, NOT FM initialization");
        return 0;
    }
}
