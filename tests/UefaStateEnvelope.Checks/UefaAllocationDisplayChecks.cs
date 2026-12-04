using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Buffers.Binary;
using FmLauncher;

internal static class UefaAllocationDisplayChecks
{
    private static int checks;
    private static void Need(bool value,string message)
    {++checks;if(!value)throw new InvalidDataException(message);}
    private static void Reject(Action action,string message)
    {
        try{action();}catch(InvalidDataException){++checks;return;}
        throw new InvalidDataException(message);
    }
    public static int Main(string[] args)
    {
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var saved=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,
            manifest.RootElement.GetProperty("RulesSha256").GetString()!);
        var state=UefaDomainCodec.Decode(saved,UefaDomainCodec.ReadStoredWorld(saved));
        var book=state.Seeding;var before=JsonSerializer.Serialize(book);
        var view=UefaAllocationDisplay.Create(book,2008);
        Need(view.Season==2008&&view.Associations.Count==53&&view.Total==233,"Wrong actual season/cohort");
        var italy=view.Associations.Single(a=>a.NationUid==776);
        Need(italy.Champions==new UefaAllocationPlaceCounts(4,0)
            &&italy.Europa==new UefaAllocationPlaceCounts(2,0)
            &&italy.Conference==new UefaAllocationPlaceCounts(0,1)&&italy.Total==7,"Italy actual allocation differs");
        Need(view.Associations.All(a=>a.Conference.Direct==0),"Conference Q4 misreported as direct phase");
        var access=UefaAccessList.Parse(File.ReadAllText(manifest.RootElement.GetProperty("Annual")
            .GetProperty("ReferenceData").GetProperty("Path").GetString()!));
        var eps=UefaAllocationDisplay.ExplainEps(book,2008,access);
        Need(eps.Count==2&&eps.Sum(e=>e.ExtraChampionsLeaguePlaces)==2,"EPS summary lost or invented an additional place");
        Need(eps.Single(e=>e.NationUid==765) is {PreviousSeasonRank:1,PreviousSeasonMilli:25035},"England frozen EPS reason differs");
        Need(eps.Single(e=>e.NationUid==771) is {PreviousSeasonRank:2,PreviousSeasonMilli:22000,AccessRank:4},"Germany EPS confused with five-year access rank");
        Need(!eps.Any(e=>e.NationUid==776),"Italy invented EPS instead of its actual access reason");
        var plans=book.AnnualAccessPlans??throw new InvalidDataException("Actual fixture has no plans");
        var plan=plans.Single(p=>p.Season==2008);
        foreach(var row in view.Associations){
            Need(row.Total==row.Entries.Count,"Displayed counts differ from summary entries");
            foreach(var e in row.Entries){
                var seat=plan.Entrants.Single(p=>p.TeamUid==e.TeamUid);
                Need(e.Entry==UefaAccessList.Entry(e.Entry.Cup,seat.Seed)
                    &&seat.CompetitionUid==e.CompetitionUid,"Displayed entry route differs from frozen sporting plan");
            }
        }
        Need(view.Associations.Sum(a=>a.Holders.Count)==3,"Holder summary lost a winner");
        Need(view.Associations.Sum(a=>a.Moves.Count)==plan.Moves.Length,"Move-up summary lost an adjustment");
        Need(view.Associations.Sum(a=>a.Byes.Count)==(plan.Byes?.Length??0),"BYE summary lost a receipt");
        Need(view.Associations.SelectMany(a=>a.Entries).Select(e=>e.TeamUid).Distinct().Count()==233,"Transfers counted as extra initial entrants");
        var old=UefaAllocationDisplay.Create(book,2007);
        Need(old.Season==2007&&old.Total==plans.Single(p=>p.Season==2007).Entrants.Length,"Historical display used current field");
        Reject(()=>UefaAllocationDisplay.Create(book,2009),"Future forecast substituted for actual allocation");
        Reject(()=>UefaAllocationDisplay.Create(book with{AnnualAccessPlans=null},2008),"Absent actual allocation became zero/fallback");
        Reject(()=>UefaAllocationDisplay.Create(book with{AnnualAccessPlans=plans.Append(plan).ToArray()},2008),"Ambiguous allocation accepted");
        var missing=plan with{DrawClubs=null};
        Reject(()=>UefaAllocationDisplay.Create(book with{AnnualAccessPlans=plans.Select(p=>p.Season==2008?missing:p).ToArray()},2008),"Missing frozen association metadata accepted");
        var roundTrip=JsonSerializer.Deserialize<UefaSeedingBook>(before)!;
        Need(JsonSerializer.Serialize(view)==JsonSerializer.Serialize(UefaAllocationDisplay.Create(roundTrip,2008)),"Saved/reloaded data reranked display");
        Need(JsonSerializer.Serialize(eps)==JsonSerializer.Serialize(UefaAllocationDisplay.ExplainEps(roundTrip,2008,access)),"Reload changed frozen EPS explanation");
        Need(before==JsonSerializer.Serialize(book),"Display changed sporting/save data");
        string directory=Path.GetDirectoryName(Path.GetFullPath(args[2]))!;
        byte[] summary=UefaAllocationSummaryImage.Encode(book,access);
        Need(summary.SequenceEqual(UefaAllocationSummaryImage.Encode(roundTrip,access)),"Reload changed summary display image");
        Need(before==JsonSerializer.Serialize(book),"Summary transport changed source book");
        File.WriteAllBytes(Path.Combine(directory,"SUMMARY.bin"),summary);
        byte[] rules=UefaDomesticRulesImage.Encode(book,access),bundle=UefaDisplayBundleImage.Encode(book,access);
        Need(BinaryPrimitives.ReadInt32LittleEndian(rules)==UefaDomesticRulesImage.Magic,"Wrong base Rules protocol");
        Need(rules.Length==32+53*plans.Length*32,"Rules must cover each actual frozen association-year");
        int[] Rule(int season,int uid){
            for(int at=32;at<rules.Length;at+=32)if(BitConverter.ToInt32(rules,at)==season&&BitConverter.ToInt32(rules,at+4)==uid)
                return Enumerable.Range(0,8).Select(i=>BitConverter.ToInt32(rules,at+i*4)).ToArray();
            throw new InvalidDataException("Missing Rules country");
        }
        Need(Rule(2008,771)[3]==4&&view.Associations.Single(a=>a.NationUid==771).Champions.Total==5,
            "Base German Rules must exclude EPS while actual coefficients retain it");
        Need(Rule(2008,765)[3]==4&&view.Associations.Single(a=>a.NationUid==765).Champions.Total==5,
            "Base English Rules accidentally copied actual fiveCL places");
        Need(Rule(2008,776).Skip(3).Take(3).SequenceEqual(new[]{4,2,1})&&Rule(2008,776)[6]==32,
            "Italian base counts/top-league identity differ");
        Need(BinaryPrimitives.ReadInt32LittleEndian(bundle)==UefaDisplayBundleImage.Magic
            &&BitConverter.ToInt32(bundle,8)==bundle.Length&&BitConverter.ToInt32(bundle,12)==summary.Length
            &&bundle.AsSpan(32,summary.Length).SequenceEqual(summary)&&bundle.AsSpan(32+summary.Length).SequenceEqual(rules),
            "Display bundle changed summary or boundary lengths");
        Need(bundle.SequenceEqual(UefaDisplayBundleImage.Encode(roundTrip,access))&&before==JsonSerializer.Serialize(book),
            "Base Rules/bundle mutated sporting selection or changed on reload");
        File.WriteAllBytes(Path.Combine(directory,"RULES_BASE.bin"),rules);
        File.WriteAllBytes(Path.Combine(directory,"DISPLAY_BUNDLE.bin"),bundle);
        File.WriteAllLines(Path.Combine(directory,"SUMMARY_EXPECTED.txt"),plans.OrderBy(p=>p.Season).SelectMany(p=>{
            var ep=UefaAllocationDisplay.ExplainEps(book,p.Season,access).ToDictionary(e=>e.NationUid);
            return UefaAllocationDisplay.Create(book,p.Season).Associations.Select(a=>
                $"{p.Season} {a.NationUid} {a.Champions.Direct} {a.Champions.Qualifying} {a.Europa.Direct} {a.Europa.Qualifying} {a.Conference.Direct} {a.Conference.Qualifying} {ep.GetValueOrDefault(a.NationUid)?.PreviousSeasonRank??0} {ep.GetValueOrDefault(a.NationUid)?.AccessRank??0}");
        }));
        File.WriteAllBytes(Path.Combine(directory,"METADATA.bin"),UefaNativeQualifyingMetadata.Encode(plan));
        File.WriteAllLines(Path.Combine(directory,"EXPECTED.txt"),view.Associations.Select(a=>
            $"{a.NationUid} {a.Champions.Direct} {a.Champions.Qualifying} {a.Europa.Direct} {a.Europa.Qualifying} {a.Conference.Direct} {a.Conference.Qualifying}"));
        File.WriteAllText(args[2],JsonSerializer.Serialize(new{Status="AUTHENTICATED_DISPLAY_MODEL_PASS_NOT_NATIVE_UI",Checks=checks,View=view},new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine($"PASS {checks} checks; {view.Associations.Count} associations / {view.Total} actual entrants; no native writes/calls");
        return 0;
    }
}
