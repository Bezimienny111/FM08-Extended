using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace FmLauncher;

internal static class UefaDomainCodec
{
    internal const int SectionVersion = 1;
    // ABI4 is larger than the section bound after JSON/base64 expansion. Keep
    // its exact native bytes in a required binary section, with metadata/hash
    // in the original run book. IDs6+ remain opaque for legacy schemas1..3.
    internal const int NativeWorld4Section = 6;
    private const int MaximumRows = 100000;
    [JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
    private sealed record Section<T>(int Schema, T Value);
    private static readonly JsonSerializerOptions Options = new() { MaxDepth = 64 };

    // Unknown envelope sections are deliberately not public JSON properties.
    // Detach them explicitly whenever a domain candidate crosses owner threads.
    internal static UefaDomainState Detach(UefaDomainState value)
    {
        ArgumentNullException.ThrowIfNull(value);
        var copy=JsonSerializer.Deserialize<UefaDomainState>(JsonSerializer.SerializeToUtf8Bytes(value,Options),Options)
            ??throw Invalid("Unreadable domain state copy");
        return copy with{UnknownSections=value.UnknownSections.ToDictionary(p=>p.Key,p=>p.Value.ToArray())};
    }

    internal static UefaStateSnapshot Encode(UefaDomainState value, Guid career, Guid revision,
        int season, ulong sequence, string executableSha256, string rulesSha256)
    {
        Validate(value);
        return EncodeSections(value,career,revision,season,sequence,executableSha256,rulesSha256);
    }

    // Publisher candidates are first serialized to privately owned bytes, then
    // FULLY decoded/validated exactly once before the frozen object can escape.
    // This replaces validation of both a temporary mutable graph and its exact
    // serialized graph. Ordinary external Encode/Decode contracts stay strict.
    internal static UefaFrozenSnapshot FreezeCandidate(UefaDomainState value,Guid career,Guid revision,
        int season,ulong sequence,string executableSha256,string rulesSha256,UefaWorldKey world)
    {
        var snapshot=EncodeSections(value,career,revision,season,sequence,executableSha256,rulesSha256);
        var frozen=new UefaFrozenSnapshot(snapshot);
        _=frozen.Decode(world);
        return frozen;
    }

    private static UefaStateSnapshot EncodeSections(UefaDomainState value,Guid career,Guid revision,
        int season,ulong sequence,string executableSha256,string rulesSha256)
    {
        if (value.Runs.NativeCheckpoint is { } native && native.Season != season)
            throw Invalid("Native UEFA checkpoint belongs to a different season");
        var runs=value.Runs;
        byte[]? binary=null;
        if(runs.NativeCheckpoint is {Schema:4} modern){
            if(value.UnknownSections.ContainsKey(NativeWorld4Section))throw Invalid("Required native section collides with unknown section");
            binary=modern.Image.ToArray();
            // Empty means an explicit section6 reference ONLY in schema4.
            // The domain in memory always retains the complete native image.
            runs=runs with{NativeCheckpoint=modern with{Image=Array.Empty<byte>()}};
        }
        var sections = new Dictionary<int, byte[]> {
            [1] = Write(runs), [2] = Write(value.Draws), [3] = Write(value.Discipline),
            [4] = Write(value.Seeding), [5] = Write(value.Accounting)
        };
        if(binary is not null)sections.Add(NativeWorld4Section,binary);
        foreach (var (id, body) in value.UnknownSections)
        {
            if (id <= 5 || body is null) throw Invalid("Invalid unknown section");
            sections.Add(id, body.ToArray());
        }
        var result = new UefaStateSnapshot(career, revision, season, sequence, executableSha256, rulesSha256, sections);
        UefaStateEnvelope.ValidateSnapshot(result); // Identity and bounded logical history; no wire packing here.
        return result;
    }

    internal static UefaDomainState Decode(UefaStateSnapshot snapshot, UefaWorldKey expectedWorld)
    {
        UefaStateEnvelope.ValidateSnapshot(snapshot);
        var result=ReadSections(snapshot);
        Validate(result);
        ValidateBinding(result,snapshot,expectedWorld);
        return result;
    }

    private static UefaDomainState ReadSections(UefaStateSnapshot snapshot)
    {
        var s = snapshot.Sections;
        var runs=Read<UefaRunBook>(s[1]);bool modern=runs.NativeCheckpoint is {Schema:4};
        if(modern){
            var checkpoint=runs.NativeCheckpoint!;
            if(checkpoint.Image is not {Length:0}||!s.TryGetValue(NativeWorld4Section,out var binary)
                ||binary is not {Length:UefaNativeWorld4Image.ByteLength})
                throw Invalid("Missing or duplicate required binary native section");
            runs=runs with{NativeCheckpoint=checkpoint with{Image=binary.ToArray()}};
        }
        var result = new UefaDomainState(runs, Read<UefaDrawBook>(s[2]),
            Read<UefaDisciplineBook>(s[3]), Read<UefaSeedingBook>(s[4]), Read<UefaAccountingBook>(s[5])) {
            UnknownSections = s.Where(p => p.Key > 5&&(!modern||p.Key!=NativeWorld4Section)).ToDictionary(p => p.Key, p => p.Value.ToArray())
        };
        return result;
    }

    private static void ValidateBinding(UefaDomainState result,UefaStateSnapshot snapshot,UefaWorldKey expectedWorld)
    {
        ValidateWorld(expectedWorld);
        if (result.Runs.NativeCheckpoint is { } native && native.Season != snapshot.Season)
            throw Invalid("Native UEFA checkpoint belongs to a different envelope season");
        var actual = result.Runs.World;
        if (actual.Token != expectedWorld.Token || actual.CreatedDay != expectedWorld.CreatedDay
            || actual.CreatedYear != expectedWorld.CreatedYear || actual.Marker != expectedWorld.Marker
            || !actual.DatabaseSha256.Equals(expectedWorld.DatabaseSha256, StringComparison.OrdinalIgnoreCase)
            || !actual.CompetitionUids.SequenceEqual(expectedWorld.CompetitionUids))
            throw Invalid("UEFA state does not match the loaded native world");
    }

    // A certificate owns the EXACT section bytes that passed a full Decode.
    // It never stores a caller-visible mutable graph. Every read deserializes
    // fresh objects and rechecks the requested world; changed input bytes can
    // enter only through Create and its complete ordinary validation again.
    internal sealed class ValidatedSnapshot
    {
        private readonly UefaStateSnapshot owned;
        private ValidatedSnapshot(UefaStateSnapshot owned){this.owned=owned;}
        private static UefaStateSnapshot Copy(UefaStateSnapshot source)=>source with{
            Sections=source.Sections.ToDictionary(p=>p.Key,p=>p.Value.ToArray())};
        internal static ValidatedSnapshot Create(UefaStateSnapshot source,UefaWorldKey world,out UefaDomainState first)
        {
            var copy=Copy(source);
            first=Decode(copy,world);
            return new(copy);
        }
        internal UefaStateSnapshot ReadSnapshot()=>Copy(owned);
        internal byte[] Encode()=>UefaStateEnvelope.Encode(owned);
        internal UefaDomainState Read(UefaWorldKey world)
        {
            var result=ReadSections(owned);
            ValidateBinding(result,owned,world);
            return result;
        }
    }

    private static byte[] Write<T>(T value)
    {
        var bytes = JsonSerializer.SerializeToUtf8Bytes(new Section<T>(SectionVersion, value), Options);
        InspectJson(bytes); return bytes;
    }
    // Identity stored in an already native-byte-bound companion. This is not
    // proof of the live world: VerifyLoaded must compare native token/date next.
    internal static UefaWorldKey ReadStoredWorld(UefaStateSnapshot snapshot)
    {
        UefaStateEnvelope.ValidateSnapshot(snapshot);
        var world=Read<UefaRunBook>(snapshot.Sections[1]).World;
        ValidateWorld(world);return world;
    }
    private static T Read<T>(byte[] bytes) where T : class
    {
        InspectJson(bytes);
        try
        {
            var section = JsonSerializer.Deserialize<Section<T>>(bytes, Options);
            if (section is null || section.Schema != SectionVersion || section.Value is null)
                throw Invalid("Unsupported or missing UEFA domain section schema");
            return section.Value;
        }
        catch (JsonException error) { throw new InvalidDataException("Invalid UEFA domain section", error); }
    }
    private static void InspectJson(byte[] bytes)
    {
        if (bytes.Length > UefaStateEnvelope.MaximumExpandedSection) throw Invalid("Oversized UEFA domain section");
        try
        {
            using var document = JsonDocument.Parse(bytes, new JsonDocumentOptions { MaxDepth = 64 });
            void Walk(JsonElement e)
            {
                if (e.ValueKind == JsonValueKind.Object)
                {
                    var names = new HashSet<string>(StringComparer.Ordinal);
                    foreach (var p in e.EnumerateObject())
                    { if (!names.Add(p.Name)) throw Invalid("Duplicate UEFA JSON property"); Walk(p.Value); }
                }
                else if (e.ValueKind == JsonValueKind.Array) foreach (var item in e.EnumerateArray()) Walk(item);
            }
            Walk(document.RootElement);
        }
        catch (JsonException error) { throw new InvalidDataException("Unreadable UEFA domain section", error); }
    }

    internal static void Validate(UefaDomainState value)
    {
        Need(value, "state"); Need(value.Runs, "runs"); Need(value.Draws, "draws");
        Need(value.Discipline, "discipline"); Need(value.Seeding, "seeding"); Need(value.Accounting, "accounting");
        ValidateWorld(value.Runs.World);
        var competitions = value.Runs.World.CompetitionUids.ToHashSet();
        var stages = new Dictionary<UefaStageKey, UefaStageState>();
        var members = new Dictionary<UefaStageKey, HashSet<int>>();
        foreach (var stage in Rows(value.Runs.Stages))
        {
            Key(stage.Key); Defined(stage.Kind); Defined(stage.Progress);
            if (!competitions.Contains(stage.Key.CompetitionUid) || !stages.TryAdd(stage.Key, stage))
                throw Invalid("Unknown competition or duplicate stage");
            DistinctUids(stage.EntrantUids); DistinctUids(stage.CompletedChainOperations);
            members.Add(stage.Key, stage.EntrantUids.ToHashSet());
            if (stage.Progress == UefaStageProgress.Unbuilt && stage.CompletedChainOperations.Length != 0)
                throw Invalid("Unbuilt stage has completed operations");
        }
        UefaStageState Stage(UefaStageKey key)
        { Key(key); return stages.TryGetValue(key, out var s) ? s : throw Invalid("Unknown stage reference"); }
        void Member(UefaStageKey key, int team)
        {
            Uid(team); var stage = Stage(key);
            if (!members[key].Contains(team)) throw Invalid("Club is not an entrant of its stage");
        }
        var pairStages = new HashSet<UefaStageKey>();
        foreach (var table in Rows(value.Draws.PairTables))
        {
            var stage = Stage(table.Stage); DistinctUids(table.SlotTeamUids);
            int n = table.SlotTeamUids.Length;
            if (n is < 2 or > 2048 || n % 2 != 0 || table.Matchdays is < 1 or > 366
                || !pairStages.Add(table.Stage) || !stage.EntrantUids.ToHashSet().SetEquals(table.SlotTeamUids)
                || Rows(table.Opponents).Length != (long)n * table.Matchdays)
                throw Invalid("Invalid pair table dimensions or entrants");
            for (int day = 0; day < table.Matchdays; day++) for (int slot = 0; slot < n; slot++)
            {
                int cell = table.Opponents[day * n + slot];
                if (cell == 0 || cell == int.MinValue || Math.Abs(cell) > n || Math.Abs(cell) - 1 == slot)
                    throw Invalid("Invalid pair table opponent");
                int other = Math.Abs(cell) - 1, reciprocal = table.Opponents[day * n + other];
                if (reciprocal != (cell > 0 ? -(slot + 1) : slot + 1))
                    throw Invalid("Pair table is not reciprocal");
            }
        }
        foreach (var stage in stages.Values)
            if (stage.Kind == UefaStageKind.LeaguePhase && stage.Progress is UefaStageProgress.Playing or UefaStageProgress.Completed
                && !pairStages.Contains(stage.Key)) throw Invalid("Active league phase has no frozen pair table");
        var fixtures = new Dictionary<UefaMatchKey, UefaFixtureState>();
        foreach (var fixture in Rows(value.Draws.Fixtures))
        {
            Match(fixture.Key); Member(fixture.Key.Stage, fixture.HomeUid); Member(fixture.Key.Stage, fixture.AwayUid);
            if (fixture.NativeCompleted && value.Runs.NativeCheckpoint is null)
                throw Invalid("Native fixture completion requires a verified native checkpoint");
            Year(fixture.Date.Year);
            if (fixture.HomeUid == fixture.AwayUid || !fixtures.TryAdd(fixture.Key, fixture)
                || fixture.Result is { } result && (result.Home < 0 || result.Away < 0))
                throw Invalid("Invalid or duplicate fixture");
        }
        var seats = new HashSet<(UefaStageKey, int, int)>();
        foreach (var binding in Rows(value.Draws.Bindings))
        {
            var target = Stage(binding.Target); Stage(binding.Source);
            Nonnegative(binding.TargetRound, binding.TargetSeat, binding.SourceRound, binding.SourceTie);
            if (!seats.Add((binding.Target, binding.TargetRound, binding.TargetSeat))) throw Invalid("Duplicate qualifier seat");
            if (binding.ResolvedTeamUid is { } team)
            { Uid(team); if (target.EntrantUids.Length != 0) Member(binding.Target, team); }
        }
        var extraDraws = new HashSet<(UefaStageKey, int)>();
        foreach (var draw in Rows(value.Draws.ExtraDraws))
        { Stage(draw.Source); Nonnegative(draw.Round); DistinctUids(draw.PickedTies); if (!extraDraws.Add((draw.Source, draw.Round))) throw Invalid("Duplicate extra draw"); }
        var cardKeys = new HashSet<(UefaStageKey, int)>();
        foreach (var total in Rows(value.Discipline.Totals))
        { Member(total.Stage, total.TeamUid); Nonnegative(total.Yellow, total.SecondYellow, total.DirectRed); if (total.PenaltyPoints < 0 || !cardKeys.Add((total.Stage, total.TeamUid))) throw Invalid("Invalid or duplicate discipline total"); }
        var appliedCards = new HashSet<UefaMatchKey>();
        foreach (var match in Rows(value.Discipline.AppliedFixtures))
            if (!fixtures.TryGetValue(match, out var fixture) || (fixture.Result is null && !fixture.NativeCompleted) || !appliedCards.Add(match))
                throw Invalid("Unplayed, unknown or duplicate processed discipline fixture");
        var tableIds = new HashSet<Guid>();
        foreach (var table in Rows(value.Seeding.Tables))
        {
            Defined(table.Purpose); Defined(table.Entity); Year(table.CalculationSeason); Year(table.FromSeason); Year(table.ToSeason);
            if (table.Id == Guid.Empty || !tableIds.Add(table.Id) || table.FromSeason > table.ToSeason)
                throw Invalid("Invalid frozen ranking identity or interval");
            var rows = Rows(table.Rows); var entities = new HashSet<int>();
            for (int i = 0; i < rows.Length; i++)
            { Uid(rows[i].EntityUid); if (rows[i].Rank != i + 1 || rows[i].CoefficientMilli < 0 || !entities.Add(rows[i].EntityUid)) throw Invalid("Invalid frozen ranking row"); }
        }
        var held = new HashSet<(UefaStageKey, int)>();
        foreach (var size in Rows(value.Seeding.HeldSizes))
        {
            Stage(size.Stage); Nonnegative(size.Round, size.Teams, size.NewEntries, size.Transfers);
            if (size.NewEntries > size.Teams || size.Transfers > size.Teams || !held.Add((size.Stage, size.Round))) throw Invalid("Invalid held round size");
        }
        var seated = new HashSet<(int, int, int)>();
        foreach (var seat in Rows(value.Seeding.Seated))
        { Cup(seat.CompetitionUid, seat.Season, competitions); Uid(seat.TeamUid); Nonnegative(seat.Seed); if (!seated.Add((seat.CompetitionUid, seat.Season, seat.TeamUid))) throw Invalid("Club seated twice in a competition season"); }
        var holders = new HashSet<(int, int)>();
        foreach (var holder in Rows(value.Seeding.Titleholders))
        { Cup(holder.CompetitionUid, holder.Season, competitions); Uid(holder.TeamUid); if (!holders.Add((holder.CompetitionUid, holder.Season))) throw Invalid("Duplicate titleholder"); }
        var fallbackKeys=new HashSet<(int,int)>();
        foreach(var table in Rows(value.Seeding.DomesticFallbacks??Array.Empty<UefaDomesticFallbackTable>())) {
            Year(table.Season);
            if(table.NationUid<=0||(table.CountryPool?table.LeagueUid!=0:table.LeagueUid<=0)||!fallbackKeys.Add((table.NationUid,table.Season)))
                throw Invalid("Invalid or duplicate frozen domestic fallback");
            var fallbackRows=Rows(table.Rows); var fallbackUids=new HashSet<int>(); int lastScore=int.MaxValue;
            if(fallbackRows.Length<1||fallbackRows.Length>(table.CountryPool?20:128))throw Invalid("Invalid fallback table size");
            foreach(var row in fallbackRows) {
                if(row.TeamUid<=0||!fallbackUids.Add(row.TeamUid)||row.Reputation is <1 or >10000
                    ||row.FactorPercent is <85 or >115||row.Reputation*row.FactorPercent>lastScore)
                    throw Invalid("Invalid or unsorted fallback table row");
                lastScore=row.Reputation*row.FactorPercent;
            }
        }
        var annualSeasons=new HashSet<int>();
        foreach(var plan in Rows(value.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>())) {
            if(!annualSeasons.Add(plan.Season))throw Invalid("Duplicate frozen annual access season");
            foreach(var seat in Rows(plan.Entrants))Cup(seat.CompetitionUid,seat.Season,competitions);
            UefaSeasonAccessPlanner.ValidateFrozen(plan,value.Seeding);
        }
        var qualifyingSeasons=new HashSet<int>();
        foreach(var run in Rows(value.Seeding.QualifyingSeasons??Array.Empty<UefaQualifyingSeasonState>())) {
            if(!qualifyingSeasons.Add(run.Season))throw Invalid("Duplicate saved qualifying season");
            var annual=(value.Seeding.AnnualAccessPlans??Array.Empty<UefaAnnualAccessPlan>()).SingleOrDefault(p=>p.Season==run.Season)
                ??throw Invalid("Qualifying progression has no frozen annual access plan");
            UefaQualifyingSeason.Validate(annual,run);
        }
        var clubPoints = new HashSet<(int, int)>();
        foreach (var points in Rows(value.Accounting.Clubs))
        { Year(points.Season); Uid(points.TeamUid); Uid(points.NationUid); Nonnegative(points.Matches); if (points.MatchMilli < 0 || points.BonusMilli < 0 || !clubPoints.Add((points.Season, points.TeamUid))) throw Invalid("Invalid club coefficient row"); }
        var nationPoints = new HashSet<(int, int)>();
        foreach (var points in Rows(value.Accounting.Nations))
        { Year(points.Season); Uid(points.NationUid); if (points.PointsMilli < 0 || points.EntrantDenominator <= 0 || !nationPoints.Add((points.Season, points.NationUid))) throw Invalid("Invalid nation coefficient row"); }
        var ledger = new HashSet<UefaLedgerKey>();
        foreach (var entry in Rows(value.Accounting.AppliedEvents))
        {
            Need(entry.Key, "ledger key"); var key = entry.Key; Defined(key.Kind); Member(key.Stage, key.TeamUid);
            if (string.IsNullOrWhiteSpace(key.RuleCode) || key.RuleCode.Length > 128 || !ledger.Add(key)) throw Invalid("Invalid or duplicate processed event");
            if (key.Match is { } match && (match.Stage != key.Stage || !fixtures.TryGetValue(match, out var fixture) || fixture.Result is null
                || key.TeamUid != fixture.HomeUid && key.TeamUid != fixture.AwayUid))
                throw Invalid("Processed event refers to a different, unplayed or unknown match");
            if (key.Kind == UefaLedgerKind.MatchCoefficient && key.Match is null) throw Invalid("Match coefficient has no fixture");
            if (key.Kind is UefaLedgerKind.StageBonus or UefaLedgerKind.SeasonCoefficientStore && key.Match is not null)
                throw Invalid("Stage/season event unexpectedly refers to one match");
            if (key.Kind == UefaLedgerKind.Payment)
            { if (entry.Currency is null || entry.Currency.Length != 3 || entry.Currency.Any(c => c is < 'A' or > 'Z')) throw Invalid("Payment has no explicit currency unit"); }
            else if (entry.MoneyMinor != 0 || entry.Currency != "") throw Invalid("Non-payment event contains money");
        }
        Need(value.UnknownSections, "unknown sections");
        // Modern coefficient ledgers carry their exact source scores, frozen
        // reviewed rules and typed closure receipts. Replay them on every
        // encode/decode; an optional unchecked JSON annotation is insufficient.
        // One synchronous replay validates ALL accounting closures (including
        // those without a projection) and then every bound native receipt.
        UefaCoefficientProjectionReceipts.ValidateStateAndClosures(value);
        UefaModernFinancialFacts.RefuseLegacy(value);
        if (value.Runs.NativeCheckpoint is {Schema:4}) UefaNativeWorld4Image.ValidateProjection(value);
        else if (value.Runs.NativeCheckpoint is {Schema:3}) UefaNativeWorldImage.ValidateProjection(value);
        else if (value.Runs.NativeCheckpoint is {Schema:2}) UefaNativeFullImage.ValidateProjection(value);
        else if (value.Runs.NativeCheckpoint is not null) UefaNativeRuntimeImage.ValidateProjection(value);
    }
    private static void ValidateWorld(UefaWorldKey world)
    {
        Need(world, "world"); Year(world.CreatedYear);
        if (world.Token >= 10000000 || world.CreatedDay >= (DateTime.IsLeapYear(world.CreatedYear) ? 366 : 365)
            || world.DatabaseSha256 is null || world.DatabaseSha256.Length != 64 || world.DatabaseSha256.Any(c => !Uri.IsHexDigit(c)))
            throw Invalid("Invalid native world binding");
        DistinctUids(world.CompetitionUids);
        if (world.CompetitionUids.Length == 0 || !world.CompetitionUids.SequenceEqual(world.CompetitionUids.Order())) throw Invalid("Non-canonical competition binding");
    }
    private static void Cup(int uid, int season, HashSet<int> known)
    { Uid(uid); Year(season); if (!known.Contains(uid)) throw Invalid("Unknown competition binding"); }
    private static void Key(UefaStageKey key)
    { Need(key, "stage key"); Uid(key.CompetitionUid); Year(key.Season); if (key.Stage is < 0 or > 255) throw Invalid("Invalid stage index"); }
    private static void Match(UefaMatchKey key)
    { Need(key, "fixture key"); Key(key.Stage); Nonnegative(key.Round, key.Slot); if (key.Leg is < 1 or > 2) throw Invalid("Invalid fixture leg"); }
    private static void Year(int year) { if (year is < 1900 or > 2200) throw Invalid("Invalid engine-calendar season/date"); }
    private static void Uid(int uid) { if (uid < 0) throw Invalid("Negative UID"); }
    private static void Nonnegative(params int[] values) { if (values.Any(v => v < 0)) throw Invalid("Negative UEFA counter/index"); }
    private static T Need<T>(T? value, string name) where T : class => value ?? throw Invalid("Missing " + name);
    private static T[] Rows<T>(T[]? rows)
    { if (rows is null || rows.Length > MaximumRows || rows.Any(row => row is null)) throw Invalid("Missing, null or excessive rows"); return rows; }
    private static void DistinctUids(int[]? values)
    { var rows = Rows(values); if (rows.Any(v => v < 0) || rows.Distinct().Count() != rows.Length) throw Invalid("Negative or duplicate UID/index"); }
    private static void Defined<T>(T value) where T : struct, Enum { if (!Enum.IsDefined(value)) throw Invalid("Unsupported domain enum"); }
    private static InvalidDataException Invalid(string message) => new(message);
}

// Own immutable copies of section bytes. Disk encoding/compression is deferred
// until a save actually requests it; callers always receive detached sections.
internal sealed class UefaFrozenSnapshot
{
    private UefaStateSnapshot? owned;
    private UefaDomainCodec.ValidatedSnapshot? validated;
    private readonly object encodingGate = new();
    private byte[]? encoded;
    private readonly int season;
    private readonly Guid revision;
    internal UefaFrozenSnapshot(UefaStateSnapshot source)
    {
        UefaStateEnvelope.ValidateSnapshot(source);
        owned = Copy(source);
        season=source.Season;revision=source.RevisionId;
    }
    private static UefaStateSnapshot Copy(UefaStateSnapshot source) => source with {
        Sections = source.Sections.ToDictionary(p => p.Key, p => p.Value.ToArray())
    };
    internal int Season => season;
    internal Guid Revision => revision;
    internal UefaStateSnapshot Read()
    {lock(encodingGate)return validated is null?Copy(owned!):validated.ReadSnapshot();}
    internal UefaDomainState Decode(UefaWorldKey world)
    {
        lock(encodingGate){
            if(validated is not null)return validated.Read(world);
            var certificate=UefaDomainCodec.ValidatedSnapshot.Create(owned!,world,out var state);
            // Failed validation leaves the original owned bytes and no certificate.
            validated=certificate;owned=null;return state;
        }
    }
    internal byte[] CopyEncoded()
    {
        lock (encodingGate) { encoded ??= validated is null?UefaStateEnvelope.Encode(owned!):validated.Encode(); return encoded.ToArray(); }
    }
}
