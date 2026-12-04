using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

// New native freeze/returned-credit events and their held facts must appear in
// ONE immutable publication. Technical owned bytes only; no native payer/FX.
internal static class ModernFreshFactPublicationChecks
{
    private static void P(byte[] b,int at,int n)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),n);
    internal static int Main(string[] args)
    {
        byte[] raw=File.ReadAllBytes(args[0]);var saved=UefaStateEnvelope.Decode(raw,new Guid(raw.AsSpan(32,16)),
            Convert.ToHexString(raw.AsSpan(64,32)),Convert.ToHexString(raw.AsSpan(96,32)));
        var world=UefaDomainCodec.ReadStoredWorld(saved);var complete=UefaDomainCodec.Decode(saved,world);
        var paid=UefaNativeWorld4Image.FromCheckpoint(complete.Runs.NativeCheckpoint!,complete);
        int year=paid.Season,checks=0;
        void Need(bool yes,string why){if(!yes)throw new Exception(why);checks++;}
        void Reject(Action call,string why){try{call();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){checks++;return;}throw new Exception(why);}
        Need(paid.Finance.Years.Length==1,"single owned year fixture");
        var receipts=new List<UefaModernFinancialFacts.Retained>{UefaModernFinancialFacts.Find(complete,year,4,-1)!};
        foreach(int kind in new[]{1,2,3})for(int cup=0;cup<3;cup++)receipts.Add(UefaModernFinancialFacts.Find(complete,year,kind,cup)!);
        Need(receipts.Count==10&&receipts.All(r=>r is not null),"all original immutable held receipts");
        byte[] before=paid.Bytes,finance=paid.Finance.Bytes;
        P(finance,12,1);P(finance,16+4,0);P(finance,16+8,1);Array.Clear(finance,16+48,320);
        int initial=paid.Finance.Years[0].InitialCount;
        foreach(int row in Enumerable.Range(0,initial).Concat(Enumerable.Range(512,324))){
            int at=16+UefaNativeFinance2Image.RowsOffset+row*32;
            if(row<512){P(finance,at+4,0);P(finance,at+8,0);}
            Array.Clear(finance,at+16,16);
        }
        UefaNativeFinance2Image.Read(finance);finance.CopyTo(before,UefaNativeWorld4Image.FinanceOffset);
        int removed=checked((int)paid.Finance.Events-1);
        P(before,UefaNativeWorld4Image.FullOffset+12,BitConverter.ToInt32(before,UefaNativeWorld4Image.FullOffset+12)-removed);
        P(before,UefaNativeWorld4Image.FullOffset+20,checked((int)paid.Watermark-removed));
        P(before,12,checked((int)paid.Watermark-removed));P(before,20,1);
        var node=JsonNode.Parse(complete.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText())!;
        node["Captures"]!.AsArray().Clear();
        var extra=new Dictionary<string,JsonElement>(complete.Accounting.Extra){[UefaModernFinancialFacts.Key]=JsonSerializer.SerializeToElement(node)};
        var state=complete with{Runs=complete.Runs with{NativeCheckpoint=null},Accounting=complete.Accounting with{Extra=extra}};
        var initialWorld=UefaNativeWorld4Image.Read(before,state);state=initialWorld.Project(state,complete.Runs.NativeCheckpoint!.NativeSaveDate);
        var snapshot=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),year,1,saved.ExecutableSha256,saved.RulesSha256);
        var epoch=Guid.NewGuid();var publisher=new UefaStatePublisher(epoch,snapshot,world,initialWorld.Watermark);
        var old=publisher.ReadPublished(epoch);
        Reject(()=>UefaNativeCheckpointBridge.PublishWorld4(publisher,epoch,paid.Epoch,paid.Bytes),"native freezes without retained facts must refuse");
        Reject(()=>UefaNativeCheckpointBridge.PublishWorld4(publisher,epoch,paid.Epoch,paid.Bytes,committedFacts:receipts.Take(9).ToArray()),"partial retained coverage must refuse");
        Reject(()=>UefaNativeCheckpointBridge.PublishWorld4(publisher,epoch,paid.Epoch,paid.Bytes,committedFacts:receipts.Append(receipts[0]).ToArray()),"duplicate fact group must refuse");
        Need(publisher.ReadPublished(epoch).Revision==old.Revision&&publisher.ReadPublished(epoch).ProcessedEvent==old.ProcessedEvent,
            "rejected proposals publish neither orphan facts nor future native events");
        UefaNativeCheckpointBridge.PublishWorld4(publisher,epoch,paid.Epoch,paid.Bytes,committedFacts:receipts.ToArray());
        var current=publisher.ReadPublished(epoch);var after=UefaDomainCodec.Decode(current.Frozen.Read(),world);
        Need(current.ProcessedEvent==paid.Watermark&&current.Revision!=old.Revision,"one native transition publishes all committed groups and returned credits");
        Need(UefaNativeWorld4Image.FromCheckpoint(after.Runs.NativeCheckpoint!,after).Bytes.SequenceEqual(paid.Bytes),"exact paid native archive retained");
        Need(after.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText()==complete.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText(),"exact original policy/quote/source bytes attached atomically");
        Need(receipts.All(r=>UefaModernFinancialFacts.Find(after,year,r.Kind,r.Cup)!.AcknowledgementSha256==r.AcknowledgementSha256),"original conversion acknowledgements survive publication");
        UefaNativeCheckpointBridge.PublishWorld4(publisher,epoch,paid.Epoch,paid.Bytes,committedFacts:receipts.ToArray());
        Need(publisher.ReadPublished(epoch).Revision==current.Revision,"repeated retained objects and native state are idempotent");
        var loaded=UefaDomainCodec.Decode(UefaStateEnvelope.Decode(UefaStateEnvelope.Encode(current.Frozen.Read()),snapshot.CareerId,
            snapshot.ExecutableSha256,snapshot.RulesSha256),world);
        Need(UefaNativeWorld4Image.FromCheckpoint(loaded.Runs.NativeCheckpoint!,loaded).Finance.Bytes.SequenceEqual(paid.Finance.Bytes),"physical envelope codec retains all receipts after fresh commit");
        string json=JsonSerializer.Serialize(new{Status="PASS_OWNED_FRESH_FACTS_AND_NATIVE_CREDITS_ONE_PUBLICATION_NOT_FM",
            Checks=checks,Groups=10,NativeReceipts=paid.Finance.Years[0].Credits,BeforeEvents=initialWorld.Finance.Events,
            AfterEvents=paid.Finance.Events,OriginalFxReused=true,ActualNativeHandshake="PENDING"});
        File.WriteAllText(args[1],json);Console.WriteLine(json);return 0;
    }
}
