using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

// Complete owned companion derivative only. No accepted save migration, live
// capture, real FX, database edit or actual game balance is performed here.
internal static class ModernFinancialFactsChecks
{
    private static int checks;
    private static void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
    private static void Reject(Action action,string why)
    {try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Accepted: "+why);}
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static void Put(byte[] b,int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),value);
    private static UefaNativeScoreArchiveImage DrawScores(UefaPairTable table)
    {
        var rows=new List<(int,int)>();int[] ids=table.SlotTeamUids;
        for(int d=0;d<table.Matchdays;d++)for(int i=0;i<36;i++)if(table.Opponents[d*36+i]>0)rows.Add((ids[i],ids[table.Opponents[d*36+i]-1]));
        byte[] b=new byte[UefaNativeScoreArchiveImage.ByteLength];Put(b,0,1);Put(b,4,b.Length);Put(b,8,table.Stage.Season);Put(b,12,rows.Count);
        for(int i=0;i<rows.Count;i++){
            int p=16+i*28;Put(b,p,table.Stage.CompetitionUid);Put(b,p+4,table.Stage.Season);Put(b,p+12,rows[i].Item1);Put(b,p+16,rows[i].Item2);
            Put(b,p+20,(table.Stage.Season<<16)+243);
        }
        return UefaNativeScoreArchiveImage.Read(b,table.Stage.Season);
    }
    private static byte[] Finance(int season,int[] initial,int[] phase,string policy,UefaModernFinancePolicy.Group[] groups,bool paid)
    {
        byte[] b=new byte[UefaNativeFinance2Image.ByteLength];Put(b,0,2);Put(b,4,b.Length);Put(b,8,1);
        Put(b,16,season);Put(b,20,1023);Put(b,28,initial.Length);Convert.FromHexString(policy).CopyTo(b,32);int events=11;
        foreach(var group in groups){
            int g=group.Kind==4?0:1+(group.Kind-1)*3+group.Cup,first=g==0?0:512+(g-1)*36;
            Convert.FromHexString(group.FactsSha256).CopyTo(b,16+48+g*32);var quotes=group.Quotes;
            for(int i=0;i<quotes.Length;i++){
                var q=quotes[i];int p=16+368+(first+i)*32;int actualPaid=paid&&q.Reason==1?1:0;events+=actualPaid;
                foreach(var cell in new[]{(0,q.TeamUid),(4,q.CompetitionUid),(8,q.Stage),(12,q.Kind),(16,q.Reason),(20,q.Euro),(24,q.Euro*2),(28,actualPaid)})Put(b,p+cell.Item1,cell.Item2);
            }
        }
        Put(b,12,events);Put(b,24,events);var native=UefaNativeFinance2Image.Read(b);
        Need(native.Years[0].InitialUids.SequenceEqual(initial)&&native.Years[0].PhaseUids.SequenceEqual(phase),"typed native initial/canonical field");return b;
    }
    private static byte[] World(byte[] sporting,byte[] finance)
    {
        byte[] b=new byte[UefaNativeWorld4Image.ByteLength],full=sporting.ToArray();int added=BitConverter.ToInt32(finance,12);
        Put(full,12,checked(BitConverter.ToInt32(full,12)+added));Put(full,20,checked(BitConverter.ToInt32(full,20)+added));
        Put(b,0,4);Put(b,4,b.Length);Put(b,8,BitConverter.ToInt32(full,24+80));Put(b,12,BitConverter.ToInt32(full,20));
        Put(b,16,BitConverter.ToInt32(full,8));Put(b,20,added);Put(b,24,2);full.CopyTo(b,32);finance.CopyTo(b,64404);return b;
    }
    private static UefaDomainState Edit(UefaDomainState state,Action<JsonNode> change)
    {
        var node=JsonNode.Parse(state.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText())!;change(node);
        var extra=new Dictionary<string,JsonElement>(state.Accounting.Extra){[UefaModernFinancialFacts.Key]=JsonSerializer.SerializeToElement(node)};
        return state with{Accounting=state.Accounting with{Extra=extra}};
    }
    private static UefaDomainState AlignOwnedPhaseFixture(UefaDomainState state,UefaNativeFullImage full)
    {
        // The historical toy paired a source native plan with an independently
        // generated managed plan. Derive the NEW test fixture from its exact
        // native matrix. Dates are retained toy matchday dates, not FM evidence.
        var pairs=state.Draws.PairTables.ToList();var fixtures=state.Draws.Fixtures.ToList();
        var tables=state.Seeding.Tables.ToList();
        for(int cup=0;cup<3;cup++){
            var c=full.Phase.Cups[cup];var stage=new UefaStageKey(c.Uid,full.Season,0);
            int[] matrix=Enumerable.Range(0,c.Games).SelectMany(day=>Enumerable.Range(0,36)
                .Select(slot=>(int)(sbyte)full.Bytes[UefaNativeFullImage.PlansOffset+cup*1104+20+day*64+slot])).ToArray();
            int index=pairs.FindIndex(p=>p.Stage==stage);Need(index>=0,"owned phase pair table exists");
            pairs[index]=pairs[index] with{SlotTeamUids=c.Slots.ToArray(),Matchdays=c.Games,Opponents=matrix};
            var dates=fixtures.Where(f=>f.Key.Stage==stage).GroupBy(f=>f.Key.Round)
                .ToDictionary(g=>g.Key,g=>g.Select(f=>f.Date).Distinct().Single());
            fixtures.RemoveAll(f=>f.Key.Stage==stage);
            for(int day=0;day<c.Games;day++){
                int match=0;
                for(int slot=0;slot<36;slot++)if(matrix[day*36+slot]>0)
                    fixtures.Add(new(new(stage,day,match++,1),c.Slots[slot],c.Slots[matrix[day*36+slot]-1],dates[day],null));
                Need(match==18,"owned exact native oriented round");
            }
            var rows=c.Seeds.OrderByDescending(r=>r[9]).ThenBy(r=>r[10])
                .Select((r,i)=>new UefaRankingRow(i+1,r[0],r[9])).ToArray();
            int tableIndex=tables.FindIndex(t=>t.Purpose==UefaRankingPurpose.Draw&&t.Entity==UefaRankingEntity.Club
                &&t.CalculationSeason==full.Season&&t.Rows.Select(r=>r.EntityUid).Order().SequenceEqual(c.Slots.Order()));
            Need(tableIndex>=0,"owned native draw ranking exists");tables[tableIndex]=tables[tableIndex] with{Rows=rows};
        }
        return state with{Draws=state.Draws with{PairTables=pairs.ToArray(),Fixtures=fixtures.ToArray()},
            Seeding=state.Seeding with{Tables=tables.ToArray()}};
    }
    internal static int Main(string[] args)
    {
        Need(args.Length==3&&!Directory.Exists(args[2]),"approved finance source, retained OWNED toy save, NEW output folder");
        string toy=Path.GetFullPath(args[1]);byte[] native=File.ReadAllBytes(toy);string nativeHash=Hash(native);
        var bound=File.ReadAllBytes(Path.Combine(Path.GetDirectoryName(toy)!,".fm08-uefa",nativeHash+".uefa"));
        Need(Encoding.ASCII.GetString(bound,0,8)=="FMUEFAC1","owned companion binder");
        string exe=Convert.ToHexString(bound.AsSpan(56+64,32)),rules=Convert.ToHexString(bound.AsSpan(56+96,32));
        var saved=UefaCompanionStore.LoadMatchedSave(toy,exe,rules);var context=UefaDomainCodec.Decode(saved,UefaDomainCodec.ReadStoredWorld(saved));
        var old=UefaNativeWorldImage.FromCheckpoint(context.Runs.NativeCheckpoint!,context);
        byte[] raw=old.Full.Bytes.ToArray();Put(raw,12,checked((int)(old.Full.RetiredEvents-old.Finance.Events)));
        Put(raw,20,checked((int)(old.Full.Watermark-old.Finance.Events)));var full=UefaNativeFullImage.Read(raw,context.Seeding,true);
        Need(!full.InitialQualifyingPending&&full.Phase.Cups.All(c=>(c.Stages&1)!=0),"owned completed native sporting frame");
        context=AlignOwnedPhaseFixture(context,full);
        byte[] rates=File.ReadAllBytes(Path.Combine(args[0],"OFFICIAL_RATE_FACTS_2026_27.json"));byte[] approval=File.ReadAllBytes(Path.Combine(args[0],"APPROVED_FINANCE_POLICY.json"));
        var policy=UefaModernFinancePolicy.Read(rates,approval,Hash(rates),Hash(approval));int year=full.Season;
        var plan=context.Seeding.AnnualAccessPlans!.Single(p=>p.Season==year);var run=context.Seeding.QualifyingSeasons!.Single(r=>r.Season==year);
        int[] initial=plan.Entrants.Select(e=>e.TeamUid).Order().ToArray(),phase=full.Phase.Cups.SelectMany(c=>c.Slots).ToArray();
        var groups=new List<UefaModernFinancePolicy.Group>{policy.Qualification(plan,run,phase)};
        foreach(int kind in new[]{1,2,3})for(int cup=0;cup<3;cup++){
            int[] ids=full.Phase.Cups[cup].Slots;
            if(kind==1)groups.Add(policy.Entry(year,cup,ids));
            else if(kind==2){
                var observations=ids.Select((id,i)=>{int nation=plan.DrawClubs!.Single(c=>c.TeamUid==id).NationUid;
                    return new UefaModernFinancePolicy.TvClub(id,nation,Array.FindIndex(plan.Ranking,r=>r.NationUid==nation)+1,
                        BitConverter.SingleToUInt32Bits(1000-i),1000000-i*1000);}).ToArray();
                groups.Add(policy.Television(year,cup,ids,observations,new string('c',64))); // explicit MOCK native capture
            }else{
                var table=context.Draws.PairTables.Single(t=>t.Stage==new UefaStageKey(full.Phase.Cups[cup].Uid,year,0));
                groups.Add(policy.LeagueRanking(year,cup,ids,full.Phase.Cups[cup].Bracket.Skip(2).Take(36).ToArray(),table,DrawScores(table)));
            }
        }
        var state=context with{Runs=context.Runs with{NativeCheckpoint=null}};state=UefaModernFinancialFacts.EnsurePolicy(state,rates,approval);
        var retained=new List<UefaModernFinancialFacts.Retained>();
        foreach(var group in groups){
            var prices=group.Quotes.Select(q=>new UefaNativeFinance2Image.Award(q.TeamUid,q.CompetitionUid,q.Stage,q.Kind,q.Reason,q.Euro,q.Euro*2,0)).ToArray();
            var receipt=UefaModernFinancialFacts.RetainForCommit(context,full,rates,approval,group,prices);retained.Add(receipt);
            string digest=receipt.AcknowledgementSha256;var alias=receipt.Quotes;alias[0]=alias[0] with{NativeBase=1};
            Need(receipt.AcknowledgementSha256==digest&&receipt.Quotes[0].NativeBase!=1,"immutable accepted conversion");
            state=UefaModernFinancialFacts.Attach(state,receipt);
        }
        byte[] finance=Finance(year,initial,phase,policy.Sha256,groups.ToArray(),true);byte[] world=World(raw,finance);
        var image=UefaNativeWorld4Image.Read(world,state);state=image.Project(state,context.Runs.NativeCheckpoint!.NativeSaveDate);
        var snapshot=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),year,1,exe,rules);
        byte[] envelope=UefaStateEnvelope.Encode(snapshot);
        var loaded=UefaDomainCodec.Decode(UefaStateEnvelope.Decode(envelope,snapshot.CareerId,exe,rules),state.Runs.World);
        Need(UefaNativeCheckpointBridge.RestoreWorld4Image(snapshot,state.Runs.World).SequenceEqual(world),"exact paid World4 and facts survive full domain codec");
        Need(retained.All(r=>UefaModernFinancialFacts.Find(loaded,r.Season,r.Kind,r.Cup)!.AcknowledgementSha256==r.AcknowledgementSha256),"loaded receipts keep original price/source epoch acknowledgements");
        Need(UefaDomainCodec.Encode(loaded,snapshot.CareerId,snapshot.RevisionId,year,1,exe,rules).Sections[5].SequenceEqual(snapshot.Sections[5]),"accounting facts byte stable after roundtrip");
        Reject(()=>UefaNativeWorld4Image.Read(world,context),"no silent structural-only acceptance of paid money without approved facts");
        var missing=Edit(state,n=>n["Captures"]!.AsArray().RemoveAt(0));Reject(()=>UefaNativeWorld4Image.Read(world,missing),"missing frozen group receipt");
        var badBase=Edit(state,n=>n["Captures"]![0]!["Quotes"]![0]!["NativeBase"]=1);Reject(()=>UefaNativeWorld4Image.Read(world,badBase),"retained base conversion changed");
        var badPolicy=Edit(state,n=>n["Policies"]![0]!["Sha256"]=new string('a',64));Reject(()=>UefaNativeWorld4Image.Read(world,badPolicy),"approved policy identity changed");
        var wrongWorld=Edit(state,n=>n["Captures"]![0]!["World"]!["Token"]=1);Reject(()=>UefaNativeWorld4Image.Read(world,wrongWorld),"foreign quote world");
        var noTvProof=groups.Single(g=>g.Kind==2&&g.Cup==0);
        using(var tv=JsonDocument.Parse(noTvProof.Facts)){
            var input=tv.RootElement.GetProperty("Inputs");var unproved=policy.Television(year,0,input.GetProperty("Canonical").Deserialize<int[]>()!,input.GetProperty("Observed").Deserialize<UefaModernFinancePolicy.TvClub[]>()!);
            Reject(()=>UefaModernFinancialFacts.RetainForCommit(context,full,rates,approval,unproved,retained.Single(r=>r.Kind==2&&r.Cup==0).Quotes),"external/unproven TV capture refuses retention");
        }
        byte[] changedPrice=world.ToArray();int p=64404+16+368+512*32+24;Put(changedPrice,p,BitConverter.ToInt32(changedPrice,p)+1);
        Reject(()=>UefaNativeWorld4Image.Read(changedPrice,state),"native base price differs from retained receipt even with valid scalar bounds");
        Reject(()=>UefaDomainCodec.Encode(state with{Runs=state.Runs with{NativeCheckpoint=context.Runs.NativeCheckpoint}},Guid.NewGuid(),Guid.NewGuid(),year,1,exe,rules),"modern facts cannot downgrade into classic financial schema");
        Need(UefaModernFinancialFacts.Attach(state,retained[0]).Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText()==state.Accounting.Extra![UefaModernFinancialFacts.Key].GetRawText(),"same retained receipt attach idempotent");
        Directory.CreateDirectory(args[2]);File.WriteAllBytes(Path.Combine(args[2],"owned-modern-paid.uefa-envelope.bin"),envelope);
        File.WriteAllBytes(Path.Combine(args[2],"owned-modern-paid-world4.bin"),world);
        var result=new{Status="PASS_COMPLETE_OWNED_WORLD4_FINANCIAL_FACTS_REPLAY_NOT_GAME_OR_ACCEPTED_SAVE_MIGRATION",Checks=checks,Season=year,Initial=initial.Length,
            NativeReturnedReceipts=image.Finance.Years[0].Credits,TVRecipients=108,EnvelopeBytes=envelope.Length,AccountingSectionBytes=snapshot.Sections[5].Length,
            PolicySha256=policy.Sha256,OriginalToySaveUnchanged=Hash(File.ReadAllBytes(toy))==nativeHash,MockFXAndGoals=true};
        File.WriteAllText(Path.Combine(args[2],"RESULT.json"),JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(result));return 0;
    }
}
