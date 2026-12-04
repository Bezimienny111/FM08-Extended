using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class RuntimePolicySourceChecks
{
    static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    static int Main(string[] args){try{
        if(args.Length!=4)throw new ArgumentException("envelope,rates,approval,output");
        byte[] bytes=File.ReadAllBytes(args[0]),rates=File.ReadAllBytes(args[1]),approval=File.ReadAllBytes(args[2]);
        var saved=UefaStateEnvelope.Decode(bytes,new Guid(bytes.AsSpan(32,16)),Convert.ToHexString(bytes.AsSpan(64,32)),Convert.ToHexString(bytes.AsSpan(96,32)));
        var world=UefaDomainCodec.ReadStoredWorld(saved);var state=UefaDomainCodec.Decode(saved,world);
        var image=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        var policy=UefaModernFinancePolicy.Read(rates,approval,Hash(rates),Hash(approval));
        var facts=UefaModernFinancialFacts.Find(state,image.Season,1,0)??throw new InvalidDataException("Missing current CL entry facts");
        var original=facts.CopyPolicy();
        if(Hash(rates)!=original.SourceSha256||Hash(approval)!=original.ApprovalSha256||!rates.AsSpan().SequenceEqual(original.Source)||!approval.AsSpan().SequenceEqual(original.Approval))
            throw new InvalidDataException("Owned money fixture does not exercise the declared exact policy inputs");
        if(image.Finance.Years.Length!=1||image.Finance.Years[0].Season!=image.Season||image.Finance.Years[0].PolicySha256!=policy.Sha256)
            throw new InvalidDataException("Money-monitor fixture requires one current finance year,not a multi-year career");
        string result=JsonSerializer.Serialize(new{Status="PASS_EXACT_TARGET_POLICY_AND_OWNED_MONEY_FIXTURE_NOT_FM",Checks=5,ControllerSha256=Hash(File.ReadAllBytes(typeof(UefaPrivateProgram).Assembly.Location)),RatesSha256=Hash(rates),ApprovalSha256=Hash(approval),PolicySha256=policy.Sha256,FixtureSha256=Hash(bytes),Season=image.Season,GameStarted=false,ProcessMemoryAccess=false});
        using(var stream=new FileStream(args[3],FileMode.CreateNew))stream.Write(System.Text.Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception error){Console.Error.WriteLine(error.GetBaseException());return 1;}}
}
