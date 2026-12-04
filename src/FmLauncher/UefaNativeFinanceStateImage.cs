using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;

namespace FmLauncher;

// Required pointer-free financial archive. Prices and returned-credit receipts
// are native base-currency integers, never invented GBP/ISO minor units.
// No IO/payment/RNG. World3 and the authenticated companion own identity.
internal sealed class UefaNativeFinanceStateImage
{
    internal const int ByteLength=1000540,YearLength=3324,YearLimit=301;
    internal sealed class Year
    {
        private readonly byte[] bytes;
        internal int Season {get;}
        internal uint Flags {get;}
        internal int Credits {get;}
        internal int Events=>1+System.Numerics.BitOperations.PopCount(Flags)+Credits;
        internal int[] TeamUids=>Enumerable.Range(0,108).Select(i=>I(bytes,12+i*16)).ToArray();
        internal byte[] Bytes=>bytes.ToArray();
        internal Year(byte[] source,int season,uint flags,int credits)
        {bytes=source.ToArray();Season=season;Flags=flags;Credits=credits;}
    }
    private readonly byte[] bytes;
    private readonly Year[] years;
    internal byte[] Bytes=>bytes.ToArray();
    internal Year[] Years=>years.ToArray();
    internal uint Events {get;}
    internal string Sha256=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    private UefaNativeFinanceStateImage(byte[] b,Year[] y,uint events){bytes=b;years=y;Events=events;}
    private static void Need([DoesNotReturnIf(false)] bool value,string reason)
    {if(!value)throw new InvalidDataException("UEFA financial archive: "+reason);}
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static bool Zero(byte[] b,int at,int n)=>b.AsSpan(at,n).IndexOfAnyExcept((byte)0)<0;
    private static bool Money(int n)=>n is >0 and <=1000000000;

    internal static UefaNativeFinanceStateImage Read(byte[] input)
    {
        Need(input is {Length:ByteLength},"exact length");
        byte[] b=input.ToArray();uint count=U(b,8),events=U(b,12);
        Need(U(b,0)==1&&U(b,4)==ByteLength&&count<=YearLimit,"ABI/bytes/year count");
        var years=new Year[count];uint calculated=0;
        for(int index=0;index<count;index++){
            byte[] y=b.AsSpan(16+index*YearLength,YearLength).ToArray();
            int season=I(y,0);uint flags=U(y,4);
            Need(season is >=1900 and <=2200&&flags<=15,"year/flags; no first-year direct exception");
            Need(index==0||season==years[index-1].Season+1,"archive season gap/order");
            int[] ids=Enumerable.Range(0,108).Select(i=>I(y,12+i*16)).ToArray();
            byte[] book=y.AsSpan(8,1732).ToArray();
            byte[]? facts=(flags&4)!=0?y.AsSpan(1740,600).ToArray():null;
            byte[]? clTv=(flags&4)!=0?y.AsSpan(2916,288).ToArray():null;
            int credits=UefaNativeFinanceImage.ValidateNative(book,facts,clTv,ids,season);
            void Plan(int flag,int offset,int[] field){
                if((flags&(uint)flag)==0){Need(Zero(y,offset,field.Length*8),"unfrozen quote bytes");return;}
                for(int i=0;i<field.Length;i++)Need(I(y,offset+i*8)==field[i]&&Money(I(y,offset+i*8+4)),"quote identity/amount");
            }
            Plan(1,2340,ids.Take(36).ToArray());Plan(2,2628,ids.Skip(36).Take(36).ToArray());
            Plan(4,2916,ids.Take(36).ToArray());
            if((flags&4)==0)Need(Zero(y,1740,600),"unfrozen modern CL facts");
            int[] elQuarter=Array.Empty<int>();
            if((flags&8)!=0){
                elQuarter=Enumerable.Range(0,8).Select(i=>I(y,3268+i*4)).ToArray();
                var semi=Enumerable.Range(0,4).Select(i=>I(y,3300+i*4)).ToArray();
                var final=Enumerable.Range(0,2).Select(i=>I(y,3316+i*4)).ToArray();
                Need(elQuarter.Distinct().Count()==8&&elQuarter.All(id=>ids.Skip(36).Take(36).Contains(id))
                    &&semi.Distinct().Count()==4&&semi.All(elQuarter.Contains)
                    &&final.Distinct().Count()==2&&final.All(semi.Contains),"EL quarter/semi/final subset");
                Plan(8,3204,elQuarter);
            }else Need(Zero(y,3204,120),"unfrozen EL TV prices/field");
            for(int i=0;i<72;i++){
                uint paid=U(book,8+i*16);int entryFlag=i<36?1:2,tvFlag=i<36?4:8;
                if((paid&1)!=0){
                    Need((flags&(uint)entryFlag)!=0,"entry receipt lacks frozen plan");
                    int at=(i<36?2340:2628)+(i%36)*8;
                    Need(I(book,12+i*16)==I(y,at+4),"entry receipt differs from frozen price");
                }
                if((paid&2)!=0){
                    Need((flags&(uint)tvFlag)!=0,"TV receipt lacks frozen plan");
                    int item=i<36?i:Array.IndexOf(elQuarter,ids[i]);
                    Need(item>=0,"EL TV recipient outside frozen eight");
                    Need(I(book,16+i*16)==I(y,(i<36?2916:3204)+item*8+4),"TV receipt differs from frozen price");
                }
            }
            Need(index+1==count||credits==116,"prior financial season is incomplete");
            years[index]=new(y,season,flags,credits);calculated=checked(calculated+(uint)years[index].Events);
        }
        Need(Zero(b,16+(int)count*YearLength,(YearLimit-(int)count)*YearLength),"nonzero unused archive tail");
        Need(events==calculated&&events<=YearLimit*121,"exact cumulative event count");
        return new(b,years,events);
    }

    // A restore/publication may append seasons, freeze plans and acknowledge
    // returned credits. It cannot erase a prior year or change an unpaid price.
    internal uint NewEventsSince(UefaNativeFinanceStateImage previous)
    {
        Need(previous is not null&&years.Length>=previous.years.Length,"history removal");
        for(int i=0;i<previous.years.Length;i++){
            Year old=previous.years[i],now=years[i];byte[] a=old.Bytes,b=now.Bytes;
            Need(old.Season==now.Season&&old.TeamUids.SequenceEqual(now.TeamUids),"season/participant rewrite");
            if(i+1<previous.years.Length){Need(a.SequenceEqual(b),"archived season changed");continue;}
            Need((old.Flags&now.Flags)==old.Flags,"frozen plan removed");
            foreach(var block in new[]{(1,2340,288),(2,2628,288),(4,1740,600),(4,2916,288),(8,3204,120)})
                if((old.Flags&(uint)block.Item1)!=0)
                    Need(a.AsSpan(block.Item2,block.Item3).SequenceEqual(b.AsSpan(block.Item2,block.Item3)),"frozen facts/price/field rewrite");
            for(int t=0;t<108;t++){
                int at=12+t*16;uint was=U(a,at+4),paid=U(b,at+4);
                Need((was&paid)==was,"returned credit removed");
                if((was&1)!=0)Need(I(a,at+8)==I(b,at+8),"paid entry amount rewrite");
                if((was&2)!=0)Need(I(a,at+12)==I(b,at+12),"paid TV amount rewrite");
            }
        }
        Need(Events>=previous.Events,"financial event count regressed");
        return Events-previous.Events;
    }
}
