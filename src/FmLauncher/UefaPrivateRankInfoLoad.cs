using System;
using System.IO;
using System.Linq;

namespace FmLauncher;

// Shares the authenticated phase5 load hold. ACK is last; native publication
// must complete before phase7 can adopt/release the saved session.
internal sealed class UefaPrivateRankInfoLoad
{
    internal const int HeaderBytes=64,MaxImageBytes=32+301*25964,ControlBytes=HeaderBytes+MaxImageBytes;
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint load,control;
    private uint stagedSerial,stagedGeneration,highestSerial;
    private byte[]? stagedImage;
    internal UefaPrivateRankInfoLoad(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint load,uint control)
    {
        this.read=read;this.write=write;this.load=load;this.control=control;
        byte[] h=read(control,HeaderBytes);
        if(h.Length!=HeaderBytes||U(h,0)!=1||U(h,4)!=ControlBytes||h.AsSpan(8).IndexOfAnyExcept((byte)0)>=0)
            throw new InvalidDataException("Rank-info channel is not fresh and compatible");
    }
    private static uint U(byte[] h,int at)=>BitConverter.ToUInt32(h,at);
    private void Held(byte[] h)
    {
        if(h.Length!=64||U(h,0)!=UefaPrivateLoadMonitor.ModernAbi||U(h,4)!=UefaPrivateLoadMonitor.ModernSize
            ||U(h,16)!=1||U(h,12)==0||U(h,20)==0||U(h,24)==0||U(h,28)==0
            ||!read(load,64).AsSpan().SequenceEqual(h))throw new InvalidDataException("Rank-info load hold expired");
    }
    internal void Observe(UefaDomainState domain,byte[] loadHeader)
    {
        Held(loadHeader);uint phase=U(loadHeader,8);byte[] h=read(control,HeaderBytes);
        if(h.Length!=64||U(h,0)!=1||U(h,4)!=ControlBytes||U(h,60)!=0||U(h,16)==0||U(h,36)!=1
            ||U(h,24)!=U(loadHeader,24)||U(h,28)!=U(loadHeader,28)||U(h,32)!=U(loadHeader,12)||U(h,44)!=U(loadHeader,20))
            throw new InvalidDataException("Rank-info request differs from the held native load");
        if(phase==5){
            if(U(loadHeader,44)!=0||U(h,8)!=1||U(h,12)!=0||U(h,20)!=0||U(h,40)!=0
                ||U(h,48)!=0||U(h,52)!=0||U(h,56)!=0||U(h,16)<=highestSerial||U(h,32)<=stagedGeneration)
                throw new InvalidDataException("Rank-info load request is stale or already answered");
            _=UefaPrivateWorldIdentity.VerifyLoaded(domain,U(loadHeader,28),U(loadHeader,32),domain.Runs.World.DatabaseSha256);
            byte[] image=Stage(domain,h,()=>Held(loadHeader));
            stagedImage=image;stagedSerial=U(h,16);stagedGeneration=U(h,32);return;
        }
        if(phase!=7||stagedImage is null||U(h,8)!=2||U(h,12)!=1||U(h,20)!=1||U(h,16)!=stagedSerial
            ||U(h,32)!=stagedGeneration||U(h,40)!=stagedImage.Length||U(h,48)!=U(stagedImage,20)
            ||U(h,52)!=U(stagedImage,24)||U(h,56)!=U(stagedImage,28))
            throw new InvalidDataException("Native rank-info publication is not confirmed");
        Held(loadHeader);
    }
    private byte[] Stage(UefaDomainState domain,byte[] h,Action held)
    {
        byte[] image=UefaNativeRankInfoBookImage.Encode(domain,U(h,24),U(h,28));
        held();
        if(!read(control,64).AsSpan().SequenceEqual(h))throw new InvalidDataException("Rank-info request changed during encoding");
        write(checked(control+64),image);
        if(!read(checked(control+64),image.Length).AsSpan().SequenceEqual(image))throw new InvalidDataException("Rank-info staged image readback differs");
        write(checked(control+40),BitConverter.GetBytes(image.Length));
        byte[] expected=h.ToArray();BitConverter.GetBytes(image.Length).CopyTo(expected,40);
        held();
        if(!read(control,64).AsSpan().SequenceEqual(expected))throw new InvalidDataException("Rank-info request expired before ACK");
        write(checked(control+20),BitConverter.GetBytes(1));highestSerial=U(h,16);return image;
    }
    internal bool TryStagePlan(UefaDomainState domain,uint annual,UefaPrivateAnnualRequest request,byte[] annualHeader)
    {
        void PlanHeld()
        {
            if(!request.ExtendedProtocol||annualHeader.Length!=64||!request.Matches(annualHeader)
                ||U(annualHeader,0)!=UefaPrivateAnnualTransport.ExtendedAbi||U(annualHeader,4)!=UefaPrivateAnnualTransport.Size
                ||U(annualHeader,8)!=1||U(annualHeader,12)!=0||U(annualHeader,16)!=2||U(annualHeader,52)!=1||U(annualHeader,56)!=1
                ||request.Generation==0||request.NativeEpoch==0||request.WorldToken==0
                ||!read(annual,64).AsSpan().SequenceEqual(annualHeader)
                ||!read(checked(annual+64),UefaNativeFullImage.ByteLength).AsSpan().SequenceEqual(request.ReadCaptured()))
                throw new InvalidDataException("Rank-info initial/annual publication hold expired");
        }
        PlanHeld();byte[] h=read(control,HeaderBytes);
        if(h.Length!=64||U(h,0)!=1||U(h,4)!=ControlBytes||U(h,60)!=0||U(h,12)!=0||U(h,20)!=0||U(h,40)!=0
            ||U(h,24)!=request.NativeEpoch||U(h,28)!=request.WorldToken||U(h,32)!=request.Generation
            ||U(h,36)!=(request.Initial?2u:3u)||U(h,44)==0||U(h,48)!=0||U(h,52)!=0||U(h,56)!=0)
            throw new InvalidDataException("Rank-info request differs from the native initial/annual writer");
        if(U(h,8)==0)return false; // Native helper has published phase2,plan_prepare is next on that same native thread.
        if(U(h,8)!=1||U(h,16)==0||U(h,16)<=highestSerial)
            throw new InvalidDataException("Rank-info initial/annual request is stale or already answered");
        _=UefaPrivateWorldIdentity.VerifyLoaded(domain,request.WorldToken,request.PackedDate,domain.Runs.World.DatabaseSha256);
        var years=domain.Seeding.QualifyingSeasons??throw new InvalidDataException("Missing published qualifying seasons");
        if(years.Length==0||years.Max(y=>y.Season)!=request.TargetYear)
            throw new InvalidDataException("Rank-info book does not end at the prepared initial/annual target");
        Stage(domain,h,PlanHeld);return true;
    }
}
