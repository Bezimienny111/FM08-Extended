using System;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;

namespace FmLauncher;

// Pointer-free evidence, separate from cup events and native sporting bytes.
// Observations are accepted only by the owner of the current loaded publisher.
internal static class UefaDomesticTableRetention
{
    internal const string Key="CompletedDomesticTablesV1";
    internal sealed record Observation(int CompetitionUid,int NationUid,int Season,uint PackedDate,
        UefaAnnualInputSnapshot.TableRow[] Rows,string SourceSha256);
    internal sealed record Archive(int Schema,Guid CareerId,string WorldSha256,Observation[] Tables);
    private static void Need(bool ok,string message){if(!ok)throw new InvalidDataException("Domestic table retention: "+message);}
    internal static string WorldHash(UefaWorldKey world)=>Convert.ToHexString(SHA256.HashData(JsonSerializer.SerializeToUtf8Bytes(new{
        world.Token,world.CreatedDay,world.CreatedYear,world.Marker,world.DatabaseSha256,Cups=world.CompetitionUids.Order().ToArray()}))).ToLowerInvariant();
    private static void Validate(Observation value)
    {
        ArgumentNullException.ThrowIfNull(value);
        Need(value.CompetitionUid>0&&value.NationUid>0&&value.Season is >=1900 and <=2200,"invalid table identity");
        int year=(int)(value.PackedDate>>16),day=(int)(value.PackedDate&65535);
        Need(year is >=1900 and <=2200&&day<(DateTime.IsLeapYear(year)?366:365)&&value.Season<=year,"invalid observation date");
        Need(value.SourceSha256 is {Length:64}&&value.SourceSha256.All(Uri.IsHexDigit),"missing bounded native evidence hash");
        Need(value.Rows is {Length:>=2 and <=128}&&value.Rows.All(r=>r is not null&&r.TeamUid>0&&r.QualificationKey>=0&&r.QualificationKey<value.Rows.Length)
            &&value.Rows.Select(r=>r.TeamUid).Distinct().Count()==value.Rows.Length
            &&value.Rows.Select(r=>r.QualificationKey).Order().SequenceEqual(Enumerable.Range(0,value.Rows.Length))
            &&value.Rows.SequenceEqual(value.Rows.OrderBy(r=>r.QualificationKey)),"incomplete, duplicate or unordered qualification rows");
    }
    internal static Archive Read(UefaDomainState state,Guid career)
    {
        Need(career!=Guid.Empty,"missing authenticated career");string world=WorldHash(state.Runs.World);
        if(state.Seeding.Extra?.TryGetValue(Key,out var stored)!=true)return new(1,career,world,Array.Empty<Observation>());
        var result=stored.Deserialize<Archive>()??throw new InvalidDataException("Missing domestic archive");
        Need(result.Schema==1&&result.CareerId==career&&result.WorldSha256==world&&result.Tables is {Length:<=10000},"foreign career/world, unsupported schema or oversized archive");
        foreach(var item in result.Tables)Validate(item);
        Need(result.Tables.Select(t=>(t.CompetitionUid,t.Season)).Distinct().Count()==result.Tables.Length,"duplicate competition/season");
        return result;
    }
    internal static UefaDomainState Merge(UefaDomainState state,Guid career,IEnumerable<Observation> observed)
    {
        var archive=Read(state,career);var tables=archive.Tables.ToDictionary(t=>(t.CompetitionUid,t.Season));bool changed=false;
        foreach(var source in observed){
            Validate(source);var key=(source.CompetitionUid,source.Season);
            if(tables.TryGetValue(key,out var previous)){
                Need(previous.NationUid==source.NationUid&&previous.Rows.SequenceEqual(source.Rows),"conflicting completed table for the same competition/season");
                continue; // Keep the first stable observation and its provenance.
            }
            tables.Add(key,source with{Rows=source.Rows.ToArray()});changed=true;
        }
        if(!changed)return state;
        Need(tables.Count<=10000,"archive limit exceeded");
        var extra=state.Seeding.Extra?.ToDictionary(p=>p.Key,p=>p.Value.Clone())??new Dictionary<string,JsonElement>();
        extra[Key]=JsonSerializer.SerializeToElement(archive with{Tables=tables.Values.OrderBy(t=>t.Season).ThenBy(t=>t.CompetitionUid).ToArray()});
        return state with{Seeding=state.Seeding with{Extra=extra}};
    }
    internal static UefaAnnualInputSnapshot.CompletedTable[] Tables(UefaDomainState state,Guid career)=>Read(state,career).Tables
        .Select(t=>new UefaAnnualInputSnapshot.CompletedTable(t.CompetitionUid,t.NationUid,t.Season,t.Rows.ToImmutableArray(),t.SourceSha256)).ToArray();
}
