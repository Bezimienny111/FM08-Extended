using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

namespace FmLauncher;

// Explicit opt-in ABI2. ABI1 channels keep their old lengths/guards until the
// producer AND both native/managed load barriers are switched together. This
// decoder has no process IO, RNG, allocation of country places or file hooks.
internal sealed class UefaNativeFullImage
{
    internal const int ByteLength=64372,PhaseOffset=24,AnnualOffset=33348,ProposalOffset=59312,PlansOffset=61060;
    internal byte[] Bytes {get;}
    internal int Season {get;}
    internal uint RetiredEvents {get;}
    internal uint AnnualFlags {get;}
    internal bool InitialQualifyingPending=>(AnnualFlags&5)==4;
    internal bool HasExplicitHolderProvenance=>(AnnualFlags&4)!=0;
    internal ulong Watermark {get;}
    internal uint Epoch=>Phase.Epoch;
    internal UefaNativeRuntimeImage Phase {get;}
    internal UefaNativeQualifyingImage? Annual {get;}
    internal string LogicalSha256=>Convert.ToHexString(SHA256.HashData(Bytes.AsSpan(8,16).ToArray()
        .Concat(Encoding.ASCII.GetBytes(Phase.LogicalSha256)).Concat(Bytes.Skip(AnnualOffset)).ToArray()));

    private UefaNativeFullImage(byte[] bytes,int season,uint retired,uint flags,ulong watermark,
        UefaNativeRuntimeImage phase,UefaNativeQualifyingImage? annual)
    {Bytes=bytes;Season=season;RetiredEvents=retired;AnnualFlags=flags;Watermark=watermark;Phase=phase;Annual=annual;}
    private static void Need([DoesNotReturnIf(false)] bool value,string reason)
    {if(!value)throw new InvalidDataException("UEFA full native checkpoint: "+reason);}

    internal static (uint Epoch,uint Watermark,int Season) Header(byte[] input)
    {
        Need(input is not null&&input.Length==ByteLength,"wrong complete frame length");
        uint U(int at)=>BinaryPrimitives.ReadUInt32LittleEndian(input.AsSpan(at,4));
        Need(U(0)==2&&U(4)==ByteLength&&U(8) is >=1900 and <=2200,"unsupported full ABI or phase year");
        Need(U(PhaseOffset)==1&&U(PhaseOffset+4)==UefaNativeRuntimeImage.ByteLength,"invalid nested phase transport");
        return(U(PhaseOffset+80),U(20),(int)U(8));
    }

    internal static UefaNativeFullImage Read(byte[] input,UefaSeedingBook seeding,bool allowInitialQualifying=false)
    {
        var header=Header(input);byte[] bytes=input.ToArray();
        int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(bytes.AsSpan(at,4));
        uint U(int at)=>BinaryPrimitives.ReadUInt32LittleEndian(bytes.AsSpan(at,4));
        bool Zero(int at,int count)=>bytes.AsSpan(at,count).IndexOfAnyExcept((byte)0)<0;
        uint flags=U(16);bool initial=(flags&4)!=0;
        Need(flags is 0 or 2 or 3||allowInitialQualifying&&flags is 4 or 6 or 7,"invalid attempted/active flags or unsupported initial mode");
        var phase=UefaNativeRuntimeImage.Read(bytes.AsSpan(PhaseOffset,UefaNativeRuntimeImage.ByteLength).ToArray());
        if(initial&&(flags&1)==0)Need(U(12)==0&&phase.Watermark==0&&phase.Cups.All(c=>c.Stages==0&&c.Events.Length==0
            &&c.CompletedWinners==0),"fresh qualifying bootstrap cannot invent preceding finals/events");
        UefaNativeQualifyingImage? annual=null;ulong watermark=(ulong)U(12)+phase.Watermark;
        if(I(AnnualOffset)!=0){
            int year=I(AnnualOffset+8);
            Need(year==header.Season+(initial||(flags&1)!=0?0:1),"phase/qualifier year mismatch");
            var plans=(seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).Where(p=>p.Season==year).ToArray();
            Need(plans.Length==1,"missing unique frozen domestic allocation for annual native data");
            var previous=(seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>()).SingleOrDefault(s=>s.Season==year);
            annual=UefaNativeQualifyingImage.Read(bytes.AsSpan(AnnualOffset,UefaNativeQualifyingImage.ByteLength).ToArray(),plans[0],previous);
            watermark+=1+annual.Revision+((flags&2)!=0?1u:0u)+((flags&1)!=0?1u:0u);
            if((flags&1)==0&&!initial){
                Need(phase.Cups.All(c=>c.Stages==63&&c.CompletedWinners==23),"annual qualifiers require all preceding finals");
                for(int c=0;c<3;c++)Need(plans[0].Holders.Single(h=>h.Title==(UefaQualifyingCup)c).TeamUid
                    ==phase.Cups[c].Winners[22],"annual allocation does not belong to these previous final winners");
            }
        }else Need((flags==0||initial&&flags==4)&&Zero(AnnualOffset,UefaNativeQualifyingImage.ByteLength),"orphan annual flags or nonempty absent qualifier data");
        Need(watermark<=uint.MaxValue&&watermark==header.Watermark,"cumulative event watermark mismatch");
        if((flags&2)==0){
            if(initial&&annual is not null){
                var plan=(seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).Single(p=>p.Season==annual.State.Season);
                int holder=plan.Holders.Single(h=>h.Title==UefaQualifyingCup.Champions).TeamUid;
                Need(I(ProposalOffset)==1&&I(ProposalOffset+4)==header.Season&&I(ProposalOffset+8)==holder&&holder>0
                    &&Zero(ProposalOffset+12,ByteLength-ProposalOffset-12),"initial pending proposal must retain only the authenticated CL holder");
            }else Need(Zero(ProposalOffset,ByteLength-ProposalOffset),"proposal exists without a spent draw attempt");
        }
        else {
            Need(annual is not null&&I(AnnualOffset+100)==0x7FFFF&&I(ProposalOffset)==1
                &&I(ProposalOffset+4)==annual.State.Season,"phase proposal requires completed qualifiers in the same year");
            var plan=(seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).Single(p=>p.Season==annual!.State.Season);
            bool minimalPolicy=(I(PlansOffset+1044)&0x200)!=0;
            if(initial||minimalPolicy)Need(I(ProposalOffset+8)==plan.Holders.Single(h=>h.Title==UefaQualifyingCup.Champions).TeamUid,
                "initial attempted draw loses the retained CL holder");
            // One owned read, one frozen annual metadata block for all3 cups.
            // Encode validates the COMPLETE source/identity/ranking evidence;
            // every cup still checks its own entrants against that same block.
            // No cache survives this invocation or accepts another frame/book.
            int[][]? metadataClubs=null;
            if(plan.DrawClubs is not null){
                byte[] metadata=UefaNativeQualifyingMetadata.Encode(plan);
                int count=BinaryPrimitives.ReadInt32LittleEndian(metadata.AsSpan(12,4));
                metadataClubs=Enumerable.Range(0,count).Select(n=>Enumerable.Range(0,4)
                    .Select(k=>BinaryPrimitives.ReadInt32LittleEndian(metadata.AsSpan(16+n*16+k*4,4))).ToArray()).ToArray();
            }
            for(int c=0;c<3;c++){
                int at=PlansOffset+c*1104,games=c==2?6:8,uid=phase.Cups[c].Uid;
                int policy=I(at+1044),domesticPairs=(policy&0x00FF0000)>>16;
                bool countryException=(policy&0x100)!=0;
                Need(((policy&0x200)!=0)==minimalPolicy
                    &&policy==(0x3F|(minimalPolicy?0x200:0)|(countryException?0x100:0)|(domesticPairs<<16))
                    &&(countryException?minimalPolicy&&domesticPairs>=1&&domesticPairs<=18*games&&(flags&1)!=0:domesticPairs==0),
                    "unknown phase-draw policy bits or uncommitted exception receipt");
                Need(I(at)==uid&&I(at+4)==0&&I(at+8)==36&&I(at+12)==games&&I(at+16)==36
                    &&I(at+1048)==1&&I(at+1052)==(c==2?6:4)&&I(at+1056)==(c==2?6:9)
                    &&I(at+1060)==(c==2?1:2)&&I(at+1064)==(c==2?-1:1)
                    &&I(at+1068)==games/2&&I(at+1072)==2&&I(at+1092)==(c==0?1:0)
                    &&I(at+1096)==(countryException?games:0)&&I(at+1100)==2,"invalid frozen phase plan dimensions or association constraints");
                var field=UefaQualifyingSeason.Field(plan,annual!.State,new((UefaQualifyingCup)c,
                    UefaQualifyingPath.Main,UefaQualifyingRound.LeaguePhase));
                var teams=Enumerable.Range(0,36).Select(t=>Enumerable.Range(0,4)
                    .Select(k=>I(ProposalOffset+8+(c*36+t)*16+k*4)).ToArray()).ToArray();
                Need(field is {Length:36}&&teams.Select(t=>t[0]).ToHashSet().SetEquals(field)
                    &&teams.Select(t=>t[0]).Distinct().Count()==36&&teams.All(t=>t[0]>0&&t[1]>0&&t[2]>=0)
                    &&teams.Select(t=>t[3]).Order().SequenceEqual(Enumerable.Range(1,36))
                    &&teams.OrderBy(t=>t[3]).Select(t=>t[2]).SequenceEqual(teams.Select(t=>t[2]).OrderDescending()),
                    "proposal differs from actual qualified field or frozen coefficient order");
                if(metadataClubs is not null){
                    var clubs=metadataClubs;
                    foreach(var t in teams){
                        var club=clubs.SingleOrDefault(row=>row[0]==t[0]);
                        Need(club is not null&&t[1]==club[1]&&t[2]==club[2]
                            &&t[3]==1+clubs.Count(other=>other[3]<club[3]&&teams.Any(s=>s[0]==other[0])),
                            "phase proposal differs from frozen qualifying association, coefficient or D.8 order");
                    }
                }
                uint bits=U(ProposalOffset+1736+c*4);Need(bits<=4095,"invalid future bracket decisions");
                for(int day=0;day<16;day++)for(int slot=0;slot<64;slot++){
                    int other=(sbyte)bytes[at+20+day*64+slot];
                    if(day>=games||slot>=36){Need(other==0,"nonempty unused phase matrix");continue;}
                    Need(Math.Abs(other) is >=1 and <=36&&Math.Abs(other)!=slot+1
                        &&(sbyte)bytes[at+20+day*64+Math.Abs(other)-1]==-Math.Sign(other)*(slot+1),
                        "invalid reciprocal signed phase matrix");
                }
                if((flags&1)==0)continue;
                Need(phase.Cups[c].Slots.ToHashSet().SetEquals(field!)&&phase.Cups[c].PairBits==bits,"active phase does not match earned field/decisions");
                var nations=teams.ToDictionary(t=>t[0],t=>t[1]);int actualDomestic=0;
                for(int slot=0;slot<36;slot++){
                    var row=phase.Cups[c].Seeds.Single(s=>s[0]==phase.Cups[c].Slots[slot]);
                    var t=teams.Single(t=>t[0]==row[0]);
                    Need(row[9]==t[2]&&row[10]==t[3],"active phase coefficient metadata changed");
                    var opponents=Enumerable.Range(0,games).Select(day=>Math.Abs((sbyte)bytes[at+20+day*64+slot])-1).ToArray();
                    foreach(int other in opponents)if(other>slot&&nations[phase.Cups[c].Slots[other]]==nations[row[0]])actualDomestic++;
                    Need(opponents.Where(other=>nations[phase.Cups[c].Slots[other]]!=nations[row[0]])
                        .GroupBy(other=>nations[phase.Cups[c].Slots[other]]).All(g=>g.Count()<=2),
                        "phase exception cannot relax foreign-association opponent limit");
                    for(int day=0;day<games;day++)Need(row[11+day]==phase.Cups[c].Slots[opponents[day]],
                        "active phase uses a different fixed opponent matrix");
                }
                Need(actualDomestic==domesticPairs,"persisted minimal-country count differs from actual phase fixtures");
            }
        }
        return new(bytes,header.Season,U(12),flags,watermark,phase,annual);
    }

    internal UefaNativeCheckpoint Checkpoint(uint? nativeSaveDate=null)=>new(2,Season,Epoch,Watermark,
        Convert.ToHexString(SHA256.HashData(Bytes)).ToLowerInvariant(),Bytes.ToArray()){NativeSaveDate=nativeSaveDate};
    internal static UefaNativeFullImage FromLegacy(UefaNativeCheckpoint saved,UefaSeedingBook seeding)
    {
        Need(saved.Schema==1&&(seeding.AnnualAccessPlans?.Length??0)==0&&(seeding.QualifyingSeasons?.Length??0)==0,
            "legacy image cannot supply omitted annual allocations or qualifying results");
        var phase=UefaNativeRuntimeImage.FromCheckpoint(saved);var bytes=new byte[ByteLength];
        void U(int at,uint value)=>BinaryPrimitives.WriteUInt32LittleEndian(bytes.AsSpan(at,4),value);
        U(0,2);U(4,ByteLength);U(8,checked((uint)saved.Season));U(20,checked((uint)phase.Watermark));
        phase.Bytes.CopyTo(bytes,PhaseOffset);
        return Read(bytes,seeding);
    }
    internal static UefaNativeFullImage FromCheckpoint(UefaNativeCheckpoint saved,UefaSeedingBook seeding,bool allowInitialQualifying=false)
    {
        Need(saved.Schema==2&&saved.Image is not null&&saved.Sha256 is not null
            &&saved.Sha256.Equals(Convert.ToHexString(SHA256.HashData(saved.Image)),StringComparison.OrdinalIgnoreCase),"schema/digest mismatch");
        var image=Read(saved.Image,seeding,allowInitialQualifying);
        Need(saved.Season==image.Season&&saved.SourceEpoch==image.Epoch&&saved.EventWatermark==image.Watermark,"checkpoint identity mismatch");
        ValidateNativeSaveDate(saved.NativeSaveDate);
        return image;
    }
    // Shared scalar guard. A caller that has already validated the exact nested
    // Full image need not serialize, hash and decode that image again merely
    // to validate the optional date. This grants no image-validation bypass.
    internal static void ValidateNativeSaveDate(uint? value)
    {
        if(value is uint date){
            int year=(int)(date>>16),day=(int)(date&65535);
            Need(year is >=1900 and <=2200&&day<(DateTime.IsLeapYear(year)?366:365),"invalid native save date");
        }
    }

    internal UefaDomainState Project(UefaDomainState state,uint? nativeSaveDate=null)
    {
        var old=state.Runs.NativeCheckpoint;
        // Caller must already freeze the actual new-year pair tables, draw
        // coefficients AND native dates. Never synthesize calendar dates here.
        // Initial config still carries technical draw-template slots, not an
        // earned league-phase field. Never publish those as actual entrants.
        bool InitialStage(UefaStageKey key)=>key.Season==Season&&key.Stage<6&&Phase.Cups.Any(c=>c.Uid==key.CompetitionUid);
        var result=InitialQualifyingPending?state with{
            Runs=state.Runs with{NativeCheckpoint=null,Stages=state.Runs.Stages.Where(s=>!InitialStage(s.Key)).ToArray()},
            Draws=state.Draws with{
                PairTables=state.Draws.PairTables.Where(p=>!InitialStage(p.Stage)).ToArray(),
                Fixtures=state.Draws.Fixtures.Where(f=>!InitialStage(f.Key.Stage)).ToArray(),
                Bindings=state.Draws.Bindings.Where(b=>!InitialStage(b.Target)&&!InitialStage(b.Source)).ToArray()},
            Discipline=state.Discipline with{Totals=state.Discipline.Totals.Where(t=>!InitialStage(t.Stage)).ToArray(),
                AppliedFixtures=state.Discipline.AppliedFixtures.Where(m=>!InitialStage(m.Stage)).ToArray()},
            Seeding=state.Seeding with{Seated=state.Seeding.Seated.Where(s=>s.Season!=Season).Concat(Annual is null
                    ?Array.Empty<UefaSeatedEntrant>():state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==Season).Entrants).ToArray(),
                Tables=state.Seeding.Tables.Where(t=>t.CalculationSeason!=Season||t.Purpose!=UefaRankingPurpose.Draw).ToArray()}
        }:Phase.Project(state with{Runs=state.Runs with{NativeCheckpoint=null}},Season,nativeSaveDate);
        if(Annual is not null){
            var history=(result.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>())
                .Where(s=>s.Season!=Annual.State.Season).Append(Annual.State).OrderBy(s=>s.Season).ToArray();
            result=result with{Seeding=result.Seeding with{QualifyingSeasons=history}};
        }
        var checkpoint=old is {Schema:2}&&FromCheckpoint(old,state.Seeding).LogicalSha256==LogicalSha256
            ?old with{NativeSaveDate=nativeSaveDate??old.NativeSaveDate}
            :Checkpoint(nativeSaveDate??old?.NativeSaveDate) with{Extra=old?.Extra};
        return result with{Runs=result.Runs with{NativeCheckpoint=checkpoint}};
    }

    internal static void ValidateProjection(UefaDomainState state,bool allowInitialQualifying=false)
    {
        var saved=state.Runs.NativeCheckpoint!;var image=FromCheckpoint(saved,state.Seeding,allowInitialQualifying);
        // Reuse the independent ABI1 phase validation without pretending its
        // phase-only event count is the cumulative cross-year watermark.
        var phaseState=state with{Runs=state.Runs with{NativeCheckpoint=image.Phase.Checkpoint(image.Season)
            with{NativeSaveDate=saved.NativeSaveDate}}};
        if(image.InitialQualifyingPending){
            bool InitialStage(UefaStageKey key)=>key.Season==image.Season&&key.Stage<6&&image.Phase.Cups.Any(c=>c.Uid==key.CompetitionUid);
            Need(!state.Runs.Stages.Any(s=>InitialStage(s.Key))&&!state.Draws.PairTables.Any(p=>InitialStage(p.Stage))
                &&!state.Draws.Fixtures.Any(f=>InitialStage(f.Key.Stage))
                &&(image.Annual is not null||!state.Seeding.Seated.Any(s=>s.Season==image.Season))
                &&!state.Discipline.Totals.Any(t=>InitialStage(t.Stage))&&!state.Discipline.AppliedFixtures.Any(m=>InitialStage(m.Stage)),
                "initial qualifier bootstrap exposes unearned template phase entrants/results");
        }else UefaNativeRuntimeImage.ValidateProjection(phaseState);
        if(image.Annual is not null){
            var plan=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==image.Annual.State.Season);
            var run=state.Seeding.QualifyingSeasons?.SingleOrDefault(s=>s.Season==plan.Season);
            Need(run is not null&&UefaNativeQualifyingImage.Encode(plan,run).SequenceEqual(image.Annual.Bytes),"managed qualifying state differs from native checkpoint");
        }
    }
}
