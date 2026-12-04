using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;

namespace FmLauncher;

internal sealed record UefaPrivateMoneyContext(UefaPrivateMoneyRequest Request,UefaPublishedCheckpoint Checkpoint,
    UefaDomainState State,UefaNativeWorld4Image Image);

// One owned process/publisher and one held native command at a time. Rates and
// approved facts are replayed before native commit; existing frozen groups never
// request fresh FX/ranking. No files, native credits or process attachment here.
internal sealed class UefaPrivateMoneyMonitor
{
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint control,transport;
    private readonly UefaPrivateSaveMonitor saves;
    private readonly byte[] rateBytes,approvalBytes;
    private readonly UefaModernFinancePolicy policy;
    private readonly Action<UefaPrivateMoneyRequest> validateHeld;
    private readonly Func<UefaPrivateMoneyContext,UefaAnnualInputSnapshot> nativeTvSource;
    private readonly Action<string> log;
    private (uint Gen,uint Epoch,uint Serial,int Phase,uint Events)? handled;
    private (uint Gen,uint Epoch)? lifecycle;
    private readonly Dictionary<int,UefaNativeScoreArchiveImage> scores=new();
    private UefaAnnualInputSnapshot? tvSnapshot;
    private UefaPrivateMoneyContext? offeredSource;
    private UefaModernFinancePolicy.Group? offer;
    private UefaModernFinancialFacts.Retained? pending;
    private (uint Gen,uint Epoch,uint Serial,int Cup,uint Events)? scoreRequest;
    internal string? Problem {get;private set;}

    internal UefaPrivateMoneyMonitor(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint control,uint transport,
        UefaPrivateSaveMonitor saves,byte[] rates,byte[] approval,Action<UefaPrivateMoneyRequest> validateHeld,
        Func<UefaPrivateMoneyContext,UefaAnnualInputSnapshot> nativeTvSource,Action<string> log)
    {
        if(!saves.ModernMoney)throw new InvalidOperationException("Modern money owner requires its matching save channel");
        this.read=read;this.write=write;this.control=control;this.transport=transport;this.saves=saves;
        rateBytes=rates.ToArray();approvalBytes=approval.ToArray();
        string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
        policy=UefaModernFinancePolicy.Read(rateBytes,approvalBytes,Hash(rateBytes),Hash(approvalBytes));
        this.validateHeld=validateHeld;this.nativeTvSource=nativeTvSource;this.log=log;
    }
    private static uint U(byte[] b,int at)=>BitConverter.ToUInt32(b,at);
    private static int I(byte[] b,int at)=>BitConverter.ToInt32(b,at);
    private void Need(bool yes,string why){if(!yes)throw new InvalidDataException("UEFA money owner: "+why);}
    internal UefaModernFinancialFacts.Retained[] RetainedForCapture(UefaCapturedNativeState capture)
    {
        if(pending is null)return Array.Empty<UefaModernFinancialFacts.Retained>();
        Need(capture.Abi==5,"pending facts cannot use an older native channel");
        var header=UefaNativeWorld4Image.Header(capture.Bytes);
        var finance=UefaNativeFinance2Image.Read(capture.Bytes.AsSpan(UefaNativeWorld4Image.FinanceOffset,UefaNativeFinance2Image.ByteLength).ToArray());
        var year=finance.Years.SingleOrDefault(y=>y.Season==pending.Season);
        int group=pending.Kind==4?0:1+(pending.Kind-1)*3+pending.Cup;
        if(year is null||(year.FrozenGroups&(1u<<group))==0)return Array.Empty<UefaModernFinancialFacts.Retained>();
        Need(header.Season==pending.Season&&year.PolicySha256==pending.PolicySha256&&year.FactSha256(group)==pending.FactsSha256,
            "native committed another group than the held receipt");
        return new[]{pending};
    }
    private UefaPrivateMoneyContext Context(UefaPrivateMoneyRequest req)
    {
        validateHeld(req);Need(req.PolicySha256==policy.Sha256,"native/managed approved policy mismatch");
        var capture=UefaPrivateTransportReader.ReadModern(read,transport);
        var checkpoint=saves.SynchronizeMoneySource(req,capture);
        var state=checkpoint.Frozen.Decode(saves.RegisteredWorld!);
        // An identical logical checkpoint may preserve the pre-load epoch.
        // New quote provenance belongs to the currently held native owner.
        var image=UefaNativeWorld4Image.Read(capture.Bytes,state);
        Need(image.Season==req.Season&&image.Watermark==req.Events,"published money source differs");
        validateHeld(req);return new(req,checkpoint,state,image);
    }
    private void Reply(UefaPrivateMoneyRequest req,int decision)
    {
        validateHeld(req);Need(req.Matches(read(control,80)),"request changed before reply");
        write(control+UefaPrivateMoneyTransport.Decision,BitConverter.GetBytes(decision));
    }
    private void GroupCommand(UefaPrivateMoneyRequest req,int kind,int cup,int count,int decision,UefaModernFinancePolicy.Group? group=null)
    {
        validateHeld(req);Need(req.Matches(read(control,80)),"request changed before group command");
        if(group is not null){
            byte[] rows=new byte[512*32];var quotes=group.Quotes;
            for(int i=0;i<quotes.Length;i++){
                var q=quotes[i];int at=i*32;
                foreach(var cell in new[]{(0,q.TeamUid),(4,q.CompetitionUid),(8,q.Stage),(12,q.Kind),(16,q.Reason),(20,q.Euro)})
                    BinaryPrimitives.WriteInt32LittleEndian(rows.AsSpan(at+cell.Item1,4),cell.Item2);
            }
            write(control+UefaPrivateMoneyTransport.RowsOffset,rows);write(control+112,Convert.FromHexString(group.FactsSha256));
        }
        byte[] fields=new byte[12];BinaryPrimitives.WriteInt32LittleEndian(fields.AsSpan(0,4),kind);
        BinaryPrimitives.WriteInt32LittleEndian(fields.AsSpan(4,4),cup);BinaryPrimitives.WriteInt32LittleEndian(fields.AsSpan(8,4),count);
        write(control+44,fields);
        Need(req.MatchesCommand(read(control,80),kind,cup,count)
            &&read(control+UefaPrivateMoneyTransport.SourceOffset,UefaNativeFullImage.ByteLength).AsSpan().SequenceEqual(req.ReadCaptured()),
            "source changed during command publication");
        write(control+UefaPrivateMoneyTransport.Decision,BitConverter.GetBytes(decision));
    }
    private UefaModernFinancePolicy.Group? Quote(UefaPrivateMoneyContext context,int group)
    {
        var image=context.Image;var state=context.State;int kind=group==0?4:1+(group-1)/3,cup=group==0?-1:(group-1)%3;
        int[] all=image.Full.Phase.Cups.SelectMany(c=>c.Slots).ToArray();
        if(kind==4){
            var plan=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==image.Season);
            var run=state.Seeding.QualifyingSeasons!.Single(r=>r.Season==image.Season);
            return policy.Qualification(plan,run,all);
        }
        int[] ids=image.Full.Phase.Cups[cup].Slots;
        if(kind==1)return policy.Entry(image.Season,cup,ids);
        if(kind==2){
            if(tvSnapshot is null){
                validateHeld(context.Request);tvSnapshot=nativeTvSource(context);validateHeld(context.Request);
                Need(tvSnapshot.PackedDate==context.Request.PackedDate,"native TV snapshot belongs to another date");
            }
            return policy.TelevisionFromNative(image.Season,cup,ids,tvSnapshot);
        }
        if((image.Full.Phase.Cups[cup].Stages&1)==0)return null;
        if(!scores.TryGetValue(cup,out var archive))return null;
        var table=state.Draws.PairTables.Single(t=>t.Stage==new UefaStageKey(image.Full.Phase.Cups[cup].Uid,image.Season,0));
        return policy.LeagueRanking(image.Season,cup,ids,image.Full.Phase.Cups[cup].Bracket.Skip(2).Take(36).ToArray(),table,archive);
    }
    private void Ready(UefaPrivateMoneyContext context)
    {
        var req=context.Request;var year=context.Image.Finance.Years.Single(y=>y.Season==req.Season);
        Need(year.PolicySha256==policy.Sha256,"native year has another financial policy");
        for(int g=0;g<10;g++)if((year.FrozenGroups&(1u<<g))==0){
            int kind=g==0?4:1+(g-1)/3,cup=g==0?-1:(g-1)%3;
            if(kind==3&&(context.Image.Full.Phase.Cups[cup].Stages&1)==0)continue;
            if(kind==3&&!scores.ContainsKey(cup)){
                scoreRequest=(req.Generation,req.NativeEpoch,req.CommandSerial,cup,req.Events);
                GroupCommand(req,3,cup,0,6);return;
            }
            var group=Quote(context,g);if(group is null)continue;
            Need(pending is null,"previous quote receipt has not been published");
            offer=group;offeredSource=context;
            GroupCommand(req,kind,cup,group.Quotes.Length,2,group);return;
        }
        bool finals=context.Image.Full.Phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23);
        for(int g=0;g<10;g++)if((year.FrozenGroups&(1u<<g))!=0){
            int kind=g==0?4:1+(g-1)/3,cup=g==0?-1:(g-1)%3;
            if(kind==2&&!finals||kind==3&&(context.Image.Full.Phase.Cups[cup].Stages&1)==0)continue;
            int first=g==0?0:512+(g-1)*36,count=g==0?year.InitialCount:36;
            if(Enumerable.Range(first,count).Any(i=>year.AwardAt(i) is {Reason:1,Paid:0})){
                GroupCommand(req,kind,cup,0,5);return;
            }
        }
        Reply(req,1);
    }
    internal void Tick()
    {
        if(Problem is not null)return;
        try{
            byte[] h=read(control,80);Need(h.Length==80&&U(h,0)==1&&U(h,4)==UefaPrivateMoneyTransport.Size,"control ABI");
            if(U(h,8)==0)return;
            int phase=I(h,16);
            if(phase<0)throw new InvalidDataException("Native money operation held: "+phase);
            if(U(h,12)==0){
                if(phase==5){Need(pending is null,"native finished before pending facts published");saves.MoneyPending=false;}
                return;
            }
            if(phase is 0 or 5||I(h,56)!=0)return;
            saves.MoneyPending=true;var req=UefaPrivateMoneyTransport.Read(read,control);
            var key=(req.Generation,req.NativeEpoch,req.CommandSerial,req.Phase,req.Events);if(handled==key)return;
            if(lifecycle!=(req.Generation,req.NativeEpoch)){
                Need(pending is null,"new native lifecycle discarded held facts");
                lifecycle=(req.Generation,req.NativeEpoch);scores.Clear();tvSnapshot=null;offer=null;offeredSource=null;scoreRequest=null;
            }
            var context=Context(req);
            if(req.Phase==1)Ready(context);
            else if(req.Phase==2){
                Need(offer is not null&&offeredSource is not null&&pending is null,"unexpected converted quote");
                var original=offeredSource!.Request;
                Need(req.Kind==offer!.Kind&&req.Cup==offer.Cup&&req.Count==offer.Quotes.Length&&req.FactsSha256==offer.FactsSha256
                    &&req.Generation==original.Generation&&req.NativeEpoch==original.NativeEpoch&&req.CommandSerial==original.CommandSerial
                    &&req.Events==original.Events&&req.ReadCaptured().AsSpan().SequenceEqual(original.ReadCaptured()),"converted quote does not match held approved proposal");
                pending=UefaModernFinancialFacts.RetainForCommit(offeredSource.State,offeredSource.Image.Full,rateBytes,approvalBytes,offer,req.ReadQuotes());
                validateHeld(req);write(control+144,Convert.FromHexString(pending.AcknowledgementSha256));Reply(req,3);
            }else if(req.Phase==3){
                if(pending is not null){
                    var stored=UefaModernFinancialFacts.Find(context.State,pending.Season,pending.Kind,pending.Cup);
                    Need(stored is not null&&stored.AcknowledgementSha256==pending.AcknowledgementSha256,"native committed result lacks exact retained publication");
                    pending=null;offer=null;offeredSource=null;
                }
                Reply(req,4);
                if(req.Result==0){Problem="Native partial payment retained: "+req.Credits+" credits; gameplay remains held";log(Problem);}
            }else if(req.Phase==4){
                Need(scoreRequest is { } s&&s.Gen==req.Generation&&s.Epoch==req.NativeEpoch&&s.Serial==req.CommandSerial
                    &&s.Cup==req.Cup&&req.Kind==3&&s.Events==req.Events,"unrequested phase score response");
                scores[req.Cup]=req.ReadScores();scoreRequest=null;Reply(req,7);
            }
            handled=key;
        }catch(Exception error){
            Problem=error.GetBaseException().Message;saves.MoneyPending=true;log("UEFA money owner blocked: "+Problem);
            // A semantic rejection at quote phase lets native cancel ONLY its
            // uncommitted draft. Missing/changed source is never an ACK to pay.
            byte[] h=read(control,80);
            if(h.Length==80&&U(h,0)==1&&U(h,4)==UefaPrivateMoneyTransport.Size&&U(h,12)==1&&I(h,16) is >=1 and <=4&&I(h,56)==0)
                write(control+UefaPrivateMoneyTransport.Decision,BitConverter.GetBytes(-1));
        }
    }
}
