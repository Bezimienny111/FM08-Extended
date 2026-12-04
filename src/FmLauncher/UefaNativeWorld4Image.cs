using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace FmLauncher;

// Required modern-money ABI4. This typed transport does not activate native
// payments or install hooks. World3/Finance1 retain their original decoder.
// The owner must additionally replay approved policy2 quotes from retained
// facts before accepting payment proposals; a hash alone is not that proof.
internal sealed class UefaNativeWorld4Image
{
    internal const int FullOffset=32,FinanceOffset=64404,ByteLength=8227540;
    private readonly byte[] bytes;
    internal byte[] Bytes=>bytes.ToArray();
    internal UefaNativeFullImage Full {get;}
    internal UefaNativeFinance2Image Finance {get;}
    internal int Season=>Full.Season;
    internal uint Epoch=>Full.Epoch;
    internal ulong Watermark=>Full.Watermark;
    internal string LogicalSha256 {get;}
    private UefaNativeWorld4Image(byte[] b,UefaNativeFullImage full,UefaNativeFinance2Image finance)
    {
        bytes=b;Full=full;Finance=finance;
        using var hash=IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
        hash.AppendData(Encoding.ASCII.GetBytes(full.LogicalSha256));
        hash.AppendData(b.AsSpan(FinanceOffset));
        LogicalSha256=Convert.ToHexString(hash.GetHashAndReset()).ToLowerInvariant();
    }
    private static void Need([DoesNotReturnIf(false)] bool ok,string message)
    {if(!ok)throw new InvalidDataException("UEFA modern financial world: "+message);}
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    internal static (uint Epoch,uint Watermark,int Season) Header(byte[] input)
    {
        Need(input is {Length:ByteLength},"exact ABI4 frame length");
        Need(U(input,0)==4&&U(input,4)==ByteLength&&U(input,24)==2&&U(input,28)==0,"ABI/bytes/required policy/reserved");
        var full=UefaNativeFullImage.Header(input.AsSpan(FullOffset,UefaNativeFullImage.ByteLength).ToArray());
        Need(U(input,8)==full.Epoch&&U(input,12)==full.Watermark&&U(input,16)==full.Season,"nested identity/watermark");
        return full;
    }
    internal static UefaNativeWorld4Image Read(byte[] input,UefaDomainState context)
    {
        Header(input);byte[] b=input.ToArray();
        var full=UefaNativeFullImage.Read(b.AsSpan(FullOffset,UefaNativeFullImage.ByteLength).ToArray(),context.Seeding,true);
        var finance=UefaNativeFinance2Image.Read(b.AsSpan(FinanceOffset,UefaNativeFinance2Image.ByteLength).ToArray());
        Need(U(b,20)==finance.Events&&finance.Events<=full.RetiredEvents,"financial events already counted in whole watermark");
        var years=finance.Years;
        if(years.Length==0){
            Need(full.InitialQualifyingPending&&full.RetiredEvents==0&&full.Phase.Watermark==0,
                "empty archive only before first earned league phases");
        }else{
            Need(!full.InitialQualifyingPending&&years[^1].Season==full.Season,"active financial season");
            Need(years[^1].PhaseUids.SequenceEqual(full.Phase.Cups.SelectMany(c=>c.Slots)),"current canonical108 differs from native phases");
            foreach(var year in years){
                var plans=(context.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).Where(p=>p.Season==year.Season).ToArray();
                Need(plans.Length==1,"missing unique retained initial allocation");
                int[] initial=plans[0].Entrants.Select(e=>e.TeamUid).Distinct().Order().ToArray();
                Need(year.InitialUids.SequenceEqual(initial),"initial award cohort differs from actual annual allocation");
                var pairs=full.Phase.Cups.Select(c=>context.Draws.PairTables.Where(p=>p.Stage==new UefaStageKey(c.Uid,year.Season,0)).ToArray()).ToArray();
                Need(pairs.All(p=>p.Length==1&&p[0].SlotTeamUids.Length==36)
                    &&year.PhaseUids.SequenceEqual(pairs.SelectMany(p=>p[0].SlotTeamUids)),"historical canonical108 differs from retained earned draw");
                var run=(context.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>()).SingleOrDefault(s=>s.Season==year.Season);
                Need(run is not null,"financial year lacks retained qualifying route/results");
                UefaQualifyingSeason.Validate(plans[0],run);
                if((year.FrozenGroups&1)!=0)Need(run.Rounds.All(r=>r.Results is not null),"qualification fees before routes resolved");
                for(int c=0;c<3;c++)if((year.FrozenGroups&(1u<<(7+c)))!=0)
                    Need(year.Season==full.Season?(full.Phase.Cups[c].Stages&1)!=0:
                        context.Runs.Stages.Any(s=>s.Key==new UefaStageKey(full.Phase.Cups[c].Uid,year.Season,0)&&s.Progress==UefaStageProgress.Completed),
                        "rank award before completed league phase");
            }
        }
        UefaModernFinancialFacts.Validate(context,full,finance);
        return new(b,full,finance);
    }
    internal UefaNativeCheckpoint Checkpoint(uint? nativeSaveDate=null)=>new(4,Season,Epoch,Watermark,
        Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant(),bytes.ToArray()){NativeSaveDate=nativeSaveDate};
    internal static UefaNativeWorld4Image FromCheckpoint(UefaNativeCheckpoint saved,UefaDomainState context)
    {
        Need(saved.Schema==4&&saved.Image is not null&&saved.Sha256 is not null
            &&saved.Sha256.Equals(Convert.ToHexString(SHA256.HashData(saved.Image)),StringComparison.OrdinalIgnoreCase),"schema/digest");
        var image=Read(saved.Image,context);
        Need(saved.Season==image.Season&&saved.SourceEpoch==image.Epoch&&saved.EventWatermark==image.Watermark,"checkpoint identity");
        // Read above already validated these exact nested bytes against this
        // context. Only the saved date is external to that validated image.
        UefaNativeFullImage.ValidateNativeSaveDate(saved.NativeSaveDate);
        return image;
    }
    internal UefaDomainState Project(UefaDomainState state,uint? nativeSaveDate=null)
        =>ProjectFromVerifiedPrevious(state,state.Runs.NativeCheckpoint is {Schema:4} old?FromCheckpoint(old,state):null,nativeSaveDate);
    // Fresh retained facts make the old financial image intentionally invalid
    // against the NEW fact store (it has not frozen those groups yet). Authenticate
    // the previous image BEFORE attaching new facts; bind that typed image to the
    // exact old checkpoint here instead of replaying it against future receipts.
    internal UefaDomainState ProjectFromVerifiedPrevious(UefaDomainState state,UefaNativeWorld4Image? previous,uint? nativeSaveDate=null)
    {
        var old=state.Runs.NativeCheckpoint;
        Need(old is null&&previous is null||old is {Schema:4}&&previous is not null
            &&old.Season==previous.Season&&old.SourceEpoch==previous.Epoch&&old.EventWatermark==previous.Watermark
            &&old.Sha256.Equals(Convert.ToHexString(SHA256.HashData(previous.bytes)),StringComparison.OrdinalIgnoreCase),
            "projection requires the exact authenticated previous modern checkpoint");
        var result=Full.Project(state with{Runs=state.Runs with{NativeCheckpoint=null}},nativeSaveDate);
        var saved=old is {Schema:4}&&previous!.LogicalSha256==LogicalSha256
            ?old with{NativeSaveDate=nativeSaveDate??old.NativeSaveDate}
            :Checkpoint(nativeSaveDate??old?.NativeSaveDate) with{Extra=old?.Extra};
        return result with{Runs=result.Runs with{NativeCheckpoint=saved}};
    }
    internal static void ValidateProjection(UefaDomainState state)
    {
        var saved=state.Runs.NativeCheckpoint!;var image=FromCheckpoint(saved,state);
        UefaNativeFullImage.ValidateProjection(state with{Runs=state.Runs with{NativeCheckpoint=image.Full.Checkpoint(saved.NativeSaveDate)}},true);
    }
    internal uint NewFinancialEventsSince(UefaNativeWorld4Image previous)
    {
        Need(previous is not null&&Watermark>=previous.Watermark,"world watermark regression");
        uint added=Finance.NewEventsSince(previous.Finance);
        Need(Watermark-previous.Watermark>=added,"financial event missing from whole watermark");return added;
    }
}
