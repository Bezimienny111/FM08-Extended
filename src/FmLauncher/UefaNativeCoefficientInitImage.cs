using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;

namespace FmLauncher;

// The original held snapshot owns allocation scores. Native C600B0 creates
// missing selected blocks afterwards; this receipt owns DRAW values only.
// No native call, process IO, constructor emulation or fictional floor here.
internal sealed class UefaNativeCoefficientInitImage
{
    internal const int ByteLength=49168,RowLength=48,MaximumClubs=1024;
    private readonly byte[] bytes;
    private readonly UefaQualifyingClubMetadata[] metadata;
    internal byte[] Bytes=>bytes.ToArray();
    internal UefaQualifyingClubMetadata[] ReadMetadata()=>metadata.Select(m=>m with{
        RecentSeasonMilli=m.RecentSeasonMilli.ToArray()}).ToArray();
    private UefaNativeCoefficientInitImage(byte[] b,UefaQualifyingClubMetadata[] rows){bytes=b;metadata=rows;}
    private static void Need([DoesNotReturnIf(false)] bool value,string reason)
    {if(!value)throw new InvalidDataException("UEFA native coefficient initialization: "+reason);}
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static int[] Cohort(UefaAnnualInputSnapshot original,int[] selected)
    {
        Need(original is not null&&selected is {Length:>0 and <=MaximumClubs}&&selected.Distinct().Count()==selected.Length,
            "original snapshot/selected count/collision");
        var eligible=original.Clubs.Where(c=>c.SeniorEligible&&c.AssociationNationUid is int nation
            &&original.Ranking.Any(r=>r.NationUid==nation)).Select(c=>c.TeamUid).ToHashSet();
        Need(selected.All(eligible.Contains),"selected UID is absent/ineligible in original held source");
        return selected.ToArray();
    }
    internal static byte[] Request(UefaAnnualInputSnapshot original,int season,int[] selected)
    {
        int[] ids=Cohort(original,selected);Need(season is >=1900 and <=2200,"request season");
        byte[] result=new byte[16+ids.Length*12];
        void Put(int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(result.AsSpan(at,4),value);
        Put(0,1);Put(4,result.Length);Put(8,season);Put(12,ids.Length);
        var clubs=original.Clubs.ToDictionary(c=>c.TeamUid);
        for(int i=0;i<ids.Length;i++){
            var club=clubs[ids[i]];Put(16+i*12,club.TeamUid);Put(20+i*12,club.AssociationNationUid!.Value);
            Put(24+i*12,club.Coefficient.Existing?0:1);
            Need(club.Coefficient.Existing||club.Coefficient.AllocationMuTenths==0,"missing original block has nonzero allocation score");
        }
        return result;
    }
    internal static UefaNativeCoefficientInitImage Read(byte[] input,UefaAnnualInputSnapshot original,int season,int[] selected)
    {
        int[] ids=Cohort(original,selected);
        Need(input is {Length:ByteLength},"exact receipt bytes");byte[] b=input.ToArray();
        Need(U(b,0)==1&&U(b,4)==ByteLength&&I(b,8)==season&&I(b,12)==ids.Length,"ABI/size/season/cohort");
        var clubs=original.Clubs.ToDictionary(c=>c.TeamUid);var rows=new UefaQualifyingClubMetadata[ids.Length];
        for(int i=0;i<ids.Length;i++){
            int at=16+i*RowLength,uid=I(b,at),nation=I(b,at+4),constructor=I(b,at+8),milli=I(b,at+16),count=I(b,at+20);
            uint flags=U(b,at+44);float points=BitConverter.Int32BitsToSingle(I(b,at+12));var old=clubs[ids[i]];
            Need(uid==ids[i]&&nation==old.AssociationNationUid&&constructor>0&&flags is 0 or 1 or 7,
                "UID/order/association/constructor/creation flags");
            // FLOAT points and cached INT milli are distinct native fields;
            // actual retained blocks include non-rounding mismatches. Never
            // recalculate either one to make an unsupported equality hold.
            Need(float.IsFinite(points)&&points>=0&&milli>=0&&count is >=0 and <=5,"native scalar/history bounds");
            var history=Enumerable.Range(0,5).Select(j=>I(b,at+24+j*4)).ToArray();
            Need(history.All(v=>v>=0)&&history.Skip(count).All(v=>v==0),"negative or nonzero unused native history");
            UefaNativeCoefficientInitialization? initialization=null;
            if(old.Coefficient.Existing){
                Need(flags==0&&old.Coefficient.NativeMilli==milli&&old.Coefficient.NativePoints is float prior
                    &&BitConverter.SingleToInt32Bits(prior)==BitConverter.SingleToInt32Bits(points)
                    &&old.Coefficient.RecentFirstMilli.SequenceEqual(history.Take(count)),"preexisting native coefficient changed during selected initialization");
            }else{
                Need((flags&1)!=0&&count==5&&old.Coefficient.AllocationMuTenths==0,
                    "new block lacks original-missing receipt or complete five-item native history");
                initialization=new(original.SnapshotSha256,constructor);
            }
            rows[i]=new(uid,nation,milli,history.Take(count).Select(v=>(long)v).ToArray()){
                NativeCoefficientPoints=points,Initialization=initialization};
        }
        Need(b.AsSpan(16+ids.Length*RowLength).IndexOfAnyExcept((byte)0)<0,"nonzero unused receipt rows");
        return new(b,rows);
    }
}
