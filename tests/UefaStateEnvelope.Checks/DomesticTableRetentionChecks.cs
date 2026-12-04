using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

// Actual saved career and actual completed Serie A readback, without FM calls.
internal static class DomesticTableRetentionChecks
{
    private static int checks;
    private static void Check(bool value,string why){if(!value)throw new Exception(why);checks++;}
    private static void Reject(Action action,string why){try{action();}catch(InvalidDataException){checks++;return;}throw new Exception("Accepted "+why);}
    public static int Main(string[] args)
    {
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));var config=manifest.RootElement;
        string rules=config.GetProperty("RulesSha256").GetString()!;
        var frozen=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,rules);
        var world=UefaDomainCodec.ReadStoredWorld(frozen);var state=UefaDomainCodec.Decode(frozen,world);
        var registry=config.GetProperty("Annual").GetProperty("CountryRegistry");
        string registryPath=Path.GetFullPath(Path.Combine(Path.GetDirectoryName(Path.GetFullPath(args[1]))!,registry.GetProperty("Path").GetString()!));
        byte[] raw=File.ReadAllBytes(args[2]);using var source=JsonDocument.Parse(raw);int pid=source.RootElement.GetProperty("Pid").GetInt32();uint date=source.RootElement.GetProperty("PackedDate").GetUInt32();
        var actual=UefaAnnualInputSnapshot.Read(raw,File.ReadAllBytes(registryPath),pid,date,registry.GetProperty("Sha256").GetString()!);
        var table=actual.CompletedTables.Single(t=>t.CompetitionUid==32&&t.Season==2007);
        Check(table.NationUid==776&&table.Rows.Length==20,"Actual Serie A20 row fixture differs");
        var observation=new UefaDomesticTableRetention.Observation(table.CompetitionUid,table.NationUid,table.Season,date,table.Rows.ToArray(),table.OriginSnapshotSha256);
        var epoch=Guid.NewGuid();var publisher=new UefaStatePublisher(epoch,frozen,world,state.Runs.NativeCheckpoint!.EventWatermark);
        var before=publisher.ReadPublished(epoch);var beforeBytes=before.Frozen.CopyEncoded();
        Check(publisher.RetainDomesticTables(epoch,new[]{observation})==1,"Actual completed table not added");
        var after=publisher.ReadPublished(epoch);var next=after.Frozen.Decode(world);
        Check(after.ProcessedEvent==before.ProcessedEvent&&after.Revision!=before.Revision,"Cup event number changed or observation was not published");
        var retained=UefaDomesticTableRetention.Tables(next,frozen.CareerId).Single();
        Check(retained.Rows.SequenceEqual(table.Rows)&&retained.CompetitionUid==32&&retained.NationUid==776&&retained.Season==2007,"Actual retained table differs");
        Check(after.Frozen.Read().Sections[6].SequenceEqual(before.Frozen.Read().Sections[6]),"Native financial/sporting image changed");
        var extra=next.Seeding.Extra!.Where(p=>p.Key!=UefaDomesticTableRetention.Key).ToDictionary(p=>p.Key,p=>p.Value);
        var normalized=next with{Seeding=next.Seeding with{Extra=extra.Count==0?null:extra}};
        Check(JsonSerializer.Serialize(normalized)==JsonSerializer.Serialize(state),"Unrelated domain data changed");
        Check(publisher.RetainDomesticTables(epoch,new[]{observation})==0&&publisher.ReadPublished(epoch).Revision==after.Revision,"Identical table was rewritten");
        var encoded=after.Frozen.CopyEncoded();var decoded=UefaStateEnvelope.Decode(encoded,frozen.CareerId,frozen.ExecutableSha256,rules);
        var loaded=UefaDomainCodec.Decode(decoded,world);
        Check(UefaDomesticTableRetention.Tables(loaded,frozen.CareerId).Single().Rows.SequenceEqual(table.Rows),"Retained table lost after encoded save/load");
        // Owned reset fixture derived from the actual readback. This is NOT a
        // claim that the next season has already passed in the running game.
        var reset=System.Text.Json.Nodes.JsonNode.Parse(raw)!;
        reset["CompletedDomesticTables"]!.AsArray().Clear();
        var resetLeague=reset["Competitions"]!.AsArray().Single(c=>c!["Uid"]!.GetValue<int>()==32)!;
        resetLeague["CompletedFlag"]=0;resetLeague["Season"]=2008;
        var afterReset=UefaAnnualInputSnapshot.Read(System.Text.Encoding.UTF8.GetBytes(reset.ToJsonString()),File.ReadAllBytes(registryPath),pid,date,registry.GetProperty("Sha256").GetString()!);
        var selected=afterReset.PrepareSeason(2008,2007,UefaDomesticTableRetention.Tables(loaded,frozen.CareerId)).Countries.Single(c=>c.NationUid==776);
        Check(selected.Source==UefaAnnualInputSnapshot.DomesticSource.RetainedCompletedCareer&&selected.CompletedSeason==2007,"Annual source did not select retained actual results after reset");
        Check(selected.LeagueTable.SequenceEqual(table.Rows.Select(r=>r.TeamUid)),"Annual source changed actual final Italian order");
        Reject(()=>UefaDomesticTableRetention.Read(loaded,Guid.NewGuid()),"foreign career");
        Reject(()=>UefaDomesticTableRetention.Read(loaded with{Runs=loaded.Runs with{World=world with{Token=world.Token+1}}},frozen.CareerId),"foreign world");
        var conflicting=observation with{Rows=observation.Rows.ToArray()};
        conflicting.Rows[0]=conflicting.Rows[0] with{TeamUid=observation.Rows[1].TeamUid};
        conflicting.Rows[1]=conflicting.Rows[1] with{TeamUid=observation.Rows[0].TeamUid};
        Reject(()=>publisher.RetainDomesticTables(epoch,new[]{conflicting}),"conflicting final standings");
        Check(publisher.ReadPublished(epoch).Revision==after.Revision,"Failed update partially published");
        Reject(()=>publisher.RetainDomesticTables(epoch,new[]{observation with{Rows=observation.Rows.Take(19).ToArray()}}),"invalid truncated ranking");
        Reject(()=>publisher.RetainDomesticTables(epoch,new[]{observation with{Season=2009}}),"future table");
        observation.Rows[0]=observation.Rows[0] with{TeamUid=123456789};
        Check(UefaDomesticTableRetention.Tables(publisher.ReadPublished(epoch).Frozen.Decode(world),frozen.CareerId).Single().Rows.SequenceEqual(table.Rows),"Caller mutated retained rows");
        Check(before.Frozen.CopyEncoded().SequenceEqual(beforeBytes),"Previous immutable checkpoint changed");
        var restoredOld=new UefaStatePublisher(Guid.NewGuid(),frozen,world,before.ProcessedEvent);
        Check(UefaDomesticTableRetention.Tables(restoredOld.ReadPublished(restoredOld.RuntimeEpoch).Frozen.Decode(world),frozen.CareerId).Length==0,"Old save inherited newer table");
        var nativeProbe=CheckNativeProbe(actual,source.RootElement,config,Path.GetDirectoryName(Path.GetFullPath(args[1]))!);
        var report=new{Status="PASS_ACTUAL_SERIE_A20_RETENTION_PUBLISHER_AND_ENCODED_RESTORE_NOT_FM",Checks=checks,
            CompetitionUid=32,Season=2007,Rows=20,CupWatermark=after.ProcessedEvent,NativeBytesUnchanged=true,OldSnapshotUnchanged=true,NativeProbe=nativeProbe};
        File.WriteAllText(args[3],JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(report));return 0;
    }

    private static object CheckNativeProbe(UefaAnnualInputSnapshot basis,JsonElement source,JsonElement config,string folder)
    {
        string exe=Path.GetFullPath(Path.Combine(folder,config.GetProperty("Game").GetProperty("Path").GetString()!));byte[] imageBytes=File.ReadAllBytes(exe);
        Check(Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(imageBytes)).Equals(UefaPrivateProcessOwner.GameSha256,StringComparison.OrdinalIgnoreCase),"Probe image EXE differs");
        var image=new UefaPrivatePeImage(imageBytes,false);var memory=new System.Collections.Generic.Dictionary<uint,byte[]>();
        void Map(uint at,byte[] bytes)=>memory.Add(at,bytes);
        void Word(uint at,uint value)=>Map(at,BitConverter.GetBytes(value));
        uint root=0x50000000,compHead=root+0x100,teamHead=root+0x200,compData=root+0x300,teamData=root+0x1000,stats=root+0x2000,rowData=root+0x3000,rowBase=root+0x4000;
        var leagues=basis.Roles.Where(x=>x.LeagueUid is not null).Select(x=>x.LeagueUid!.Value).ToHashSet();
        var targets=basis.Competitions.Where(c=>c.Actual&&c.Kind==0&&leagues.Contains(c.Uid)).ToArray();
        var complete=basis.CompletedTables.Single(t=>t.CompetitionUid==32);var teams=complete.Rows.Select(row=>basis.Clubs.Single(c=>c.TeamUid==row.TeamUid)).ToArray();
        byte[] Header(uint vt,uint data,int count,bool shortCount=false){var bytes=new byte[16];BitConverter.GetBytes(vt).CopyTo(bytes,0);BitConverter.GetBytes(data).CopyTo(bytes,4);
            if(shortCount){BitConverter.GetBytes((short)count).CopyTo(bytes,8);BitConverter.GetBytes((short)count).CopyTo(bytes,12);}
            else{BitConverter.GetBytes(count).CopyTo(bytes,8);BitConverter.GetBytes(count).CopyTo(bytes,12);}return bytes;}
        byte[] Pointers(System.Collections.Generic.IEnumerable<uint> items)=>items.SelectMany(BitConverter.GetBytes).ToArray();
        Word(0x01B1ECD0+0x14,root+0x20);Word(root+0x24,compHead);
        Word(0x01B1ECD0+0x68,root+0x40);Word(root+0x44,teamHead);Word(0x01B1EE14,basis.PackedDate);
        Map(compHead,Header(source.GetProperty("CompContainer").GetProperty("Vtable").GetUInt32(),compData,targets.Length));
        Map(compData,Pointers(targets.Select(c=>c.Pointer)));
        Map(teamHead,Header(source.GetProperty("TeamContainer").GetProperty("Vtable").GetUInt32(),teamData,teams.Length));Map(teamData,Pointers(teams.Select(c=>c.TeamPointer)));
        foreach(var c in targets){var raw=new byte[0x140];var sourceComp=source.GetProperty("Competitions").EnumerateArray().Single(v=>v.GetProperty("Uid").GetInt32()==c.Uid);
            BitConverter.GetBytes(sourceComp.GetProperty("Vtable").GetUInt32()).CopyTo(raw,0);BitConverter.GetBytes(c.Uid).CopyTo(raw,0x14);BitConverter.GetBytes(c.NationPointer).CopyTo(raw,0x64);
            BitConverter.GetBytes((ushort)2007).CopyTo(raw,0xD8);raw[0xE9]=0;
            if(c.Uid==32){raw[0xE4]=1;BitConverter.GetBytes(stats).CopyTo(raw,0xE0);}Map(c.Pointer,raw);}
        var statistics=new byte[0x40];BitConverter.GetBytes(0x015F040Cu).CopyTo(statistics,0);BitConverter.GetBytes(targets.Single(c=>c.Uid==32).Pointer).CopyTo(statistics,8);
        Header(0x015F0310,rowData,20,true).CopyTo(statistics,0x2C);Map(stats,statistics);Map(rowData,Pointers(Enumerable.Range(0,20).Select(i=>rowBase+(uint)i*0x40)));
        for(int i=0;i<20;i++){Word(teams[i].TeamPointer+0x14,(uint)teams[i].TeamUid);var raw=new byte[0x1B];BitConverter.GetBytes(teams[i].TeamPointer).CopyTo(raw,0);raw[0x1A]=(byte)i;Map(rowBase+(uint)i*0x40,raw);}
        int reads=0,bytesRead=0;
        byte[] Read(uint at,int size){reads++;bytesRead+=size;foreach(var p in memory)if(at>=p.Key&&(ulong)at+(uint)size<=(ulong)p.Key+(uint)p.Value.Length)
                return p.Value.AsSpan((int)(at-p.Key),size).ToArray();return image.AtAddress(at,size);}
        var found=UefaAnnualNativeInputReader.ReadCompletedTables(Read,basis,basis.PackedDate,new System.Collections.Generic.HashSet<(int,int)>());
        Check(found.Length==1&&found[0].Rows.SequenceEqual(complete.Rows),"Bounded native probe did not preserve actual Serie A order");
        Check(reads<350&&bytesRead<100000,"Native domestic probe exceeded narrow budget");var firstReads=reads;var firstBytes=bytesRead;reads=bytesRead=0;
        Check(UefaAnnualNativeInputReader.ReadCompletedTables(Read,basis,basis.PackedDate,new System.Collections.Generic.HashSet<(int,int)>{(32,2007)}).Length==0,"Known table was recollected");
        Check(reads<80&&bytesRead<20000,"Already retained table scanned unnecessary rows/teams");int skippedReads=reads,skippedBytes=bytesRead;
        memory[rowBase+0x40][0x1A]=0;
        Reject(()=>UefaAnnualNativeInputReader.ReadCompletedTables(Read,basis,basis.PackedDate,new System.Collections.Generic.HashSet<(int,int)>()),"duplicate native qualification position");
        memory[rowBase+0x40][0x1A]=1;BitConverter.GetBytes(123456789u).CopyTo(memory[rowBase],0);
        Reject(()=>UefaAnnualNativeInputReader.ReadCompletedTables(Read,basis,basis.PackedDate,new System.Collections.Generic.HashSet<(int,int)>()),"foreign native TEAM pointer");
        return new{Status="PASS_OWNED_MEMORY_WITH_PINNED_EXE_GETTERS_NOT_LIVE_FM",FirstReads=firstReads,FirstBytes=firstBytes,KnownTableReads=skippedReads,KnownTableBytes=skippedBytes};
    }
}
