using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace FmLauncher;

// Derived, pointer-free DISPLAY transport, NOT a new save/companion format.
// Reconstruct from authenticated frozen plans once after load/publication.
// No native reads/calls, RNG, allocation changes or missing-year substitution.
internal static class UefaAllocationSummaryImage
{
    internal const int Magic=0x31534155; // UAS1, little endian
    internal const int HeaderBytes=32,CountryBytes=64,EntryBytes=32,NoticeBytes=48;
    internal const int MaximumBytes=8*1024*1024;
    internal static byte[] Encode(UefaSeedingBook book,UefaAccessList access)
    {
        ArgumentNullException.ThrowIfNull(book);ArgumentNullException.ThrowIfNull(access);
        var plans=book.AnnualAccessPlans??throw new InvalidDataException("No actual allocation summaries");
        if(plans.Length is <1 or >301||plans.Select(p=>p.Season).Distinct().Count()!=plans.Length)
            throw new InvalidDataException("Missing or ambiguous allocation summary seasons");
        var countries=new List<int[]>();var entries=new List<int[]>();var notices=new List<int[]>();
        static int Cup(UefaQualifyingCup c)=>UefaQualificationPlan.CompetitionUid(c);
        static (int Low,int High) Parts(long value)=>(unchecked((int)value),unchecked((int)(value>>32)));
        foreach(var plan in plans.OrderBy(p=>p.Season)){
            var view=UefaAllocationDisplay.Create(book,plan.Season);
            var eps=UefaAllocationDisplay.ExplainEps(book,plan.Season,access).ToDictionary(e=>e.NationUid);
            if(view.Associations.Count!=53||view.Total>512)
                throw new InvalidDataException("Unsupported summary association/entrant shape");
            int noticeStart=notices.Count;
            foreach(var row in view.Associations.OrderBy(a=>a.NationUid)){
                var domestic=plan.Domestic.Single(d=>d.NationUid==row.NationUid);
                eps.TryGetValue(row.NationUid,out var award);var points=Parts(award?.PreviousSeasonMilli??0);
                countries.Add(new[]{plan.Season,row.NationUid,(int)row.DomesticSource,
                    domestic.MainCupWinner??0,domestic.LeagueCupWinner??0,award?.PreviousSeasonRank??0,
                    points.Low,points.High,award?.AccessRank??0,row.Champions.Direct,row.Champions.Qualifying,
                    row.Europa.Direct,row.Europa.Qualifying,row.Conference.Direct,row.Conference.Qualifying,0});
                foreach(var entry in row.Entries.OrderBy(e=>e.CompetitionUid).ThenBy(e=>e.TeamUid)){
                    var holder=row.Holders.SingleOrDefault(h=>h.TeamUid==entry.TeamUid);
                    // A simulated/frozen initial table is not a completed career
                    // position. Suppress its ordinal rather than mislabel it.
                    int position=row.DomesticSource is UefaDomesticResultSource.CompletedCareer
                        or UefaDomesticResultSource.RetainedCompletedCareer
                        ?Array.IndexOf(domestic.LeagueTable,entry.TeamUid)+1:0;
                    int seed=plan.Entrants.Single(e=>e.TeamUid==entry.TeamUid).Seed;
                    entries.Add(new[]{plan.Season,row.NationUid,entry.TeamUid,entry.CompetitionUid,
                        seed,position,holder is null?0:Cup(holder.WonCup),holder?.ViaDomestic==true?1:0});
                }
                if(award is not null)
                    notices.Add(new[]{plan.Season,row.NationUid,1,0,1301394,0,0,
                        award.PreviousSeasonRank,award.AccessRank,points.Low,points.High,0});
                foreach(var holder in row.Holders){
                    var seat=plan.Entrants.Single(e=>e.TeamUid==holder.TeamUid);
                    notices.Add(new[]{plan.Season,row.NationUid,2,holder.TeamUid,seat.CompetitionUid,
                        -1,seat.Seed,Cup(holder.WonCup),holder.ViaDomestic?1:0,0,0,0});
                }
                foreach(var move in row.Moves)
                    notices.Add(new[]{plan.Season,row.NationUid,3,move.TeamUid??0,Cup(move.Cup),
                        move.FromSeed,move.ToSeed??-1,move.Rule,0,0,0,0});
                foreach(var bye in row.Byes){
                    var coefficient=Parts(bye.CoefficientMilli);
                    notices.Add(new[]{plan.Season,row.NationUid,4,bye.TeamUid,Cup(bye.Cup),
                        bye.FromSeed,bye.ToSeed,bye.MissingAssociationUnits,0,coefficient.Low,coefficient.High,0});
                }
            }
            if(notices.Count-noticeStart>128)throw new InvalidDataException("Summary notice limit exceeded");
        }
        int bytes=checked(HeaderBytes+plans.Length*4+countries.Count*CountryBytes
            +entries.Count*EntryBytes+notices.Count*NoticeBytes);
        if(bytes>MaximumBytes)throw new InvalidDataException("Summary display transport exceeds8MiB");
        byte[] output=new byte[bytes];int offset=0;
        void Put(int value){BinaryPrimitives.WriteInt32LittleEndian(output.AsSpan(offset,4),value);offset+=4;}
        foreach(int value in new[]{Magic,1,bytes,plans.Length,countries.Count,entries.Count,notices.Count,0})Put(value);
        foreach(int season in plans.Select(p=>p.Season).Order())Put(season);
        foreach(var list in new[]{countries,entries,notices})foreach(var row in list)foreach(int value in row)Put(value);
        if(offset!=bytes)throw new InvalidDataException("Summary image length mismatch");
        return output;
    }
}
