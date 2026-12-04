using System;
using System.Collections.Generic;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace FmLauncher;

// Saved approved policy/quote facts, not a process reader, FX function or payer.
// Retained is held immutably by the managed owner BEFORE native commit; Attach
// is published only WITH the resulting World4 event. No file IO lives here.
internal static class UefaModernFinancialFacts
{
    internal const string Key="NativeModernFinancialFactsV1";
    [JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
    internal sealed record Policy(int Schema,string Sha256,string SourceSha256,string ApprovalSha256,byte[] Source,byte[] Approval);
    [JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
    internal sealed record Capture(int Schema,UefaWorldKey World,int Season,int Kind,int Cup,string PolicySha256,
        uint NativeSourceEpoch,string NativeFullSourceSha256,string FactsSha256,byte[] Facts,UefaNativeFinance2Image.Award[] Quotes);
    [JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
    private sealed record Store(int Schema,Policy[] Policies,Capture[] Captures);
    internal sealed class Retained
    {
        private readonly Policy policy;private readonly Capture capture;
        internal string AcknowledgementSha256 {get;}
        internal string PolicySha256=>policy.Sha256;
        internal string FactsSha256=>capture.FactsSha256;
        internal int Season=>capture.Season;
        internal int Kind=>capture.Kind;
        internal int Cup=>capture.Cup;
        internal UefaNativeFinance2Image.Award[] Quotes=>capture.Quotes.ToArray();
        internal Retained(Policy p,Capture c){policy=Copy(p);capture=Copy(c);AcknowledgementSha256=Digest(new{Policy=policy,Capture=capture});}
        internal Policy CopyPolicy()=>Copy(policy);
        internal Capture CopyCapture()=>Copy(capture);
    }
    private static void Need([DoesNotReturnIf(false)] bool ok,string why)
    {if(!ok)throw new InvalidDataException("UEFA saved modern money: "+why);}
    private static bool Pin(string? s)=>s is {Length:64}&&s.All(Uri.IsHexDigit);
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static string Digest<T>(T value)=>Hash(JsonSerializer.SerializeToUtf8Bytes(value));
    private static T Copy<T>(T value)=>JsonSerializer.Deserialize<T>(JsonSerializer.SerializeToUtf8Bytes(value))??throw new InvalidDataException("Null modern financial copy");
    private static bool SameWorld(UefaWorldKey a,UefaWorldKey b)=>a.Token==b.Token&&a.CreatedDay==b.CreatedDay&&a.CreatedYear==b.CreatedYear
        &&a.Marker==b.Marker&&a.DatabaseSha256 is {Length:64}&&a.DatabaseSha256.Equals(b.DatabaseSha256,StringComparison.OrdinalIgnoreCase)
        &&a.CompetitionUids is not null&&b.CompetitionUids is not null&&a.CompetitionUids.SequenceEqual(b.CompetitionUids);
    private static Store Read(UefaDomainState state)
    {
        if(state.Accounting.Extra is null||!state.Accounting.Extra.TryGetValue(Key,out var value))return new(1,Array.Empty<Policy>(),Array.Empty<Capture>());
        try{
            var store=value.Deserialize<Store>()??throw new InvalidDataException("Null modern money store");
            Need(store.Schema==1&&store.Policies is {Length:<=301}&&store.Captures is {Length:<=3010},"bounded store schema");
            Need(JsonSerializer.SerializeToUtf8Bytes(store).AsSpan().SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(value)),"canonical typed store, no ambiguous or duplicate properties");
            return store;
        }catch(JsonException error){throw new InvalidDataException("Malformed modern money store",error);}
    }
    private static UefaDomainState Write(UefaDomainState state,Store store)
    {
        var extra=state.Accounting.Extra is null?new Dictionary<string,JsonElement>():new(state.Accounting.Extra);
        extra[Key]=JsonSerializer.SerializeToElement(store);return state with{Accounting=state.Accounting with{Extra=extra}};
    }
    private static (Policy,UefaModernFinancePolicy) PolicyFrom(byte[] source,byte[] approval)
    {
        var policy=UefaModernFinancePolicy.Read(source,approval,Hash(source),Hash(approval));
        return(new(1,policy.Sha256,policy.SourceFactsSha256,policy.ApprovalSha256,source.ToArray(),approval.ToArray()),policy);
    }
    private static UefaModernFinancePolicy ReadPolicy(Policy policy)
    {
        Need(policy is not null&&policy.Schema==1&&Pin(policy.Sha256)&&Pin(policy.SourceSha256)&&Pin(policy.ApprovalSha256),"policy metadata");
        var value=UefaModernFinancePolicy.Read(policy.Source,policy.Approval,policy.SourceSha256,policy.ApprovalSha256);
        Need(value.Sha256==policy.Sha256,"approved versioned policy digest");return value;
    }
    // Can be attached in the SAME immutable publication as a newly begun year.
    // This is not a native commit or permission to update the rules in an old save.
    internal static UefaDomainState EnsurePolicy(UefaDomainState state,byte[] source,byte[] approval)
    {
        var (definition,_)=PolicyFrom(source,approval);var store=Read(state);
        var prior=store.Policies.Where(p=>p.Sha256==definition.Sha256).ToArray();Need(prior.Length<=1,"duplicate saved policy");
        if(prior.Length==1){Need(Digest(prior[0])==Digest(definition),"saved policy source rewrite");return state;}
        Need(store.Policies.Length<301,"policy archive full");
        return Write(state,store with{Policies=store.Policies.Append(definition).OrderBy(p=>p.Sha256,StringComparer.Ordinal).ToArray()});
    }
    internal static Retained RetainForCommit(UefaDomainState sourceState,UefaNativeFullImage sourceFull,
        byte[] rates,byte[] approval,UefaModernFinancePolicy.Group group,UefaNativeFinance2Image.Award[] converted)
    {
        var (definition,policy)=PolicyFrom(rates,approval);
        Need(sourceFull is not null&&sourceFull.Epoch>0&&sourceFull.Season==group.Season&&!sourceFull.InitialQualifyingPending
            &&policy.Sha256==group.PolicySha256,"held earned-phase source epoch/season/policy");
        var replay=policy.Replay(group.Facts,sourceState,sourceFull);
        if(group.Kind==4){
            using var f=JsonDocument.Parse(group.Facts);int[] ids=f.RootElement.GetProperty("Inputs").GetProperty("Canonical108").Deserialize<int[]>()!;
            Need(ids.SequenceEqual(sourceFull.Phase.Cups.SelectMany(c=>c.Slots)),"retained qualifying phase field differs from held native field");
        }else Need(group.Cup is >=0 and <3&&group.Quotes.Select(q=>q.TeamUid).SequenceEqual(sourceFull.Phase.Cups[group.Cup].Slots),"retained money cohort differs from held native field");
        Need(replay.FactsSha256==group.FactsSha256,"fresh proposal approved replay");ValidateQuotes(replay,converted);
        var capture=new Capture(1,Copy(sourceState.Runs.World),group.Season,group.Kind,group.Cup,policy.Sha256,
            sourceFull.Epoch,sourceFull.LogicalSha256.ToLowerInvariant(),group.FactsSha256,group.Facts,converted.ToArray());
        return new(definition,capture);
    }
    private static void ValidateQuotes(UefaModernFinancePolicy.Group replay,UefaNativeFinance2Image.Award[] prices)
    {
        var quotes=replay.Quotes;
        Need(prices is not null&&prices.Length==quotes.Length,"converted quote coverage");
        for(int i=0;i<quotes.Length;i++){
            var a=quotes[i];var b=prices[i];
            Need(b.TeamUid==a.TeamUid&&b.CompetitionUid==a.CompetitionUid&&b.Stage==a.Stage&&b.Kind==a.Kind&&b.Reason==a.Reason
                &&b.Euro==a.Euro&&b.Paid==0&&(a.Reason==2?b.NativeBase==0:b.NativeBase is >0 and <=1000000000),"exact original EUR/context and once-converted price");
        }
    }
    // Native commit has already returned; caller publishes this candidate WITH
    // the native snapshot/event in one transaction. Calling Validate before that
    // snapshot is attached intentionally rejects unmatched/pending receipts.
    internal static UefaDomainState Attach(UefaDomainState state,Retained retained)
    {
        var definition=retained.CopyPolicy();var capture=retained.CopyCapture();
        Need(SameWorld(capture.World,state.Runs.World),"different retained financial world");var store=Read(state);
        var policy=store.Policies.Where(p=>p.Sha256==definition.Sha256).ToArray();Need(policy.Length<=1,"duplicate policy");
        if(policy.Length==1)Need(Digest(policy[0])==Digest(definition),"changed policy definition");
        else store=store with{Policies=store.Policies.Append(definition).OrderBy(p=>p.Sha256,StringComparer.Ordinal).ToArray()};
        var existing=store.Captures.Where(c=>c.Season==capture.Season&&c.Kind==capture.Kind&&c.Cup==capture.Cup).ToArray();
        Need(existing.Length<=1,"duplicate financial fact key");
        if(existing.Length==1){Need(Digest(existing[0])==Digest(capture),"frozen financial facts/prices/provenance rewrite");return Write(state,store);}
        Need(store.Captures.Length<3010,"financial fact archive full");
        return Write(state,store with{Captures=store.Captures.Append(capture).OrderBy(c=>c.Season).ThenBy(c=>c.Kind).ThenBy(c=>c.Cup).ToArray()});
    }
    // Existing frozen groups use their original price/source epoch. A current
    // lifecycle handshake separately authenticates the loaded world; it must
    // not replace these receipts with freshly observed coefficients or FX.
    internal static Retained? Find(UefaDomainState state,int season,int kind,int cup)
    {
        var store=Read(state);var captures=store.Captures.Where(c=>c.Season==season&&c.Kind==kind&&c.Cup==cup).ToArray();
        Need(captures.Length<=1,"duplicate financial key");if(captures.Length==0)return null;
        var p=store.Policies.SingleOrDefault(p=>p.Sha256==captures[0].PolicySha256);Need(p is not null,"missing receipt policy");
        return new(p,captures[0]);
    }
    internal static void Validate(UefaDomainState context,UefaNativeFullImage full,UefaNativeFinance2Image finance)
    {
        var store=Read(context);var policies=new Dictionary<string,UefaModernFinancePolicy>(StringComparer.Ordinal);
        foreach(var p in store.Policies){var policy=ReadPolicy(p);Need(policies.TryAdd(policy.Sha256,policy),"duplicate policy source");}
        var captures=new Dictionary<(int,int,int),Capture>();
        foreach(var c in store.Captures){
            Need(c is not null&&c.Schema==1&&c.World is not null&&SameWorld(c.World,context.Runs.World)
                &&c.NativeSourceEpoch>0&&Pin(c.NativeFullSourceSha256)&&Pin(c.FactsSha256)&&c.Facts is {Length:>0 and <=1048576}
                &&Hash(c.Facts)==c.FactsSha256&&Pin(c.PolicySha256)&&captures.TryAdd((c.Season,c.Kind,c.Cup),c),"financial provenance/hash/key");
        }
        var required=new HashSet<(int,int,int)>();
        foreach(var year in finance.Years){
            Need(policies.TryGetValue(year.PolicySha256,out var policy),"native year lacks its approved policy");
            for(int group=0;group<10;group++)if((year.FrozenGroups&(1u<<group))!=0){
                int kind=group==0?4:1+(group-1)/3,cup=group==0?-1:(group-1)%3;var key=(year.Season,kind,cup);required.Add(key);
                Need(captures.TryGetValue(key,out var capture)&&capture.PolicySha256==year.PolicySha256
                    &&capture.FactsSha256==year.FactSha256(group),"frozen native group lacks exact saved price facts");
                var replay=policy.Replay(capture.Facts,context,full);ValidateQuotes(replay,capture.Quotes);
                Need(replay.Season==year.Season&&replay.Kind==kind&&replay.Cup==cup,"replayed financial key");
                int first=group==0?0:512+(group-1)*36,n=group==0?year.InitialCount:36;
                Need(capture.Quotes.Length==n,"native/saved complete price cohort");
                for(int i=0;i<n;i++)Need((year.AwardAt(first+i) with{Paid=0})==capture.Quotes[i],"frozen EUR/base price/context differs from retained conversion receipt");
            }
        }
        Need(captures.Count==required.Count&&captures.Keys.All(required.Contains),"orphan/extra uncommitted financial facts");
    }
    internal static void RefuseLegacy(UefaDomainState state)
    {Need(state.Runs.NativeCheckpoint is {Schema:4}||state.Accounting.Extra is null||!state.Accounting.Extra.ContainsKey(Key),"modern money facts cannot downgrade to legacy mode");}
}
