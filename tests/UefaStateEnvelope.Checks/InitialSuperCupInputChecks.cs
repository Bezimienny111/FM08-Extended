using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class InitialSuperCupInputChecks
{
    internal static int Main(string[] args)
    {
        byte[] source=File.ReadAllBytes(args[0]);int checks=0;
        string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
        void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
        byte[] Input(byte[] b)=>new UefaInitialDomesticResults(b,Hash(b)).SuperCupInitialInput();
        byte[] wire=Input(source);Need(wire.Length==72&&BitConverter.ToUInt32(wire)==1
            &&BitConverter.ToUInt32(wire,4)==72&&BitConverter.ToUInt32(wire,8)==2,"explicit native ABI1/72/two rows");
        Need(wire.AsSpan(16,32).SequenceEqual(SHA256.HashData(source)),"exact authenticated source hash in native input");
        Need(Enumerable.Range(0,6).Select(i=>BitConverter.ToInt32(wire,48+i*4))
            .SequenceEqual(new[]{2006,868,728,2007,868,603}),"correct initial holders for both explicit source years");
        void Reject(Action<JsonObject> edit,string why){var root=JsonNode.Parse(source)!.AsObject();edit(root);
            bool refused=false;try{_=Input(System.Text.Encoding.UTF8.GetBytes(root.ToJsonString()));}catch(InvalidDataException){refused=true;}
            Need(refused,why);}
        JsonNode Earlier(JsonObject r)=>r["Seasons"]!.AsArray().Single(n=>n!["NativeSeason"]!.GetValue<int>()==2006)!;
        Reject(r=>{var rows=r["Seasons"]!.AsArray();rows.RemoveAt(rows.IndexOf(Earlier(r)));},"missing earlier source cannot reuse future year");
        Reject(r=>Earlier(r)["CompetitionSeason"]="2026/27","swapped modern season label refused");
        Reject(r=>Earlier(r)["Titleholders"]=null,"no legacy fallback for missing explicit holders");
        File.WriteAllBytes(args[1],wire);
        Console.WriteLine(System.Text.Json.JsonSerializer.Serialize(new{Status="PASS_OWNED_INITIAL_SUPERCUP_INPUT_NOT_FM",Checks=checks,
            SourceSHA256=Hash(source),WireSHA256=Hash(wire),Bytes=wire.Length}));return 0;
    }
}
