using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class ModernFinancePolicyChecks
{
    private static int checks;
    private static void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
    private static void Reject(Action action,string why)
    {try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Accepted: "+why);}
    private static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    private static void Put(byte[] b,int offset,int n)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(offset,4),n);
    private static (UefaPairTable,UefaNativeScoreArchiveImage) League(int cup,int[] ids,bool draws)
    {
        int games=cup==2?6:8;int uid=UefaQualificationPlan.CompetitionUid((UefaQualifyingCup)cup);
        int[] ring=Enumerable.Range(0,36).ToArray(),matrix=new int[36*games];
        byte[] bytes=new byte[UefaNativeScoreArchiveImage.ByteLength];Put(bytes,0,1);Put(bytes,4,bytes.Length);Put(bytes,8,2007);Put(bytes,12,18*games);
        int row=0;
        for(int day=0;day<games;day++){
            for(int k=0;k<18;k++){
                int home=ring[k],away=ring[35-k];if((day+k)%2!=0)(home,away)=(away,home);
                matrix[day*36+home]=away+1;matrix[day*36+away]=-(home+1);
                int at=16+row++*28;Put(bytes,at,uid);Put(bytes,at+4,2007);Put(bytes,at+12,ids[home]);Put(bytes,at+16,ids[away]);
                Put(bytes,at+20,(2007<<16)+243+day*7);Put(bytes,at+24,draws?0:1);
            }
            int last=ring[^1];for(int i=35;i>1;i--)ring[i]=ring[i-1];ring[1]=last;
        }
        return (new(new(uid,2007,0),ids.ToArray(),games,matrix),UefaNativeScoreArchiveImage.Read(bytes,2007));
    }
    internal static int Main(string[] args)
    {
        Need(args.Length==3&&!Directory.Exists(args[2]),"finance folder, existing diagnostic annual plan, NEW evidence folder required");
        byte[] facts=File.ReadAllBytes(Path.Combine(args[0],"OFFICIAL_RATE_FACTS_2026_27.json"));
        byte[] approval=File.ReadAllBytes(Path.Combine(args[0],"APPROVED_FINANCE_POLICY.json"));
        var policy=UefaModernFinancePolicy.Read(facts,approval,Hash(facts),Hash(approval));
        Reject(()=>UefaModernFinancePolicy.Read(facts,approval,new string('0',64),Hash(approval)),"wrong manifest source pin");
        var changed=JsonNode.Parse(facts)!;changed["Rates"]!["CL"]!["Participation"]=1;
        byte[] tampered=JsonSerializer.SerializeToUtf8Bytes(changed);
        Reject(()=>UefaModernFinancePolicy.Read(tampered,approval,Hash(tampered),Hash(approval)),"re-pinned changed amount still lacks approved semantic hash");
        var allGroups=new List<UefaModernFinancePolicy.Group>();
        long[] pools={853000000,198000000,57000000};int[] entries={18620000,4310000,3170000};
        long[] allDrawTotals={307950000,78750000,37812000};long[] noDrawTotals={207150000,57150000,23448000};
        for(int cup=0;cup<3;cup++){
            int[] ids=Enumerable.Range(1001+cup*100,36).ToArray();
            var entry=policy.Entry(2007,cup,ids);Need(entry.Quotes.Length==36&&entry.Quotes.All(q=>q.Euro==entries[cup]&&q.Stage==0&&q.Kind==1),"all36 modern EUR entries cup "+cup);
            allGroups.Add(entry);
            var inputs=ids.Select((id,i)=>new UefaModernFinancePolicy.TvClub(id,100+i/4,1+i/4,BitConverter.SingleToUInt32Bits(1000-i),1000000-i*1000)).ToArray();
            var tv=policy.Television(2007,cup,ids,inputs);
            Need(tv.Quotes.Length==36&&tv.Quotes.Sum(q=>(long)q.Euro)==pools[cup],"all36 including EL/Conference exact TV pool "+cup);
            Need(tv.Quotes[0].Euro>tv.Quotes[^1].Euro&&tv.Quotes.All(q=>q.Euro>0),"descending positive shares");
            Need(policy.Television(2007,cup,ids,inputs.Reverse().ToArray()).FactsSha256==tv.FactsSha256,"input enumeration cannot rerank/requote");
            allGroups.Add(tv);
            var (table,archive)=League(cup,ids,true);var rank=policy.LeagueRanking(2007,cup,ids,ids,table,archive);
            Need(rank.Quotes.Sum(q=>(long)q.Euro)==allDrawTotals[cup],"one draw saving per actual MATCH and exact ranking pool "+cup);
            var (_,noDraw)=League(cup,ids,false);
            Need(policy.LeagueRanking(2007,cup,ids,ids,table,noDraw).Quotes.Sum(q=>(long)q.Euro)==noDrawTotals[cup],"no unplayed/default draw savings "+cup);
            allGroups.Add(rank);
            Reject(()=>policy.LeagueRanking(2007,cup,ids,ids.Reverse().Skip(1).Append(ids[0]).ToArray(),table,archive),"duplicate final rank");
            Reject(()=>policy.Television(2007,cup,ids,inputs.Skip(1).Append(inputs[1]).ToArray()),"duplicate TV club");
            Reject(()=>policy.Television(2007,cup,ids,inputs.Select((r,i)=>i==0?r with{NativeCoefficientBits=0x7FC00000}:r).ToArray()),"missing/nonfinite observed native coefficient");
            var reduced=table with{Opponents=table.Opponents[..^1]};Reject(()=>policy.LeagueRanking(2007,cup,ids,ids,reduced,archive),"partial phase matrix");
            byte[] alias=tv.Facts;alias[0]=0;var quoteAlias=tv.Quotes;quoteAlias[0]=quoteAlias[0] with{Euro=1};
            Need(tv.Facts[0]!=0&&tv.Quotes[0].Euro!=1,"frozen facts/quotes have no mutable external aliases");
        }
        // Full-precision native FLOAT is deliberately not allocation mu tenths.
        int[] precisionIds=Enumerable.Range(1,36).ToArray();
        var precision=precisionIds.Select(id=>new UefaModernFinancePolicy.TvClub(id,1,1,BitConverter.SingleToUInt32Bits(1f),1000)).ToArray();
        precision[1]=precision[1] with{NativeCoefficientBits=BitConverter.SingleToUInt32Bits(1.00001f)};
        using(var exact=JsonDocument.Parse(policy.Television(2007,0,precisionIds,precision).Facts))
            Need(exact.RootElement.GetProperty("Inputs").GetProperty("Ranks")[0].GetProperty("TeamUid").GetInt32()==2,"sub-milli native precision changes club rank without invented ten-year history");

        // The existing historical E annual allocation is a TECHNICAL fixture:
        // its old participant provenance is NOT approved modern starting data.
        var annual=JsonSerializer.Deserialize<UefaAnnualAccessPlan>(File.ReadAllBytes(args[1]))!;
        var run=UefaQualifyingSeason.Begin(annual);var graph=UefaQualificationPlan.Build(annual.Shape);
        Reject(()=>policy.Qualification(annual,run,Enumerable.Range(1,108).ToArray()),"cannot quote incomplete qualifying routes");
        foreach(var node in graph.Nodes.Where(n=>n.Key.Round!=UefaQualifyingRound.LeaguePhase)){
            var round=run.Rounds.Single(r=>r.Key==node.Key);if(round.Results is not null)continue;
            int[] field=UefaQualifyingSeason.Field(annual,run,node.Key)!;
            int[]? extra=node.Key==new UefaQualifyingKey(UefaQualifyingCup.Champions,UefaQualifyingPath.Champions,UefaQualifyingRound.Q1)
                ?Enumerable.Range(0,field.Length/2).Take(graph.ExtraConferenceQ3Losers).ToArray():null;
            run=UefaQualifyingSeason.Draw(annual,run,node.Key,field,extra);
            run=UefaQualifyingSeason.Complete(annual,run,node.Key,annual.Season,round.NativeStage,field.Where((_,i)=>i%2==0).ToArray());
        }
        int[] earned=Enum.GetValues<UefaQualifyingCup>().SelectMany(c=>UefaQualifyingSeason.Field(annual,run,
            graph.Nodes.Single(n=>n.Key.Cup==c&&n.Key.Round==UefaQualifyingRound.LeaguePhase).Key)!).ToArray();
        var qualification=policy.Qualification(annual,run,earned);allGroups.Add(qualification);
        Need(qualification.Quotes.Length==annual.Entrants.Length&&qualification.Quotes.Select(q=>q.TeamUid).SequenceEqual(annual.Entrants.Select(e=>e.TeamUid).Order()),"variable initial cohort, sorted one route ledger per club");
        using var path=JsonDocument.Parse(qualification.Facts);var breakdown=path.RootElement.GetProperty("Inputs").GetProperty("Breakdown").EnumerateArray().ToArray();
        var clPo=breakdown.Where(r=>r.GetProperty("Played").EnumerateArray().Any(s=>s.GetProperty("Key").GetProperty("Cup").GetInt32()==0&&s.GetProperty("Key").GetProperty("Round").GetInt32()==3)).ToArray();
        Need(clPo.Length>0&&clPo.All(r=>r.GetProperty("RoundFees").GetInt32()==0),"CL playoff participants lose all per-round fees, not just playoff fee");
        Need(clPo.Count(r=>r.GetProperty("ChampionsPlayoffLoser").GetInt32()==4290000)==clPo.Length/2,"actual CL playoff losers get 4.29m exactly once despite cross-cup flow");
        Need(qualification.Quotes.Any(q=>q.Reason==2&&q.Euro==0)&&qualification.Quotes.Any(q=>q.Reason==1&&q.Euro>0),"known-no-due direct entries and due qualification awards coexist");
        Need(policy.Qualification(annual,JsonSerializer.Deserialize<UefaQualifyingSeasonState>(JsonSerializer.SerializeToUtf8Bytes(run))!,earned).FactsSha256==qualification.FactsSha256,"save/reload of complete results preserves exact quote facts");
        Reject(()=>policy.Qualification(annual,run,earned.Reverse().ToArray()),"cross-cup participant swap");
        foreach(var bye in annual.Byes??Array.Empty<UefaAnnualBye>()){
            var item=breakdown.Single(r=>r.GetProperty("TeamUid").GetInt32()==bye.TeamUid);
            var skipped=UefaAccessList.Entry(bye.Cup,bye.FromSeed);
            Need(!item.GetProperty("Played").EnumerateArray().Any(s=>s.GetProperty("Key").Deserialize<UefaQualifyingKey>()==skipped),"approved BYE is not a played paid round");
        }
        Directory.CreateDirectory(args[2]);
        foreach(var group in allGroups)File.WriteAllBytes(Path.Combine(args[2],$"facts-{group.Season}-{group.Cup}-{group.Kind}.json"),group.Facts);
        File.WriteAllBytes(Path.Combine(args[2],"completed-qualifying-fixture.json"),JsonSerializer.SerializeToUtf8Bytes(run));
        // Owned C interop fixture: one consistent actual qualifying graph and
        // cohort across all ten groups. TV/league scores remain EXPLICIT mock
        // inputs; this is not native capture or a launchable pricing proposal.
        var nativeGroups=new List<UefaModernFinancePolicy.Group>{qualification};
        for(int kind=1;kind<=3;kind++)for(int cup=0;cup<3;cup++){
            int[] ids=earned.Skip(cup*36).Take(36).ToArray();
            if(kind==1)nativeGroups.Add(policy.Entry(annual.Season,cup,ids));
            else if(kind==2)nativeGroups.Add(policy.Television(annual.Season,cup,ids,ids.Select((id,i)=>new UefaModernFinancePolicy.TvClub(
                id,1+i/4,1+i/4,BitConverter.SingleToUInt32Bits(1000-i),1000000-i*1000)).ToArray()));
            else{
                var (table,scores)=League(cup,ids,true);
                Need(annual.Season==2007,"owned score fixture season");
                nativeGroups.Add(policy.LeagueRanking(annual.Season,cup,ids,ids,table,scores));
            }
        }
        using(var writer=new BinaryWriter(File.Open(Path.Combine(args[2],"OWNED_NATIVE_QUOTE_INPUT.bin"),FileMode.CreateNew))){
            writer.Write(System.Text.Encoding.ASCII.GetBytes("UEFA2Q01"));writer.Write(annual.Season);writer.Write(annual.Entrants.Length);
            foreach(int id in annual.Entrants.Select(e=>e.TeamUid).Order())writer.Write(id);
            foreach(int id in earned)writer.Write(id);writer.Write(Convert.FromHexString(policy.Sha256));writer.Write(nativeGroups.Count);
            foreach(var group in nativeGroups){
                var quotes=group.Quotes;writer.Write(group.Kind);writer.Write(group.Cup);writer.Write(quotes.Length);writer.Write(Convert.FromHexString(group.FactsSha256));
                foreach(var q in quotes){writer.Write(q.TeamUid);writer.Write(q.CompetitionUid);writer.Write(q.Stage);writer.Write(q.Kind);writer.Write(q.Reason);writer.Write(q.Euro);writer.Write(0);writer.Write(0);}
            }
        }
        var result=new{Status="PASS_PRODUCTION_EUR_QUOTES_WITH_TECHNICAL_FIXTURES_NOT_FM_FX_OR_PAYMENT",Checks=checks,
            PolicySha256=policy.Sha256,AllThreeTVPoolsEUR=pools,InitialClubs=qualification.Quotes.Length,
            QualifyingEUR=qualification.Quotes.Sum(q=>(long)q.Euro),GeneratedGroups=allGroups.Count,QualificationFixture="Historical E plan, not corrected first-season participants"};
        File.WriteAllText(Path.Combine(args[2],"RESULT.json"),JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(result));return 0;
    }
}

internal static class ModernNativeReceiptChecks
{
    private static void Need(bool ok,string why){if(!ok)throw new Exception(why);}
    internal static int Main(string[] args)
    {
        Need(args.Length==4&&!File.Exists(args[3]),"owned quote input, actual C partial/complete images and NEW result required");
        byte[] partialBytes=File.ReadAllBytes(args[1]),completeBytes=File.ReadAllBytes(args[2]);
        var partial=UefaNativeFinance2Image.Read(partialBytes);var complete=UefaNativeFinance2Image.Read(completeBytes);
        using var reader=new BinaryReader(File.OpenRead(args[0]));
        Need(System.Text.Encoding.ASCII.GetString(reader.ReadBytes(8))=="UEFA2Q01","fixture input magic");
        int season=reader.ReadInt32(),initial=reader.ReadInt32();int[] ids=Enumerable.Range(0,initial).Select(_=>reader.ReadInt32()).ToArray();
        int[] phase=Enumerable.Range(0,108).Select(_=>reader.ReadInt32()).ToArray();string policy=Convert.ToHexString(reader.ReadBytes(32)).ToLowerInvariant();
        Need(partial.Years.Length==1&&complete.Years.Length==1&&complete.Years[0].Complete&&!partial.Years[0].Complete,"partial and complete actual C lifetime");
        var year=complete.Years[0];Need(year.Season==season&&year.InitialCount==initial&&year.PolicySha256==policy
            &&year.InitialUids.SequenceEqual(ids)&&year.PhaseUids.SequenceEqual(phase),"exact approved fixture identity/order/policy");
        int groups=reader.ReadInt32(),due=0,television=0;Need(groups==10&&year.FrozenGroups==1023,"all ten actual frozen groups");
        for(int g=0;g<groups;g++){
            int kind=reader.ReadInt32(),cup=reader.ReadInt32(),count=reader.ReadInt32();byte[] facts=reader.ReadBytes(32);
            Need(completeBytes.AsSpan(year.Offset+48+g*32,32).SequenceEqual(facts),"retained source group hash");
            Need(count==(g==0?initial:36)&&kind==(g==0?4:1+(g-1)/3)&&cup==(g==0?-1:(g-1)%3),"logical group identity");
            for(int i=0;i<count;i++){
                int[] input=Enumerable.Range(0,8).Select(_=>reader.ReadInt32()).ToArray();
                var row=year.AwardAt(g==0?i:512+(g-1)*36+i);
                Need(row.TeamUid==input[0]&&row.CompetitionUid==input[1]&&row.Stage==input[2]&&row.Kind==input[3]
                    &&row.Reason==input[4]&&row.Euro==input[5]&&input[6]==0&&input[7]==0,"original approved quote survives native archive");
                // x2 is the explicit MOCK FX function used by the owned C test,
                // never an assertion about EUR/native-base in the real game.
                Need(row.NativeBase==row.Euro*2&&row.Paid==(row.Reason==1?1:0),"actual returned MOCK conversion/credit receipt");
                if(row.Reason==1){due++;if(kind==2)television++;}
            }
        }
        Need(reader.BaseStream.Position==reader.BaseStream.Length,"no unused input bytes");
        Need(due==504&&television==108&&complete.Events==due+11,"exact actual C payment counters");
        Need(complete.NewEventsSince(partial)==(uint)(due-partial.Years[0].Credits),"all and only unpaid C receipts added after partial retry");
        var result=new{Status="PASS_ACTUAL_PRICED_C_ARCHIVE_TO_MANAGED_RECEIPTS_NOT_FM_OR_WORLD4_OWNER",Initial=initial,ReturnedCredits=due,
            TVRecipients=television,PartialCredits=partial.Years[0].Credits,Events=complete.Events,PolicySha256=policy,
            PartialSha256=partial.Sha256,CompleteSha256=complete.Sha256,ActualGameFXVerified=false};
        File.WriteAllText(args[3],JsonSerializer.Serialize(result,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(result));return 0;
    }
}
