using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace FmLauncher;

// Saved confirmation consistency, not a process accessor/native writer. The
// authenticated held producer obtains NativeReceipt40 after native readback.
// These hashes/echoes do not independently prove FM execution or disk durability.
internal static class UefaCoefficientProjectionReceipts
{
    internal const string ClosedKey="NativeCoefficientProjectionReceipts";
    internal const string InitialKey="CoefficientProjectionReceipt",PolicyKey="CoefficientProjectionPolicy";
    private static void Need([DoesNotReturnIf(false)] bool valid,string why)
    {if(!valid)throw new InvalidDataException("UEFA saved coefficient projection: "+why);}
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static string Digest<T>(T value)=>Hash(JsonSerializer.SerializeToUtf8Bytes(value));
    private static bool Pin(string? s)=>s is {Length:64}&&s.All(Uri.IsHexDigit);
    private static uint Bits(float f)=>unchecked((uint)BitConverter.SingleToInt32Bits(f));
    private static float Float(uint b)=>BitConverter.Int32BitsToSingle(unchecked((int)b));
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static T Copy<T>(T value)=>JsonSerializer.Deserialize<T>(JsonSerializer.SerializeToUtf8Bytes(value))??throw new InvalidDataException("Null projection value");
    private static T Read<T>(JsonElement element)
    {
        try{return element.Deserialize<T>(new JsonSerializerOptions{UnmappedMemberHandling=JsonUnmappedMemberHandling.Disallow})??throw new InvalidDataException("Null saved projection element");}
        catch(JsonException e){throw new InvalidDataException("Malformed saved coefficient projection",e);}
    }
    private static UefaDomainState Detach(UefaDomainState state)
    {
        var copy=Copy(state);return copy with{UnknownSections=state.UnknownSections.ToDictionary(p=>p.Key,p=>p.Value.ToArray())};
    }
    private static UefaNativeCoefficientProjectionImage.ClubValue ClubValue(byte[] b,int at)
    {
        Need(b[at+10]==0&&b[at+11]==0,"nonzero club value reserved bytes");
        return new(U(b,at),I(b,at+4),ImmutableArray.Create(b[at+8],b[at+9]),
            Enumerable.Range(0,5).Select(i=>I(b,at+12+i*4)).ToImmutableArray());
    }
    private static UefaNativeCoefficientProjectionImage.NationValue NationValue(byte[] b,int at)
        =>new(Enumerable.Range(0,6).Select(i=>U(b,at+i*4)).ToImmutableArray(),U(b,at+24),U(b,at+28));
    // Mode2 requires the corresponding self-contained math envelope. StoreClosed,
    // ValidateState and AssertClosedCommit additionally replay that envelope against
    // actual state/full/archive/ledger. A standalone envelope check is consistency,
    // not a substitute for that state-dependent complete coverage validation.
    internal static UefaNativeCoefficientProjectionImage.Request ValidateStored(
        UefaNativeCoefficientProjectionImage.Receipt receipt,UefaCoefficientPolicy frozenPolicy,
        UefaCoefficientSeasonAccounting.Envelope? requiredClosure=null)
    {
        ArgumentNullException.ThrowIfNull(frozenPolicy);_=frozenPolicy.ExportFrozen();
        Need(receipt is not null&&receipt.Binding is not null&&!receipt.CompactRequest.IsDefault&&!receipt.NativeReceipt.IsDefault
            &&receipt.TargetMathPolicy==UefaNativeCoefficientProjectionImage.TargetMath&&Pin(receipt.SourceSnapshotSha256)
            &&Pin(receipt.FullRequestSha256)&&Pin(receipt.NativeReceiptSha256),"missing/foreign receipt source/hash/math binding");
        var raw=UefaNativeCoefficientProjectionImage.ExpandCompact(receipt.CompactRequest.ToArray(),receipt.FullRequestSha256);
        int clubCount=I(raw,40),nationCount=I(raw,44);var id=receipt.Binding;
        Need(I(raw,0)==1&&I(raw,4)==UefaNativeCoefficientProjectionImage.ByteLength&&I(raw,8)==(int)receipt.ProjectionMode
            &&I(raw,12)==id.Season&&U(raw,16)==id.Epoch&&U(raw,20)==id.OwnerToken
            &&U(raw,24)==unchecked((uint)id.OperationId)&&U(raw,28)==(uint)(id.OperationId>>32)
            &&U(raw,32)==id.AnnualGeneration&&U(raw,36)==id.CommandSerial&&clubCount==receipt.ClubCount&&nationCount==receipt.NationCount,
            "request48 identity/mode/cohort differs from typed receipt");
        Need(raw.AsSpan(UefaNativeCoefficientProjectionImage.HeaderBytes+clubCount*84,
                UefaNativeCoefficientProjectionImage.NationsOffset-(UefaNativeCoefficientProjectionImage.HeaderBytes+clubCount*84)).IndexOfAnyExcept((byte)0)<0
            &&raw.AsSpan(UefaNativeCoefficientProjectionImage.NationsOffset+nationCount*68).IndexOfAnyExcept((byte)0)<0,
            "restored unused native request rows must be zero");
        var clubs=Enumerable.Range(0,clubCount).Select(i=>{
            int at=48+i*84;return new UefaNativeCoefficientProjectionImage.Club(I(raw,at),I(raw,at+4),I(raw,at+8),I(raw,at+12),I(raw,at+16),ClubValue(raw,at+20),ClubValue(raw,at+52));
        }).ToImmutableArray();
        var nations=Enumerable.Range(0,nationCount).Select(i=>{
            int at=UefaNativeCoefficientProjectionImage.NationsOffset+i*68;
            return new UefaNativeCoefficientProjectionImage.Nation(I(raw,at),NationValue(raw,at+4),NationValue(raw,at+36));
        }).ToImmutableArray();
        Need(clubs.Select(c=>c.TeamUid).SequenceEqual(clubs.Select(c=>c.TeamUid).OrderBy(n=>n)),"club cohort must retain canonical ascending TEAM order");
        // Encoding revalidates every scalar, vector, unique UID, raw/association
        // identity, ring head, mode constraint and owner identity. Byte equality
        // checks canonical encoding instead of silently normalizing unknown data.
        var request=new UefaNativeCoefficientProjectionImage.Request(receipt.ProjectionMode,id,receipt.SourceSnapshotSha256,receipt.ClosureSha256,clubs,nations);
        Need(request.CopyEncoded().SequenceEqual(raw),"saved request does not roundtrip exactly");
        var echo=UefaNativeCoefficientProjectionImage.ReadReceipt(request,receipt.NativeReceipt.ToArray());
        Need(echo.NativeReceiptSha256==receipt.NativeReceiptSha256&&Digest(echo)==Digest(receipt),"native40 echo/hash or typed wrapper mismatch");
        if(receipt.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.InitialCache20){
            Need(receipt.ClosureSha256 is null&&requiredClosure is null,"initial receipt cannot claim a closed season");ValidateInitial(request,frozenPolicy);
        }else{
            Need(receipt.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.ClosureExact&&requiredClosure is not null,
                "required closed-season math envelope is unavailable");
            ValidateClosedTargets(request,frozenPolicy,requiredClosure);
        }
        return request;
    }
    internal static UefaNativeCoefficientProjectionImage.Request ValidateStored(
        UefaNativeCoefficientProjectionImage.Receipt receipt,byte[] frozenPolicy,
        UefaCoefficientSeasonAccounting.Envelope? requiredClosure=null)
        =>ValidateStored(receipt,UefaCoefficientPolicy.FromFrozen(frozenPolicy),requiredClosure);
    private static float ClubSum(IEnumerable<int> oldest)
    {
        float sum=0;foreach(int milli in oldest)sum=(float)((double)sum+(double)milli*0.001);
        Need(float.IsFinite(sum)&&sum>=0,"club history sum overflow");return sum;
    }
    private static void ValidateInitial(UefaNativeCoefficientProjectionImage.Request r,UefaCoefficientPolicy policy)
    {
        var nations=r.Nations.ToDictionary(n=>n.Uid);
        foreach(var n in r.Nations){
            float sum=policy.SumNationHistory(n.Before.HistoryBits.Take(5).Select(Float),policy.RankingSumYears);
            Need(n.After.HistoryBits.SequenceEqual(n.Before.HistoryBits)&&n.After.CurrentBits==Bits(sum)&&n.After.PreviousBits==Bits(sum),
                "initial target must use first five CLOSED nation values and preserve history");
        }
        foreach(var c in r.Clubs){
            var target=policy.ApplyClubFloor(ClubSum(c.Before.RecentMilli.Reverse()),Float(nations[c.AssociationUid].After.CurrentBits));
            Need(c.After.FloatBits==Bits(target.Points)&&c.After.NativeInt==target.StoredMilli&&c.After.Current.SequenceEqual(c.Before.Current)
                &&c.After.RecentMilli.SequenceEqual(c.Before.RecentMilli),"initial club SUM/20percent floor/history/current target mismatch");
        }
    }
    private static void ValidateClosedTargets(UefaNativeCoefficientProjectionImage.Request request,UefaCoefficientPolicy policy,
        UefaCoefficientSeasonAccounting.Envelope envelope)
    {
        Need(envelope.Receipt is not null&&Pin(envelope.Sha256)&&Digest(envelope.Receipt)==envelope.Sha256&&request.ClosureSha256==envelope.Sha256,
            "required closure envelope hash differs from applied projection");var r=envelope.Receipt;
        Need(r.Schema==1&&r.Status=="SOURCE_ONLY_NATIVE_PROJECTION_PENDING"&&r.Season==request.Binding.Season&&r.Before is not null
            &&r.Before.Season==r.Season&&r.Before.SnapshotSha256==request.SourceSnapshotSha256&&Pin(r.SourceFullSha256)&&Pin(r.ArchiveSha256)
            &&r.SourceFull is {Length:UefaNativeFullImage.ByteLength}&&r.Archive is {Length:UefaCoefficientSeasonAccounting.ArchiveBytes}
            &&Hash(r.SourceFull)==r.SourceFullSha256&&Hash(r.Archive)==r.ArchiveSha256&&r.PolicySha256==policy.SourceSha256
            &&r.FrozenPolicy is not null&&r.FrozenPolicy.SequenceEqual(policy.ExportFrozen()),"closure source/baseline/frozen policy mismatch");
        var fullHeader=UefaNativeFullImage.Header(r.SourceFull);Need(fullHeader.Season==r.Season&&fullHeader.Epoch==request.Binding.Epoch,"closure Full season/epoch differs from native confirmation");
        Need(r.Before.Nations is {Length:53}&&r.Nations is {Length:53}&&r.Before.ExistingClubs is not null&&r.Clubs is not null
            &&r.Clubs.Length==request.Clubs.Length&&r.Before.ExistingClubs.Length==request.Clubs.Length
            &&r.Before.Nations.All(n=>n is not null)&&r.Nations.All(n=>n is not null)&&r.Before.ExistingClubs.All(c=>c is not null)&&r.Clubs.All(c=>c is not null)
            &&r.Before.Nations.Select(n=>n.NationUid).SequenceEqual(request.Nations.Select(n=>n.Uid))
            &&r.Before.Nations.Select(n=>n.NationUid).Distinct().Count()==53&&r.Nations.Select(n=>n.NationUid).Distinct().Count()==53
            &&r.Before.ExistingClubs.Select(c=>c.TeamUid).Distinct().Count()==request.Clubs.Length&&r.Clubs.Select(c=>c.TeamUid).Distinct().Count()==request.Clubs.Length,
            "closure cohort/order/unique identity mismatch");
        var oldNations=r.Before.Nations.ToDictionary(n=>n.NationUid);var targets=r.Nations.ToDictionary(n=>n.NationUid);
        Need(targets.Keys.ToHashSet().SetEquals(oldNations.Keys),"closure nation cohort differs");
        foreach(var n in request.Nations){var b=oldNations[n.Uid];var t=targets[n.Uid];
            Need(b.LastClosedSeason==r.Season-1&&b.HistorySix is {Length:6}&&t.BeforeHistorySix is {Length:6}&&t.TargetHistorySix is {Length:6}
                &&n.Before.HistoryBits.SequenceEqual(b.HistorySix.Select(Bits))&&n.Before.HistoryBits.SequenceEqual(t.BeforeHistorySix.Select(Bits))
                &&n.Before.CurrentBits==b.RankingBits&&n.Before.CurrentBits==t.BeforeRankingBits
                &&n.Before.PreviousBits==b.PreviousRankingBits&&n.Before.PreviousBits==t.BeforePreviousRankingBits
                &&n.After.HistoryBits.SequenceEqual(t.TargetHistorySix.Select(Bits))&&n.After.CurrentBits==t.TargetRankingBits
                &&n.After.PreviousBits==n.Before.CurrentBits,"closure nation exact before/after history/cache differs");
        }
        var oldClubs=r.Before.ExistingClubs.ToDictionary(c=>c.TeamUid);var targetClubs=r.Clubs.ToDictionary(c=>c.TeamUid);
        Need(targetClubs.Keys.ToHashSet().SetEquals(oldClubs.Keys)&&targetClubs.Keys.ToHashSet().SetEquals(request.Clubs.Select(c=>c.TeamUid)),"closure existing-club cohort differs");
        foreach(var c in request.Clubs){var b=oldClubs[c.TeamUid];var t=targetClubs[c.TeamUid];
            Need(b.NationUid==c.AssociationUid&&t.NationUid==c.AssociationUid&&b.OldestFirstMilli is {Length:5}&&t.BeforeHistory is {Length:5}&&t.TargetHistory is {Length:5}
                &&c.Before.FloatBits==b.PointsBits&&c.Before.FloatBits==t.BeforePointsBits&&c.Before.NativeInt==b.StoredMilli&&c.Before.NativeInt==t.BeforeStoredMilli
                &&c.Before.RecentMilli.SequenceEqual(b.OldestFirstMilli.Reverse())&&c.Before.RecentMilli.SequenceEqual(t.BeforeHistory.Reverse())
                &&c.After.FloatBits==t.TargetPointsBits&&c.After.NativeInt==t.TargetStoredMilli&&c.After.RecentMilli.SequenceEqual(t.TargetHistory.Reverse())
                &&c.After.Current.SequenceEqual(new byte[]{0,0}),"closure club exact native recent-order/cache/current targets differ");
        }
    }
    private static UefaNativeCoefficientProjectionImage.Receipt[] ReadClosed(UefaDomainState state)
    {
        if(state.Accounting.Extra is null||!state.Accounting.Extra.TryGetValue(ClosedKey,out var value))return Array.Empty<UefaNativeCoefficientProjectionImage.Receipt>();
        Need(value.ValueKind==JsonValueKind.Array&&value.GetArrayLength() is >0 and <=301,"malformed/empty/oversized closed native receipt history");
        var rows=Read<UefaNativeCoefficientProjectionImage.Receipt[]>(value);
        Need(rows.All(r=>r is not null&&r.Binding is not null&&r.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.ClosureExact)
            &&rows.Select(r=>r.Binding.Season).Distinct().Count()==rows.Length
            &&rows.Select(r=>r.Binding.Season).SequenceEqual(rows.Select(r=>r.Binding.Season).OrderBy(s=>s)),"closed native receipts must be unique ascending closed seasons");
        return rows;
    }
    private static UefaCoefficientSeasonAccounting.Envelope RequiredClosure(UefaDomainState state,UefaNativeCoefficientProjectionImage.Receipt receipt)
    {
        Need(state.Accounting.Extra is not null&&state.Accounting.Extra.TryGetValue(UefaCoefficientSeasonAccounting.ClosureKey,out _),"required coefficient closure absent");
        var all=Read<UefaCoefficientSeasonAccounting.Envelope[]>(state.Accounting.Extra[UefaCoefficientSeasonAccounting.ClosureKey]);
        Need(all.All(e=>e is not null&&e.Receipt is not null)&&all.Select(e=>e.Receipt.Season).Distinct().Count()==all.Length,"invalid/duplicate closed math envelopes");
        var found=all.SingleOrDefault(e=>e.Receipt.Season==receipt.Binding.Season);Need(found is not null,"required coefficient closure season absent");
        var policy=UefaCoefficientPolicy.FromFrozen(found.Receipt.FrozenPolicy);
        var validated=UefaCoefficientSeasonAccounting.ValidateClosure(state,policy,receipt.Binding.Season);
        Need(validated.Sha256==receipt.ClosureSha256,"saved native confirmation references another closure");return validated;
    }
    internal static void ValidateState(UefaDomainState state)=>ValidateStateCore(state,null);
    internal static void ValidateStateAndClosures(UefaDomainState state)=>ValidateStateCore(state,null,true);
    private static void ValidateStateCore(UefaDomainState state,UefaNativeCoefficientProjectionImage.Receipt? pending,bool allClosures=false)
    {
        Need(state is not null&&state.Accounting is not null&&state.Seeding is not null,"missing typed state accounting/seeding");
        // One immutable input graph for this synchronous validation. A closed
        // season is referenced both by its accounting receipt and by the next
        // annual plan. Replay its complete math once HERE, while still checking
        // each distinct native receipt/policy/hash against that validated math.
        // This cache never escapes the call or survives a changed input graph.
        var closed=ReadClosed(state);
        var closures=allClosures?UefaCoefficientSeasonAccounting.ValidateAllClosureReceipts(state):new Dictionary<int,UefaCoefficientSeasonAccounting.Envelope>();
        UefaCoefficientSeasonAccounting.Envelope ClosureFor(UefaNativeCoefficientProjectionImage.Receipt receipt)
        {
            int season=receipt.Binding.Season;
            if(!closures.TryGetValue(season,out var closure)){
                closure=RequiredClosure(state,receipt);closures.Add(season,closure);
            }else Need(closure.Sha256==receipt.ClosureSha256,"saved native confirmation references another closure");
            return closure;
        }
        foreach(var receipt in closed){
            var closure=ClosureFor(receipt);_=ValidateStored(receipt,closure.Receipt.FrozenPolicy,closure);
        }
        foreach(var plan in state.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()){
            bool hasReceipt=plan.Extra?.ContainsKey(InitialKey)==true,hasPolicy=plan.Extra?.ContainsKey(PolicyKey)==true;
            Need(hasReceipt==hasPolicy,"annual native confirmation and frozen policy must be retained together");if(!hasReceipt)continue;
            var receipt=Read<UefaNativeCoefficientProjectionImage.Receipt>(plan.Extra![InitialKey]);var frozen=Read<byte[]>(plan.Extra[PolicyKey]);
            Need(receipt.Binding is not null,"annual projection identity missing");
            if(receipt.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.InitialCache20){
                Need(receipt.Binding.Season==plan.Season,"initial projection season differs from prepared annual plan");_=ValidateStored(receipt,frozen);
            }else{
                Need(receipt.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.ClosureExact&&receipt.Binding.Season+1==plan.Season,"annual closed projection must precede target plan by one year");
                var closure=ClosureFor(receipt);_=ValidateStored(receipt,frozen,closure);
                Need(closed.Any(r=>r.Binding.Season==receipt.Binding.Season&&Digest(r)==Digest(receipt))
                    ||pending is not null&&Digest(pending)==Digest(receipt),"annual closure confirmation is not retained in accounting history");
            }
        }
    }
    internal static UefaDomainState StoreClosed(UefaDomainState state,UefaNativeCoefficientProjectionImage.Receipt receipt,UefaCoefficientPolicy policy)
    {
        ArgumentNullException.ThrowIfNull(state);var copy=Detach(state);var retained=Copy(receipt);ValidateStateCore(copy,retained);
        Need(retained.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.ClosureExact&&retained.Binding is not null,"StoreClosed requires mode2 native confirmation");
        var closure=UefaCoefficientSeasonAccounting.ValidateClosure(copy,policy,retained.Binding.Season);_=ValidateStored(retained,policy,closure);
        var rows=ReadClosed(copy);var old=rows.SingleOrDefault(r=>r.Binding.Season==retained.Binding.Season);
        if(old is not null){Need(Digest(old)==Digest(retained),"conflicting native confirmation for already retained season");return copy;}
        Need(rows.Length<301&&(rows.Length==0||rows[^1].Binding.Season<retained.Binding.Season),"native confirmation history cannot be rewritten/backfilled");
        var extra=copy.Accounting.Extra is null?new Dictionary<string,JsonElement>():new(copy.Accounting.Extra);
        extra[ClosedKey]=JsonSerializer.SerializeToElement(rows.Append(retained).ToArray());
        var candidate=copy with{Accounting=copy.Accounting with{Extra=extra}};ValidateState(candidate);return candidate;
    }
    internal static void AssertClosedCommit(UefaDomainState state,UefaNativeCoefficientProjectionImage.Receipt receipt,
        string sourceFullSha256,uint nativeEpoch,uint ownerToken,int season)
    {
        Need(receipt is not null&&receipt.Binding is not null&&Pin(sourceFullSha256)&&receipt.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.ClosureExact
            &&receipt.Binding.Season==season&&receipt.Binding.Epoch==nativeEpoch&&receipt.Binding.OwnerToken==ownerToken,"closed commit source owner identity mismatch");
        ValidateState(state);var closure=RequiredClosure(state,receipt);
        Need(closure.Receipt.SourceFullSha256==sourceFullSha256,"closed commit source Full hash differs");
        Need(ReadClosed(state).Any(r=>r.Binding.Season==season&&Digest(r)==Digest(receipt)),"closed native confirmation has not been retained exactly");
        _=ValidateStored(receipt,closure.Receipt.FrozenPolicy,closure);
    }
}
