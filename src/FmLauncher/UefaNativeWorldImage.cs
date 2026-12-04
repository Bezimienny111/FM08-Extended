using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace FmLauncher;

// Explicit required-money ABI3. Legacy Full2 is retained as a nested sporting
// frame; there is no implicit downgrade that could lose returned-credit flags.
// This decoder alone does not enable or install a new save/load channel.
internal sealed class UefaNativeWorldImage
{
    internal const int ByteLength=1064944,FullOffset=32,FinanceOffset=64404;
    private readonly byte[] bytes;
    internal byte[] Bytes=>bytes.ToArray();
    internal UefaNativeFullImage Full {get;}
    internal UefaNativeFinanceStateImage Finance {get;}
    internal int Season=>Full.Season;
    internal uint Epoch=>Full.Epoch;
    internal ulong Watermark=>Full.Watermark;
    internal string LogicalSha256=>Convert.ToHexString(SHA256.HashData(
        Encoding.ASCII.GetBytes(Full.LogicalSha256).Concat(Finance.Bytes).ToArray())).ToLowerInvariant();
    private UefaNativeWorldImage(byte[] b,UefaNativeFullImage full,UefaNativeFinanceStateImage finance)
    {bytes=b;Full=full;Finance=finance;}
    private static void Need([DoesNotReturnIf(false)] bool value,string reason)
    {if(!value)throw new InvalidDataException("UEFA required financial world: "+reason);}
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    internal static (uint Epoch,uint Watermark,int Season) Header(byte[] input)
    {
        Need(input is {Length:ByteLength},"exact frame length");
        Need(U(input,0)==3&&U(input,4)==ByteLength&&U(input,24)==1&&U(input,28)==0,"ABI/bytes/flags/reserved");
        var full=UefaNativeFullImage.Header(input.AsSpan(FullOffset,UefaNativeFullImage.ByteLength).ToArray());
        Need(U(input,8)==full.Epoch&&U(input,12)==full.Watermark&&U(input,16)==full.Season,"nested identity/watermark");
        return full;
    }
    internal static UefaNativeWorldImage Read(byte[] input,UefaDomainState context)
    {
        Header(input);byte[] b=input.ToArray();
        var full=UefaNativeFullImage.Read(b.AsSpan(FullOffset,UefaNativeFullImage.ByteLength).ToArray(),context.Seeding,true);
        var finance=UefaNativeFinanceStateImage.Read(b.AsSpan(FinanceOffset,UefaNativeFinanceStateImage.ByteLength).ToArray());
        Need(U(b,20)==finance.Events&&finance.Events<=full.RetiredEvents,"financial cumulative events are already in whole watermark");
        var years=finance.Years;
        if(years.Length==0){
            Need(full.RetiredEvents==0&&full.Phase.Watermark==0&&(full.InitialQualifyingPending
                ||full.Watermark==0&&full.Annual is null&&full.AnnualFlags==0),
                "missing archive outside untouched or pending first-qualification bootstrap");
        }else{
            Need(years[^1].Season==full.Season,"financial year differs from active phases");
            Need(years[^1].TeamUids.SequenceEqual(full.Phase.Cups.SelectMany(c=>c.Slots)),"current financial canonical108 differs from phases");
            foreach(var year in years){
                var pairs=full.Phase.Cups.Select(c=>context.Draws.PairTables.Where(p=>p.Stage.CompetitionUid==c.Uid
                    &&p.Stage.Season==year.Season&&p.Stage.Stage==0).ToArray()).ToArray();
                Need(pairs.All(p=>p.Length==1&&p[0].SlotTeamUids.Length==36),"archive year lacks retained exact three phase fields");
                Need(year.TeamUids.SequenceEqual(pairs.SelectMany(p=>p[0].SlotTeamUids)),"historical financial field differs from retained draw");
                if(year.Season<full.Season)foreach(var cup in full.Phase.Cups.Take(2))
                    Need(context.Runs.Stages.Any(s=>s.Key==new UefaStageKey(cup.Uid,year.Season,5)
                        &&s.Progress==UefaStageProgress.Completed),"archived paid TV lacks retained completed final");
            }
            var latest=years[^1];byte[] y=latest.Bytes;
            if((latest.Flags&4)!=0){
                var cl=full.Phase.Cups[0];Need((cl.Stages&1)!=0,"CL TV facts require completed league ranking");
                int[] ranked=cl.Bracket.Skip(2).Take(36).ToArray();
                for(int i=0;i<36;i++)Need(U(y,1740+24+i*16+12)==Array.IndexOf(ranked,latest.TeamUids[i])+1,
                    "CL TV position differs from frozen native final table");
            }
            if((latest.Flags&8)!=0){
                var el=full.Phase.Cups[1];Need((el.Stages&16)!=0,"EL TV field requires resolved semifinal winners");
                foreach(var round in new[]{(16,4,3268,8),(20,2,3300,4),(22,1,3316,2)}){
                    int[] actual=Enumerable.Range(round.Item1,round.Item2).SelectMany(t=>{
                        var sides=UefaNativeRuntimeImage.Sides(el,t);return new[]{sides.Home,sides.Away};}).ToArray();
                    int[] frozen=Enumerable.Range(0,round.Item4).Select(i=>(int)U(y,round.Item3+i*4)).ToArray();
                    Need(actual.ToHashSet().SetEquals(frozen),"EL TV field differs from native quarter/semi/final participants");
                }
            }
            for(int c=0;c<2;c++)if(Enumerable.Range(c*36,36).Any(i=>(U(y,16+i*16)&2)!=0))
                Need((full.Phase.Cups[c].Stages&32)!=0,"TV credit before native final completion");
        }
        return new(b,full,finance);
    }
    internal UefaNativeCheckpoint Checkpoint(uint? nativeSaveDate=null)=>new(3,Season,Epoch,Watermark,
        Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant(),bytes.ToArray()){NativeSaveDate=nativeSaveDate};
    internal static UefaNativeWorldImage FromCheckpoint(UefaNativeCheckpoint saved,UefaDomainState context)
    {
        Need(saved.Schema==3&&saved.Image is not null&&saved.Sha256 is not null
            &&saved.Sha256.Equals(Convert.ToHexString(SHA256.HashData(saved.Image)),StringComparison.OrdinalIgnoreCase),"schema/digest");
        var image=Read(saved.Image,context);
        Need(saved.Season==image.Season&&saved.SourceEpoch==image.Epoch&&saved.EventWatermark==image.Watermark,"checkpoint identity");
        // Reuse full save-date validation, without downgrading the saved value.
        UefaNativeFullImage.FromCheckpoint(image.Full.Checkpoint(saved.NativeSaveDate),context.Seeding,true);
        return image;
    }
    internal UefaDomainState Project(UefaDomainState state,uint? nativeSaveDate=null)
    {
        var old=state.Runs.NativeCheckpoint;
        var result=Full.Project(state with{Runs=state.Runs with{NativeCheckpoint=null}},nativeSaveDate);
        var saved=old is {Schema:3}&&FromCheckpoint(old,state).LogicalSha256==LogicalSha256
            ?old with{NativeSaveDate=nativeSaveDate??old.NativeSaveDate}
            :Checkpoint(nativeSaveDate??old?.NativeSaveDate) with{Extra=old?.Extra};
        return result with{Runs=result.Runs with{NativeCheckpoint=saved}};
    }
    internal static void ValidateProjection(UefaDomainState state)
    {
        var saved=state.Runs.NativeCheckpoint!;var image=FromCheckpoint(saved,state);
        UefaNativeFullImage.ValidateProjection(state with{Runs=state.Runs with{
            NativeCheckpoint=image.Full.Checkpoint(saved.NativeSaveDate)}},true);
    }
    internal uint NewFinancialEventsSince(UefaNativeWorldImage previous)
    {
        // A legitimate reload changes process epoch; the publisher separately
        // authenticates that fresh epoch and the persistent career/world.
        Need(previous is not null&&Watermark>=previous.Watermark,"world watermark regression");
        uint added=Finance.NewEventsSince(previous.Finance);
        Need(Watermark-previous.Watermark>=added,"financial events absent from cumulative native watermark");
        return added;
    }
}
