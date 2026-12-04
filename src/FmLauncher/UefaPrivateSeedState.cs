using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Xml.Linq;

namespace FmLauncher;

// Builds the first-season managed baseline from the SAME frozen draw and XML
// schedule used by the native host. No synthetic people, match scores or money.
internal sealed class UefaPrivateSeedState
{
    private readonly byte[] seedJson;
    private readonly Dictionary<int, byte[]> resources;
    internal int Season { get; }
    internal UefaPrivateSeedState(string seedPath, IReadOnlyDictionary<int, string> xmlFiles,byte[]? nativeSeed=null)
    {
        seedJson = File.ReadAllBytes(seedPath); resources = xmlFiles.ToDictionary(p => p.Key, p => File.ReadAllBytes(p.Value));
        int[] years = resources.Select(p => (int?)XDocument.Parse(System.Text.Encoding.UTF8.GetString(p.Value))
            .Root?.Elements("integer").Single(x => (string?)x.Attribute("id") == "year").Attribute("value")
            ?? throw new InvalidDataException("Missing UEFA base year")).Distinct().ToArray();
        if (years.Length != 1 || years[0] is < 1900 or > 2200 || !resources.Keys.Order().SequenceEqual(new[] { 1301394,1301396,99000001 }))
            throw new InvalidDataException("Invalid three-cup baseline resource set");
        Season = years[0];
        ValidateBootstrapRanking(nativeSeed);
    }
    private void ValidateBootstrapRanking(byte[]? nativeSeed)
    {
        using var doc=JsonDocument.Parse(seedJson);var root=doc.RootElement;
        if(root.GetProperty("Schema").GetInt32()!=1)throw new InvalidDataException("Unsupported frozen seed schema");
        var cups=root.GetProperty("Cups").EnumerateArray().ToArray();int[] expected={1301394,1301396,99000001};
        if(cups.Length!=3||!cups.Select(c=>c.GetProperty("CompetitionUid").GetInt32()).SequenceEqual(expected))
            throw new InvalidDataException("Bootstrap requires the exact three ordered cups");
        int Native(int at)=>System.Buffers.Binary.BinaryPrimitives.ReadInt32LittleEndian(nativeSeed!.AsSpan(at,4));
        if(nativeSeed is not null&&(nativeSeed.Length!=8256||Native(0)!=0x55534544||Native(4)!=1||Native(8)!=3))
            throw new InvalidDataException("Bootstrap native/JSON header mismatch");
        var seen=new HashSet<int>();
        for(int cup=0;cup<3;cup++){
            var c=cups[cup];var rows=c.GetProperty("RankingRows").EnumerateArray().ToArray();
            int games=c.GetProperty("Games").GetInt32();var slots=c.GetProperty("SlotTeamUids").EnumerateArray().Select(x=>x.GetInt32()).ToArray();
            if(games!=(cup==2?6:8)||rows.Length!=36||slots.Length!=36||slots.Any(uid=>uid<=0||!seen.Add(uid)))
                throw new InvalidDataException("Invalid bootstrap dimensions/club identity");
            var ranked=rows.Select(r=>(Uid:r.GetProperty("TeamUid").GetInt32(),Coef:r.GetProperty("CoefficientX1000").GetInt32(),
                Order:r.GetProperty("CoefficientTieOrder").GetInt32())).ToArray();
            if(!ranked.Select(r=>r.Uid).SequenceEqual(slots)||ranked.Any(r=>r.Coef<0||r.Order<1||r.Order>36)
                ||ranked.Select(r=>r.Order).Distinct().Count()!=36
                ||ranked.Any(r=>ranked.Any(other=>r.Coef>other.Coef&&r.Order>other.Order)))
                throw new InvalidDataException("Bootstrap coefficient order contradicts its frozen coefficients; rebuild the technical seed");
            if(nativeSeed is null)continue;
            int offset=12+cup*(12+36*76);
            if(Native(offset)!=expected[cup]||Native(offset+4)!=games||Native(offset+8)!=c.GetProperty("PairDecisions").GetInt32())
                throw new InvalidDataException("Bootstrap native/JSON cup mismatch");
            for(int i=0;i<36;i++){
                var opponents=rows[i].GetProperty("OpponentUids").EnumerateArray().Select(x=>x.GetInt32()).ToArray();
                if(opponents.Length!=games)throw new InvalidDataException("Bootstrap opponent dimensions mismatch");
                int[] row=new[]{ranked[i].Uid}.Concat(new int[7]).Append(rows[i].GetProperty("DisciplinePoints").GetInt32())
                    .Append(ranked[i].Coef).Append(ranked[i].Order).Concat(opponents).Concat(new int[8-games]).ToArray();
                if(Enumerable.Range(0,19).Any(k=>Native(offset+12+i*76+k*4)!=row[k]))
                    throw new InvalidDataException("Bootstrap native/JSON ranking row mismatch");
            }
        }
    }
    internal UefaDomainState Create(UefaWorldKey world)
    {
        using var doc = JsonDocument.Parse(seedJson); var root = doc.RootElement;
        if (root.GetProperty("Schema").GetInt32() != 1) throw new InvalidDataException("Unsupported frozen seed schema");
        var stages = new List<UefaStageState>(); var pairTables = new List<UefaPairTable>(); var fixtures = new List<UefaFixtureState>();
        var frozen = new List<UefaFrozenTable>(); var seated = new List<UefaSeatedEntrant>(); var seen = new HashSet<int>();
        foreach (var cup in root.GetProperty("Cups").EnumerateArray())
        {
            int uid = cup.GetProperty("CompetitionUid").GetInt32(), games = cup.GetProperty("Games").GetInt32();
            if (!seen.Add(uid) || !resources.TryGetValue(uid, out var resource) || games != (uid == 99000001 ? 6 : 8)) throw new InvalidDataException("Invalid cup seed");
            int[] slots = cup.GetProperty("SlotTeamUids").EnumerateArray().Select(x => x.GetInt32()).ToArray();
            int[] matrix = cup.GetProperty("PairTable").EnumerateArray().Select(x => x.GetInt32()).ToArray();
            var phase = new UefaStageKey(uid, Season, 0);
            stages.Add(new(phase, UefaStageKind.LeaguePhase, UefaStageProgress.Built, slots, Array.Empty<int>()));
            pairTables.Add(new(phase, slots, games, matrix));
            seated.AddRange(slots.Select((team, i) => new UefaSeatedEntrant(uid, Season, i + 1, team)));
            var seed = cup.GetProperty("RankingRows").EnumerateArray().Select(r => (Uid: r.GetProperty("TeamUid").GetInt32(),
                Coef: r.GetProperty("CoefficientX1000").GetInt64(), Order: r.GetProperty("CoefficientTieOrder").GetInt32())).ToArray();
            frozen.Add(new(Guid.NewGuid(), UefaRankingPurpose.Draw, UefaRankingEntity.Club, Season, Season - 5, Season - 1,
                seed.OrderByDescending(r => r.Coef).ThenBy(r => r.Order).Select((r, i) => new UefaRankingRow(i + 1, r.Uid, r.Coef)).ToArray()));
            var xml = XDocument.Parse(System.Text.Encoding.UTF8.GetString(resource));
            if ((int?)xml.Root?.Attribute("competition") != uid) throw new InvalidDataException("UEFA XML identity mismatch");
            var schedule = xml.Root!.Elements("list").Single(x => (string?)x.Attribute("id") == "league_fixtures")
                .Element("record")!.Elements("list").Single(x => (string?)x.Attribute("id") == "league_fixtures").Elements("record").ToArray();
            // Explicit native pair dates use COMP+E6's2000 epoch; the managed
            // domain stores actual FM season dates, never that template epoch.
            int pairBaseYear=schedule.Min(r=>(int)r.Attribute("year")!);
            if(pairBaseYear!=2000&&pairBaseYear!=Season)throw new InvalidDataException("Unexpected native fixture epoch");
            DateOnly Date(XElement row) => new(Season+(int)row.Attribute("year")!-pairBaseYear,
                DateTime.ParseExact((string)row.Attribute("month")!, "MMM", CultureInfo.InvariantCulture).Month, (int)row.Attribute("day_of_month")!);
            DateOnly[] dates = schedule.Select(Date).Distinct().Order().ToArray();
            if (dates.Length != games || schedule.Length != games * 18 || slots.Length != 36 || matrix.Length != games * 36)
                throw new InvalidDataException("UEFA calendar/draw dimensions mismatch");
            for (int day = 0; day < games; day++)
            {
                var rows = schedule.Where(r => Date(r) == dates[day]).OrderBy(r => (int)r.Attribute("home_team")!).ToArray();
                if (rows.Length != 18) throw new InvalidDataException("Invalid matchday size");
                for (int match = 0; match < rows.Length; match++) {
                    int home = (int)rows[match].Attribute("home_team")!, away = (int)rows[match].Attribute("away_team")!;
                    if (home is < 0 or >= 36 || away is < 0 or >= 36 || matrix[day * 36 + home] != away + 1)
                        throw new InvalidDataException("XML fixture differs from frozen native pair table");
                    fixtures.Add(new(new(phase, day, match, 1), slots[home], slots[away], dates[day], null));
                }
            }
        }
        if (seen.Count != 3) throw new InvalidDataException("Incomplete three-cup seed");
        var state = new UefaDomainState(new(world, stages.ToArray()),
            new(pairTables.ToArray(), fixtures.ToArray(), Array.Empty<UefaQualifierBinding>(), Array.Empty<UefaExtraDraw>()),
            new(Array.Empty<UefaCardTotal>(), Array.Empty<UefaMatchKey>()),
            new(frozen.ToArray(), Array.Empty<UefaHeldSize>(), seated.ToArray(), Array.Empty<UefaTitleholder>()),
            new(Array.Empty<UefaClubPoints>(), Array.Empty<UefaNationPoints>(), Array.Empty<UefaLedgerEntry>()));
        UefaDomainCodec.Validate(state); return state;
    }
}
