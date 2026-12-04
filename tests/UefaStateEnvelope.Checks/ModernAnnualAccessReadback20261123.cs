using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

// Authenticated file-only annual readback; no native process access or import.
internal static class ModernAnnualAccessReadback20261123
{
    private static bool Direct(UefaSeatedEntrant entrant)
    {
        var cup = entrant.CompetitionUid switch {
            1301394 => UefaQualifyingCup.Champions,
            1301396 => UefaQualifyingCup.Europa,
            99000001 => UefaQualifyingCup.Conference,
            _ => throw new InvalidDataException("Unknown actual allocation cup")
        };
        return UefaAccessList.Entry(cup, entrant.Seed).Round == UefaQualifyingRound.LeaguePhase;
    }
    public static int Main(string[] args)
    {
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var frozen=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,
            manifest.RootElement.GetProperty("RulesSha256").GetString()!);
        var state=UefaDomainCodec.Decode(frozen,UefaDomainCodec.ReadStoredWorld(frozen));
        var policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(args[2]));
        int season=int.Parse(args[3]);
        var closure=UefaCoefficientSeasonAccounting.ValidateClosure(state,policy,season);
        var full=UefaNativeFullImage.Read(closure.Receipt.SourceFull,state.Seeding,true);
        var plan=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==season+1);
        UefaSeasonAccessPlanner.ValidateFrozen(plan,state.Seeding);
        if(plan.Extra is null||plan.Extra.ContainsKey(UefaFirstDrawCoefficients.Key)
            ||plan.Extra.ContainsKey(UefaInitialDomesticResults.Key)
            ||plan.Extra.ContainsKey("InitialAssociationHistoryReceipts"))
            throw new InvalidDataException("Later access plan reuses initial external inputs");
        var eps=UefaCoefficientSeasonAccounting.ReadEps(state,policy,season+1);
        var retained=plan.Extra["VerifiedSingleSeasonEpsSources"]
            .Deserialize<UefaAnnualInputSnapshot.VerifiedAssociationSeasonPoints[]>()!;
        if(eps.Length!=53||retained.Length!=53||eps.Any(e=>!retained.Contains(e)
            ||e.SourceProofSha256!=closure.Sha256
            ||!plan.Ranking.Any(n=>n.NationUid==e.NationUid&&n.PreviousSeasonMilli==e.PointsMilli)))
            throw new InvalidDataException("New EPS is not exact actual closed-season accounting");
        if(plan.Domestic.Any(d=>d.Source==UefaDomesticResultSource.FrozenInitialSource)
            ||plan.Entrants.Select(e=>e.TeamUid).Distinct().Count()!=plan.Entrants.Length)
            throw new InvalidDataException("Initial domestic source or duplicate annual participant");
        var holders=plan.Holders.Select(h=>{
            int oldCup=UefaQualificationPlan.CompetitionUid(h.Title);
            int winner=full.Phase.Cups.Single(c=>c.Uid==oldCup).Winners[22];
            var entries=plan.Entrants.Where(e=>e.TeamUid==h.TeamUid).ToArray();
            if(h.TeamUid!=winner||entries.Length!=1)throw new InvalidDataException("Holder identity/entry differs from actual final");
            var entry=entries[0];
            if(h.Title!=UefaQualifyingCup.Conference){
                if(entry.CompetitionUid!=1301394||entry.Seed!=0)
                    throw new InvalidDataException("CL/EL holder lacks guaranteed CL phase entry");
            }else if(entry.CompetitionUid!=1301394&&(entry.CompetitionUid!=1301396||entry.Seed!=0))
                throw new InvalidDataException("Conference holder lacks EL phase or higher CL route");
            return new{WonCup=oldCup,h.TeamUid,h.ViaDomestic,EntryCup=entry.CompetitionUid,EntrySeed=entry.Seed};
        }).ToArray();
        if(holders.Length!=3)throw new InvalidDataException("Three actual titleholders required");
        var countryOf=(plan.DrawClubs??throw new InvalidDataException("Missing frozen club association metadata"))
            .ToDictionary(c=>c.TeamUid,c=>c.NationUid);
        if(plan.Entrants.Any(e=>!countryOf.ContainsKey(e.TeamUid)))throw new InvalidDataException("Actual entrant association missing");
        var old=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==season);
        var before=old.Entrants.Select(e=>e.TeamUid).ToHashSet();var after=plan.Entrants.Select(e=>e.TeamUid).ToHashSet();
        var orders=state.Draws.Fixtures.Where(f=>f.Key.Stage.Season==season
            &&f.Extra?.ContainsKey(UefaCoefficientSeasonAccounting.NativeLegOrderKey)==true)
            .Select(f=>f.Extra![UefaCoefficientSeasonAccounting.NativeLegOrderKey]
                .Deserialize<UefaCoefficientSeasonAccounting.NativeLegOrder>()).ToArray();
        var result=new{Status="AUTHENTICATED_ACTUAL_CLOSED_EPS_AND_NEXT_ACCESS_HOLDERS_PASS_NOT_NEW_NATIVE_DRAW_TEST",
            ClosedSeason=season,AllocationSeason=plan.Season,ActualArchiveMatches=BitConverter.ToInt32(closure.Receipt.Archive,12),
            ClosureSha256=closure.Sha256,Clubs=closure.Receipt.Clubs.Length,Nations=eps.Length,
            AllEpsExactActualClosure=true,NoExternalInitialSourceReused=true,Participants=after.Count,
            Added=after.Except(before).Count(),Removed=before.Except(after).Count(),Titleholders=holders,
            DomesticSources=plan.Domestic.GroupBy(d=>d.Source).Select(g=>new{Source=g.Key.ToString(),Countries=g.Count()}).ToArray(),
            ItalianDomestic=plan.Domestic.Where(d=>d.NationUid==776).ToArray(),
            RetainedDomesticTables=UefaDomesticTableRetention.Read(state,frozen.CareerId).Tables,
            ActualPlaces=plan.Ranking.OrderBy(n=>n.NationUid).Select(n=>new{n.NationUid,Season=plan.Season,
                ChampionsDirect=plan.Entrants.Count(e=>countryOf[e.TeamUid]==n.NationUid&&e.CompetitionUid==1301394&&Direct(e)),
                ChampionsQualifying=plan.Entrants.Count(e=>countryOf[e.TeamUid]==n.NationUid&&e.CompetitionUid==1301394&&!Direct(e)),
                EuropaDirect=plan.Entrants.Count(e=>countryOf[e.TeamUid]==n.NationUid&&e.CompetitionUid==1301396&&Direct(e)),
                EuropaQualifying=plan.Entrants.Count(e=>countryOf[e.TeamUid]==n.NationUid&&e.CompetitionUid==1301396&&!Direct(e)),
                ConferenceDirect=plan.Entrants.Count(e=>countryOf[e.TeamUid]==n.NationUid&&e.CompetitionUid==99000001&&Direct(e)),
                ConferenceQualifying=plan.Entrants.Count(e=>countryOf[e.TeamUid]==n.NationUid&&e.CompetitionUid==99000001&&!Direct(e)),
                Total=plan.Entrants.Count(e=>countryOf[e.TeamUid]==n.NationUid)}).ToArray(),
            NativeLegOrderReceipts=orders,RemoteWrites=0,RemoteCalls=0};
        string json=JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true});
        File.WriteAllText(args[4],json);Console.WriteLine(json);return 0;
    }
}
