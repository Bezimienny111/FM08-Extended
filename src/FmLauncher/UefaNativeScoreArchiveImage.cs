using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;

namespace FmLauncher;

// Exact read-only archive packet. The annual owner separately authenticates
// the held world/Full/epoch before and after transport. Season accounting must
// ALSO compare complete expected fields/order with the frozen native graph.
internal sealed class UefaNativeScoreArchiveImage
{
    internal const int ByteLength=50416,MaximumRecords=1800,RecordLength=28;
    internal sealed record Row(int CompetitionUid,int Season,int Stage,int HomeUid,int AwayUid,
        uint NativeDate,int HomeGoals,int AwayGoals);
    private readonly byte[] bytes;
    private readonly Row[] rows;
    internal byte[] Bytes=>bytes.ToArray();
    internal Row[] Rows=>rows.ToArray();
    internal int Season {get;}
    internal string Sha256=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    private UefaNativeScoreArchiveImage(byte[] source,int season,Row[] records){bytes=source;Season=season;rows=records;}
    private static void Need(bool yes,string reason){if(!yes)throw new InvalidDataException("UEFA native score archive: "+reason);}
    internal static UefaNativeScoreArchiveImage Read(byte[] source,int season)
    {
        Need(source is {Length:ByteLength}&&season is >=1900 and <2200,"exact packet bytes/season required");
        byte[] b=source!.ToArray();
        int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
        Need(I(0)==1&&I(4)==ByteLength&&I(8)==season,"archive ABI/size/season mismatch");
        int count=I(12);Need(count is >=1 and <=MaximumRecords,"archive count outside capacity");
        var result=new Row[count];var keys=new HashSet<(int,int,int,int)>();
        for(int i=0;i<count;i++){
            int at=16+i*RecordLength,cup=I(at),year=I(at+4),stage=I(at+8),home=I(at+12),away=I(at+16);
            uint date=unchecked((uint)I(at+20)),goals=unchecked((uint)I(at+24));
            Need(cup is 1301394 or 1301396 or 99000001&&year==season&&stage is >=0 and <=126
                &&home>0&&away>0&&home!=away,"invalid cup/season/stage/teams");
            Need((goals&0xFFFF0000u)==0&&(goals&255)<=127&&((goals>>8)&255)<=127,"invalid native signed-goal bytes/reserved bits");
            int dateYear=(int)(date>>16),day=(int)(date&65535);
            Need((dateYear==season||dateYear==season+1)&&day<(DateTime.IsLeapYear(dateYear)?366:365),"invalid archive date/year/day");
            DateOnly played=new DateOnly(dateYear,1,1).AddDays(day);
            Need(dateYear==season?played.Month>=7:played.Month<7,"fixture outside the actual July-June sporting season");
            Need(keys.Add((cup,stage,home,away)),"duplicate oriented native fixture");
            result[i]=new(cup,year,stage,home,away,date,(int)(goals&255),(int)((goals>>8)&255));
        }
        Need(b.AsSpan(16+count*RecordLength).IndexOfAnyExcept((byte)0)<0,"nonzero unused archive tail");
        return new(b,season,result);
    }
}
