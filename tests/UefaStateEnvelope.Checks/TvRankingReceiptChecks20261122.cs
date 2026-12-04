using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Actual frozen X48 access plan + actual Aug30 native TV observation. No FM IO.
internal static class TvRankingReceiptChecks20261122
{
    public static int Main(string[] args)
    {
        int checks=0;
        void Need(bool yes,string why){if(!yes)throw new Exception(why);checks++;}
        void Refuse(Action action,string why){try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Accepted "+why);}
        string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
        Need(args.Length==8&&!Directory.Exists(args[5]),"save manifest capture snapshot registry NEWoutput oldsave oldmanifest");
        UefaDomainState Load(string save,string manifest){
            using var md=JsonDocument.Parse(File.ReadAllBytes(manifest));
            var frozen=UefaCompanionStore.LoadMatchedSave(save,UefaPrivateProcessOwner.GameSha256,md.RootElement.GetProperty("RulesSha256").GetString()!);
            return UefaDomainCodec.Decode(frozen,UefaDomainCodec.ReadStoredWorld(frozen));
        }
        var initial=Load(args[0],args[1]);
        var full=UefaNativeFullImage.Read(File.ReadAllBytes(Path.Combine(args[2],"money-source-full.bin")),initial.Seeding,true);
        // TV Replay needs the earned slot->club table, not a fabricated full
        // world projection. Use the SAME actual plan-matrix decoding as the
        // production activation bridge; this fixture does not claim a save.
        var pairs=full.Phase.Cups.Select((c,cup)=>new UefaPairTable(new(c.Uid,full.Season,0),c.Slots,c.Games,
            Enumerable.Range(0,c.Games).SelectMany(day=>Enumerable.Range(0,36).Select(slot=>
                (int)(sbyte)full.Bytes[UefaNativeFullImage.PlansOffset+cup*1104+20+day*64+slot])).ToArray())).ToArray();
        var state=initial with{Draws=initial.Draws with{PairTables=pairs}};
        byte[] raw=File.ReadAllBytes(args[3]);using var observed=JsonDocument.Parse(raw);
        var snapshot=UefaAnnualInputSnapshot.Read(raw,File.ReadAllBytes(args[4]),observed.RootElement.GetProperty("Pid").GetInt32(),
            observed.RootElement.GetProperty("PackedDate").GetUInt32());
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));var money=manifest.RootElement.GetProperty("ModernMoney");
        byte[] rates=File.ReadAllBytes(money.GetProperty("Rates").GetProperty("Path").GetString()!);
        byte[] approval=File.ReadAllBytes(money.GetProperty("Approval").GetProperty("Path").GetString()!);
        var policy=UefaModernFinancePolicy.Read(rates,approval,Hash(rates),Hash(approval));
        int[] ids=full.Phase.Cups[2].Slots;var plan=state.Seeding.AnnualAccessPlans!.Single(p=>p.Season==2007);
        var current=policy.TelevisionFromNative(2007,2,ids,snapshot);
        using var facts=JsonDocument.Parse(current.Facts);var inputs=facts.RootElement.GetProperty("Inputs");
        var clubs=inputs.GetProperty("Observed").Deserialize<UefaModernFinancePolicy.TvClub[]>()!;
        var receipt=inputs.GetProperty("NativeAssociationRanking").Deserialize<UefaModernFinancePolicy.TvRankingReceipt>()!;
        Need(clubs.Single(c=>c.TeamUid==401748).AssociationRank==52&&Array.FindIndex(plan.Ranking,r=>r.NationUid==62002127)+1==53,
            "actual failed cohort Montenegro52 vs access53 reproduced");
        var withoutReceipt=policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256);
        Refuse(()=>policy.Replay(withoutReceipt.Facts,state,full),"original receipt-free rank mismatch");
        Need(policy.Replay(current.Facts,state,full).Facts.AsSpan().SequenceEqual(current.Facts),"new native TV receipt replays byte-exact");
        Need(current.Quotes.Sum(q=>(long)q.Euro)==57000000,"full Conference pool conserved");
        Need(current.Quotes.SequenceEqual(withoutReceipt.Quotes),"receipt fix preserves approved current native50/50 amounts");
        Need(receipt.Rows.Length==53&&receipt.Rows.Select(r=>r.Rank).SequenceEqual(Enumerable.Range(1,53)),"entire native ranking retained");
        var persisted=JsonSerializer.Deserialize<UefaModernFinancePolicy.TvRankingReceipt>(JsonSerializer.SerializeToUtf8Bytes(receipt))!;
        Need(policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,persisted).Facts.AsSpan().SequenceEqual(current.Facts),"receipt JSON roundtrip exact");
        Refuse(()=>policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,receipt with{Rows=receipt.Rows[..^1]}),"missing federation");
        Refuse(()=>policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,receipt with{Schema=2}),"unknown receipt schema");
        Refuse(()=>policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,receipt with{NativeSnapshotSha256=new string('a',64)}),"foreign source hash");
        Refuse(()=>policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,receipt with{PackedDate=2006u<<16}),"wrong capture season");
        Refuse(()=>policy.Television(2007,2,ids,clubs.Select(c=>c.TeamUid==401748?c with{AssociationRank=53}:c).ToArray(),snapshot.SnapshotSha256,receipt),"TV row rank tampered");
        var duplicate=receipt.Rows.ToArray();duplicate[^1]=duplicate[0];
        Refuse(()=>policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,receipt with{Rows=duplicate}),"duplicate federation/rank");
        var badOrder=receipt.Rows.ToArray();badOrder[0]=badOrder[0] with{NativePointsBits=0};
        Refuse(()=>policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,receipt with{Rows=badOrder}),"ascending coefficient order");
        var other=receipt.Rows.First(r=>!clubs.Any(c=>c.NationUid==r.NationUid));
        var foreign=receipt with{Rows=receipt.Rows.Select(r=>r.NationUid==other.NationUid?r with{NationUid=999999993}:r).ToArray()};
        var foreignGroup=policy.Television(2007,2,ids,clubs,snapshot.SnapshotSha256,foreign);
        Refuse(()=>policy.Replay(foreignGroup.Facts,state,full),"foreign federation registry");
        var target=receipt.Rows.First(r=>r.NationUid!=62002127);
        var wrongClub=policy.Television(2007,2,ids,clubs.Select(c=>c.TeamUid==401748?c with{NationUid=target.NationUid,AssociationRank=target.Rank}:c).ToArray(),snapshot.SnapshotSha256,receipt);
        Refuse(()=>policy.Replay(wrongClub.Facts,state,full),"changed sporting club nation");
        var legacyClubs=clubs.Select(c=>c with{AssociationRank=Array.FindIndex(plan.Ranking,r=>r.NationUid==c.NationUid)+1}).ToArray();
        var legacy=policy.Television(2007,2,ids,legacyClubs,snapshot.SnapshotSha256);
        Need(policy.Replay(legacy.Facts,state,full).Facts.AsSpan().SequenceEqual(legacy.Facts),"legacy receipt-free facts preserve exact bytes");
        // Full existing paid companion is authenticated/decoded under its OWN
        // rules. New receipt support must neither rewrite nor reject it.
        var old=Load(args[6],args[7]);var oldImage=UefaNativeWorld4Image.FromCheckpoint(old.Runs.NativeCheckpoint!,old);
        Need(oldImage.Finance.Years.Sum(y=>y.Credits)==1795,"all1795 old paid receipts decode unchanged");
        Directory.CreateDirectory(args[5]);File.WriteAllBytes(Path.Combine(args[5],"CURRENT_TV_FACTS.json"),current.Facts);
        var report=new{Status="PASS_ACTUAL_X48_TV_RANK_MISMATCH_REPLAY_AND_LEGACY1795_NOT_FM_RETRY",Checks=checks,
            ActualTeam=401748,NativeRank=52,AnnualRank=53,PoolEUR=57000000,NativeRankingRows=53,
            RemoteCalls=false,RemoteWrites=false,OldReceipts=1795,PolicySha256=policy.Sha256};
        string json=JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true});File.WriteAllText(Path.Combine(args[5],"RESULT.json"),json);Console.WriteLine(json);return 0;
    }
}
