using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;

namespace FmLauncher;

// Matches the separate AnnualBoundary ABI1. Used only by the owner of a fresh
// private child, never a general attach/write endpoint. No hook is armed here.
internal sealed class UefaPrivateAnnualRequest
{
    private readonly byte[] header, captured;
    internal uint Generation => U(20);
    internal uint NativeEpoch => U(24);
    internal uint Events => U(28);
    internal int SourceYear => checked((int)U(32));
    internal int TargetYear => checked((int)U(36));
    internal uint WorldToken => U(40);
    internal uint PackedDate => U(44);
    internal int ReceiverUid => checked((int)U(48));
    internal bool ExtendedProtocol=>U(0)==UefaPrivateAnnualTransport.ExtendedAbi;
    internal bool Initial=>ExtendedProtocol&&TargetYear==SourceYear;
    private uint U(int at) => BinaryPrimitives.ReadUInt32LittleEndian(header.AsSpan(at,4));
    internal UefaPrivateAnnualRequest(byte[] header,byte[] captured)
    { this.header=header.ToArray();this.captured=captured.ToArray(); }
    internal byte[] ReadCaptured() => captured.ToArray();
    internal bool Matches(byte[] current)
    {
        if(current.Length!=UefaPrivateAnnualTransport.HeaderSize)return false;
        // active/phase/decision/result and the sample header are handshake state.
        return header.AsSpan(0,12).SequenceEqual(current.AsSpan(0,12))
            &&header.AsSpan(20,32).SequenceEqual(current.AsSpan(20,32))
            &&(ExtendedProtocol||header.AsSpan(60,4).SequenceEqual(current.AsSpan(60,4)));
    }
}

internal static class UefaPrivateAnnualTransport
{
    internal const int Abi=1,ExtendedAbi=2,Size=140964,HeaderSize=64,CapturedOffset=64,
        HistoryOffset=64436,PlanOffset=90400,MetadataOffset=116364,
        SampleCountOffset=132764,SampleSerialOffset=132768,SamplesOffset=132772,SampleCapacity=8192;
    private static void Need(bool value,string message)
    { if(!value)throw new InvalidDataException("UEFA annual owner: "+message); }
    private static uint U(byte[] data,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(data.AsSpan(at,4));
    private static uint At(uint address,int offset)=>checked(address+(uint)offset);
    private static byte[] Exact(Func<uint,int,byte[]> read,uint address,int length)
    {
        byte[] value=read(address,length);
        Need(value is not null&&value.Length==length,"short control read");return value!;
    }
    private static byte[] Waiting(Func<uint,int,byte[]> read,uint address,UefaPrivateAnnualRequest? request=null,bool allowExtended=false)
    {
        var h=Exact(read,address,HeaderSize);
        Need((U(h,0)==Abi||(allowExtended||request?.ExtendedProtocol==true)&&U(h,0)==ExtendedAbi)
            &&U(h,4)==Size&&U(h,8)==1,"ABI or disabled control");
        Need(U(h,12)==1&&U(h,16)==1&&U(h,20)!=0&&U(h,24)!=0&&U(h,40)!=0&&U(h,44)!=0
            &&U(h,56)==0&&U(h,60)==0,"not a held pending annual request");
        Need(U(h,32) is >=1900 and <2200&&(U(h,36)==U(h,32)+1||U(h,0)==ExtendedAbi&&U(h,36)==U(h,32))
            &&U(h,48) is 1301394 or 1301396 or 99000001,"invalid year or modern receiver");
        Need(request is null||request.Matches(h),"stale generation/world/source identity");return h;
    }
    internal static UefaPrivateAnnualRequest ReadRequest(Func<uint,int,byte[]> read,uint address,UefaSeedingBook seeding,bool allowExtended=false)
        =>ReadRequest(read,address,_=>seeding,allowExtended);
    internal static UefaPrivateAnnualRequest ReadRequest(Func<uint,int,byte[]> read,uint address,
        Func<UefaPrivateAnnualRequest,UefaSeedingBook> resolveSeeding,bool allowExtended=false)
    {
        byte[] first=Waiting(read,address,null,allowExtended);Need(U(first,52)==0,"request already has an owner command");
        byte[] captured=Exact(read,At(address,CapturedOffset),UefaNativeFullImage.ByteLength);
        byte[] after=Waiting(read,address,null,allowExtended);
        Need(first.AsSpan().SequenceEqual(after),"request changed during capture");
        var request=new UefaPrivateAnnualRequest(first,captured);
        var image=UefaNativeFullImage.Read(captured,resolveSeeding(request),request.ExtendedProtocol);
        Need(image.Epoch==U(first,24)&&image.Watermark==U(first,28)&&image.Season==U(first,32),"source is not the exact native world/year");
        if(request.Initial)Need(image.InitialQualifyingPending&&image.Annual is null&&image.Watermark==0,
            "first qualifying request requires untouched pending initial world, never invented old finals");
        else{
            Need(!image.InitialQualifyingPending&&image.Phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23),"source is not the exact three completed cups");
            Need(image.Annual is null||(image.AnnualFlags==3||request.ExtendedProtocol&&image.AnnualFlags==7)
                &&image.Annual.State.Season==image.Season,"source annual history is not closed");
        }
        return request;
    }
    private static byte[] SamplesHeader(Func<uint,int,byte[]> read,uint address)
    {
        byte[] h=Exact(read,At(address,SampleCountOffset),8);
        Need(U(h,0)<=SampleCapacity,"fallback sample capacity");return h;
    }
    internal static byte[]? ReadSamples(Func<uint,int,byte[]> read,uint address,UefaPrivateAnnualRequest request)
    {
        byte[] before=Waiting(read,address,request);uint decision=U(before,52);
        Need(decision is 0 or 2,"unexpected owner decision while sampling");
        byte[] sh=SamplesHeader(read,address);uint count=U(sh,0),serial=U(sh,4);
        // Native publishes serial before clearing decision: serial alone is NOT
        // a completion receipt and must never let the next command race it.
        if(decision==2||serial==0)return null;
        Need(count>0&&serial==request.Generation,"foreign sample generation");
        byte[] samples=Exact(read,At(address,SamplesOffset),checked((int)count));
        Need(samples.All(value=>value<=30),"native RNG outside [0,31)");
        byte[] after=Waiting(read,address,request);
        Need(before.AsSpan().SequenceEqual(after)&&sh.AsSpan().SequenceEqual(SamplesHeader(read,address)),
            "sample receipt changed during read");return samples;
    }
    internal static void RequestSamples(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint address,
        UefaPrivateAnnualRequest request,int count)
    {
        Need(count is >=1 and <=SampleCapacity,"invalid requested fallback count");
        var h=Waiting(read,address,request);Need(U(h,52)==0,"another annual command is pending");
        byte[] sh=SamplesHeader(read,address);
        Need(U(sh,0)==0||U(sh,0)==count,"fallback batch cannot be resized or rerolled");
        if(U(sh,4)!=0){Need(ReadSamples(read,address,request)?.Length==count,"invalid cached fallback batch");return;}
        write(At(address,SampleCountOffset),BitConverter.GetBytes(count));
        Need(U(SamplesHeader(read,address),0)==count&&U(SamplesHeader(read,address),4)==0,"fallback count write/readback failed");
        Need(Waiting(read,address,request).AsSpan().SequenceEqual(h),"request changed before sample command");
        write(At(address,52),BitConverter.GetBytes(2)); // publish only after count
    }
    internal static void Submit(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint address,
        UefaPrivateAnnualRequest request,UefaAnnualAccessPlan plan,UefaAnnualHistoryReceipt? receipt)
    {
        Need(plan.Season==request.TargetYear,"allocation belongs to another year");
        byte[] prepared=UefaNativeQualifyingImage.Encode(plan,UefaQualifyingSeason.Begin(plan,true));
        byte[] metadata=UefaNativeQualifyingMetadata.Encode(plan),source=request.ReadCaptured();
        byte[] history=source.AsSpan(UefaNativeFullImage.AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray();
        if(history.Any(b=>b!=0)){
            Need(receipt is not null&&receipt.NativeEpoch==request.NativeEpoch&&receipt.Watermark==request.Events
                &&receipt.Season==request.SourceYear&&receipt.ReadImage().SequenceEqual(history),"missing exact immutable previous-year receipt");
        }else Need(receipt is null,"history receipt supplied for the first annual handoff");
        byte[] before=Waiting(read,address,request);Need(U(before,52)==0,"another annual command is pending");
        byte[] sampleHeader=SamplesHeader(read,address);
        byte[]? samples=ReadSamples(read,address,request);
        Need(U(sampleHeader,0)==0?U(sampleHeader,4)==0:samples is not null,"fallback batch has not completed");
        Need(Exact(read,At(address,CapturedOffset),source.Length).SequenceEqual(source),"captured history changed before submission");
        foreach(var row in new[]{(HistoryOffset,history),(PlanOffset,prepared),(MetadataOffset,metadata)}){
            write(At(address,row.Item1),row.Item2);
            Need(Exact(read,At(address,row.Item1),row.Item2.Length).SequenceEqual(row.Item2),"detached plan write/readback failed");
        }
        Need(Waiting(read,address,request).AsSpan().SequenceEqual(before)
            &&sampleHeader.AsSpan().SequenceEqual(SamplesHeader(read,address))
            &&Exact(read,At(address,CapturedOffset),source.Length).SequenceEqual(source),"request changed before plan commit");
        if(samples is not null)Need(samples.SequenceEqual(ReadSamples(read,address,request)!),"fallback factors changed before plan commit");
        if(request.Initial){
            int holder=plan.Holders.Single(h=>h.Title==UefaQualifyingCup.Champions).TeamUid;
            Need(holder>0,"missing authenticated first-year CL holder");
            write(At(address,60),BitConverter.GetBytes(holder));
            Need(BitConverter.ToInt32(Exact(read,At(address,60),4))==holder,"first-year CL holder readback failed");
            // This is ABI2's explicit command field, not an identity change.
            byte[] last=Exact(read,address,HeaderSize);
            Need(request.Matches(last)&&U(last,52)==0&&U(last,56)==0&&U(last,12)==1&&U(last,16)==1,
                "initial request changed before plan commit");
        }
        write(At(address,52),BitConverter.GetBytes(1)); // commit LAST; never ACK a partial write
    }

    // ABI2 command4 temporarily borrows the contiguous history+plan scratch
    // (51928 bytes) BEFORE Submit rewrites both real payloads. The immutable
    // source Full, RNG samples and metadata region are never used as scratch.
    internal sealed class CoefficientRequest
    {
        private readonly Func<uint,int,byte[]> read;
        private readonly uint address;
        private readonly UefaPrivateAnnualRequest request;
        private readonly UefaAnnualInputSnapshot original;
        private readonly int[] selected;
        private UefaNativeCoefficientInitImage? completed;
        internal string SourceSnapshotSha256=>original.SnapshotSha256;
        internal int[] Selected=>selected.ToArray();
        internal CoefficientRequest(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint address,
            UefaPrivateAnnualRequest request,UefaAnnualInputSnapshot original,int[] selected)
        {
            this.read=read;this.address=address;this.request=request;this.original=original;this.selected=selected.ToArray();
            Need(request.ExtendedProtocol,"native coefficient initialization requires explicitly selected ABI2");
            byte[] input=UefaNativeCoefficientInitImage.Request(original,request.TargetYear,this.selected);
            Need(input.Length<=12304&&UefaNativeCoefficientInitImage.ByteLength<=MetadataOffset-HistoryOffset,"coefficient scratch dimensions");
            byte[] before=Waiting(read,address,request);Need(U(before,52)==0,"coefficient initialization raced another command");
            Source();byte[] scratch=new byte[UefaNativeCoefficientInitImage.ByteLength];input.CopyTo(scratch,0);
            write(At(address,HistoryOffset),scratch);
            Need(Exact(read,At(address,HistoryOffset),scratch.Length).SequenceEqual(scratch),"coefficient request write/readback");
            Need(Waiting(read,address,request).AsSpan().SequenceEqual(before),"source generation changed before coefficient command");
            Source();write(At(address,52),BitConverter.GetBytes(4)); // command published last
        }
        private void Source()=>Need(Exact(read,At(address,CapturedOffset),UefaNativeFullImage.ByteLength)
            .SequenceEqual(request.ReadCaptured()),"native coefficient initialization source frame changed");
        internal UefaNativeCoefficientInitImage? Poll()
        {
            byte[] before=Waiting(read,address,request);uint command=U(before,52);
            Need(command is 0 or 4,"unexpected command during coefficient initialization");Source();
            if(completed is not null){Need(command==0,"completed coefficient response was replaced");return completed;}
            if(command==4)return null;
            byte[] receipt=Exact(read,At(address,HistoryOffset),UefaNativeCoefficientInitImage.ByteLength);
            var value=UefaNativeCoefficientInitImage.Read(receipt,original,request.TargetYear,selected);
            Need(Waiting(read,address,request).AsSpan().SequenceEqual(before),"coefficient response changed during read");Source();
            completed=value;return value;
        }
    }

    // Closed source season only. Uses the SAME temporary history+plan scratch
    // as command4, so callers finish/copy this response before another command.
    internal sealed class ScoreArchiveRequest
    {
        private readonly Func<uint,int,byte[]> read;
        private readonly uint address;
        private readonly UefaPrivateAnnualRequest request;
        private UefaNativeScoreArchiveImage? completed;
        internal ScoreArchiveRequest(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint address,UefaPrivateAnnualRequest request)
        {
            this.read=read;this.address=address;this.request=request;
            Need(request.ExtendedProtocol&&!request.Initial,"actual completed-season archive requires explicit ABI2 ordinary renewal");
            byte[] before=Waiting(read,address,request);Need(U(before,52)==0,"archive raced another owner command");
            Source();Need(Waiting(read,address,request).AsSpan().SequenceEqual(before),"archive request generation changed");
            write(At(address,52),BitConverter.GetBytes(5));
        }
        private void Source()=>Need(Exact(read,At(address,CapturedOffset),UefaNativeFullImage.ByteLength)
            .SequenceEqual(request.ReadCaptured()),"archive source Full changed");
        internal UefaNativeScoreArchiveImage? Poll()
        {
            byte[] before=Waiting(read,address,request);uint command=U(before,52);
            Need(command is 0 or 5,"unexpected command while collecting score archive");Source();
            if(completed is not null){Need(command==0,"completed archive was replaced");return completed;}
            if(command==5)return null;
            var value=UefaNativeScoreArchiveImage.Read(Exact(read,At(address,HistoryOffset),UefaNativeScoreArchiveImage.ByteLength),request.SourceYear);
            Need(Waiting(read,address,request).AsSpan().SequenceEqual(before),"archive response header changed");Source();
            completed=value;return value;
        }
    }

    internal sealed class ProjectionRequest
    {
        internal const int ControlBytes=692632,ControlHeaderBytes=64,ReceiptOffset=692592;
        private readonly Func<uint,int,byte[]> read;
        private readonly uint address,projection;
        private readonly UefaPrivateAnnualRequest source;
        private readonly UefaNativeCoefficientProjectionImage.Request planned;
        private readonly uint ownerAbi;
        private UefaNativeCoefficientProjectionImage.Receipt? completed;
        internal ProjectionRequest(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint annualAddress,uint projectionAddress,
            UefaPrivateAnnualRequest source,UefaNativeCoefficientProjectionImage.Request planned,uint ownerAbi=1)
        {
            Need(ownerAbi is 1 or 2,"explicit projection owner ABI required");this.ownerAbi=ownerAbi;
            this.read=read;address=annualAddress;projection=projectionAddress;this.source=source;this.planned=planned;
            var id=planned.Binding;
            Need(source.ExtendedProtocol&&id.Season==source.SourceYear&&id.Epoch==source.NativeEpoch
                &&id.OwnerToken==source.WorldToken&&id.AnnualGeneration==source.Generation
                &&(source.Initial?planned.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.InitialCache20:
                    planned.ProjectionMode is UefaNativeCoefficientProjectionImage.Mode.InitialCache20 or UefaNativeCoefficientProjectionImage.Mode.ClosureExact),
                "projection source/mode/world/generation mismatch");
            byte[] before=Waiting(read,address,source);Need(U(before,52)==0,"projection raced another owner command");
            byte[] control=Control();Need(U(control,12)==0&&(U(control,16)==0&&U(control,24)==0
                ||U(control,16)==2&&U(control,24) is 1 or 2),"projection owner is not idle/successfully retained");
            Source();byte[] bytes=planned.CopyEncoded();
            write(At(projection,ControlHeaderBytes),bytes);
            Need(Exact(read,At(projection,ControlHeaderBytes),bytes.Length).SequenceEqual(bytes),"projection request write/readback failed");
            Need(Control().AsSpan().SequenceEqual(control)&&Waiting(read,address,source).AsSpan().SequenceEqual(before),
                "projection source/control changed before command");
            Source();write(At(address,52),BitConverter.GetBytes(6));
        }
        private byte[] Control()
        {
            byte[] h=Exact(read,projection,ControlHeaderBytes);
            Need(U(h,0)==ownerAbi&&U(h,4)==ControlBytes&&U(h,8)==1&&U(h,28)==0
                &&h.AsSpan(44,20).IndexOfAnyExcept((byte)0)<0,"projection control ABI/selection/terminal problem/reserved fields");
            return h;
        }
        private void Source()=>Need(Exact(read,At(address,CapturedOffset),UefaNativeFullImage.ByteLength)
            .SequenceEqual(source.ReadCaptured()),"coefficient projection source Full changed");
        internal UefaNativeCoefficientProjectionImage.Receipt? Poll()
        {
            byte[] before=Waiting(read,address,source);uint command=U(before,52);
            Need(command is 0 or 6,"unexpected command while applying coefficient projection");Source();
            if(completed is not null){Need(command==0,"completed coefficient receipt was replaced");return completed;}
            if(command==6)return null;
            byte[] h=Control();Need(U(h,12)==0&&U(h,16)==2&&U(h,20)==source.Generation&&U(h,24) is 1 or 2,
                "coefficient projection has no native successful whole-readback receipt");
            Need(Exact(read,At(projection,ControlHeaderBytes),UefaNativeCoefficientProjectionImage.ByteLength).SequenceEqual(planned.CopyEncoded()),
                "native projection request changed before receipt");
            var result=UefaNativeCoefficientProjectionImage.ReadReceipt(planned,Exact(read,At(projection,ReceiptOffset),40));
            Need(Control().AsSpan().SequenceEqual(h)&&Waiting(read,address,source).AsSpan().SequenceEqual(before),
                "projection receipt/control changed during read");Source();
            completed=result;return result;
        }
    }
}
