using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class AnnualNativeOwnerSourceChecks
{
    private const uint Annual=0x7C000000,Projection=0x7D000000;
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static void W(byte[] b,int at,int v)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),v);
    private sealed class Memory
    {
        internal readonly Dictionary<uint,byte> Data=new();internal int Projections,Initializations,Archives,Writes;
        internal Memory(JsonElement fixture){foreach(var s in fixture.GetProperty("Segments").EnumerateArray())Put(s.GetProperty("Address").GetUInt32(),Convert.FromBase64String(s.GetProperty("Base64").GetString()!));}
        internal void Put(uint at,byte[] b){for(int i=0;i<b.Length;i++)Data[at+(uint)i]=b[i];}
        internal void Number(uint at,int n){byte[] b=new byte[4];W(b,0,n);Put(at,b);}
        internal uint Number(uint at)=>U(Read(at,4),0);
        internal byte[] Read(uint at,int count){var b=new byte[count];for(int i=0;i<count;i++)if(!Data.TryGetValue(at+(uint)i,out b[i]))throw new InvalidDataException($"Unmapped owned source {at+i:X8}");return b;}
        internal void Write(uint at,byte[] b){Writes++;Put(at,b);}
    }
    public static int Main(string[] args)
    {
        string folder=args[0];Directory.CreateDirectory(folder);
        using var memoryDoc=JsonDocument.Parse(File.ReadAllBytes(args[1]));using var sourceDoc=JsonDocument.Parse(File.ReadAllBytes(args[2]));
        var fixture=memoryDoc.RootElement;var source=sourceDoc.RootElement;byte[] registry=File.ReadAllBytes(args[3]);string generic=File.ReadAllText(args[4]);
        byte[] phase=File.ReadAllBytes(args[5]),closedFull=File.ReadAllBytes(args[6]),archive=File.ReadAllBytes(args[7]);
        int pid=source.GetProperty("Pid").GetInt32();uint date=source.GetProperty("PackedDate").GetUInt32();
        var access=UefaAccessList.Parse(generic);var policy=UefaCoefficientPolicy.LoadPinned(System.Text.Encoding.UTF8.GetBytes(generic));
        var passed=new List<string>();void Check(bool good,string label){if(!good)throw new Exception(label);passed.Add(label);}
        void Refuse(Action action,string label){try{action();}catch(InvalidDataException){Check(true,label);return;}throw new Exception("Accepted "+label);}
        var sourceClubs=source.GetProperty("ClubFirstTeams").EnumerateArray().ToDictionary(c=>c.GetProperty("TeamUid").GetInt32());
        UefaAnnualInputSnapshot Snapshot(Memory m,uint d)=>UefaAnnualNativeInputReader.ReadSnapshot(m.Read,registry,pid,d,UefaAnnualInputSnapshot.ExecutableSha256);
        Memory Fresh(bool conference=true){var m=new Memory(fixture);
            // Repair explicit OWNED fixture raw Vaduz country to the pinned
            // Swiss native relation; the retained JSON only exported association.
            uint swiss=source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray().Single(r=>r.GetProperty("NationUid").GetInt32()==770).GetProperty("NationPointer").GetUInt32();
            m.Number(sourceClubs[5720002].GetProperty("ClubPointer").GetUInt32()+0xDC,unchecked((int)swiss));
            if(conference){const uint comp=0x79000000,data=0x79001000;uint template=source.GetProperty("Competitions").EnumerateArray().Single(c=>c.GetProperty("Uid").GetInt32()==1301396).GetProperty("Address").GetUInt32();
                m.Put(comp,m.Read(template,0x140));m.Number(comp+0x14,99000001);m.Number(comp+0x2C,0);m.Number(comp+0xE0,0);
                uint head=fixture.GetProperty("CompHeader").GetUInt32(),old=m.Number(head+4);int count=unchecked((int)m.Number(head+8));var entries=new byte[(count+1)*4];m.Read(old,count*4).CopyTo(entries,0);W(entries,count*4,unchecked((int)comp));m.Put(data,entries);m.Number(head+4,unchecked((int)data));m.Number(head+8,count+1);m.Number(head+12,count+1);
            }return m;
        }
        var world=new UefaWorldKey(338370,0,2007,1,new string('A',64),new[]{1301394,1301396,99000001});
        var emptyBook=new UefaSeedingBook(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>());
        UefaDomainState State(UefaSeedingBook book)=>new(new(world,Array.Empty<UefaStageState>()),new(Array.Empty<UefaPairTable>(),Array.Empty<UefaFixtureState>(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),book,new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>()));
        var career=Guid.NewGuid();var runtime=Guid.NewGuid();
        UefaAnnualOwnerContext Context(Memory m,byte[] full,UefaDomainState state,bool initial,uint d){
            var envelope=UefaDomainCodec.Encode(state,career,Guid.NewGuid(),2008,1,UefaAnnualInputSnapshot.ExecutableSha256,new string('B',64));
            var checkpoint=new UefaPublishedCheckpoint(runtime,UefaNativeFullImage.Header(full).Watermark,envelope.RevisionId,new(envelope));var h=new byte[64];W(h,0,2);W(h,4,UefaPrivateAnnualTransport.Size);W(h,8,1);W(h,12,1);W(h,16,1);W(h,20,1);W(h,24,(int)UefaNativeFullImage.Header(full).Epoch);W(h,28,(int)UefaNativeFullImage.Header(full).Watermark);W(h,32,2008);W(h,36,initial?2008:2009);W(h,40,(int)world.Token);W(h,44,unchecked((int)d));W(h,48,1301394);
            m.Put(Annual,new byte[UefaPrivateAnnualTransport.Size]);m.Put(Annual,h);m.Put(Annual+64,full);m.Put(Projection,new byte[UefaPrivateAnnualTransport.ProjectionRequest.ControlBytes]);m.Number(Projection,1);m.Number(Projection+4,UefaPrivateAnnualTransport.ProjectionRequest.ControlBytes);m.Number(Projection+8,1);m.Number(0x01B1EE14,unchecked((int)d));return new(new(h,full),checkpoint,state);
        }
        void CompleteNative(Memory m,UefaAnnualOwnerContext ctx,byte[]? scores=null){
            int command=unchecked((int)m.Number(Annual+52));
            if(command==6){
                var b=m.Read(Projection+64,UefaNativeCoefficientProjectionImage.ByteLength);int nc=I(b,40),nn=I(b,44);m.Projections++;
                for(int j=0;j<nc;j++){
                    int at=48+j*84,uid=I(b,at),head=I(b,at+16);uint club=sourceClubs[uid].GetProperty("ClubPointer").GetUInt32(),block=m.Number(club+0x1B4),items=m.Number(block+8);
                    m.Put(block,b.AsSpan(at+52,4).ToArray());m.Put(block+20,b.AsSpan(at+56,4).ToArray());m.Put(block+24,b.AsSpan(at+60,2).ToArray());
                    for(int k=0;k<5;k++)m.Put(m.Number(items+(uint)((head+4-k)%5)*4),b.AsSpan(at+64+k*4,4).ToArray());
                }
                var rows=source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray().ToDictionary(r=>r.GetProperty("NationUid").GetInt32());var order=new List<(uint Row,float Points,int Uid)>();
                for(int j=0;j<nn;j++){
                    int at=688176+j*68,uid=I(b,at);var r=rows[uid];uint nation=r.GetProperty("NationPointer").GetUInt32(),row=r.GetProperty("RowPointer").GetUInt32();
                    m.Put(m.Number(nation+0x1C0),b.AsSpan(at+36,24).ToArray());m.Put(row+0x10,b.AsSpan(at+60,4).ToArray());m.Put(row+0x1C,b.AsSpan(at+64,4).ToArray());
                    order.Add((row,BitConverter.Int32BitsToSingle(I(b,at+60)),uid));
                }
                uint seed=fixture.GetProperty("Seed").GetUInt32(),rd=m.Number(seed+0x58);int rank=0;foreach(var row in order.OrderByDescending(r=>r.Points).ThenBy(r=>r.Uid))m.Number(rd+(uint)rank++*4,unchecked((int)row.Row));
                var receipt=new byte[40];W(receipt,0,1);W(receipt,4,40);for(int j=0;j<7;j++)W(receipt,8+j*4,I(b,new[]{8,16,20,24,28,12,40}[j]));W(receipt,36,nn);
                m.Put(Projection+UefaPrivateAnnualTransport.ProjectionRequest.ReceiptOffset,receipt);m.Number(Projection+12,0);m.Number(Projection+16,2);m.Number(Projection+20,(int)ctx.Request.Generation);m.Number(Projection+24,1);m.Number(Annual+52,0);
            }else if(command==4){
                m.Initializations++;var s=Snapshot(m,ctx.Request.PackedDate);var input=m.Read(Annual+UefaPrivateAnnualTransport.HistoryOffset,12304);int count=I(input,12);var b=new byte[49168];W(b,0,1);W(b,4,b.Length);W(b,8,ctx.Request.TargetYear);W(b,12,count);
                for(int j=0;j<count;j++){
                    int uid=I(input,16+j*12),at=16+j*48;var c=s.Clubs.Single(c=>c.TeamUid==uid);bool known=c.Coefficient.Existing;W(b,at,uid);W(b,at+4,c.AssociationNationUid!.Value);W(b,at+8,c.RawNationUid!.Value);W(b,at+12,BitConverter.SingleToInt32Bits(known?c.Coefficient.NativePoints!.Value:0.75f));W(b,at+16,known?c.Coefficient.NativeMilli!.Value:750);W(b,at+20,5);
                    int[] recent=known?c.Coefficient.RecentFirstMilli.ToArray():new[]{750,0,0,0,0};for(int k=0;k<5;k++)W(b,at+24+k*4,recent[k]);W(b,at+44,known?0:7);
                }
                m.Put(Annual+UefaPrivateAnnualTransport.HistoryOffset,b);m.Number(Annual+52,0);
            }else if(command==5){m.Archives++;m.Put(Annual+UefaPrivateAnnualTransport.HistoryOffset,scores??throw new Exception("Missing OWNED scores"));m.Number(Annual+52,0);}
            else throw new Exception("Unexpected native mock command "+command);
        }
        int guards=0,holders=0;bool stale=false;
        void Assert(UefaAnnualOwnerContext c){guards++;if(stale)throw new InvalidDataException("OWNED stale source");}
        UefaTitleholder[] Holders(UefaAnnualOwnerContext c){holders++;return new[]{600,1736,868}.Select((u,j)=>new UefaTitleholder(new[]{1301394,1301396,99000001}[j],c.Request.TargetYear-1,u)).ToArray();}
        UefaAnnualNativeOwnerSource Owner(Memory m)=>new(m.Read,m.Write,Annual,Projection,registry,access,policy,pid,UefaAnnualInputSnapshot.ExecutableSha256,Assert,Holders,c=>c.Request.SourceYear-1);
        var first=new byte[64372];W(first,0,2);W(first,4,64372);W(first,8,2008);W(first,16,4);phase.CopyTo(first,24);
        var memory=Fresh();var context=Context(memory,first,State(emptyBook),true,date);var owner=Owner(memory);
        Check(owner.Prepare(context) is null&&memory.Number(Annual+52)==6&&holders==0,"initial begins command6 before provider holders/factor budgeting");
        var initialPacket=memory.Read(Projection+64,692528);Check(owner.Prepare(context) is null&&memory.Read(Projection+64,692528).SequenceEqual(initialPacket),"pending initial projection polls same operation without regenerate/write");
        Check(owner.PreparedClosedState is null&&owner.ProjectionReceipt is null,"no native confirmation/publication candidate while projection pending");
        CompleteNative(memory,context);var draft=owner.Prepare(context)!;Check(draft is not null&&draft.FactorCount==647&&holders==1&&memory.Projections==1,"initial normalized snapshot budgets647once after one confirmed projection");
        var normalized=Snapshot(memory,date);var projectionReceipt=owner.ProjectionReceipt!;Check(normalized.SnapshotSha256!=projectionReceipt.SourceSnapshotSha256,"provider uses NEW normalized source capture not preprojection JSON");
        var factors=Enumerable.Range(0,draft!.FactorCount).Select(i=>(byte)(i%31)).ToArray();Check(draft.Complete(factors) is null&&memory.Number(Annual+52)==4,"selected init command4 async follows allocation using fixed native factors");
        Check(draft.Complete(factors) is null&&memory.Projections==1&&memory.Initializations==0,"pending selected init never reprojects reallocates or resamples");
        CompleteNative(memory,context);var result=draft.Complete(factors)!;var plan=result.AnnualAccessPlans!.Single();Check(plan.Entrants.Length==234&&plan.Byes!.Length==3,"complete canonical first plan preserves234selected and approved three early BYEs");
        Check(plan.Extra!.ContainsKey(UefaAnnualNativeOwnerSource.ProjectionReceiptKey)&&plan.Extra.ContainsKey(UefaAnnualNativeOwnerSource.ProjectionPolicyKey)&&result.Extra is null,"projection provenance resides in TARGET plan extras not seeding book extras");
        Check(draft.PreparedClosedState!() is null&&draft.ProjectionReceipt!()!.FullRequestSha256==projectionReceipt.FullRequestSha256,"Draft atomic publisher callbacks expose initialreceipt and no fake closed state");
        Check(plan.Extra["AnnualInputSourceSnapshotSha256"].GetString()==normalized.SnapshotSha256,"frozen allocation source hash is normalized afterimage capture");
        Check(JsonSerializer.Serialize(result)==JsonSerializer.Serialize(draft.Complete(factors))&&memory.Projections==1&&memory.Initializations==1,"repeated completed draft returns exact detached book without second native operations");
        Refuse(()=>draft.Complete(factors.Select((f,j)=>(byte)(j==0?30:f)).ToArray()),"changed factors cannot reroll completed owner");
        Refuse(()=>owner.Prepare(context),"source refusal is sticky and cannot resume into another operation");
        var missing=Fresh(false);var missingContext=Context(missing,first,State(emptyBook),true,date);var missingOwner=Owner(missing);Refuse(()=>missingOwner.Prepare(missingContext),"missing actual Conference COMP refuses BEFORE projection write");Check(missing.Writes==0,"actual source gap never publishes native mutation command");
        var changed=Fresh();var changedContext=Context(changed,first,State(emptyBook),true,date);var changedOwner=Owner(changed);_=changedOwner.Prepare(changedContext);stale=true;Refuse(()=>changedOwner.Prepare(changedContext),"injected stale held-world source refuses pending poll");stale=false;
        var badCheckpoint=Fresh();var badContext=Context(badCheckpoint,first,State(emptyBook),true,date);badContext=badContext with{Checkpoint=badContext.Checkpoint with{ProcessedEvent=1}};
        Refuse(()=>Owner(badCheckpoint).Prepare(badContext),"publisher checkpoint event mismatch refuses before native command");

        // Ordinary positive: remap all synthetic retained native UIDs to actual
        // eligible EXISTING source clubs. Sporting results remain OWNED data.
        memory=Fresh();uint closedDate=(2009u<<16)|156u;var snap=Snapshot(memory,date);int aa=UefaNativeFullImage.AnnualOffset;
        var shape=new UefaQualifyingShape(I(closedFull,aa+12),I(closedFull,aa+16),I(closedFull,aa+20),I(closedFull,aa+24));var graph=UefaQualificationPlan.Build(shape);var oldEntries=new List<UefaSeatedEntrant>();
        for(int n=0;n<22;n++){var node=graph.Nodes[n];for(int j=0;j<node.NewEntries;j++){
            int uid=I(closedFull,aa+108+(n*128+j)*4),cup=UefaQualificationPlan.CompetitionUid(node.Key.Cup);int seed=Enumerable.Range(0,cup==1301394?8:cup==1301396?5:4).Single(s=>UefaAccessList.Entry(node.Key.Cup,s)==node.Key);oldEntries.Add(new(cup,2008,seed,uid));
        }}
        int[] pool=snap.Clubs.Where(c=>c.SeniorEligible&&c.AssociationNationUid is int n&&snap.Ranking.Any(r=>r.NationUid==n)&&c.Coefficient.Existing).Take(oldEntries.Count).Select(c=>c.TeamUid).ToArray();
        var map=oldEntries.Select((e,j)=>(Old:e.TeamUid,New:pool[j])).ToDictionary(p=>p.Old,p=>p.New);var complete=closedFull.ToArray();
        for(int i=0;i+4<=complete.Length;i+=4)if(map.TryGetValue(I(complete,i),out int uid))W(complete,i,uid);
        // Native disciplinary events store A<B and per-side quantities.
        for(int c=0;c<3;c++){int ledger=24+11700+c*7208,count=I(complete,ledger);for(int e=0;e<count;e++){int at=ledger+296+e*48;if(I(complete,at)>I(complete,at+4))for(int k=0;k<12;k+=2){int a=I(complete,at+k*4),b=I(complete,at+(k+1)*4);W(complete,at+k*4,b);W(complete,at+(k+1)*4,a);}}}
        var entrants=oldEntries.Select(e=>e with{TeamUid=map[e.TeamUid]}).ToArray();int Nation(int uid)=>snap.Clubs.Single(c=>c.TeamUid==uid).AssociationNationUid!.Value;
        var ranks=snap.Ranking.Select(n=>new UefaAssociationAccessInput(n.NationUid,n.FiveSeasonMilli,0)).ToArray();var domestic=ranks.Select(n=>new UefaDomesticSeasonInput(n.NationUid,20000+n.NationUid,2007,UefaDomesticResultSource.CompletedCareer,
            entrants.Where(e=>Nation(e.TeamUid)==n.NationUid).Select(e=>e.TeamUid).ToArray(),null,null,snap.Clubs.Where(c=>c.SeniorEligible&&c.AssociationNationUid==n.NationUid).Select(c=>c.TeamUid).ToArray())).ToArray();
        var priorHolders=entrants.Take(3).Select((e,j)=>new UefaRebalanceHolder((UefaQualifyingCup)j,e.TeamUid,Nation(e.TeamUid),false)).ToArray();
        var previousPlan=new UefaAnnualAccessPlan(1,2008,true,ranks,domestic,priorHolders,shape,entrants,entrants.Select(e=>new UefaAnnualClubScore(e.TeamUid,0)).ToArray(),Array.Empty<UefaAccessMove>());
        var book=emptyBook with{Seated=entrants,Titleholders=priorHolders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid)).ToArray(),AnnualAccessPlans=new[]{previousPlan}};
        var full=UefaNativeFullImage.Read(complete,book,true);var scores=archive.ToArray();int[] starts={0,8,16,20,22};var seen=new Dictionary<(int,int),int>();
        for(int i=0;i<I(scores,12);i++){
            int at=16+i*28,cup=I(scores,at),stage=I(scores,at+8);W(scores,at+12,map[I(scores,at+12)]);W(scores,at+16,map[I(scores,at+16)]);if(stage==0)continue;
            var key=(cup,stage);int row=seen.GetValueOrDefault(key);seen[key]=row+1;int tie=row/(stage==5?1:2);int winner=stage>=6?full.Annual!.State.Rounds.Single(r=>r.NativeStage==stage&&UefaQualificationPlan.CompetitionUid(r.Key.Cup)==cup).Results!.Single(t=>t.Tie==tie).Winner:full.Phase.Cups.Single(c=>c.Uid==cup).Winners[starts[stage-1]+tie];W(scores,at+24,I(scores,at+12)==winner?2:512);
        }
        context=Context(memory,complete,State(book),false,closedDate);owner=Owner(memory);int holdersBefore=holders;
        Check(owner.Prepare(context) is null&&memory.Number(Annual+52)==5,"ordinary begins read-only archive5 before coefficient projection or factor allocation");
        Check(owner.Prepare(context) is null&&memory.Archives==0,"ordinary archive polling repeats same pending request");
        CompleteNative(memory,context,scores);Check(owner.Prepare(context) is null&&memory.Number(Annual+52)==6&&owner.PreparedClosedState is null,"full archive closes managed accounting once then awaits native whole-cohort6 proof");
        CompleteNative(memory,context);draft=owner.Prepare(context)!;Check(draft.FactorCount==647&&memory.Projections==1&&memory.Archives==1&&holders==holdersBefore,"ordinary uses closed actual EPS and native final winners without configured initial holders");
        Check(owner.PreparedClosedState is not null&&owner.ProjectionReceipt!.ProjectionMode==UefaNativeCoefficientProjectionImage.Mode.ClosureExact,"ordinary exposes detached closed source state only after native receipt");
        var actualClosed=owner.PreparedClosedState!;UefaCoefficientSeasonAccounting.ValidateClosuresFromReceipt(actualClosed);Check(actualClosed.Draws.Fixtures.Length==959&&actualClosed.Accounting.Extra!.ContainsKey(UefaCoefficientSeasonAccounting.ClosureKey),"ordinary source includes complete959actual fixture results plus required replayable53country closure");
        factors=Enumerable.Range(0,draft.FactorCount).Select(j=>(byte)(j%31)).ToArray();var final=draft.Complete(factors);if(final is null){CompleteNative(memory,context);final=draft.Complete(factors);}
        Check(final is not null&&final.AnnualAccessPlans!.Single(p=>p.Season==2009).Entrants.Length==234,"ordinary normalized source completes canonical next allocation with234selected");
        Check(draft.PreparedClosedState!()!.Accounting.Clubs.Length==467&&draft.ProjectionReceipt!()!.ClosureSha256 is {Length:64},"atomic draft exposes exact467closed block targets and retained native projection confirmation");
        var repeat=Context(memory,complete,actualClosed,false,closedDate);var reloadOwner=Owner(memory);Refuse(()=>reloadOwner.Prepare(repeat),"existing closed year/reload cannot fake before snapshot or project year twice");
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="PASS_OWNED_SOURCE_ORCHESTRATION_NOT_FM",Checks=passed.Count,Passed=passed,Guards=guards,InitialSelected=234,OrdinarySelected=234,Factors=647,OrdinaryArchiveMatches=959,ProjectionCallbacks="TRUSTED_OWNED_MOCK_ONLY"},new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS",Checks=passed.Count,Guards=guards}));return 0;
    }
}
