using System;
using System.IO;
using System.Linq;

namespace FmLauncher;

internal sealed record UefaCapturedNativeState(uint Serial,uint Abi,byte[] Bytes,uint Epoch,ulong Watermark,byte[]? Calendar=null)
{
    internal byte[] FullRawBytes=>Abi==5?Bytes.AsSpan(UefaNativeWorld4Image.FullOffset,UefaNativeFullImage.ByteLength).ToArray()
        :Abi==4?Bytes.AsSpan(UefaNativeWorldImage.FullOffset,UefaNativeFullImage.ByteLength).ToArray():Bytes.ToArray();
    internal UefaNativeRuntimeImage Image=>Abi==1?UefaNativeRuntimeImage.Read(Bytes)
        :throw new InvalidOperationException("Full annual capture requires its typed annual context");
}

internal static class UefaPrivateTransportReader
{
    internal const int HeaderSize = 24;
    internal const int LegacySize = HeaderSize + UefaNativeRuntimeImage.ByteLength;
    internal const int Size = HeaderSize + UefaNativeFullImage.ByteLength;
    internal const int CalendarSize = Size + UefaNativeCalendarImage.ByteLength;
    internal const int WorldHeaderSize=32,WorldCalendarOffset=WorldHeaderSize+UefaNativeWorldImage.ByteLength,WorldSize=WorldCalendarOffset+UefaNativeCalendarImage.ByteLength;
    internal const int ModernWorldSize=WorldHeaderSize+UefaNativeWorld4Image.ByteLength+UefaNativeCalendarImage.ByteLength;
    // Explicit capture ABI5 / inner World4 policy2. Existing capture ABI4 is
    // World3 policy1 and remains byte-for-byte compatible. No auto detection.
    internal static UefaCapturedNativeState ReadModern(Func<uint,int,byte[]> read,uint address)
        =>ReadModernCore(read,address,null,null)!;
    // The annual native control announces phase2 before its wrapper exports
    // the prepared World4. Poll that one pending generation without accepting
    // stale bytes or turning a legitimate writer into a permanent save error.
    internal static UefaCapturedNativeState? TryReadModernAfter(Func<uint,int,byte[]> read,uint address,uint epoch,ulong watermark)
        =>ReadModernCore(read,address,epoch,watermark);
    private static UefaCapturedNativeState? ReadModernCore(Func<uint,int,byte[]> read,uint address,uint? expectedEpoch,ulong? expectedWatermark)
    {
        byte[] first=read(address,WorldHeaderSize);
        if(first.Length!=WorldHeaderSize)throw new InvalidDataException("Truncated modern capture header");
        uint U(int at)=>BitConverter.ToUInt32(first,at);
        if(U(0)!=5||U(4)!=ModernWorldSize||U(8)>1)
            throw new InvalidDataException("Invalid or unstable explicit modern capture; no legacy fallback");
        if(U(8)==1){
            if(expectedEpoch.HasValue)return null;
            throw new InvalidDataException("Invalid or unstable explicit modern capture; no legacy fallback");
        }
        if(U(12)==0||U(24)>1||U(28)!=0)
            throw new InvalidDataException("Invalid or unstable explicit modern capture; no legacy fallback");
        if(expectedEpoch.HasValue){
            if(U(16)!=expectedEpoch.Value)throw new InvalidDataException("Prepared modern capture belongs to another native epoch");
            if(expectedWatermark>0&&U(20)==expectedWatermark-1)return null;
            if(U(20)!=expectedWatermark)throw new InvalidDataException("Prepared modern capture is not the exact pending event");
        }
        byte[] body=read(checked(address+WorldHeaderSize),ModernWorldSize-WorldHeaderSize);
        if(body.Length!=ModernWorldSize-WorldHeaderSize)
            throw new InvalidDataException("Truncated modern capture body");
        if(!first.AsSpan().SequenceEqual(read(address,WorldHeaderSize))){
            if(expectedEpoch.HasValue)return null;
            throw new InvalidDataException("Modern capture changed during read");
        }
        byte[] world=body.AsSpan(0,UefaNativeWorld4Image.ByteLength).ToArray();
        var header=UefaNativeWorld4Image.Header(world);
        var finance=UefaNativeFinance2Image.Read(world.AsSpan(UefaNativeWorld4Image.FinanceOffset,UefaNativeFinance2Image.ByteLength).ToArray());
        if(header.Epoch!=U(16)||header.Watermark!=U(20)||finance.Events!=BitConverter.ToUInt32(world,20)
            ||finance.Events>BitConverter.ToUInt32(world,UefaNativeWorld4Image.FullOffset+12))
            throw new InvalidDataException("Modern capture financial identity/watermark differs");
        var cal=body.AsSpan(UefaNativeWorld4Image.ByteLength,UefaNativeCalendarImage.ByteLength);
        byte[]? calendar=null;
        if(U(24)==1){
            calendar=cal.ToArray();
            if(BitConverter.ToUInt32(calendar)!=1||BitConverter.ToUInt32(calendar,4)!=calendar.Length
                ||BitConverter.ToInt32(calendar,8)!=header.Season||BitConverter.ToInt32(calendar,12)!=396)
                throw new InvalidDataException("Calendar differs from modern capture");
        }else if(cal.IndexOfAnyExcept((byte)0)>=0)throw new InvalidDataException("Absent modern calendar retains stale bytes");
        // Full sporting authentication + retained price/fact replay are done
        // by UefaNativeWorld4Image.Read(context), before owner publication.
        return new(U(12),5,world,header.Epoch,header.Watermark,calendar);
    }
    // Source writing/serial are published with interlocked operations. Reject
    // a changing capture instead of combining fields from two save requests.
    internal static UefaCapturedNativeState Read(Func<uint, int, byte[]> read, uint address,bool world3=false)
    {
        if(world3)return ReadWorld(read,address);
        byte[] first = read(address, HeaderSize);
        uint U(int offset) => BitConverter.ToUInt32(first, offset);
        if (first.Length != HeaderSize || !((U(0)==1&&U(4)==LegacySize)||(U(0)==2&&U(4)==Size)
            ||(U(0)==3&&U(4)==CalendarSize)) || U(8) != 0 || U(12) == 0)
            throw new InvalidDataException("No stable complete UEFA game-thread capture");
        byte[] body = read(checked(address + HeaderSize), checked((int)U(4)-HeaderSize));
        if(body.Length!=checked((int)U(4)-HeaderSize))throw new InvalidDataException("Truncated UEFA game-thread capture");
        byte[] after = read(address, HeaderSize);
        if (!first.AsSpan().SequenceEqual(after)) throw new InvalidDataException("UEFA capture changed during read");
        uint epoch;ulong watermark;byte[]? calendar=null;
        if(U(0)==1){var image=UefaNativeRuntimeImage.Read(body);epoch=image.Epoch;watermark=image.Watermark;}
        else {
            if(U(0)==3){
                calendar=body.AsSpan(UefaNativeFullImage.ByteLength,UefaNativeCalendarImage.ByteLength).ToArray();
                body=body.AsSpan(0,UefaNativeFullImage.ByteLength).ToArray();
            }
            var header=UefaNativeFullImage.Header(body);epoch=header.Epoch;watermark=header.Watermark;
            if(calendar is not null&&(BitConverter.ToUInt32(calendar)!=1||BitConverter.ToUInt32(calendar,4)!=calendar.Length
                ||BitConverter.ToInt32(calendar,8)!=header.Season||BitConverter.ToInt32(calendar,12)!=396))
                throw new InvalidDataException("Calendar does not belong to this atomic native full capture");
        }
        if (epoch != U(16) || watermark != U(20))
            throw new InvalidDataException("UEFA transport identity/watermark mismatch");
        return new(U(12), U(0),body,epoch,watermark,calendar);
    }
    private static UefaCapturedNativeState ReadWorld(Func<uint,int,byte[]> read,uint address)
    {
        byte[] first=read(address,WorldHeaderSize);
        if(first.Length!=WorldHeaderSize)throw new InvalidDataException("Truncated required-money capture header");
        uint U(int at)=>BitConverter.ToUInt32(first,at);
        if(U(0)!=4||U(4)!=WorldSize||U(8)!=0||U(12)==0||U(24)>1||U(28)!=0)
            throw new InvalidDataException("Invalid or unstable explicit World4 capture; no legacy fallback");
        byte[] body=read(checked(address+WorldHeaderSize),WorldSize-WorldHeaderSize);
        if(body.Length!=WorldSize-WorldHeaderSize||!first.AsSpan().SequenceEqual(read(address,WorldHeaderSize)))
            throw new InvalidDataException("Required-money capture changed during read");
        byte[] world=body.AsSpan(0,UefaNativeWorldImage.ByteLength).ToArray();
        var h=UefaNativeWorldImage.Header(world);
        var financial=UefaNativeFinanceStateImage.Read(world.AsSpan(UefaNativeWorldImage.FinanceOffset,UefaNativeFinanceStateImage.ByteLength).ToArray());
        if(h.Epoch!=U(16)||h.Watermark!=U(20)||financial.Events!=BitConverter.ToUInt32(world,20))
            throw new InvalidDataException("Required-money capture identity/financial watermark differs");
        byte[]? calendar=null;
        var cal=body.AsSpan(UefaNativeWorldImage.ByteLength,UefaNativeCalendarImage.ByteLength);
        if(U(24)==1){
            calendar=cal.ToArray();
            if(BitConverter.ToUInt32(calendar)!=1||BitConverter.ToUInt32(calendar,4)!=calendar.Length
                ||BitConverter.ToInt32(calendar,8)!=h.Season||BitConverter.ToInt32(calendar,12)!=396)
                throw new InvalidDataException("Calendar differs from required-money capture");
        }else if(cal.IndexOfAnyExcept((byte)0)>=0)throw new InvalidDataException("Absent calendar retains stale bytes");
        return new(U(12),4,world,h.Epoch,h.Watermark,calendar);
    }
}
