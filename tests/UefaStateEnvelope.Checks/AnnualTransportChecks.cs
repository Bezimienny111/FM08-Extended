using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;
using FmLauncher;

internal static class AnnualTransportChecks
{
    internal static void Run(Action<bool,string> check,byte[] closed,UefaSeedingBook book,
        UefaAnnualAccessPlan next,UefaAnnualHistoryReceipt receipt,byte[]? actualArchive=null)
    {
        const uint address=0x30000000;
        byte[] memory=new byte[UefaPrivateAnnualTransport.Size];int writes=0;
        Action<uint,byte[]>? onWrite=null;Action<uint,int>? onRead=null;
        void Put(int at,uint value)=>BinaryPrimitives.WriteUInt32LittleEndian(memory.AsSpan(at,4),value);
        uint U(int at)=>BinaryPrimitives.ReadUInt32LittleEndian(memory.AsSpan(at,4));
        byte[] Read(uint at,int count){onRead?.Invoke(at,count);return memory.AsSpan(checked((int)(at-address)),count).ToArray();}
        void Write(uint at,byte[] value){writes++;value.CopyTo(memory,checked((int)(at-address)));onWrite?.Invoke(at,value);}
        void Reset(){
            Array.Clear(memory);writes=0;onWrite=null;onRead=null;
            var h=UefaNativeFullImage.Header(closed);
            Put(0,1);Put(4,UefaPrivateAnnualTransport.Size);Put(8,1);Put(12,1);Put(16,1);Put(20,7);
            Put(24,h.Epoch);Put(28,h.Watermark);Put(32,(uint)h.Season);Put(36,(uint)h.Season+1);
            Put(40,123);Put(44,0x07D90080);Put(48,1301394);closed.CopyTo(memory,UefaPrivateAnnualTransport.CapturedOffset);
        }
        UefaPrivateAnnualRequest Request()=>UefaPrivateAnnualTransport.ReadRequest(Read,address,book);
        void Refuse(Action action,string label){
            try{action();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){
                check(U(52)!=1,"annual transport: "+label+" cannot commit");return;
            }throw new Exception("Accepted annual transport: "+label);
        }
        Reset();var request=Request();
        check(request.Generation==7&&request.NativeEpoch==receipt.NativeEpoch&&request.Events==receipt.Watermark
            &&request.SourceYear==2008&&request.TargetYear==2009&&request.WorldToken==123&&request.ReceiverUid==1301394,
            "annual transport decodes actual closed C32 frame and exact pending request identity");
        byte[] alias=request.ReadCaptured();alias[0]=99;
        check(request.ReadCaptured().SequenceEqual(closed),"annual request owns its immutable complete-source copy");
        foreach(var change in new[]{(0,2u),(4,1u),(8,0u),(12,0u),(16,2u),(20,0u),(24,0u),(28,receipt.Watermark+1),
            (32,1900u),(36,2010u),(40,0u),(44,0u),(48,11u),(52,2u),(56,1u),(60,1u)}){
            Reset();Put(change.Item1,change.Item2);Refuse(()=>Request(),"invalid request header at"+change.Item1);
        }
        Reset();bool changed=false;
        onRead=(at,_)=>{if(at==address+UefaPrivateAnnualTransport.CapturedOffset&&!changed){changed=true;Put(20,8);}};
        Refuse(()=>Request(),"generation changes during source capture");
        Reset();Refuse(()=>UefaPrivateAnnualTransport.ReadRequest((at,count)=>Read(at,count)[..^1],address,book),"short process read");

        Reset();request=Request();
        Refuse(()=>UefaPrivateAnnualTransport.RequestSamples(Read,Write,address,request,0),"zero sample batch");
        Refuse(()=>UefaPrivateAnnualTransport.RequestSamples(Read,Write,address,request,8193),"oversize sample batch");
        check(writes==0,"invalid fallback batch refuses before any owner write");
        UefaPrivateAnnualTransport.RequestSamples(Read,Write,address,request,7);
        check(U(UefaPrivateAnnualTransport.SampleCountOffset)==7&&U(52)==2&&writes==2,
            "fallback count is written before native sampling command");
        Put(UefaPrivateAnnualTransport.SampleSerialOffset,7);
        check(UefaPrivateAnnualTransport.ReadSamples(Read,address,request) is null,
            "serial published while native decision still2 is NOT a completed batch");
        Put(52,0);for(int i=0;i<7;i++)memory[UefaPrivateAnnualTransport.SamplesOffset+i]=(byte)(i*5);
        byte[] samples=UefaPrivateAnnualTransport.ReadSamples(Read,address,request)!;
        check(samples.SequenceEqual(new byte[]{0,5,10,15,20,25,30}),"complete native0..30 factor batch is detached and exact");
        int before=writes;UefaPrivateAnnualTransport.RequestSamples(Read,Write,address,request,7);
        check(writes==before,"same cached fallback batch does not write another RNG command");
        Refuse(()=>UefaPrivateAnnualTransport.RequestSamples(Read,Write,address,request,8),"resizing consumed fallback batch");
        Put(UefaPrivateAnnualTransport.SampleSerialOffset,8);
        Refuse(()=>UefaPrivateAnnualTransport.ReadSamples(Read,address,request),"foreign sample generation");
        Put(UefaPrivateAnnualTransport.SampleSerialOffset,7);memory[UefaPrivateAnnualTransport.SamplesOffset]=31;
        Refuse(()=>UefaPrivateAnnualTransport.ReadSamples(Read,address,request),"out-of-range native RNG factor");
        memory[UefaPrivateAnnualTransport.SamplesOffset]=0;
        UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt);
        byte[] expectedPlan=UefaNativeQualifyingImage.Encode(next,UefaQualifyingSeason.Begin(next,true));
        check(U(52)==1&&memory.AsSpan(UefaPrivateAnnualTransport.HistoryOffset,UefaNativeQualifyingImage.ByteLength).SequenceEqual(receipt.ReadImage())
            &&memory.AsSpan(UefaPrivateAnnualTransport.PlanOffset,expectedPlan.Length).SequenceEqual(expectedPlan)
            &&memory.AsSpan(UefaPrivateAnnualTransport.MetadataOffset,UefaNativeQualifyingMetadata.ByteLength)
                .SequenceEqual(UefaNativeQualifyingMetadata.Encode(next)),
            "exact retained history/new C32 allocation/frozen metadata read back BEFORE final commit1");

        Reset();request=Request();Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,null),"missing retained previous-year receipt");
        check(writes==0,"missing history receipt causes no native writes");
        var wrong=new UefaAnnualHistoryReceipt(receipt.Season,receipt.NativeEpoch,receipt.Watermark+1,receipt.SnapshotRevision,receipt.ReadImage());
        Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,wrong),"history watermark mismatch");
        Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next with{Season=2010},receipt),"wrong allocation season");
        Put(20,8);Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt),"request retired before submit");
        Reset();request=Request();memory[UefaPrivateAnnualTransport.CapturedOffset+12]^=1;
        Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt),"source bytes changed before submit");
        check(writes==0,"changed source refuses before detached payload writes");
        Reset();request=Request();Put(UefaPrivateAnnualTransport.SampleCountOffset,7);
        Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt),"fallback requested but not completed");
        Reset();request=Request();
        onWrite=(at,_)=>{if(at==address+UefaPrivateAnnualTransport.MetadataOffset)memory[UefaPrivateAnnualTransport.MetadataOffset]^=1;};
        Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt),"detached metadata write/readback failure");
        Reset();request=Request();
        onWrite=(at,_)=>{if(at==address+UefaPrivateAnnualTransport.PlanOffset)Put(40,124);};
        Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt),"world changes during detached payload write");
        Reset();request=Request();
        onWrite=(at,_)=>{if(at==address+UefaPrivateAnnualTransport.PlanOffset)memory[UefaPrivateAnnualTransport.CapturedOffset+12]^=1;};
        Refuse(()=>UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt),"captured source changes during payload write");
        Reset();request=Request();
        UefaPrivateAnnualTransport.Submit(Read,Write,address,request,next,receipt);
        check(U(52)==1&&writes==4,"zero-fallback native annual owner submits three exact payloads and one final commit");
        if(actualArchive is not null){
            var decodedArchive=UefaNativeScoreArchiveImage.Read(actualArchive,request.SourceYear);
            check(decodedArchive.Rows.Length==959&&decodedArchive.Bytes.SequenceEqual(actualArchive),"actual owned native959-score packet decodes byte-exact without inferring any results");
            Reset();request=Request();Refuse(()=>new UefaPrivateAnnualTransport.ScoreArchiveRequest(Read,Write,address,request),"ABI1 cannot silently request modern archive command5");
            Reset();Put(0,2);request=UefaPrivateAnnualTransport.ReadRequest(Read,address,book,true);
            var archiveRequest=new UefaPrivateAnnualTransport.ScoreArchiveRequest(Read,Write,address,request);
            check(U(52)==5&&writes==1&&archiveRequest.Poll() is null,"archive command5 waits for native completion before reading scratch");
            actualArchive.CopyTo(memory,UefaPrivateAnnualTransport.HistoryOffset);Put(52,0);
            var archive=archiveRequest.Poll()!;
            check(archive.Bytes.SequenceEqual(actualArchive)&&archive.Sha256==decodedArchive.Sha256&&writes==1,
                "copied complete archive is bound to exact held generation/source without RNG or new writes");
            memory[UefaPrivateAnnualTransport.HistoryOffset+24]^=1;
            check(archiveRequest.Poll()!.Bytes.SequenceEqual(actualArchive),"completed archive owns immutable receipt after scratch is reused");
            Put(20,8);Refuse(()=>archiveRequest.Poll(),"stale generation refuses even cached completed archive");
            foreach(int at in new[]{0,4,8,12,16,20,24,28,32,36,40,50415}){
                byte[] bad=actualArchive.ToArray();bad[at]^=0x80;
                // Stage/goals/team/date mutations may remain individually legal;
                // exact coverage is separately enforced by season accounting.
                if(at is 24 or 28 or 32 or 36)continue;
                Reset();Refuse(()=>UefaNativeScoreArchiveImage.Read(bad,request.SourceYear),"malformed archive field/tail at"+at);
            }
            byte[] duplicate=actualArchive.ToArray();duplicate.AsSpan(16,28).CopyTo(duplicate.AsSpan(44,28));
            Reset();Refuse(()=>UefaNativeScoreArchiveImage.Read(duplicate,request.SourceYear),"duplicate oriented archived fixture");
            byte[] reserved=actualArchive.ToArray();reserved[42]=1;
            Refuse(()=>UefaNativeScoreArchiveImage.Read(reserved,request.SourceYear),"nonzero goal reserved bits");
        }
    }
}
