using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
namespace FmLauncher;

// Approved presentation: BASE association allocation, NOT projected final clubs
// or guaranteed row ranges. EPS/holders are explicitly excluded from this view.
internal static class UefaDomesticRulesImage
{
    internal const int Magic=0x31555244,HeaderBytes=32,RowBytes=32;
    internal static byte[] Encode(UefaSeedingBook book,UefaAccessList access)
    {
        if(access.SourceRecordSha256!=UefaSeasonAccessPlanner.ReviewedByeAccessRecordSha256)
            throw new InvalidDataException("Domestic Rules require reviewed access policy");
        var plans=book.AnnualAccessPlans??throw new InvalidDataException("No frozen access source for Rules");
        if(plans.Length is <1 or >301||plans.Select(p=>p.Season).Distinct().Count()!=plans.Length)
            throw new InvalidDataException("Missing or ambiguous Rules seasons");
        var rows=new List<int[]>();
        foreach(var plan in plans.OrderBy(p=>p.Season)){
            UefaSeasonAccessPlanner.ValidateFrozen(plan,book);
            var nominal=access.Nominal(plan.Ranking,false);
            if(nominal.EpsNationUids.Length!=0||nominal.Associations.Length!=53)
                throw new InvalidDataException("Base Rules unexpectedly include EPS or wrong country shape");
            foreach(var country in nominal.Associations.OrderBy(p=>p.NationUid)){
                int Count(UefaQualifyingCup cup)=>country.Places.Where(p=>p.Cup==cup).Sum(p=>p.Count);
                int league=plan.Domestic.Single(p=>p.NationUid==country.NationUid).LeagueUid;
                rows.Add(new[]{plan.Season,country.NationUid,country.Rank,Count(UefaQualifyingCup.Champions),
                    Count(UefaQualifyingCup.Europa),Count(UefaQualifyingCup.Conference),league,0});
            }
        }
        int bytes=checked(HeaderBytes+rows.Count*RowBytes);var output=new byte[bytes];int at=0;
        void Put(int n){BinaryPrimitives.WriteInt32LittleEndian(output.AsSpan(at,4),n);at+=4;}
        foreach(int n in new[]{Magic,1,bytes,plans.Length,rows.Count,1,0,0})Put(n);
        foreach(var row in rows)foreach(int n in row)Put(n);
        return output;
    }
}

// Ephemeral display-only bundle. Old raw UAS1 remains readable by native cache;
// this does not change a .fm/.uefa envelope or existing financial receipts.
internal static class UefaDisplayBundleImage
{
    internal const int Magic=0x32424455,HeaderBytes=32;
    internal static byte[] Encode(UefaSeedingBook book,UefaAccessList access)
    {
        var summary=UefaAllocationSummaryImage.Encode(book,access);var rules=UefaDomesticRulesImage.Encode(book,access);
        int count=checked(HeaderBytes+summary.Length+rules.Length);
        if(count>UefaAllocationSummaryImage.MaximumBytes)throw new InvalidDataException("Display bundle exceeds8MiB");
        var bytes=new byte[count];int i=0;
        foreach(int n in new[]{Magic,2,count,summary.Length,rules.Length,0,0,0}){
            BinaryPrimitives.WriteInt32LittleEndian(bytes.AsSpan(i,4),n);i+=4;}
        summary.CopyTo(bytes,HeaderBytes);rules.CopyTo(bytes,HeaderBytes+summary.Length);return bytes;
    }
}
