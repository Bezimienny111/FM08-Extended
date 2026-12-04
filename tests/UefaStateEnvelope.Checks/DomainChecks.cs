using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class UefaDomainChecks
{
    private const string Exe = "157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
    private static readonly string Rules = new('B', 64);
    private static readonly Guid Career = Guid.Parse("295c0189-0e59-4a9b-9d28-0028314ca92a");
    private static readonly Guid Revision = Guid.Parse("4b5fbf43-6f82-4896-8ad2-f0448ff401b7");
    public static void Main(string[] args)
    {
        Directory.CreateDirectory(args[1]);
        var sample = Sample(args[0]); var passed = new List<string>();
        void Check(bool ok, string name) { if (!ok) throw new Exception(name); passed.Add(name); }
        if(args.Length>3){
            string research=Path.GetDirectoryName(Path.GetDirectoryName(Path.GetFullPath(args[3])))!;
            string finance=Path.Combine(research,"UEFA_TV_FACT_BINDINGS_20261119","finance-state","check-20261119-161747947");
            NativeFinanceStateImageChecks.Run(Check,finance,args[3]);
        }
        UefaQualificationChecks.Run(Check,File.ReadAllText(args[0]));
        UefaAccessRebalanceChecks.Run(Check,File.ReadAllText(args[0]));
        UefaSeedingBook AnnualRoundtrip(UefaSeedingBook book) {
            var state=sample with{Runs=sample.Runs with{World=sample.Runs.World with{
                CompetitionUids=new[]{1301394,1301396,99000001}}},Seeding=book};
            var encoded=UefaDomainCodec.Encode(state,Career,Revision,2007,1,Exe,Rules);
            return UefaDomainCodec.Decode(encoded,state.Runs.World).Seeding;
        }
        UefaSeasonAccessChecks.Run(Check,File.ReadAllText(args[0]),AnnualRoundtrip,args.Length>3?args[3]:null,args[1],args.Length>2?args[2]:null);
        UefaStateSnapshot Encode(UefaDomainState value) => UefaDomainCodec.Encode(value, Career, Revision, 2007, 1, Exe, Rules);
        void Reject(Action action, string name)
        { try { action(); } catch (InvalidDataException) { passed.Add(name); return; } throw new Exception("Accepted: " + name); }
        void RejectState(UefaDomainState state, string name) => Reject(() => Encode(state), name);
        var fallback=UefaDomesticQualification.GetOrCreateFallback(sample.Seeding,771,2007,32,
            new[]{(1000,7000),(1001,6500)},_=>15);
        var withFallback=sample with{Seeding=fallback.Book};
        var fallbackRoundtrip=UefaDomainCodec.Decode(Encode(withFallback),sample.Runs.World);
        Check(fallbackRoundtrip.Seeding.DomesticFallbacks![0].Rows.Select(r=>r.TeamUid).SequenceEqual(new[]{1000,1001})
            &&fallbackRoundtrip.Seeding.DomesticFallbacks[0].Rows.All(r=>r.FactorPercent==100),
            "frozen fallback factors and ordering survive actual typed companion encode/decode");
        RejectState(withFallback with{Seeding=fallback.Book with{DomesticFallbacks=new[]{fallback.Table,fallback.Table}}},
            "duplicate frozen fallback country-season refused by companion codec");
        RejectState(withFallback with{Seeding=fallback.Book with{DomesticFallbacks=new[]{fallback.Table with{
            Rows=fallback.Table.Rows.Select((r,i)=>i==0?r with{FactorPercent=116}:r).ToArray()}}}},
            "fallback random factor outside approved range refused by companion codec");
        var snapshot = Encode(sample);
        byte[] bytes = UefaStateEnvelope.Encode(snapshot);
        var decoded = UefaDomainCodec.Decode(UefaStateEnvelope.Decode(bytes, Career, Exe, Rules), sample.Runs.World);
        Check(bytes.SequenceEqual(UefaStateEnvelope.Encode(Encode(decoded))), "all five typed families roundtrip without loss");
        Check(decoded.Draws.PairTables[0].SlotTeamUids.Length == 36 && decoded.Draws.Fixtures.Length == 146,
            "reference 36/8 plan with144 league fixtures and2 qualifier fixtures preserved");
        Check(decoded.Draws.Fixtures.Count(f => f.Key.Stage.Stage == 2 && f.Result is not null) == 72,
            "mid-season fixture results preserved");
        Check(decoded.Draws.Bindings[0].ResolvedTeamUid == 1001 && decoded.Draws.Bindings[1].ResolvedTeamUid is null,
            "resolved and pending qualifier bindings preserved separately");
        Check(decoded.Discipline.AppliedFixtures.SequenceEqual(sample.Discipline.AppliedFixtures)
            && decoded.Accounting.AppliedEvents.SequenceEqual(sample.Accounting.AppliedEvents),
            "processed card and coefficient/payment event keys preserved");
        Check(decoded.Seeding.Tables[0].FromSeason == 2001 && decoded.Seeding.Tables[1].FromSeason == 2002,
            "access and draw ranking windows remain separate");
        Check(decoded.Draws.Fixtures[0].Date == sample.Draws.Fixtures[0].Date, "engine dates undergo no implicit19-year shift");
        Check(decoded.UnknownSections[99].SequenceEqual(new byte[] { 4, 5, 6 }), "unknown envelope section preserved");
        Check(decoded.Seeding.Tables[0].Extra!["FutureNote"].GetProperty("Number").GetInt32() == 17,
            "unknown optional nested JSON field preserved");
        Check(UefaDomainCodec.Decode(snapshot, sample.Runs.World with { DatabaseSha256 = new string('a', 64) }).Runs.World.Token == 338370,
            "world hash hexadecimal case is not identity");
        Reject(() => UefaDomainCodec.Decode(snapshot, sample.Runs.World with { Token = 338371 }), "wrong native world refused");
        Reject(() => UefaDomainCodec.Decode(snapshot, sample.Runs.World with { DatabaseSha256 = new string('C', 64) }), "wrong database refused");
        Reject(() => UefaDomainCodec.Decode(snapshot, sample.Runs.World with { CompetitionUids = new[] { 1301394 } }), "wrong competition binding refused");
        UefaStateSnapshot Body(int id, byte[] body) => snapshot with { Sections = snapshot.Sections.ToDictionary(p => p.Key, p => p.Key == id ? body : p.Value) };
        string section1 = Encoding.UTF8.GetString(snapshot.Sections[1]);
        Reject(() => UefaDomainCodec.Decode(Body(1, Encoding.UTF8.GetBytes(section1.Replace("\"Schema\":1", "\"Schema\":2"))), sample.Runs.World), "future section schema refused");
        Reject(() => UefaDomainCodec.Decode(Body(1, Encoding.UTF8.GetBytes(section1.Replace("\"Schema\":1", "\"Schema\":1,\"Schema\":1"))), sample.Runs.World), "duplicate JSON property refused");
        Reject(() => UefaDomainCodec.Decode(Body(1, Encoding.UTF8.GetBytes(section1.Replace("\"CompetitionUid\":1301394", "\"CompetitionUid\":1301394,\"UnknownIdentity\":7"))), sample.Runs.World), "unknown stage identity field refused");
        string section2 = Encoding.UTF8.GetString(snapshot.Sections[2]);
        Reject(() => UefaDomainCodec.Decode(Body(2, Encoding.UTF8.GetBytes(section2.Replace("\"Round\":0", "\"Round\":0,\"UnknownIdentity\":7"))), sample.Runs.World), "unknown match identity field refused");
        string section5 = Encoding.UTF8.GetString(snapshot.Sections[5]);
        Reject(() => UefaDomainCodec.Decode(Body(5, Encoding.UTF8.GetBytes(section5.Replace("\"RuleCode\":\"LP_WIN_V1\"", "\"RuleCode\":\"LP_WIN_V1\",\"UnknownIdentity\":7"))), sample.Runs.World), "unknown ledger identity field refused");
        Reject(() => UefaDomainCodec.Decode(Body(1, Encoding.UTF8.GetBytes("DIAGNOSTIC_NOT_UEFA_DOMAIN_STATE")), sample.Runs.World), "yesterday's diagnostic body cannot become playable state");
        Reject(() => UefaDomainCodec.Decode(snapshot with { Sections = snapshot.Sections.Where(p => p.Key != 5).ToDictionary() }, sample.Runs.World), "missing domain family refused");
        var table = sample.Draws.PairTables[0];
        var opponents = table.Opponents.ToArray(); opponents[0] = 0;
        RejectState(sample with { Draws = sample.Draws with { PairTables = new[] { table with { Opponents = opponents } } } }, "zero opponent refused");
        opponents = table.Opponents.ToArray(); opponents[0] = 2;
        RejectState(sample with { Draws = sample.Draws with { PairTables = new[] { table with { Opponents = opponents } } } }, "nonreciprocal pairing refused");
        RejectState(sample with { Draws = sample.Draws with { PairTables = Array.Empty<UefaPairTable>() } }, "active league phase cannot lose its pair table");
        RejectState(sample with { Draws = sample.Draws with { Fixtures = sample.Draws.Fixtures.Append(sample.Draws.Fixtures[0]).ToArray() } }, "duplicate match identity refused");
        var badFixtures = sample.Draws.Fixtures.ToArray(); badFixtures[0] = badFixtures[0] with { HomeUid = 999999 };
        RejectState(sample with { Draws = sample.Draws with { Fixtures = badFixtures } }, "foreign club in fixture refused");
        badFixtures = sample.Draws.Fixtures.ToArray(); badFixtures[0] = badFixtures[0] with { Result = new(-1, 0) };
        RejectState(sample with { Draws = sample.Draws with { Fixtures = badFixtures } }, "negative result refused");
        RejectState(sample with { Draws = sample.Draws with { Bindings = sample.Draws.Bindings.Append(sample.Draws.Bindings[0]).ToArray() } }, "duplicate qualifier target seat refused");
        RejectState(sample with { Discipline = sample.Discipline with { AppliedFixtures = sample.Discipline.AppliedFixtures.Concat(sample.Discipline.AppliedFixtures).ToArray() } }, "duplicate processed cards refused");
        RejectState(sample with { Discipline = sample.Discipline with { AppliedFixtures = new[] { sample.Draws.Fixtures.First(f => f.Result is null).Key } } }, "cards on an unplayed fixture refused");
        RejectState(sample with { Accounting = sample.Accounting with { AppliedEvents = sample.Accounting.AppliedEvents.Append(sample.Accounting.AppliedEvents[0]).ToArray() } }, "duplicate coefficient or payment key refused");
        var badLedger = sample.Accounting.AppliedEvents.ToArray(); badLedger[^1] = badLedger[^1] with { Currency = "" };
        RejectState(sample with { Accounting = sample.Accounting with { AppliedEvents = badLedger } }, "payment without currency unit refused");
        RejectState(sample with { Accounting = sample.Accounting with { Nations = new[] { sample.Accounting.Nations[0] with { EntrantDenominator = 0 } } } }, "zero association denominator refused");
        var badStages = sample.Runs.Stages.ToArray(); badStages[0] = badStages[0] with { EntrantUids = null! };
        RejectState(sample with { Runs = sample.Runs with { Stages = badStages } }, "missing entrant collection refused");
        badStages = sample.Runs.Stages.ToArray(); badStages[0] = badStages[0] with { Kind = (UefaStageKind)999 };
        RejectState(sample with { Runs = sample.Runs with { Stages = badStages } }, "unknown stage kind refused");
        UefaPublisherChecks.Run(sample, Encode(sample), Check);
        if (args.Length > 2) UefaSaveSessionChecks.Run(sample, Encode(sample), Path.Combine(args[1], "sessions"), args[2], Check);
        var frozen = new UefaFrozenSnapshot(snapshot); byte[] frozenBytes = frozen.CopyEncoded();
        snapshot.Sections[1][0] ^= 0x7F;
        Check(frozen.CopyEncoded().SequenceEqual(frozenBytes), "frozen packet ignores later producer buffer mutation");
        var view = frozen.Read(); view.Sections[2][0] ^= 1;
        Check(frozen.CopyEncoded().SequenceEqual(frozenBytes), "decoded view cannot mutate frozen packet");
        byte[] copy = frozen.CopyEncoded(); copy[0] ^= 1;
        Check(frozen.CopyEncoded().SequenceEqual(frozenBytes), "encoded copy cannot mutate frozen packet");
        _ = UefaDomainCodec.Decode(frozen.Read(), sample.Runs.World);
        Check(true, "frozen packet remains valid after all external mutations");
        using (var output = new FileStream(Path.Combine(args[1], "typed-snapshot.bin"), FileMode.CreateNew)) output.Write(frozenBytes);
        using (var output = new FileStream(Path.Combine(args[1], "RESULT.json"), FileMode.CreateNew))
            JsonSerializer.Serialize(output, new { Status = "PASS", Count = passed.Count, Checks = passed,
                Template = args[0], TemplateSha256 = Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(args[0]))),
                PacketBytes = frozenBytes.Length, Scope = "typed codec and atomic managed publication; no native serializer, hook-time barrier or gameplay restoration" }, new JsonSerializerOptions { WriteIndented = true });
        Console.WriteLine("PASS " + passed.Count + " typed-domain/frozen-packet checks");
    }

    private static UefaDomainState Sample(string template)
    {
        int[] matrix = File.ReadLines(template).Where(l => l.StartsWith("phase plan ")).Take(8)
            .SelectMany(l => l.Split(' ', StringSplitOptions.RemoveEmptyEntries).Skip(3).Take(36).Select(int.Parse)).ToArray();
        if (matrix.Length != 36 * 8) throw new InvalidDataException("Missing reference phase plan");
        var phase = new UefaStageKey(1301394, 2007, 2);
        var qualifying = new UefaStageKey(1301394, 2007, 0);
        var destination = new UefaStageKey(1301396, 2007, 0);
        int[] clubs = Enumerable.Range(1000, 36).ToArray(); var fixtures = new List<UefaFixtureState>();
        for (int day = 0; day < 8; day++)
        {
            int slot = 0;
            for (int team = 0; team < 36; team++) if (matrix[day * 36 + team] > 0)
                fixtures.Add(new(new(phase, day, slot++, 1), clubs[team], clubs[matrix[day * 36 + team] - 1],
                    new DateOnly(2007, 9, 12).AddDays(day * 7), day < 4 ? new(2, 1) : null));
        }
        fixtures.Add(new(new(qualifying, 0, 0, 1), 1000, 1001, new(2007, 7, 15), new(2, 1)));
        fixtures.Add(new(new(qualifying, 0, 1, 1), 1002, 1003, new(2007, 7, 15), null));
        var world = new UefaWorldKey(338370, 0, 2007, 1, new string('A', 64), new[] { 1301394, 1301396 });
        var runs = new UefaRunBook(world, new[] {
            new UefaStageState(phase, UefaStageKind.LeaguePhase, UefaStageProgress.Playing, clubs, new[] { 0, 1 }),
            new UefaStageState(qualifying, UefaStageKind.Knockout, UefaStageProgress.Playing, clubs.Take(4).ToArray(), Array.Empty<int>()),
            new UefaStageState(destination, UefaStageKind.Knockout, UefaStageProgress.Unbuilt, Array.Empty<int>(), Array.Empty<int>()) });
        var draws = new UefaDrawBook(new[] { new UefaPairTable(phase, clubs.ToArray(), 8, matrix) }, fixtures.ToArray(), new[] {
            new UefaQualifierBinding(destination, 0, 0, qualifying, 0, 0, true, 1001),
            new UefaQualifierBinding(destination, 0, 1, qualifying, 0, 1, true, null) },
            new[] { new UefaExtraDraw(qualifying, 0, new[] { 1 }) });
        var discipline = new UefaDisciplineBook(new[] { new UefaCardTotal(phase, 1000, 2, 0, 1) }, new[] { fixtures[0].Key });
        var access = new UefaFrozenTable(Guid.Parse("51442811-c2ab-4aef-baf4-fd66d02162a0"), UefaRankingPurpose.Access,
            UefaRankingEntity.Nation, 2007, 2001, 2005, new[] { new UefaRankingRow(1, 771, 70000), new UefaRankingRow(2, 772, 60000) }) {
            Extra = new() { ["FutureNote"] = JsonSerializer.SerializeToElement(new { Number = 17 }) }
        };
        var pots = new UefaFrozenTable(Guid.Parse("29f4d8b8-ab3e-410f-aaf3-4d7c0f60b903"), UefaRankingPurpose.Draw,
            UefaRankingEntity.Club, 2007, 2002, 2006, clubs.Select((uid, i) => new UefaRankingRow(i + 1, uid, 100000 - i * 1000)).ToArray());
        var seeding = new UefaSeedingBook(new[] { access, pots }, new[] { new UefaHeldSize(destination, 0, 16, 8, 8, false) },
            new[] { new UefaSeatedEntrant(1301394, 2007, 0, 1000) }, new[] { new UefaTitleholder(1301394, 2006, 1000) });
        int winner = fixtures[0].HomeUid;
        var accounting = new UefaAccountingBook(new[] { new UefaClubPoints(2007, winner, 771, 2000, 1000, 1) },
            new[] { new UefaNationPoints(2007, 771, 2000, 4) }, new[] {
                new UefaLedgerEntry(new(UefaLedgerKind.MatchCoefficient, phase, fixtures[0].Key, winner, "LP_WIN_V1"), 2000, 0, ""),
                new UefaLedgerEntry(new(UefaLedgerKind.StageBonus, phase, null, winner, "LP_ENTRY_V1"), 1000, 0, ""),
                new UefaLedgerEntry(new(UefaLedgerKind.Payment, phase, fixtures[0].Key, winner, "LP_WIN_V1"), 0, 1000000, "GBP") });
        return new(runs, draws, discipline, seeding, accounting) { UnknownSections = new Dictionary<int, byte[]> { [99] = new byte[] { 4, 5, 6 } } };
    }
}
