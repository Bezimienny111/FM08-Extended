using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class AnnualJuneHoldReadback
{
    static int Main(string[] args)
    {
        string rules=JsonDocument.Parse(File.ReadAllBytes(args[1])).RootElement.GetProperty("RulesSha256").GetString()!;
        var snapshot=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,rules);
        var state=UefaDomainCodec.Decode(snapshot,UefaDomainCodec.ReadStoredWorld(snapshot));
        var full=UefaNativeFullImage.Read(File.ReadAllBytes(args[2]).AsSpan(64,UefaNativeFullImage.ByteLength).ToArray(),state.Seeding,true);
        string reference=JsonDocument.Parse(File.ReadAllBytes(args[1])).RootElement.GetProperty("Annual").GetProperty("ReferenceData").GetProperty("Path").GetString()!;
        var policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(reference));
        byte[] packet=args.Length>4?File.ReadAllBytes(args[4]):File.ReadAllBytes(args[2]).AsSpan(64436,50416).ToArray();
        var plan=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==2007);
        uint date=BitConverter.ToUInt32(File.ReadAllBytes(args[2]),44);
        var facts=UefaCoefficientSeasonAccounting.ReadArchive(policy,full,plan,packet,date);
        var existing=state.Draws.Fixtures.ToDictionary(f=>f.Key);
        var differences=facts.Where(f=>existing.ContainsKey(f.Key)).Select(f=>new{Fact=f,Prior=existing[f.Key]})
            .Where(x=>x.Prior.HomeUid!=x.Fact.Home||x.Prior.AwayUid!=x.Fact.Away||
                x.Prior.Date!=new DateOnly((int)(x.Fact.Date>>16),1,1).AddDays((int)(x.Fact.Date&65535))||
                x.Prior.Result is not null&&(x.Prior.Result.Home!=x.Fact.HomeGoals||x.Prior.Result.Away!=x.Fact.AwayGoals)).ToArray();
        var result=new{Status="AUTHENTICATED_I_VS_ACTUAL_ANNUAL_ARCHIVE_DIAGNOSTIC",ArchiveFacts=facts.Length,
            ExistingFixtures=existing.Count,Differences=differences,InputDatabaseChanged=false};
        File.WriteAllText(args[3],JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true}));
        string original=JsonSerializer.Serialize(state);
        var bound=UefaCoefficientSeasonAccounting.BindActualArchive(state,policy,full,packet,date);
        int checks=0;
        void Check(bool ok,string message){if(!ok)throw new Exception(message);checks++;}
        void Reject(Action action){try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Invalid mutation accepted");}
        Check(differences.Length==1,"Exactly the one observed postponed match expected");
        var changed=differences.Single();var key=changed.Prior.Key;
        var corrected=bound.Draws.Fixtures.Single(f=>f.Key==key);
        Check(corrected.Date==new DateOnly(2007,12,19)&&corrected.Result==new UefaScore(0,1),"Actual date/result not retained");
        var observation=corrected.Extra![UefaCoefficientSeasonAccounting.RescheduledFixtureKey].Deserialize<UefaCoefficientSeasonAccounting.RescheduledFixture>()!;
        Check(observation.ScheduledDate==new DateOnly(2007,12,13)&&observation.PlayedDate==corrected.Date,"Original and actual dates not recorded");
        Check(bound.Draws.Fixtures.Length==951&&bound.Draws.Fixtures.All(f=>f.Result is not null),"Complete951 actual matches required");
        Check(JsonSerializer.Serialize(bound)==JsonSerializer.Serialize(UefaCoefficientSeasonAccounting.BindActualArchive(bound,policy,full,packet,date)),"Repeat changed state");
        Check(JsonSerializer.Serialize(state)==original,"Original state modified");
        UefaDomainState Change(UefaFixtureState item)=>state with{Draws=state.Draws with{Fixtures=state.Draws.Fixtures.Select(f=>f.Key==key?item:f).ToArray()}};
        Reject(()=>UefaCoefficientSeasonAccounting.BindActualArchive(Change(changed.Prior with{HomeUid=changed.Prior.AwayUid,AwayUid=changed.Prior.HomeUid}),policy,full,packet,date));
        Reject(()=>UefaCoefficientSeasonAccounting.BindActualArchive(Change(changed.Prior with{NativeCompleted=false}),policy,full,packet,date));
        Reject(()=>UefaCoefficientSeasonAccounting.BindActualArchive(Change(changed.Prior with{Result=new(0,1)}),policy,full,packet,date));
        Reject(()=>UefaCoefficientSeasonAccounting.BindActualArchive(Change(changed.Prior with{Result=new(1,0)}),policy,full,packet,date));
        var bad=bound with{Draws=bound.Draws with{Fixtures=bound.Draws.Fixtures.Select(f=>f.Key==key?f with{Date=f.Date.AddDays(1)}:f).ToArray()}};
        Reject(()=>UefaCoefficientSeasonAccounting.BindActualArchive(bad,policy,full,packet,date));
        var invalid=packet.ToArray();invalid[12]^=1;
        Reject(()=>UefaCoefficientSeasonAccounting.BindActualArchive(state,policy,full,invalid,date));
        Check(state.Accounting==bound.Accounting&&state.Discipline==bound.Discipline&&state.Runs.NativeCheckpoint==bound.Runs.NativeCheckpoint,"Unrelated money/card/checkpoint state changed");
        var published=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state).Full;
        var verified=UefaNativeCheckpointBridge.VerifiedClosureSource(published,full.Bytes,state.Seeding,full.Epoch);
        Check(verified.Bytes.SequenceEqual(full.Bytes),"Exact current held source not retained");
        Check(published.LogicalSha256==full.LogicalSha256&&published.Epoch!=full.Epoch,"Actual restored sporting identity / different lifecycle reproduction missing");
        Reject(()=>UefaNativeCheckpointBridge.VerifiedClosureSource(published,full.Bytes,state.Seeding,full.Epoch+1));
        var altered=full.Bytes;altered[UefaNativeFullImage.PlansOffset+20]^=1;
        Reject(()=>UefaNativeCheckpointBridge.VerifiedClosureSource(published,altered,state.Seeding,full.Epoch));
        Check(!published.Bytes.SequenceEqual(full.Bytes),"Real published and held source bytes unexpectedly equal");
        File.WriteAllText(Path.Combine(Path.GetDirectoryName(args[3])!,"REGRESSION.json"),JsonSerializer.Serialize(new{Status="PASS_ACTUAL951_ARCHIVE_POSTPONEMENT_OFFLINE_NOT_NEW_FM",Checks=checks,Observation=observation,NativePaymentsChanged=false}));
        Console.WriteLine(JsonSerializer.Serialize(new{result.Status,Checks=checks,Matches=bound.Draws.Fixtures.Length,Observation=observation}));return 0;
    }
}
