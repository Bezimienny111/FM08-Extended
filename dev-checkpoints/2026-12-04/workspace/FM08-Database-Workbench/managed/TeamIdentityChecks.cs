using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;
using System.Buffers.Binary;
using System.Security.Cryptography;
using FmLauncher;

internal static class TeamIdentityChecks
{
    static int Main(string[] args){try{
        if(args.Length!=4)throw new ArgumentException("snapshot,reviewed-registry,projection,new-result");
        byte[] raw=File.ReadAllBytes(args[0]);using var input=JsonDocument.Parse(raw);
        var root=input.RootElement;
        var view=UefaAnnualInputSnapshot.Read(raw,File.ReadAllBytes(args[1]),root.GetProperty("Pid").GetInt32(),root.GetProperty("PackedDate").GetUInt32());
        using var report=JsonDocument.Parse(File.ReadAllBytes(args[2]));var projection=report.RootElement;
        string hash=Convert.ToHexString(SHA256.HashData(raw)).ToLowerInvariant();int checks=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        Need(projection.GetProperty("binding").GetProperty("snapshot_sha256").GetString()==hash,"projection belongs to another snapshot");
        var rows=projection.GetProperty("rows").EnumerateArray().ToDictionary(r=>r.GetProperty("TeamUid").GetInt32());
        foreach(var club in view.Clubs){var r=rows[club.TeamUid];
            Need(r.GetProperty("ClubUid").GetInt32()==club.ClubUid&&r.GetProperty("ClubFirstTeamUid").GetInt32()==club.TeamUid
                &&r.GetProperty("Relationship").GetString()=="FIRST_TEAM"&&r.GetProperty("NativeTeamType").GetInt32()==club.TeamType
                &&r.GetProperty("UefaSeniorFirstEligible").GetBoolean()==club.SeniorEligible
                &&r.GetProperty("FileRecordTag").ValueKind==JsonValueKind.Null,"first-team projection differs from complete production reader");
        }
        int nonfirst=0;
        foreach(var source in root.GetProperty("NonQualifyingCanonicalTeams").GetProperty("Rows").EnumerateArray()){
            byte[] pair=Convert.FromHexString(source.GetProperty("IdentityAndTypeHex").GetString()!);
            int uid=BinaryPrimitives.ReadInt32LittleEndian(pair),type=BinaryPrimitives.ReadInt32LittleEndian(pair.AsSpan(4));var r=rows[uid];nonfirst++;
            Need(r.GetProperty("NativeTeamType").GetInt32()==type&&!r.GetProperty("UefaSeniorFirstEligible").GetBoolean()
                &&r.GetProperty("ClubUid").ValueKind==JsonValueKind.Null&&r.GetProperty("ClubFirstTeamUid").ValueKind==JsonValueKind.Null
                &&r.GetProperty("Relationship").GetString()=="NON_FIRST_TEAM","secondary projection invented a parent or changed identity/type");
        }
        Need(rows.Count==view.Clubs.Length+nonfirst,"extra or missing canonical team projection");
        var tables=projection.GetProperty("tables").EnumerateArray().ToArray();
        var originals=root.GetProperty("CompletedDomesticTables").EnumerateArray().ToArray();
        Need(tables.Length==originals.Length,"complete tables omitted");int sporting=0;
        foreach(var table in tables){int comp=table.GetProperty("CompetitionUid").GetInt32(),year=table.GetProperty("Season").GetInt32();
            var original=originals.Single(t=>t.GetProperty("Uid").GetInt32()==comp&&t.GetProperty("Season").GetInt32()==year);
            var before=original.GetProperty("Rows").EnumerateArray().Select(r=>r.GetRawText()).ToArray();
            var after=table.GetProperty("Rows").EnumerateArray().Select(r=>r.GetProperty("SportingRow").GetRawText()).ToArray();
            Need(before.Length==after.Length&&before.Zip(after).All(p=>JsonSerializer.Serialize(JsonDocument.Parse(p.First).RootElement)==JsonSerializer.Serialize(JsonDocument.Parse(p.Second).RootElement)),"table bytes/order or sporting fields changed");sporting+=before.Length;
            foreach(var row in table.GetProperty("Rows").EnumerateArray())Need(row.GetProperty("Team").GetProperty("SportingTableAction").GetString()=="KEEP_CANONICAL_ROW","table eligibility was used to truncate sporting rows");
        }
        string text=JsonSerializer.Serialize(new{Status="PASS_FROZEN_SNAPSHOT_PROJECTION_AGAINST_PRODUCTION_READER_NOT_LIVE_OR_UNIVERSAL_DAT_MAPPING",Checks=checks,
            SnapshotSha256=hash,FirstTeamRows=view.Clubs.Length,NonFirstRows=nonfirst,CompleteTables=tables.Length,SportingRows=sporting,
            ControllerSha256=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(typeof(UefaAnnualInputSnapshot).Assembly.Location))).ToLowerInvariant(),
            GameAccessed=false,NativeWrites=0,SourceEraFactsImported=false});
        using(var stream=new FileStream(args[3],FileMode.CreateNew))stream.Write(Encoding.UTF8.GetBytes(text));Console.WriteLine(text);return 0;
    }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
