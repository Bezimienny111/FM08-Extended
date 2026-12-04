using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;

namespace FmLauncher;

// Pointer-free command channel. This reader does not approve prices, attach
// facts, pay, activate native owners or release a native game-thread request.
internal sealed class UefaPrivateMoneyRequest
{
    private readonly byte[] header,source;
    private readonly UefaNativeFinance2Image.Award[] rows;
    private readonly byte[] scores;
    internal uint Generation {get;}
    internal uint NativeEpoch {get;}
    internal uint Events {get;}
    internal int Season {get;}
    internal uint WorldToken {get;}
    internal uint PackedDate {get;}
    internal uint CommandSerial {get;}
    internal int Phase {get;}
    internal int Kind {get;}
    internal int Cup {get;}
    internal int Count=>rows.Length;
    internal int Result {get;}
    internal uint FinancialEvents {get;}
    internal uint Credits {get;}
    internal string PolicySha256 {get;}
    internal string FactsSha256 {get;}
    internal string RetentionAckSha256 {get;}
    internal byte[] ReadCaptured()=>source.ToArray();
    internal UefaNativeFinance2Image.Award[] ReadQuotes()=>rows.ToArray();
    internal UefaNativeScoreArchiveImage ReadScores()
    {if(Phase!=4)throw new InvalidOperationException("No held score response");return UefaNativeScoreArchiveImage.Read(scores,Season);}
    internal bool Matches(byte[] current)=>current.AsSpan().SequenceEqual(header);
    internal bool MatchesCommand(byte[] current,int kind,int cup,int count)
    {
        var expected=header.ToArray();BinaryPrimitives.WriteInt32LittleEndian(expected.AsSpan(44,4),kind);
        BinaryPrimitives.WriteInt32LittleEndian(expected.AsSpan(48,4),cup);BinaryPrimitives.WriteInt32LittleEndian(expected.AsSpan(52,4),count);
        return current.AsSpan().SequenceEqual(expected);
    }
    internal UefaPrivateMoneyRequest(byte[] h,byte[] body)
    {
        header=h.ToArray();int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(h.AsSpan(at,4));
        uint U(int at)=>BinaryPrimitives.ReadUInt32LittleEndian(h.AsSpan(at,4));
        Generation=U(20);NativeEpoch=U(24);Events=U(28);Season=I(32);WorldToken=U(36);PackedDate=U(40);
        Phase=I(16);Kind=I(44);Cup=I(48);CommandSerial=U(72);Result=I(60);FinancialEvents=U(64);Credits=U(68);
        PolicySha256=Convert.ToHexString(body.AsSpan(0,32)).ToLowerInvariant();
        FactsSha256=Convert.ToHexString(body.AsSpan(32,32)).ToLowerInvariant();
        RetentionAckSha256=Convert.ToHexString(body.AsSpan(64,32)).ToLowerInvariant();
        source=body.AsSpan(UefaPrivateMoneyTransport.SourceOffset-80,UefaNativeFullImage.ByteLength).ToArray();
        var full=UefaNativeFullImage.Header(source);
        Need(full.Epoch==NativeEpoch&&full.Watermark==Events&&full.Season==Season,"source full identity differs");
        int count=I(52);rows=new UefaNativeFinance2Image.Award[count];
        for(int i=0;i<count;i++){
            int at=UefaPrivateMoneyTransport.RowsOffset-80+i*32;
            int V(int n)=>BinaryPrimitives.ReadInt32LittleEndian(body.AsSpan(at+n,4));
            rows[i]=new(V(0),V(4),V(8),V(12),V(16),V(20),V(24),V(28));
        }
        Need(body.AsSpan(UefaPrivateMoneyTransport.RowsOffset-80+count*32,(512-count)*32).IndexOfAnyExcept((byte)0)<0,
            "nonzero unused quote rows");
        scores=body.AsSpan(UefaPrivateMoneyTransport.ScoresOffset-80,UefaNativeScoreArchiveImage.ByteLength).ToArray();
        Need(PolicySha256.Any(c=>c!='0'),"nonzero approved policy required");
        if(Phase==1)Need(count==0&&Kind==0&&Cup==0&&FactsSha256.All(c=>c=='0')&&RetentionAckSha256.All(c=>c=='0'),
            "fresh command must not retain a previous quote or acknowledgement");
        if(Phase==2){
            Need(count>0&&FactsSha256.Any(c=>c!='0')&&RetentionAckSha256.All(c=>c=='0'),"new converted response shape");
            Need((Kind==4&&Cup==-1||Kind is >=1 and <=3&&Cup is >=0 and <3)
                &&rows.All(r=>r.TeamUid>0&&r.Kind==Kind&&r.Paid==0&&r.CompetitionUid is 1301394 or 1301396 or 99000001
                    &&(r.Reason==2?r.Euro==0&&r.NativeBase==0:r.Reason==1&&r.Euro is >0 and <=1000000000&&r.NativeBase is >0 and <=1000000000)),
                "malformed converted rows");
        }
        if(Phase==4){Need(count==0,"scores cannot mix with pending quotes");_=ReadScores();}
    }
    private static void Need([DoesNotReturnIf(false)] bool value,string why)
    {if(!value)throw new InvalidDataException("UEFA held money request: "+why);}
}
internal static class UefaPrivateMoneyTransport
{
    internal const int HeaderSize=80,SourceOffset=176,RowsOffset=64548,ScoresOffset=80932,Size=131348;
    internal const int Decision=56;
    internal static UefaPrivateMoneyRequest Read(Func<uint,int,byte[]> read,uint address)
    {
        byte[] h=read(address,HeaderSize);
        if(h.Length!=HeaderSize)throw new InvalidDataException("Truncated money header");
        uint U(int at)=>BinaryPrimitives.ReadUInt32LittleEndian(h.AsSpan(at,4));
        int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(h.AsSpan(at,4));
        if(U(0)!=1||U(4)!=Size||U(8)!=1||U(12)!=1||I(16) is <1 or >4||U(20)==0||U(24)==0
            ||I(32) is <1900 or >2200||U(36)==0||I(52) is <0 or >512||I(56)!=0||U(72)==0||U(76)!=0)
            throw new InvalidDataException("No stable held modern money request");
        byte[] body=read(checked(address+HeaderSize),Size-HeaderSize);
        if(body.Length!=Size-HeaderSize||!h.AsSpan().SequenceEqual(read(address,HeaderSize)))
            throw new InvalidDataException("Money request changed during read");
        return new(h,body);
    }
}
