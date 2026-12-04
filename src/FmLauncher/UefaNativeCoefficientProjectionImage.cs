using System;
using System.Buffers.Binary;
using System.Collections.Immutable;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;

namespace FmLauncher;

// Pure pointer-free projection request/receipt. No native access or apply.
// Actual owner validates unchanged held control/source before and after use.
internal static class UefaNativeCoefficientProjectionImage
{
    internal const int ByteLength=692528,HeaderBytes=48,ClubBytes=84,NationBytes=68,
        MaximumClubs=8192,MaximumNations=64,NationsOffset=688176,ReceiptBytes=40;
    internal const string TargetMath="MODERN_POLICY_F32_EACH_DOUBLE_0_001_STEP_AND_20PCT_FLOOR_NOT_GENERAL_X87_EQUIVALENCE";
    internal enum Mode { InitialCache20=1,ClosureExact=2 }
    internal sealed record Identity(int Season,uint Epoch,uint OwnerToken,uint AnnualGeneration,uint CommandSerial,ulong OperationId);
    internal sealed record ClubValue(uint FloatBits,int NativeInt,ImmutableArray<byte> Current,ImmutableArray<int> RecentMilli);
    internal sealed record Club(int TeamUid,int ClubUid,int AssociationUid,int RawNationUid,int Head,ClubValue Before,ClubValue After);
    internal sealed record NationValue(ImmutableArray<uint> HistoryBits,uint CurrentBits,uint PreviousBits);
    internal sealed record Nation(int Uid,NationValue Before,NationValue After);
    internal sealed class Request
    {
        private readonly byte[] bytes;
        internal Mode ProjectionMode {get;}
        internal Identity Binding {get;}
        internal string SourceSnapshotSha256 {get;}
        internal string? ClosureSha256 {get;}
        internal string Sha256 {get;}
        internal ImmutableArray<Club> Clubs {get;}
        internal ImmutableArray<Nation> Nations {get;}
        internal byte[] CopyEncoded()=>bytes.ToArray();
        internal byte[] CompactBytes {
            get {
                var compact=new byte[HeaderBytes+Clubs.Length*ClubBytes+Nations.Length*NationBytes];
                bytes.AsSpan(0,HeaderBytes+Clubs.Length*ClubBytes).CopyTo(compact);
                bytes.AsSpan(NationsOffset,Nations.Length*NationBytes).CopyTo(compact.AsSpan(HeaderBytes+Clubs.Length*ClubBytes));return compact;
            }
        }
        internal Request(Mode mode,Identity identity,string snapshot,string? closure,ImmutableArray<Club> clubs,ImmutableArray<Nation> nations)
        {
            ProjectionMode=mode;Binding=identity;SourceSnapshotSha256=snapshot;ClosureSha256=closure;Clubs=clubs;Nations=nations;
            bytes=Encode(mode,identity,clubs,nations);Sha256=Hash(bytes);
        }
    }
    internal sealed record Receipt(Mode ProjectionMode,Identity Binding,int ClubCount,int NationCount,
        string SourceSnapshotSha256,string? ClosureSha256,string FullRequestSha256,string NativeReceiptSha256,
        ImmutableArray<byte> CompactRequest,ImmutableArray<byte> NativeReceipt,string TargetMathPolicy);
    private static void Need([DoesNotReturnIf(false)] bool okay,string why)
    {if(!okay)throw new InvalidDataException("UEFA coefficient projection: "+why);}
    private static uint Bits(float f)=>unchecked((uint)BitConverter.SingleToInt32Bits(f));
    private static float Float(uint b)=>BitConverter.Int32BitsToSingle(unchecked((int)b));
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static string Digest<T>(T value)=>Hash(JsonSerializer.SerializeToUtf8Bytes(value));
    private static bool Pin(string? text)=>text is {Length:64}&&text.All(Uri.IsHexDigit);
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static void W(byte[] b,int at,int v)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),v);
    private static void W(byte[] b,int at,uint v)=>BinaryPrimitives.WriteUInt32LittleEndian(b.AsSpan(at,4),v);
    private static bool IsUnassignedEmptyBlock(UefaAnnualInputSnapshot.Club club)
    {
        var block=club.Coefficient;
        return club.HasNoNativeAssociationOrDivision
            &&block.NativePoints==0&&block.NativeMilli==0
            &&block.OldestFirstMilli.IsEmpty&&block.RecentFirstMilli.IsEmpty
            &&block.NativeCurrentBytes.Length==2&&block.NativeCurrentBytes.All(value=>value==0);
    }
    private static ImmutableArray<UefaAnnualInputSnapshot.Club> Cohort(UefaAnnualInputSnapshot snapshot)
    {
        Need(snapshot.NativeHistoryVectorsVerified&&snapshot.Ranking.Length==53,"verified53 native six-float histories required");
        var nations=snapshot.Ranking.Select(n=>n.NationUid).ToHashSet();
        Need(snapshot.Clubs.Where(c=>c.SeniorEligible&&c.Coefficient.Existing)
            .All(c=>c.RawNationUid is >0&&c.AssociationNationUid is >0||IsUnassignedEmptyBlock(c)),
            "existing senior coefficient block has missing actual raw/association nation; do not silently drop it from the complete cohort");
        var clubs=snapshot.Clubs.Where(c=>c.SeniorEligible&&c.AssociationNationUid is int n&&nations.Contains(n)&&c.Coefficient.Existing).OrderBy(c=>c.TeamUid).ToImmutableArray();
        Need(clubs.Length is >0 and <=MaximumClubs&&clubs.Select(c=>c.ClubUid).Distinct().Count()==clubs.Length,"complete existing-block cohort outside bound/duplicate club owner");
        foreach(var c in clubs){
            Need(c.TeamUid>0&&c.ClubUid>0&&c.RawNationUid is >0&&nations.Contains(c.RawNationUid.Value)
                &&c.AssociationNationUid==(c.ClubUid==0x5747C2?778:c.RawNationUid),"actual raw nation / eligible association / first-owner identity missing");
            var v=c.Coefficient;Need(v.NativePoints is float f&&float.IsFinite(f)&&f>=0&&v.NativeMilli is >=0&&v.RingHead is >=0 and <=4
                &&v.OldestFirstMilli.Length==5&&v.RecentFirstMilli.SequenceEqual(v.OldestFirstMilli.Reverse())&&v.NativeCurrentBytes.Length==2,"actual complete five-entry coefficient/current bytes unavailable");
        }
        return clubs;
    }
    private static ClubValue Before(UefaAnnualInputSnapshot.Club c)=>new(Bits(c.Coefficient.NativePoints!.Value),c.Coefficient.NativeMilli!.Value,
        c.Coefficient.NativeCurrentBytes,c.Coefficient.RecentFirstMilli);
    private static NationValue Before(UefaAnnualInputSnapshot.Association n)=>new(n.History.Select(Bits).ToImmutableArray(),Bits(n.NativePoints),Bits(n.PreviousRankingPoints));
    private static Club ClubRow(UefaAnnualInputSnapshot.Club c,ClubValue after)=>new(c.TeamUid,c.ClubUid,c.AssociationNationUid!.Value,c.RawNationUid!.Value,c.Coefficient.RingHead!.Value,Before(c),after);

    internal static Request EncodeInitial(UefaAnnualInputSnapshot snapshot,UefaCoefficientPolicy policy,Identity identity)
    {
        _=snapshot.ReadInitialAllocationHistoryEps(identity.Season);
        return EncodeCache(snapshot,policy,identity);
    }
    // A matched save can retain completed old phases while the NEXT year's
    // qualifiers run after the native June15 rollover. Cache reconstruction
    // does not allocate EPS places or change any history. Keep the wire season
    // bound to the authenticated Full required by the native load owner.
    internal static Request EncodeMatchedLoad(UefaAnnualInputSnapshot snapshot,UefaCoefficientPolicy policy,
        UefaNativeFullImage full,UefaDomainState state,Identity identity)
    {
        Need(identity.Season==full.Season&&identity.Epoch==full.Epoch,"matched cache identity differs from loaded Full");
        Need(snapshot.NativeNextCoefficientRollover is not null,"matched cache requires a native history deadline");
        int cacheSeason=snapshot.NativeNextCoefficientRollover!.Value.Year-1;
        if(cacheSeason==full.Season)return EncodeInitial(snapshot,policy,identity);
        Need(cacheSeason==full.Season+1&&full.AnnualFlags is 0 or 2
            &&full.Annual is not null&&full.Annual.State.Season==cacheSeason
            &&full.Phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23),
            "later cache window requires next qualifiers and all previous finals");
        _=snapshot.ReadInitialHistoryEps(cacheSeason); // actual dated native histories, no substitution
        _=UefaCoefficientSeasonAccounting.ValidateClosure(state,policy,full.Season);
        UefaCoefficientProjectionReceipts.ValidateState(state);
        Need(state.Accounting.Extra is not null
            &&state.Accounting.Extra.TryGetValue(UefaCoefficientProjectionReceipts.ClosedKey,out var stored)
            &&stored.Deserialize<UefaNativeCoefficientProjectionImage.Receipt[]>() is { } receipts
            &&receipts.Count(r=>r.Binding.Season==full.Season)==1,
            "later cache window lacks the exact retained native closure confirmation");
        return EncodeCache(snapshot,policy,identity);
    }
    private static Request EncodeCache(UefaAnnualInputSnapshot snapshot,UefaCoefficientPolicy policy,Identity identity)
    {
        _=policy.ExportFrozen();var cohort=Cohort(snapshot);
        var nations=snapshot.Ranking.Select(n=>{
            // Initial cache uses the first five. The fresh2007 sixth slot is
            // explicitly preloaded, while ordinary careers use a current slot.
            // Neither form permits copying FM07's last-five-of-six literally.
            float sum=policy.SumNationHistory(n.History.Take(5),policy.RankingSumYears);var before=Before(n);
            return new Nation(n.NationUid,before,new(before.HistoryBits,Bits(sum),Bits(sum)));
        }).ToImmutableArray();var country=nations.ToDictionary(n=>n.Uid);
        var clubs=cohort.Select(c=>{
            float sum=SumClub(c.Coefficient.OldestFirstMilli);
            var target=policy.ApplyClubFloor(sum,Float(country[c.AssociationNationUid!.Value].After.CurrentBits));var before=Before(c);
            return ClubRow(c,new(Bits(target.Points),target.StoredMilli,before.Current,before.RecentMilli));
        }).ToImmutableArray();
        return new(Mode.InitialCache20,identity,snapshot.SnapshotSha256,null,clubs,nations);
    }
    internal static Request EncodeClosure(UefaAnnualInputSnapshot snapshot,UefaDomainState closedState,
        UefaCoefficientSeasonAccounting.Envelope envelope,Identity identity)
    {
        Need(envelope is not null&&envelope.Receipt is not null,"validated closure required");var r=envelope.Receipt;
        var policy=UefaCoefficientPolicy.FromFrozen(r.FrozenPolicy);
        var validated=UefaCoefficientSeasonAccounting.ValidateClosure(closedState,policy,identity.Season,r.SourceFullSha256,r.ArchiveSha256);
        Need(validated.Sha256==envelope.Sha256&&Digest(validated)==Digest(envelope)&&r.Season==identity.Season&&r.Before.Season==identity.Season
            &&r.Before.SnapshotSha256==snapshot.SnapshotSha256&&r.Before.PackedDate==snapshot.PackedDate,"closure differs from validated state / fresh source snapshot");
        var cohort=Cohort(snapshot);
        Need(r.Clubs.Length==cohort.Length&&r.Clubs.Select(c=>c.TeamUid).ToHashSet().SetEquals(cohort.Select(c=>c.TeamUid))
            &&r.Nations.Length==53&&r.Nations.Select(n=>n.NationUid).ToHashSet().SetEquals(snapshot.Ranking.Select(n=>n.NationUid)),"closure omits/adds a current existing block or country");
        var countries=r.Nations.ToDictionary(n=>n.NationUid);var oldCountries=r.Before.Nations.ToDictionary(n=>n.NationUid);
        var nations=snapshot.Ranking.Select(n=>{
            var target=countries[n.NationUid];var old=oldCountries[n.NationUid];var before=Before(n);
            Need(before.CurrentBits==target.BeforeRankingBits&&before.PreviousBits==target.BeforePreviousRankingBits
                &&before.CurrentBits==old.RankingBits&&before.PreviousBits==old.PreviousRankingBits
                &&before.HistoryBits.SequenceEqual(target.BeforeHistorySix.Select(Bits))&&before.HistoryBits.SequenceEqual(old.HistorySix.Select(Bits)),"closure nation beforeimage differs from actual native snapshot");
            return new Nation(n.NationUid,before,new(target.TargetHistorySix.Select(Bits).ToImmutableArray(),target.TargetRankingBits,target.BeforeRankingBits));
        }).ToImmutableArray();var targetClubs=r.Clubs.ToDictionary(c=>c.TeamUid);var oldClubs=r.Before.ExistingClubs.ToDictionary(c=>c.TeamUid);
        var clubs=cohort.Select(c=>{
            var t=targetClubs[c.TeamUid];var old=oldClubs[c.TeamUid];var before=Before(c);
            Need(t.NationUid==c.AssociationNationUid&&old.NationUid==c.AssociationNationUid&&t.BeforePointsBits==before.FloatBits
                &&t.BeforeStoredMilli==before.NativeInt&&old.PointsBits==before.FloatBits&&old.StoredMilli==before.NativeInt
                &&t.BeforeHistory.SequenceEqual(c.Coefficient.OldestFirstMilli)&&old.OldestFirstMilli.SequenceEqual(c.Coefficient.OldestFirstMilli),"closure club beforeimage differs from actual native snapshot");
            // Native wire is RECENT first. Both before and target use that
            // order; closure's logical OLDEST target must be reversed here.
            return ClubRow(c,new(t.TargetPointsBits,t.TargetStoredMilli,ImmutableArray.Create((byte)0,(byte)0),t.TargetHistory.Reverse().ToImmutableArray()));
        }).ToImmutableArray();
        return new(Mode.ClosureExact,identity,snapshot.SnapshotSha256,envelope.Sha256,clubs,nations);
    }
    private static float SumClub(ImmutableArray<int> oldest)
    {
        float sum=0;foreach(int milli in oldest){double scaled=(double)milli*0.001;sum=(float)((double)sum+scaled);}
        Need(float.IsFinite(sum)&&sum>=0,"club sum overflow");return sum;
    }
    private static byte[] Encode(Mode mode,Identity id,ImmutableArray<Club> clubs,ImmutableArray<Nation> nations)
    {
        Need(mode is Mode.InitialCache20 or Mode.ClosureExact&&id is not null&&id.Season is >=1900 and <2200&&id.Epoch>0&&id.OwnerToken>0
            &&id.AnnualGeneration>0&&id.CommandSerial>0&&id.OperationId>0&&clubs.Length is >0 and <=MaximumClubs&&nations.Length==53,"projection mode / owner identity / capacity invalid");
        var countryIds=nations.Select(n=>n.Uid).ToHashSet();
        Need(countryIds.Count==53&&countryIds.All(n=>n>0)&&clubs.Select(c=>c.TeamUid).Distinct().Count()==clubs.Length
            &&clubs.Select(c=>c.ClubUid).Distinct().Count()==clubs.Length&&clubs.All(c=>c.TeamUid>0&&c.ClubUid>0&&c.Head is >=0 and <=4
                &&countryIds.Contains(c.RawNationUid)&&countryIds.Contains(c.AssociationUid)&&c.AssociationUid==(c.ClubUid==0x5747C2?778:c.RawNationUid)),"invalid/duplicate native identity cohort");
        if(mode==Mode.InitialCache20)Need(clubs.All(c=>c.Before.Current.SequenceEqual(c.After.Current)&&c.Before.RecentMilli.SequenceEqual(c.After.RecentMilli))
            &&nations.All(n=>n.Before.HistoryBits.SequenceEqual(n.After.HistoryBits)&&n.After.CurrentBits==n.After.PreviousBits),"initial projection changes history/counters or mismatches EUR caches");
        var b=new byte[ByteLength];W(b,0,1);W(b,4,ByteLength);W(b,8,(int)mode);W(b,12,id.Season);W(b,16,id.Epoch);W(b,20,id.OwnerToken);
        W(b,24,unchecked((uint)id.OperationId));W(b,28,(uint)(id.OperationId>>32));W(b,32,id.AnnualGeneration);W(b,36,id.CommandSerial);W(b,40,clubs.Length);W(b,44,nations.Length);
        for(int i=0;i<clubs.Length;i++){
            int at=HeaderBytes+i*ClubBytes;var c=clubs[i];W(b,at,c.TeamUid);W(b,at+4,c.ClubUid);W(b,at+8,c.AssociationUid);W(b,at+12,c.RawNationUid);W(b,at+16,c.Head);
            WriteClub(b,at+20,c.Before);WriteClub(b,at+52,c.After);
        }
        for(int i=0;i<nations.Length;i++){
            int at=NationsOffset+i*NationBytes;var n=nations[i];W(b,at,n.Uid);WriteNation(b,at+4,n.Before);WriteNation(b,at+36,n.After);
        }
        return b;
    }
    private static void WriteClub(byte[] b,int at,ClubValue value)
    {
        Need(float.IsFinite(Float(value.FloatBits))&&Float(value.FloatBits)>=0&&value.NativeInt>=0&&value.Current.Length==2
            &&value.RecentMilli.Length==5&&value.RecentMilli.All(n=>n>=0),"invalid club target value");
        W(b,at,value.FloatBits);W(b,at+4,value.NativeInt);b[at+8]=value.Current[0];b[at+9]=value.Current[1];
        for(int i=0;i<5;i++)W(b,at+12+i*4,value.RecentMilli[i]);
    }
    private static void WriteNation(byte[] b,int at,NationValue value)
    {
        Need(value.HistoryBits.Length==6&&value.HistoryBits.Append(value.CurrentBits).Append(value.PreviousBits).All(n=>float.IsFinite(Float(n))&&Float(n)>=0),"invalid nation target value");
        for(int i=0;i<6;i++)W(b,at+i*4,value.HistoryBits[i]);W(b,at+24,value.CurrentBits);W(b,at+28,value.PreviousBits);
    }
    internal static byte[] ExpandCompact(byte[] compact,string expectedFullSha256)
    {
        Need(compact is {Length:>=HeaderBytes}&&Pin(expectedFullSha256)&&I(compact,0)==1&&I(compact,4)==ByteLength
            &&I(compact,8) is 1 or 2&&I(compact,40) is >0 and <=MaximumClubs&&I(compact,44)==53,"invalid compact request header/bounds");
        int clubBytes=I(compact,40)*ClubBytes,nationBytes=I(compact,44)*NationBytes;
        Need(compact.Length==HeaderBytes+clubBytes+nationBytes,"compact request length mismatch");var full=new byte[ByteLength];
        compact.AsSpan(0,HeaderBytes+clubBytes).CopyTo(full);compact.AsSpan(HeaderBytes+clubBytes,nationBytes).CopyTo(full.AsSpan(NationsOffset));
        Need(Hash(full)==expectedFullSha256,"expanded whole request hash mismatch");return full;
    }
    internal static Receipt ReadReceipt(Request request,byte[] nativeReceipt)
    {
        Need(request is not null&&nativeReceipt is {Length:ReceiptBytes},"exact native40 receipt required");var id=request.Binding;
        Need(U(nativeReceipt,0)==1&&I(nativeReceipt,4)==ReceiptBytes&&I(nativeReceipt,8)==(int)request.ProjectionMode&&U(nativeReceipt,12)==id.Epoch
            &&U(nativeReceipt,16)==id.OwnerToken&&U(nativeReceipt,20)==unchecked((uint)id.OperationId)&&U(nativeReceipt,24)==(uint)(id.OperationId>>32)
            &&I(nativeReceipt,28)==id.Season&&I(nativeReceipt,32)==request.Clubs.Length&&I(nativeReceipt,36)==request.Nations.Length,"foreign mode/world/operation/season/cohort receipt");
        return new(request.ProjectionMode,id,request.Clubs.Length,request.Nations.Length,request.SourceSnapshotSha256,request.ClosureSha256,
            request.Sha256,Hash(nativeReceipt),request.CompactBytes.ToImmutableArray(),nativeReceipt.ToImmutableArray(),TargetMath);
    }
}
