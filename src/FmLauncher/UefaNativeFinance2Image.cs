using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;

namespace FmLauncher;

// Exact decoder of compiled Finance2 C bytes. No IO/FX/credit/RNG. Standalone
// structural validity is NOT career authentication, sporting eligibility, proof
// of conversion, or continuity. The future World4/companion owner supplies these.
// Legacy FinanceStateImage ABI1 is deliberately unchanged.
internal sealed class UefaNativeFinance2Image
{
    internal const int ByteLength=8163136,YearLength=27120,YearLimit=301,InitialLimit=512;
    internal const int RowLength=32,RowsOffset=368,RowLimit=836;
    internal readonly record struct Award(int TeamUid,int CompetitionUid,int Stage,int Kind,
        int Reason,int Euro,int NativeBase,int Paid);
    internal sealed class Year
    {
        private readonly byte[] source;
        internal int Offset {get;}
        internal int Season {get;}
        internal int InitialCount {get;}
        internal uint FrozenGroups {get;}
        internal uint Events {get;}
        internal int Credits {get;}
        internal bool Complete {get;}
        internal string PolicySha256=>Convert.ToHexString(source.AsSpan(Offset+16,32)).ToLowerInvariant();
        internal string FactSha256(int group)
        {Need(group is >=0 and <10,"fact group index");return Convert.ToHexString(source.AsSpan(Offset+48+group*32,32)).ToLowerInvariant();}
        internal int[] InitialUids=>Enumerable.Range(0,InitialCount).Select(i=>AwardAt(i).TeamUid).ToArray();
        internal int[] PhaseUids=>Enumerable.Range(512,108).Select(i=>AwardAt(i).TeamUid).ToArray();
        internal Year(byte[] b,int at,int season,int count,uint frozen,uint events,int credits,bool complete)
        {source=b;Offset=at;Season=season;InitialCount=count;FrozenGroups=frozen;Events=events;Credits=credits;Complete=complete;}
        internal Award AwardAt(int index)
        {
            Need(index is >=0 and <RowLimit,"award index");int p=Offset+RowsOffset+index*RowLength;
            return new(I(source,p),I(source,p+4),I(source,p+8),I(source,p+12),
                I(source,p+16),I(source,p+20),I(source,p+24),I(source,p+28));
        }
    }
    private readonly byte[] bytes;
    private readonly Year[] years;
    internal byte[] Bytes=>bytes.ToArray();
    internal Year[] Years=>years.ToArray();
    internal uint Events {get;}
    internal string Sha256 {get;}
    private UefaNativeFinance2Image(byte[] b,Year[] y,uint events)
    {bytes=b;years=y;Events=events;Sha256=Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();}
    private static void Need([DoesNotReturnIf(false)] bool ok,string message)
    {if(!ok)throw new InvalidDataException("UEFA modern financial archive: "+message);}
    private static int I(byte[] b,int p)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(p,4));
    private static uint U(byte[] b,int p)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(p,4));
    private static bool Zero(byte[] b,int p,int n)=>b.AsSpan(p,n).IndexOfAnyExcept((byte)0)<0;
    private static int CupUid(int cup)=>cup switch{0=>1301394,1=>1301396,2=>99000001,_=>0};
    private static (int First,int Count) Group(int group,int initial)=>group==0?(0,initial):(512+(group-1)*36,36);
    private static bool Ready(Award row)
    {
        int cup=row.CompetitionUid==1301394?0:row.CompetitionUid==1301396?1:row.CompetitionUid==99000001?2:-1;
        if(cup<0||row.Paid is <0 or >1)return false;
        if(row.Kind==4){
            if(row.Stage!=0&&(row.Stage<6||row.Stage>(cup==1?10:12)))return false;
            if(row.Reason==2)return row.Euro==0&&row.NativeBase==0&&row.Paid==0;
        }else if(row.Stage!=0)return false;
        return row.Reason==1&&row.Euro is >0 and <=1000000000&&row.NativeBase is >0 and <=1000000000;
    }
    internal static UefaNativeFinance2Image Read(byte[] input)
    {
        Need(input is {Length:ByteLength},"exact ABI2 byte length");byte[] b=input.ToArray();
        uint count=U(b,8);Need(U(b,0)==2&&U(b,4)==ByteLength&&count<=YearLimit,"ABI/size/year count");
        var years=new Year[count];uint total=0;
        for(int index=0;index<count;index++){
            int at=16+index*YearLength,season=I(b,at);uint flags=U(b,at+4),initial=U(b,at+12);
            Need(season is >=1900 and <=2200&&initial is >=108 and <=InitialLimit&&flags<=1023
                &&!Zero(b,at+16,32),"year/header/policy");
            Need(index==0||season==years[index-1].Season+1,"consecutive financial years");
            int n=(int)initial;uint events=1;int credits=0;bool complete=flags==1023;
            var year=new Year(b,at,season,n,flags,U(b,at+8),0,false);
            int[] initialIds=year.InitialUids,phase=year.PhaseUids;
            Need(initialIds.All(uid=>uid>0)&&initialIds.Zip(initialIds.Skip(1),(a,c)=>a<c).All(x=>x),"sorted initial identities");
            Need(Zero(b,at+RowsOffset+n*RowLength,(512-n)*RowLength),"nonzero unused initial slots");
            Need(phase.Distinct().Count()==108&&phase.All(initialIds.Contains),"canonical108 subset");
            for(int i=0;i<n;i++)Need(year.AwardAt(i).Kind==4,"qualification award kind");
            for(int i=0;i<324;i++){
                Award row=year.AwardAt(512+i);
                Need(row.TeamUid==phase[i%108]&&row.Kind==1+i/108&&row.CompetitionUid==CupUid((i%108)/36)&&row.Stage==0,
                    "entry/TV/rank canonical cohort");
            }
            for(int group=0;group<10;group++){
                var range=Group(group,n);int hash=at+48+group*32;
                bool frozen=(flags&(1u<<group))!=0;
                Need(frozen?!Zero(b,hash,32):Zero(b,hash,32),"frozen group fact hash");
                if(frozen)events++;
                for(int i=range.First;i<range.First+range.Count;i++){
                    Award row=year.AwardAt(i);
                    if(frozen){
                        Need(Ready(row),"frozen logical context/price/receipt");
                        credits+=row.Paid;events+=(uint)row.Paid;
                        if(row.Reason==1&&row.Paid==0)complete=false;
                    }else Need(row.Reason==0&&row.Euro==0&&row.NativeBase==0&&row.Paid==0
                        &&(group!=0||row.CompetitionUid==0&&row.Stage==0),"unfrozen monetary bytes");
                }
            }
            Need(events==U(b,at+8),"exact year events");
            Need(index+1==count||complete,"unfinished previous financial season");
            years[index]=new(b,at,season,n,flags,events,credits,complete);total=checked(total+events);
        }
        Need(Zero(b,16+(int)count*YearLength,(YearLimit-(int)count)*YearLength),"nonzero unused archive tail");
        Need(total==U(b,12),"exact total events");return new(b,years,total);
    }
    // Publication in ONE live world/epoch only. A separately authenticated save
    // load may restore an older archive; it does not use this forward transition.
    internal uint NewEventsSince(UefaNativeFinance2Image previous)
    {
        Need(previous is not null&&years.Length>=previous.years.Length&&Events>=previous.Events,"archive/event removal");
        for(int i=0;i<previous.years.Length;i++){
            Year old=previous.years[i],now=years[i];
            if(i+1<previous.years.Length){
                Need(previous.bytes.AsSpan(old.Offset,YearLength).SequenceEqual(bytes.AsSpan(now.Offset,YearLength)),"archived year changed");
                continue;
            }
            Need(old.Season==now.Season&&old.InitialCount==now.InitialCount&&old.PolicySha256==now.PolicySha256
                &&(old.FrozenGroups&now.FrozenGroups)==old.FrozenGroups,"year/policy/frozen groups changed");
            for(int row=0;row<RowLimit;row++){
                Award a=old.AwardAt(row),b=now.AwardAt(row);
                Need(a.TeamUid==b.TeamUid&&a.Kind==b.Kind,"participant or award kind changed");
            }
            for(int group=0;group<10;group++)if((old.FrozenGroups&(1u<<group))!=0){
                Need(previous.bytes.AsSpan(old.Offset+48+group*32,32).SequenceEqual(bytes.AsSpan(now.Offset+48+group*32,32)),"frozen input hash changed");
                var range=Group(group,old.InitialCount);
                for(int row=range.First;row<range.First+range.Count;row++){
                    Award a=old.AwardAt(row),b=now.AwardAt(row);
                    Need(a.Paid==0||b.Paid==1,"returned credit removed");
                    Need((a with{Paid=0})==(b with{Paid=0}),"frozen context or original/native price changed");
                }
            }
        }
        return Events-previous.Events;
    }
}
