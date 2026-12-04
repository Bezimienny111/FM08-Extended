using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class ModernWorldPublicationChecks
{
    internal static int Main(string[] args)
    {
        byte[] bytes=File.ReadAllBytes(args[0]);
        var snapshot=UefaStateEnvelope.Decode(bytes,new Guid(bytes.AsSpan(32,16)),
            Convert.ToHexString(bytes.AsSpan(64,32)),Convert.ToHexString(bytes.AsSpan(96,32)));
        var world=UefaDomainCodec.ReadStoredWorld(snapshot);var state=UefaDomainCodec.Decode(snapshot,world);
        var native=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        var epoch=Guid.NewGuid();var publisher=new UefaStatePublisher(epoch,snapshot,world,native.Watermark);
        int checks=0;void Need(bool yes,string why){if(!yes)throw new Exception(why);checks++;}
        void Refuse(Action call,string why){try{call();}catch(InvalidDataException){checks++;return;}throw new Exception(why);}
        var prior=publisher.ReadPublished(epoch);
        UefaNativeCheckpointBridge.PublishWorld4(publisher,epoch,native.Epoch,native.Bytes);
        Need(publisher.ReadPublished(epoch).Revision==prior.Revision,"same paid native capture is idempotent");
        var calendar=state.Draws.Fixtures.Where(f=>f.Key.Stage.Season==native.Season&&f.Key.Stage.Stage==0)
            .Select(f=>new UefaNativePhaseCalendarRecord(f.Key.Stage.CompetitionUid,native.Season,f.HomeUid,f.AwayUid,f.Date)).ToArray();
        Need(calendar.Length==396,"complete retained native phase calendar");
        UefaNativeCheckpointBridge.PublishNextWorld4Phases(publisher,epoch,native.Epoch,native.Bytes,calendar);
        Need(publisher.ReadPublished(epoch).Revision==prior.Revision,"same phase handoff retains paid prices/facts");
        UefaNativeCheckpointBridge.PublishNextWorld4Annual(publisher,epoch,native.Epoch,native.Bytes,state.Seeding);
        Need(publisher.ReadPublished(epoch).Revision==prior.Revision,"same annual handoff retains native archive");
        var receipt=UefaNativeCheckpointBridge.CreateAnnualHistoryReceipt(publisher.ReadPublished(epoch),world,epoch,native.Epoch,native.Full.Bytes);
        Need(receipt.Season==native.Season&&receipt.Watermark==native.Watermark,"completed annual receipt includes modern financial watermark");
        Refuse(()=>UefaNativeCheckpointBridge.PublishNextWorldPhases(publisher,epoch,native.Epoch,native.Bytes,calendar),"legacy world phase path refuses modern frame");
        Refuse(()=>UefaNativeCheckpointBridge.PublishNextAnnual(publisher,epoch,native.Epoch,native.Full.Bytes,state.Seeding),"sporting-only annual path cannot discard modern money");
        Refuse(()=>UefaNativeCheckpointBridge.PublishNextWorld4Phases(publisher,epoch,native.Epoch,native.Bytes,calendar[..^1]),"missing actual fixture refuses phase handoff");
        Refuse(()=>UefaNativeCheckpointBridge.PublishNextWorld4Annual(publisher,epoch,native.Epoch+1,native.Bytes,state.Seeding),"wrong lifecycle refuses annual handoff");
        var final=UefaDomainCodec.Decode(publisher.ReadPublished(epoch).Frozen.Read(),world);
        Need(UefaNativeWorld4Image.FromCheckpoint(final.Runs.NativeCheckpoint!,final).Bytes.SequenceEqual(native.Bytes),"all paid archive bytes retained");
        Need(final.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText()==state.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText(),"exact approved fact/pricing inputs retained");
        string json=JsonSerializer.Serialize(new{Status="PASS_OWNED_MODERN_PHASE_ANNUAL_PUBLICATION_REPLAY_NOT_NEW_SEASON_OR_FM",Checks=checks,
            NativeReceipts=native.Finance.Years.Sum(y=>y.Credits),CalendarRows=calendar.Length,RepeatedPhaseAndAnnual=true,ActualNextSeason="PENDING"});
        File.WriteAllText(args[1],json);Console.WriteLine(json);return 0;
    }
}
