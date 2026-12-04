using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using FmLauncher;

// OWNED managed coefficient-load/ACK proof. Memory starts from retained semantic
// observations, not a runtime dump. Native40 replies are CONSTRUCTED owned echoes.
internal static class PrivateCoefficientLoadChecks
{
    private const uint Load=0x7B000000,Projection=0x7D000000,Epoch=77,Generation=9,Token=456;
    private static readonly string Rules=new('b',64);
    private static readonly List<string> passed=new();
    private static byte[] registry=Array.Empty<byte>();private static int pid;private static UefaCoefficientPolicy policy=null!;
    private static JsonElement source,fixture;private static uint date;
    private static void Check(bool yes,string why){if(!yes)throw new Exception(why);passed.Add(why);}
    private static void Need(bool yes,string why){if(!yes)throw new InvalidDataException("Owned native model: "+why);}
    private static void Reject(Action action,string why){try{action();}catch(InvalidDataException){Check(true,why);return;}throw new Exception("Accepted: "+why);}
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static void W(byte[] b,int at,uint v)=>BinaryPrimitives.WriteUInt32LittleEndian(b.AsSpan(at,4),v);
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static string Digest(UefaDomainState state)=>Hash(JsonSerializer.SerializeToUtf8Bytes(new{State=state,Unknown=state.UnknownSections.OrderBy(p=>p.Key).Select(p=>new{p.Key,p.Value})}));
    private sealed class Page {internal readonly byte[] Bytes=new byte[4096],Mapped=new byte[4096];}
    private sealed class Memory
    {
        private readonly Dictionary<uint,Page> pages=new();internal int Writes,CacheApplications,Adoptions;
        internal Action<uint,int>? Reading;
        internal Memory(){foreach(var segment in fixture.GetProperty("Segments").EnumerateArray())Put(segment.GetProperty("Address").GetUInt32(),Convert.FromBase64String(segment.GetProperty("Base64").GetString()!));
            var vaduz=source.GetProperty("ClubFirstTeams").EnumerateArray().Single(c=>c.GetProperty("TeamUid").GetInt32()==5720002);
            uint swiss=source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray().Single(n=>n.GetProperty("NationUid").GetInt32()==770).GetProperty("NationPointer").GetUInt32();
            Number(vaduz.GetProperty("ClubPointer").GetUInt32()+0xDC,swiss);Number(0x01B1EE14,date);
            Put(Load,new byte[UefaPrivateLoadMonitor.WorldSize]);Put(Projection,new byte[692632]);Number(Projection,2);Number(Projection+4,692632);Number(Projection+8,1);
        }
        internal void Put(uint at,byte[] b){for(int i=0;i<b.Length;i++){uint key=(at+(uint)i)&0xFFFFF000u;int offset=(int)((at+(uint)i)&4095);if(!pages.TryGetValue(key,out var p))pages.Add(key,p=new());p.Bytes[offset]=b[i];p.Mapped[offset]=1;}}
        internal void Number(uint at,uint v){var b=new byte[4];W(b,0,v);Put(at,b);}
        internal uint Number(uint at)=>U(Read(at,4),0);
        internal byte[] Read(uint at,int count){Reading?.Invoke(at,count);var b=new byte[count];for(int i=0;i<count;i++){uint a=at+(uint)i;if(!pages.TryGetValue(a&0xFFFFF000u,out var p)||p.Mapped[a&4095]==0)throw new InvalidDataException($"Unmapped retained byte {a:X8}");b[i]=p.Bytes[a&4095];}return b;}
        internal void Write(uint at,byte[] b){Writes++;Put(at,b);}
        internal void Ready(){Number(Projection+12,0);Number(Projection+16,0);Number(Projection+20,Generation);Number(Projection+24,0);}
        internal byte[] Header()=>Read(Load,64);
        internal void LoadFrame(UefaDomainState state,byte[] full,uint watermark){
            byte[] h=new byte[64];W(h,0,4);W(h,4,UefaPrivateLoadMonitor.WorldSize);W(h,8,7);W(h,12,Generation);W(h,16,1);W(h,24,Epoch);W(h,28,state.Runs.World.Token);W(h,32,date);W(h,56,watermark);W(h,60,1);
            Put(Load,h);Put(Load+UefaPrivateLoadMonitor.RestoreOffset+32,full);Ready();Writes=0;
        }
    }
    private static UefaAnnualInputSnapshot Snapshot(Memory m)=>UefaAnnualNativeInputReader.ReadSnapshot(m.Read,registry,pid,date,UefaAnnualInputSnapshot.ExecutableSha256);
    private static UefaDomainState Empty()=>new(new(UefaPrivateWorldIdentity.Register(Token,(2007u<<16),new string('a',64)),Array.Empty<UefaStageState>()),
        new(Array.Empty<UefaPairTable>(),Array.Empty<UefaFixtureState>(),Array.Empty<UefaQualifierBinding>(),Array.Empty<UefaExtraDraw>()),
        new(Array.Empty<UefaCardTotal>(),Array.Empty<UefaMatchKey>()),new(Array.Empty<UefaFrozenTable>(),Array.Empty<UefaHeldSize>(),Array.Empty<UefaSeatedEntrant>(),Array.Empty<UefaTitleholder>()),
        new(Array.Empty<UefaClubPoints>(),Array.Empty<UefaNationPoints>(),Array.Empty<UefaLedgerEntry>())){UnknownSections=new Dictionary<int,byte[]>{{99,new byte[]{1,2,3}}}};
    private static byte[] PendingFull(byte[] phase,bool initial){var b=new byte[64372];W(b,0,2);W(b,4,64372);W(b,8,2008);W(b,16,initial?4u:0u);phase.CopyTo(b,24);W(b,104,Epoch);return b;}
    private static byte[] Echo(byte[] request,uint epoch){var b=new byte[40];W(b,0,1);W(b,4,40);W(b,8,U(request,8));W(b,12,epoch);W(b,16,U(request,20));W(b,20,U(request,24));W(b,24,U(request,28));W(b,28,U(request,12));W(b,32,U(request,40));W(b,36,U(request,44));return b;}
    private static uint ClubBlock(Memory m,int uid){var c=source.GetProperty("ClubFirstTeams").EnumerateArray().Single(c=>c.GetProperty("TeamUid").GetInt32()==uid);return m.Number(c.GetProperty("ClubPointer").GetUInt32()+0x1B4);}
    private static void NativeValues(Memory m,byte[] request,bool apply,bool lifecycle=false)
    {
        int nc=I(request,40),nn=I(request,44);Need(nn==53,"exact53nations");
        for(int i=0;i<nc;i++){int at=48+i*84,head=I(request,at+16);uint block=ClubBlock(m,I(request,at)),items=m.Number(block+8);Need(m.Read(block+12,1)[0]==5&&m.Read(block+16,1)[0]==head,"ring metadata must agree");
            void Field(uint p,int before,int after,int count){if(apply){Need(m.Read(p,count).SequenceEqual(request.AsSpan(before,count).ToArray()),"exact native beforeimage");if(!request.AsSpan(before,count).SequenceEqual(request.AsSpan(after,count)))m.Put(p,request.AsSpan(after,count).ToArray());}else Need(m.Read(p,count).SequenceEqual(request.AsSpan(after,count).ToArray()),"exact native afterimage");}
            Field(block,at+20,at+52,4);Field(block+20,at+24,at+56,4);Field(block+24,at+28,at+60,2);
            for(int k=0;k<5;k++)Field(m.Number(items+(uint)((head+4-k)%5)*4),at+32+k*4,at+64+k*4,4);
        }
        var rowMap=source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray().ToDictionary(r=>r.GetProperty("NationUid").GetInt32());
        var order=new List<(uint Row,float Value,int Uid)>();
        for(int i=0;i<nn;i++){int at=688176+i*68,uid=I(request,at);var r=rowMap[uid];uint nation=r.GetProperty("NationPointer").GetUInt32(),row=r.GetProperty("RowPointer").GetUInt32();
            void Field(uint p,int before,int after,int count){if(apply){Need(m.Read(p,count).SequenceEqual(request.AsSpan(before,count).ToArray()),"exact nation beforeimage");if(!request.AsSpan(before,count).SequenceEqual(request.AsSpan(after,count)))m.Put(p,request.AsSpan(after,count).ToArray());}else Need(m.Read(p,count).SequenceEqual(request.AsSpan(after,count).ToArray()),"exact nation afterimage");}
            Field(m.Number(nation+0x1C0),at+4,at+36,24);Field(row+0x10,at+28,at+60,4);
            if(lifecycle){uint previous=m.Number(row+0x1C);Need(previous==U(request,at+64)||previous==U(request,at+60),"only approved lifecycle previous cache alternatives");}
            else Field(row+0x1C,at+32,at+64,4);
            order.Add((row,BitConverter.Int32BitsToSingle(I(request,at+60)),uid));
        }
        if(apply){uint rows=m.Number(fixture.GetProperty("Seed").GetUInt32()+0x58);int i=0;foreach(var r in order.OrderByDescending(r=>r.Value).ThenBy(r=>r.Uid))m.Number(rows+(uint)i++*4,r.Row);}
        else {uint rows=m.Number(fixture.GetProperty("Seed").GetUInt32()+0x58);float previous=float.MaxValue;var seen=new HashSet<uint>();for(int i=0;i<nn;i++){uint row=m.Number(rows+(uint)i*4);Need(seen.Add(row)&&order.Any(r=>r.Row==row),"same53rowpointers");float f=BitConverter.Int32BitsToSingle(unchecked((int)m.Number(row+0x10)));Need(f<=previous,"descending order");previous=f;}}
    }
    private static void Complete(Memory m,bool adopt=false)
    {
        var packet=m.Read(Projection+64,692528);Need(m.Number(Projection+16)==1,"pending native request");
        NativeValues(m,packet,!adopt,adopt);if(adopt)m.Adoptions++;else m.CacheApplications++;
        m.Put(Projection+692592,Echo(packet,Epoch));m.Number(Projection+12,0);m.Number(Projection+16,2);m.Number(Projection+20,Generation);m.Number(Projection+24,1);
    }
    private static string Histories(Memory m)
    {
        using var stream=new MemoryStream();foreach(var c in Snapshot(m).Clubs.Where(c=>c.Coefficient.Existing).OrderBy(c=>c.TeamUid)){
            uint b=ClubBlock(m,c.TeamUid);stream.Write(m.Read(b+4,16));uint items=m.Number(b+8);stream.Write(m.Read(items,20));for(int i=0;i<5;i++)stream.Write(m.Read(m.Number(items+(uint)i*4),4));stream.Write(m.Read(b+24,2));}
        foreach(var n in source.GetProperty("Seeding").GetProperty("Ranking").EnumerateArray()){uint p=n.GetProperty("NationPointer").GetUInt32();stream.Write(m.Read(p+0x1BC,16));stream.Write(m.Read(m.Number(p+0x1C0),24));}return Hash(stream.ToArray());
    }
    private static UefaPrivateCoefficientLoad NewLoader(Memory m)=>new(m.Read,m.Write,Load,Projection,registry,pid,policy,(s,h)=>{
        Need(U(h,12)==Generation&&U(h,24)==Epoch&&U(h,28)==s.Runs.World.Token&&U(h,32)==date,"trusted held identity");});
    private static void CacheOnly(byte[] phase)
    {
        foreach(bool initial in new[]{false,true}){
            var m=new Memory();var state=Empty();var full=PendingFull(phase,initial);m.LoadFrame(state,full,0);var loader=NewLoader(m);string history=Histories(m),before=Digest(state);
            m.Number(Projection+20,Generation-1);Check(!loader.Poll(state,m.Header())&&m.Writes==0,"load waits for native begin-ready generation before any request flags"+initial);
            m.Ready();Check(!loader.Poll(state,m.Header())&&m.Number(Projection+16)==1,"mode1 cache request submitted only after native begin-ready flags"+initial);
            byte[] wire=m.Read(Projection+64,692528);Check(I(wire,8)==1&&I(wire,12)==2008&&U(wire,16)==Epoch&&I(wire,44)==53&&I(wire,40)==467,"retained reader yields actual467existing blocks and53nations with operational epoch");
            Check(Snapshot(m).Clubs.Where(c=>c.Coefficient.Existing&&c.SeniorEligible).All(c=>c.RawNationUid is >0),"actual raw nation UID supplied by reader rather than old JSON missingfield");
            var vaduz=Snapshot(m).Clubs.Single(c=>c.ClubUid==0x5747C2);Check(vaduz.RawNationUid==770&&vaduz.AssociationNationUid==778,"raw Vaduz770 and UEFA778 retained distinctly");
            int writes=m.Writes;Check(!loader.Poll(state,m.Header())&&m.Writes==writes&&m.Read(Projection+64,692528).SequenceEqual(wire),"pending cache request polls exact same operation no rewrite");
            Complete(m);Check(loader.Poll(state,m.Header()),"mode1 completion releases coefficient callback flags"+initial);
            Check(history==Histories(m)&&before==Digest(state),"mode1 changes cache only no history push current reset or publisher/state edit");
            writes=m.Writes;Check(loader.Poll(state,m.Header())&&m.Writes==writes&&m.CacheApplications==1,"completed callback idempotent without second native projection");
        }
    }
    private static void Refusals(byte[] phase)
    {
        foreach(int field in new[]{0,4,28,44}){var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);m.Number(Projection+(uint)field,99);Reject(()=>NewLoader(m).Poll(s,m.Header()),"owner ABI2/bytes/reason/reserved refusal field"+field);Check(m.Writes==0,"invalid owner control sends no request");}
        {var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);var loader=NewLoader(m);Check(!loader.Poll(s,m.Header()),"begin request for stale-source probes");s.UnknownSections[99][0]^=1;Reject(()=>loader.Poll(s,m.Header()),"changed state/unknown hash during cache operation refuses");}
        {var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);var loader=NewLoader(m);loader.Poll(s,m.Header());m.Number(Load+24,Epoch+1);Reject(()=>loader.Poll(s,m.Header()),"same generation changed epoch header refuses");}
        {var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);var loader=NewLoader(m);loader.Poll(s,m.Header());Complete(m);m.Number(Projection+20,Generation+1);Reject(()=>loader.Poll(s,m.Header()),"native receipt generation mismatch refuses");}
        {var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);var loader=NewLoader(m);loader.Poll(s,m.Header());Complete(m);m.Number(Projection+64+100,m.Number(Projection+64+100)^1);Reject(()=>loader.Poll(s,m.Header()),"completed native request changed byte refuses immutable pending hash");}
        {var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);var loader=NewLoader(m);loader.Poll(s,m.Header());Complete(m);m.Number(Projection+692592+12,Epoch-1);Reject(()=>loader.Poll(s,m.Header()),"native40 echo wrong epoch refuses");}
        {var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);var loader=NewLoader(m);loader.Poll(s,m.Header());Complete(m);bool once=false;m.Reading=(a,n)=>{if(!once&&a==Projection+692592){once=true;m.Number(Projection+36,1);}};Reject(()=>loader.Poll(s,m.Header()),"owner control changed during native receipt readback refuses");}
        {var m=new Memory();var s=Empty();m.LoadFrame(s,PendingFull(phase,true),0);var c=source.GetProperty("ClubFirstTeams").EnumerateArray().Single(c=>c.GetProperty("TeamUid").GetInt32()==158);m.Number(c.GetProperty("ClubPointer").GetUInt32()+0xDC,0);Reject(()=>NewLoader(m).Poll(s,m.Header()),"missing raw native nation does not become invented validUID");}
    }
    private static (UefaDomainState State,byte[] Full,UefaNativeCoefficientProjectionImage.Request Request,UefaNativeCoefficientProjectionImage.Receipt Receipt) Closed(Memory m,byte[] originalFull,byte[] archive)
    {
        var snapshot=Snapshot(m);var eligible=snapshot.Clubs.Where(c=>c.SeniorEligible&&c.Coefficient.Existing&&c.AssociationNationUid is >0).OrderBy(c=>c.TeamUid).ToArray();
        int at=UefaNativeFullImage.AnnualOffset;var shape=new UefaQualifyingShape(I(originalFull,at+12),I(originalFull,at+16),I(originalFull,at+20),I(originalFull,at+24));var graph=UefaQualificationPlan.Build(shape);
        var old=new List<int>();for(int n=0;n<graph.Nodes.Count;n++)for(int j=0;j<graph.Nodes[n].NewEntries;j++)old.Add(I(originalFull,at+108+(n*128+j)*4));
        var map=old.Order().Select((u,i)=>(u,actual:eligible[i].TeamUid)).ToDictionary(p=>p.u,p=>p.actual);Need(map.Count==237&&map.Keys.All(u=>u>=1001&&u<2000),"bounded explicit OWNED fixture remap");
        var full=originalFull.ToArray();for(int p=0;p<full.Length;p+=4)if(map.TryGetValue(I(full,p),out int actual))W(full,p,unchecked((uint)actual));
        var entrants=new List<UefaSeatedEntrant>();for(int n=0;n<graph.Nodes.Count;n++){var node=graph.Nodes[n];if(node.NewEntries==0)continue;int limit=node.Key.Cup==UefaQualifyingCup.Champions?8:node.Key.Cup==UefaQualifyingCup.Europa?5:4;int seed=Enumerable.Range(0,limit).Single(i=>UefaAccessList.Entry(node.Key.Cup,i)==node.Key);for(int j=0;j<node.NewEntries;j++)entrants.Add(new(UefaQualificationPlan.CompetitionUid(node.Key.Cup),2008,seed,I(full,at+108+(n*128+j)*4)));}
        int Nation(int uid)=>eligible.Single(c=>c.TeamUid==uid).AssociationNationUid!.Value;
        var ranking=snapshot.Ranking.Select(n=>new UefaAssociationAccessInput(n.NationUid,n.FiveSeasonMilli,0)).ToArray();
        var domestic=ranking.Select(n=>new UefaDomesticSeasonInput(n.NationUid,20000+n.NationUid,2007,UefaDomesticResultSource.CompletedCareer,eligible.Where(c=>c.AssociationNationUid==n.NationUid).Select(c=>c.TeamUid).Take(128).ToArray(),null,null,eligible.Where(c=>c.AssociationNationUid==n.NationUid).Select(c=>c.TeamUid).ToArray())).ToArray();
        var holders=entrants.Take(3).Select((e,i)=>new UefaRebalanceHolder((UefaQualifyingCup)i,e.TeamUid,Nation(e.TeamUid),false)).ToArray();
        var plan=new UefaAnnualAccessPlan(1,2008,false,ranking,domestic,holders,shape,entrants.ToArray(),eligible.Select(c=>new UefaAnnualClubScore(c.TeamUid,c.Coefficient.AllocationMuTenths)).ToArray(),Array.Empty<UefaAccessMove>());
        var s=Empty();s=s with{Seeding=s.Seeding with{AnnualAccessPlans=new[]{plan},Seated=plan.Entrants,Titleholders=holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),2007,h.TeamUid)).ToArray()}};
        var scores=archive.ToArray();for(int i=0;i<I(scores,12);i++){int p=16+i*28;W(scores,p+12,(uint)map[I(scores,p+12)]);W(scores,p+16,(uint)map[I(scores,p+16)]);}
        // Complete owned archive fixture already has winner-consistent goals.
        var image=UefaNativeFullImage.Read(full,s.Seeding,true);s=UefaCoefficientSeasonAccounting.BindActualArchive(s,policy,image,scores,date);
        var calculated=UefaCoefficientSeasonAccounting.Close(policy,s,image,scores,UefaCoefficientSeasonAccounting.ReadBaseline(snapshot,2008));s=UefaCoefficientSeasonAccounting.Update(s,calculated,policy);
        var request=UefaNativeCoefficientProjectionImage.EncodeClosure(snapshot,s,calculated.ClosedSeason,new(2008,U(full,104),Token,3,4,1000));
        var receipt=UefaNativeCoefficientProjectionImage.ReadReceipt(request,Echo(request.CopyEncoded(),U(full,104)));s=UefaCoefficientProjectionReceipts.StoreClosed(s,receipt,policy);return(s,full,request,receipt);
    }
    private static void ClosedAdoption(byte[] full,byte[] scores)
    {
        var m=new Memory();var c=Closed(m,full,scores);NativeValues(m,c.Request.CopyEncoded(),true);string history=Histories(m),saved=Digest(c.State);byte[] immutable=c.Request.CopyEncoded(),native=c.Receipt.NativeReceipt.ToArray();
        byte[] restored=c.Full.ToArray();W(restored,104,Epoch);m.LoadFrame(c.State,restored,U(restored,20));var loader=NewLoader(m);
        Check(!loader.Poll(c.State,m.Header()),"saved modern closure still starts fresh mode1 cache normalization");Complete(m);
        Check(!loader.Poll(c.State,m.Header())&&m.Read(Projection+64,692528).SequenceEqual(immutable)&&m.Read(Projection+692592,40).SequenceEqual(native),"mode2 submits ORIGINAL saved wire/receipt unchanged, oldepoch input preserved");
        Check(U(m.Read(Projection+64,692528),16)!=Epoch,"saved request is not rewritten into new operational epoch");
        int cache=m.CacheApplications;Complete(m,true);Check(loader.Poll(c.State,m.Header())&&m.Adoptions==1&&m.CacheApplications==cache,"mode2 readonly adoption completes with operational epoch without another native write");
        Check(U(m.Read(Projection+692592,40),12)==Epoch&&U(native,12)!=Epoch&&Digest(c.State)==saved&&Histories(m)==history,"saved state/receipt immutable and current native histories not pushed while reply epoch rebinds");
        int writes=m.Writes;Check(loader.Poll(c.State,m.Header())&&m.Writes==writes,"saved-mode2 completed poll idempotent");
        var corrupt=UefaDomainCodec.Detach(c.State);var entries=corrupt.Accounting.Extra![UefaCoefficientProjectionReceipts.ClosedKey].Deserialize<UefaNativeCoefficientProjectionImage.Receipt[]>()!;
        entries[0]=entries[0] with{NativeReceiptSha256=new string('a',64)};corrupt.Accounting.Extra[UefaCoefficientProjectionReceipts.ClosedKey]=JsonSerializer.SerializeToElement(entries);
        var bad=new Memory();bad.LoadFrame(corrupt,restored,U(restored,20));Reject(()=>NewLoader(bad).Poll(corrupt,bad.Header()),"changed saved native receipt hash refuses before normalization/adoption");Check(bad.Writes==0,"invalid saved confirmation writes no request");
    }
    // Source uses the same actual financial fixture/valid native draw metadata
    // as the existing private World load checks. Never a real playable career.
    private static UefaDomainState FinancialState(byte[] world,byte[] metadata,byte[] previous)
    {
        byte[] full=world.AsSpan(32,64372).ToArray();var phase=UefaNativeRuntimeImage.Read(full.AsSpan(24,33324).ToArray());int year=I(full,8);var stages=new List<UefaStageState>();var pairs=new List<UefaPairTable>();var fixtures=new List<UefaFixtureState>();var tables=new List<UefaFrozenTable>();
        foreach(var cup in phase.Cups){var key=new UefaStageKey(cup.Uid,year,0);stages.Add(new(key,UefaStageKind.LeaguePhase,UefaStageProgress.Built,cup.Slots,Array.Empty<int>()));var matrix=new int[36*cup.Games];for(int d=0;d<cup.Games;d++){int slot=0;for(int t=0;t<36;t++){int other=Array.IndexOf(cup.Slots,cup.Seeds.Single(s=>s[0]==cup.Slots[t])[11+d]);matrix[d*36+t]=(t<other?1:-1)*(other+1);if(t<other)fixtures.Add(new(new(key,d,slot++,1),cup.Slots[t],cup.Slots[other],new DateOnly(year,9,12).AddDays(d*21),null));}}
            pairs.Add(new(key,cup.Slots,cup.Games,matrix));tables.Add(new(Guid.NewGuid(),UefaRankingPurpose.Draw,UefaRankingEntity.Club,year,year-5,year-1,cup.Seeds.OrderByDescending(s=>s[9]).ThenBy(s=>s[10]).Select((s,i)=>new UefaRankingRow(i+1,s[0],s[9])).ToArray()));}
        var rows=Enumerable.Range(0,I(metadata,12)).Select(i=>new UefaQualifyingClubMetadata(I(metadata,16+i*16),I(metadata,20+i*16),I(metadata,24+i*16),Array.Empty<long>())).ToArray();
        int a=33348;var shape=new UefaQualifyingShape(I(full,a+12),I(full,a+16),I(full,a+20),I(full,a+24));var graph=UefaQualificationPlan.Build(shape);var entries=new List<UefaSeatedEntrant>();for(int n=0;n<graph.Nodes.Count;n++){var node=graph.Nodes[n];if(node.NewEntries==0)continue;int count=node.Key.Cup==UefaQualifyingCup.Champions?8:node.Key.Cup==UefaQualifyingCup.Europa?5:4;int seed=Enumerable.Range(0,count).Single(i=>UefaAccessList.Entry(node.Key.Cup,i)==node.Key);for(int j=0;j<node.NewEntries;j++)entries.Add(new(UefaQualificationPlan.CompetitionUid(node.Key.Cup),year,seed,I(full,a+108+(n*128+j)*4)));}
        var countries=rows.Select(r=>r.NationUid).Distinct().Order().ToArray();var ranking=countries.Select((n,i)=>new UefaAssociationAccessInput(n,1000000-i*1000,100-i)).ToArray();var domestic=countries.Select(n=>new UefaDomesticSeasonInput(n,20000+n,year-1,UefaDomesticResultSource.CompletedCareer,rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).Take(128).ToArray(),null,null,rows.Where(r=>r.NationUid==n).Select(r=>r.TeamUid).ToArray())).ToArray();var prior=UefaNativeRuntimeImage.Read(previous.AsSpan(24,33324).ToArray());var holders=prior.Cups.Select((c,i)=>new UefaRebalanceHolder((UefaQualifyingCup)i,c.Winners[22],rows.Single(r=>r.TeamUid==c.Winners[22]).NationUid,false)).ToArray();
        var plan=new UefaAnnualAccessPlan(1,year,false,ranking,domestic,holders,shape,entries.ToArray(),rows.Select(r=>new UefaAnnualClubScore(r.TeamUid,r.CoefficientMilli/100)).ToArray(),Array.Empty<UefaAccessMove>()){DrawClubs=rows};
        var s=Empty();s=s with{Runs=s.Runs with{Stages=stages.ToArray()},Draws=s.Draws with{PairTables=pairs.ToArray(),Fixtures=fixtures.ToArray()},Seeding=s.Seeding with{Tables=tables.ToArray(),AnnualAccessPlans=new[]{plan},Seated=plan.Entrants,Titleholders=holders.Select(h=>new UefaTitleholder(UefaQualificationPlan.CompetitionUid(h.Title),year-1,h.TeamUid)).ToArray()}};return UefaNativeWorldImage.Read(world,s).Project(s,date);
    }
    private static void AckWait(string folder,byte[] world,byte[] metadata,byte[] previous)
    {
        Directory.CreateDirectory(folder);var state=FinancialState(world,metadata,previous);var snapshot=UefaDomainCodec.Encode(state,Guid.NewGuid(),Guid.NewGuid(),2008,1,UefaAnnualInputSnapshot.ExecutableSha256,Rules);
        string save=Path.Combine(folder,"owned-nonplayable-load.fm");File.WriteAllBytes(save,Encoding.ASCII.GetBytes("OWNED_COMPLETED_BYTES_NOT_A_PLAYABLE_FM_SAVE"));_=UefaCompanionStore.CommitCompletedSave(save,snapshot);
        var m=new Memory();const uint gate=0x79000000,probes=0x79010000,transport=0x79200000;m.Put(gate,new byte[UefaSaveBarrierPatch.Size]);m.Put(probes,new byte[UefaSaveProbePatch.StateSize]);m.Put(transport,new byte[UefaPrivateTransportReader.WorldSize]);
        var saves=new UefaPrivateSaveMonitor(m.Read,m.Write,gate,probes,transport,2007,Rules,Path.Combine(folder,"journal"),_=>state.Runs.World,_=>state,_=>{},true);var coefficient=NewLoader(m);
        using var loader=new UefaPrivateLoadMonitor(m.Read,m.Write,Load,saves,Rules,state.Runs.World.DatabaseSha256,Path.Combine(folder,"loads"),_=>{},true,coefficient.Poll);
        void Phase(uint p){m.Number(Load,4);m.Number(Load+4,UefaPrivateLoadMonitor.WorldSize);m.Number(Load+8,p);m.Number(Load+12,Generation);m.Number(Load+16,1);m.Number(Load+24,Epoch);}
        Phase(1);loader.Tick();Check(loader.Problem is null&&m.Number(Load+36)==1,"phase1 begin acknowledged before owned source read");
        m.Put(Load+64,Encoding.Unicode.GetBytes(save));m.Number(Load+48,(uint)save.Length);Phase(3);loader.Tick();Check(loader.Problem is null&&m.Number(Load+40)==1,"matched physical owned pair staged before native archive");
        m.Number(Load+28,state.Runs.World.Token);m.Number(Load+32,date);m.Number(Load+56,990);m.Number(Load+60,1);Phase(5);loader.Tick();Check(loader.Problem is null&&m.Number(Load+44)==1&&saves.Session is null,"phase5 verified but publisher not yet adopted");
        m.Number(Load+44,0);Phase(7);m.Number(Projection+20,Generation-1);loader.Tick();
        Check(loader.Problem is null&&m.Number(Load+44)==0&&saves.Session is null,"ACK2 waits for native matched-load begin-ready");
        bool locked=false;try{using var f=new FileStream(save,FileMode.Open,FileAccess.Write,FileShare.Read);}catch(IOException){locked=true;}Check(locked,"physical owned source remains write-locked while coefficients wait");
        m.Ready();loader.Tick();Check(loader.Problem is null&&m.Number(Projection+16)==1&&m.Number(Load+44)==0&&saves.Session is null,"ACK2 waits during cache20 native request");
        string history=Histories(m);Complete(m);loader.Tick();Check(loader.Problem is null&&m.Number(Load+44)==2&&saves.Session is not null,"ACK2 released only after exact mode1 native40 reply");
        var published=saves.Session!.Publisher.ReadPublished(saves.RuntimeEpoch).Frozen.Read();Check(published.CareerId==snapshot.CareerId&&published.RevisionId==snapshot.RevisionId&&published.Sequence==snapshot.Sequence&&published.Sections.All(p=>snapshot.Sections[p.Key].SequenceEqual(p.Value)),"cache-only load adopts unchanged saved publisher revision and all source sections");
        Check(history==Histories(m)&&saves.NativeEpoch==Epoch,"loaded history unchanged and operational epoch only rebound outside saved image");
        using var writable=new FileStream(save,FileMode.Open,FileAccess.Write,FileShare.Read);Check(writable.CanWrite,"source write lock released after ACK2");
    }
    public static int Main(string[] args)
    {
        string folder=args[0];Directory.CreateDirectory(folder);using var fm=JsonDocument.Parse(File.ReadAllBytes(args[1]));using var sm=JsonDocument.Parse(File.ReadAllBytes(args[2]));fixture=fm.RootElement;source=sm.RootElement;pid=source.GetProperty("Pid").GetInt32();registry=File.ReadAllBytes(args[3]);policy=UefaCoefficientPolicy.LoadPinned(File.ReadAllBytes(args[4]));date=(2009u<<16)|156;
        var phase=File.ReadAllBytes(args[5]);CacheOnly(phase);Refusals(phase);
        var closure=JsonSerializer.Deserialize<UefaDomainState>(File.ReadAllBytes(args[6]))!.Accounting.Extra![UefaCoefficientSeasonAccounting.ClosureKey].Deserialize<UefaCoefficientSeasonAccounting.Envelope[]>()!.Single();
        ClosedAdoption(File.ReadAllBytes(args[7]),closure.Receipt.Archive);AckWait(Path.Combine(folder,"load-pair"),File.ReadAllBytes(args[8]),File.ReadAllBytes(args[9]),File.ReadAllBytes(args[10]));
        File.WriteAllText(Path.Combine(folder,"RESULT.json"),JsonSerializer.Serialize(new{Status="PASS_OWNED_MANAGED_COEFFICIENT_LOAD_NOT_FM",Checks=passed.Count,Passed=passed,Native40="CONSTRUCTED_OWNED_FORMAT",MemoryFixtureStatus=fixture.GetProperty("Status").GetString()},new JsonSerializerOptions{WriteIndented=true}));Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS",Checks=passed.Count}));return 0;
    }
}
