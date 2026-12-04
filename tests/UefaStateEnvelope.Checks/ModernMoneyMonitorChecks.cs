using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

// Managed owner exercised against bounded MOCK native memory/FX/credits.
// Uses approved policy and a previously authenticated owned World4 fixture.
// The separate compiled-C protocol checks cover the real native owner; this
// check does not claim that the two processes or FM callbacks are connected.
internal static class ModernMoneyMonitorChecks
{
    private static int checks;
    private static void Need(bool yes,string why){if(!yes)throw new Exception(why);checks++;}
    private static void P(byte[] b,int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),value);
    private static int I(byte[] b,int at)=>BitConverter.ToInt32(b,at);
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    internal static int Main(string[] args)
    {
        byte[] raw=File.ReadAllBytes(args[0]);var saved=UefaStateEnvelope.Decode(raw,new Guid(raw.AsSpan(32,16)),
            Convert.ToHexString(raw.AsSpan(64,32)),Convert.ToHexString(raw.AsSpan(96,32)));
        string folder=Path.GetFullPath(args[1]);if(Directory.Exists(folder))throw new IOException("New output folder required");Directory.CreateDirectory(folder);
        var world=UefaDomainCodec.ReadStoredWorld(saved);var complete=UefaDomainCodec.Decode(saved,world);
        var paid=UefaNativeWorld4Image.FromCheckpoint(complete.Runs.NativeCheckpoint!,complete);
        var original=UefaModernFinancialFacts.Find(complete,paid.Season,1,0)!;var definition=original.CopyPolicy();
        var policy=UefaModernFinancePolicy.Read(definition.Source,definition.Approval,definition.SourceSha256,definition.ApprovalSha256);
        int total=0;
        foreach(string scenario in new[]{"fresh","frozen-unpaid","tampered-eur","partial-credit","wrong-world"}){
            bool fresh=scenario!="frozen-unpaid";int removed=fresh?37:36;
            byte[] before=paid.Bytes;int fin=UefaNativeWorld4Image.FinanceOffset,year=fin+16;
            P(before,fin+12,I(before,fin+12)-removed);P(before,year+8,I(before,year+8)-removed);
            if(fresh){P(before,year+4,I(before,year+4)&~2);Array.Clear(before,year+48+32,32);}
            for(int row=512;row<548;row++){
                int at=year+UefaNativeFinance2Image.RowsOffset+row*32;
                if(fresh)Array.Clear(before,at+16,12);P(before,at+28,0);
            }
            foreach(int at in new[]{12,UefaNativeWorld4Image.FullOffset+12,UefaNativeWorld4Image.FullOffset+20})P(before,at,I(before,at)-removed);
            P(before,20,I(before,20)-removed);
            var state=complete with{Runs=complete.Runs with{NativeCheckpoint=null}};
            if(fresh){
                var store=JsonNode.Parse(state.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText())!;
                var captures=store["Captures"]!.AsArray();int index=Enumerable.Range(0,captures.Count)
                    .Single(i=>captures[i]!["Kind"]!.GetValue<int>()==1&&captures[i]!["Cup"]!.GetValue<int>()==0);
                captures.RemoveAt(index);
                state=state with{Accounting=state.Accounting with{Extra=new Dictionary<string,JsonElement>(state.Accounting.Extra){
                    [UefaModernFinancialFacts.Key]=JsonSerializer.SerializeToElement(store)}}};
            }
            var start=UefaNativeWorld4Image.Read(before,state);state=start.Project(state,complete.Runs.NativeCheckpoint!.NativeSaveDate);
            var snapshot=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),paid.Season,1,saved.ExecutableSha256,saved.RulesSha256);
            uint newEpoch=paid.Epoch+17,serial=1;P(before,8,(int)newEpoch);
            P(before,UefaNativeWorld4Image.FullOffset+UefaNativeFullImage.PhaseOffset+80,(int)newEpoch);
            UefaNativeWorld4Image.Read(before,state);
            const uint control=0x20000000,transport=0x21000000;
            byte[] wire=new byte[UefaPrivateMoneyTransport.Size],capture=new byte[UefaPrivateTransportReader.ModernWorldSize];
            byte[] Read(uint at,int count){if(at>=control&&(ulong)at-control+(uint)count<=(ulong)wire.Length)return wire.AsSpan((int)(at-control),count).ToArray();
                if(at>=transport&&(ulong)at-transport+(uint)count<=(ulong)capture.Length)return capture.AsSpan((int)(at-transport),count).ToArray();throw new InvalidDataException("Unmapped owned memory");}
            void Write(uint at,byte[] bytes){if(at<control||(ulong)at-control+(uint)bytes.Length>(ulong)wire.Length)throw new InvalidDataException("Unmapped owner write");bytes.CopyTo(wire,(int)(at-control));}
            uint date=complete.Runs.NativeCheckpoint!.NativeSaveDate!.Value;
            void Captured(){P(capture,0,5);P(capture,4,capture.Length);P(capture,12,1);P(capture,16,(int)newEpoch);
                P(capture,20,I(before,12));before.CopyTo(capture,32);}
            void Request(int phase,int kind=0,int cup=0,int count=0,int result=1,int events=0,int credits=0){
                Array.Clear(wire);foreach(var c in new[]{(0,1),(4,wire.Length),(8,1),(12,1),(16,phase),(20,7),(24,(int)newEpoch),
                    (28,I(before,12)),(32,paid.Season),(36,(int)world.Token),(40,(int)date),(44,kind),(48,cup),(52,count),
                    (60,result),(64,events),(68,credits),(72,(int)serial)})P(wire,c.Item1,c.Item2);
                Convert.FromHexString(policy.Sha256).CopyTo(wire,80);before.AsSpan(UefaNativeWorld4Image.FullOffset,UefaNativeFullImage.ByteLength).CopyTo(wire.AsSpan(UefaPrivateMoneyTransport.SourceOffset));Captured();
            }
            var logs=new List<string>();UefaPrivateMoneyMonitor? money=null;
            var saves=new UefaPrivateSaveMonitor(Read,Write,1,2,transport,paid.Season,saved.RulesSha256,Path.Combine(folder,scenario),
                _=>world,_=>state,logs.Add,modernMoney:true,modernFactReceipts:c=>money!.RetainedForCapture(c));
            var epoch=Guid.NewGuid();var publisher=new UefaStatePublisher(epoch,snapshot,world,start.Watermark);
            saves.AdoptLoaded(new UefaSaveSession(publisher,world,9,Path.Combine(folder,scenario)),world,newEpoch,9);
            int tvCalls=0;money=new(Read,Write,control,transport,saves,definition.Source,definition.Approval,
                r=>{if(!r.Matches(Read(control,80)))throw new InvalidDataException("Stale held owner");},
                _=>{tvCalls++;throw new Exception("Frozen TV must not be reranked");},logs.Add);
            void Tick(){money.Tick();if(money.Problem is not null)throw new Exception(scenario+": "+money.Problem);}
            void Advance(int n){foreach(int at in new[]{12,20,UefaNativeWorld4Image.FullOffset+12,UefaNativeWorld4Image.FullOffset+20,fin+12,year+8})P(before,at,I(before,at)+n);}
            Request(1);
            if(scenario=="wrong-world"){
                P(wire,36,(int)world.Token+1);money.Tick();Need(money.Problem is not null&&I(wire,56)==-1,"foreign world refused before any command");
                Need(publisher.ReadPublished(epoch).Revision==snapshot.RevisionId,"foreign world cannot publish");continue;
            }
            Tick();Need(!saves.CanBeginLoad&&saves.MoneyPending,"load held during money operation");
            Need(I(wire,56)==(fresh?2:5)&&I(wire,44)==1&&I(wire,48)==0,"missing entry proposed; frozen entry paid without quote");
            string? newAck=null;
            if(fresh){
                var group=policy.Entry(paid.Season,0,paid.Full.Phase.Cups[0].Slots);
                var quotes=group.Quotes.Select(q=>new UefaNativeFinance2Image.Award(q.TeamUid,q.CompetitionUid,q.Stage,q.Kind,q.Reason,q.Euro,q.Euro*2,0)).ToArray();
                Need(wire.AsSpan(112,32).SequenceEqual(Convert.FromHexString(group.FactsSha256)),"approved entry facts used");
                Request(2,1,0,36);Convert.FromHexString(group.FactsSha256).CopyTo(wire,112);
                for(int row=0;row<36;row++){var q=quotes[row];int at=UefaPrivateMoneyTransport.RowsOffset+row*32;
                    foreach(var c in new[]{(0,q.TeamUid),(4,q.CompetitionUid),(8,q.Stage),(12,q.Kind),(16,q.Reason),(20,q.Euro),(24,q.NativeBase)})P(wire,at+c.Item1,c.Item2);}
                if(scenario=="tampered-eur"){
                    P(wire,UefaPrivateMoneyTransport.RowsOffset+20,quotes[0].Euro+1);money.Tick();
                    Need(money.Problem is not null&&I(wire,56)==-1,"incorrect converted EUR rejected before native commit");
                    Need(UefaModernFinancialFacts.Find(UefaDomainCodec.Decode(publisher.ReadPublished(epoch).Frozen.Read(),world),paid.Season,1,0) is null,
                        "rejected quote never publishes a frozen receipt");continue;
                }
                Tick();Need(I(wire,56)==3,"semantic quote approval required before commit");newAck=Convert.ToHexString(wire.AsSpan(144,32)).ToLowerInvariant();
                Need(newAck.Any(c=>c!='0'),"immutable retention acknowledgement published");
                P(before,year+4,I(before,year+4)|2);Convert.FromHexString(group.FactsSha256).CopyTo(before,year+48+32);
                wire.AsSpan(UefaPrivateMoneyTransport.RowsOffset,36*32).CopyTo(before.AsSpan(year+UefaNativeFinance2Image.RowsOffset+512*32));Advance(1);
                Request(3,1,0,36,events:1);Tick();Need(I(wire,56)==4,"new freeze published before native retention ACK");
                var retainedState=UefaDomainCodec.Decode(publisher.ReadPublished(epoch).Frozen.Read(),world);
                var retained=UefaModernFinancialFacts.Find(retainedState,paid.Season,1,0)!;
                Need(retained.AcknowledgementSha256==newAck&&retained.CopyCapture().NativeSourceEpoch==newEpoch,"new facts use current loaded epoch, not original saved epoch");
                serial++;Request(1);Tick();Need(I(wire,56)==5,"committed unpaid group scheduled without second FX");
            }
            int credited=scenario=="partial-credit"?2:36;
            for(int i=0;i<credited;i++)P(before,year+UefaNativeFinance2Image.RowsOffset+(512+i)*32+28,1);Advance(credited);
            Request(3,1,0,result:credited==36?1:0,events:credited,credits:credited);
            if(credited!=36){money.Tick();Need(money.Problem is not null&&I(wire,56)==4&&saves.MoneyPending,"partial returned credits published, held and acknowledged");}
            else{Tick();Need(I(wire,56)==4,"returned credits published before acknowledgement");}
            var after=UefaDomainCodec.Decode(publisher.ReadPublished(epoch).Frozen.Read(),world);
            Need(UefaNativeWorld4Image.FromCheckpoint(after.Runs.NativeCheckpoint!,after).Finance.Years[0].Credits==paid.Finance.Years[0].Credits-36+credited,
                "exact returned receipt count retained");
            Need(UefaModernFinancialFacts.Find(after,paid.Season,1,0)!.AcknowledgementSha256==(newAck??original.AcknowledgementSha256),"original FX/prices and acknowledgement preserved");
            Need(tvCalls==0,"frozen TV never requested new native rankings");total+=credited;
            if(credited!=36)continue;
            serial++;Request(1);Tick();Need(I(wire,56)==1,"all settled groups finish without another payment");
            P(wire,12,0);P(wire,16,5);P(wire,56,0);money.Tick();Need(saves.CanBeginLoad&&!saves.MoneyPending,"load released only after native finish");
            Request(1);P(wire,20,8);Tick();Need(I(wire,56)==1,"new invocation does not reprice or repay settled groups");
            File.WriteAllBytes(Path.Combine(folder,scenario+".envelope.bin"),UefaStateEnvelope.Encode(publisher.ReadPublished(epoch).Frozen.Read()));
        }
        string result=JsonSerializer.Serialize(new{Status="PASS_OWNED_MANAGED_MONEY_MONITOR_APPROVED_POLICY_MOCK_NATIVE_NOT_FM",Checks=checks,
            Scenarios=5,MockReturnedCredits=total,FreshFx="MOCK x2",ActualNativeFactoryAndController="PENDING"});
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),result);Console.WriteLine(result);return 0;
    }
}
