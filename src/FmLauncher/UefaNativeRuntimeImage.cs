using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Security.Cryptography;

namespace FmLauncher;

internal sealed record UefaNativeCardEvent(int A, int B, int[] Cards);
internal sealed record UefaNativeCup(int Uid, int Games, int[] Slots, int[][] Seeds, int PairBits,
    uint Stages, int[] Bracket, int[] Winners, int CompletedWinners, int[] Points,
    int[] Played, UefaNativeCardEvent[] Events);

// ABI1 is the explicit x86 pointer-free transport in Fm08UefaRuntime.h.
// This decoder never reads another process or installs a hook. The native
// restore API independently validates the image before modifying its state.
internal sealed class UefaNativeRuntimeImage
{
    internal const int ByteLength = 33324;
    private static readonly int[] Uids = { 1301394, 1301396, 99000001 };
    private static readonly int[] RoundStarts = { 0, 8, 16, 20, 22 };
    private static readonly int[] RoundSizes = { 8, 8, 4, 2, 1 };
    internal byte[] Bytes { get; }
    internal uint Epoch { get; }
    internal ulong Watermark { get; }
    internal UefaNativeCup[] Cups { get; }
    internal string LogicalSha256
    {
        get
        {
            // Diagnostics and process/load epoch are not a new game-state
            // revision. Include stage masks/watermark and all owned cup data.
            byte[] logical = Bytes.AsSpan(84).ToArray();
            return Convert.ToHexString(SHA256.HashData(Bytes.AsSpan(52, 16).ToArray().Concat(logical).ToArray()));
        }
    }

    private UefaNativeRuntimeImage(byte[] bytes, uint epoch, ulong watermark, UefaNativeCup[] cups)
    { Bytes = bytes; Epoch = epoch; Watermark = watermark; Cups = cups; }
    private static void Need([DoesNotReturnIf(false)] bool condition, string message)
    { if (!condition) throw new InvalidDataException("UEFA native checkpoint: " + message); }

    internal static UefaNativeRuntimeImage Read(byte[] input)
    {
        Need(input is not null && input.Length == ByteLength, "wrong transport length");
        byte[] bytes = input.ToArray();
        int position = 0;
        int[] Read(int count)
        {
            var values = new int[count];
            for (int i = 0; i < count; i++, position += 4)
                values[i] = BinaryPrimitives.ReadInt32LittleEndian(bytes.AsSpan(position, 4));
            return values;
        }
        var header = Read(2); Need(header[0] == 1 && header[1] == ByteLength, "unsupported ABI");
        var status = Read(19);
        Need(status[0] == 1 && status[2] > 0 && status[17] == 2 && status[18] != 0, "inactive native world");
        var slots = new int[3][]; var seeds = new int[3][][];
        for (int c = 0; c < 3; c++) slots[c] = Read(36);
        Need(slots.SelectMany(x => x).All(x => x > 0)
            && slots.SelectMany(x => x).Distinct().Count() == 108, "duplicate or invalid field UID");
        for (int c = 0; c < 3; c++) { seeds[c] = new int[36][]; for (int t = 0; t < 36; t++) seeds[c][t] = Read(19); }
        int[] decisions = Read(3);
        var brackets = new int[3][]; var winners = new int[3][]; var completed = new int[3];
        for (int c = 0; c < 3; c++) { brackets[c] = Read(223); winners[c] = Read(23); completed[c] = Read(1)[0]; }
        var cups = new UefaNativeCup[3]; ulong events = 0;
        for (int c = 0; c < 3; c++)
        {
            int games = c == 2 ? 6 : 8;
            int[] counts = Read(2), points = Read(36), played = Read(36);
            Need(counts[0] >= 0 && counts[0] <= 36 * games / 2 && counts[1] == 0, "invalid or poisoned card ledger");
            var matches = new UefaNativeCardEvent[counts[0]];
            for (int i = 0; i < 144; i++)
            {
                var fixture = Read(12);
                if (i < counts[0]) matches[i] = new(fixture[0], fixture[1], fixture.Skip(2).ToArray());
                else Need(fixture.All(x => x == 0), "unexpected unused ledger data");
            }
            uint mask = unchecked((uint)status[11 + c]);
            Need(mask <= 63 && (mask == 0 || (mask & (mask + 1)) == 0), "non-prefix stage mask");
            Need(decisions[c] is >= 0 and <= 4095, "bad bracket decisions");
            cups[c] = new(Uids[c], games, slots[c], seeds[c], decisions[c], mask,
                brackets[c], winners[c], completed[c], points, played, matches);
            ValidateCup(cups[c]);
            events += (ulong)matches.Length + (ulong)Enumerable.Range(0, 6).Count(i => (mask & (1u << i)) != 0);
        }
        Need(position == ByteLength && events == unchecked((uint)status[14]), "event watermark mismatch");
        return new(bytes, unchecked((uint)status[18]), events, cups);
    }

    private static void ValidateCup(UefaNativeCup c)
    {
        Need(c.Seeds.Select(s => s[0]).ToHashSet().SetEquals(c.Slots)
            && c.Seeds.Select(s => s[10]).Order().SequenceEqual(Enumerable.Range(1, 36)), "seed identity/order mismatch");
        var seed = c.Seeds.ToDictionary(s => s[0]);
        foreach (var row in c.Seeds)
        {
            Need(row.Skip(1).Take(7).All(x => x == 0) && row[8] == -1 && row[9] >= 0, "mutable or missing seed input");
            int[] opponents = row.Skip(11).Take(c.Games).ToArray();
            Need(opponents.Distinct().Count() == c.Games && opponents.All(t => t != row[0] && seed.ContainsKey(t))
                && row.Skip(11 + c.Games).All(x => x == 0), "invalid opponent list");
            foreach (int other in opponents) Need(seed[other].Skip(11).Take(c.Games).Contains(row[0]), "nonreciprocal opponent graph");
        }
        var index = c.Slots.Select((uid, i) => (uid, i)).ToDictionary(x => x.uid, x => x.i);
        var pairs = new HashSet<(int, int)>(); var points = new int[36]; var played = new int[36];
        foreach (var e in c.Events)
        {
            Need(e.A < e.B && index.ContainsKey(e.A) && index.ContainsKey(e.B)
                && seed[e.A].Skip(11).Take(c.Games).Contains(e.B) && pairs.Add((e.A, e.B)), "foreign or duplicate card fixture");
            for (int side = 0; side < 2; side++)
            {
                int yellow = e.Cards[side], direct = e.Cards[2 + side], second = e.Cards[4 + side];
                int penalty = e.Cards[6 + side], players = e.Cards[8 + side];
                Need(players is >= 1 and <= 23 && yellow >= 0 && yellow <= players * 2
                    && direct >= 0 && direct <= players && second >= 0 && second <= players - direct
                    && penalty >= yellow + 3 * (direct + second) - 2 * second
                    && penalty <= yellow + 3 * (direct + second), "invalid disciplinary event");
                int t = index[side == 0 ? e.A : e.B]; points[t] += penalty; played[t]++;
            }
        }
        Need(points.SequenceEqual(c.Points) && played.SequenceEqual(c.Played)
            && played.All(x => x <= c.Games) && (c.Stages == 0 || played.All(x => x == c.Games)), "incomplete or inconsistent discipline coverage");
        if (c.Stages == 0)
        { Need(c.Bracket.All(x => x == 0) && c.Winners.All(x => x == 0) && c.CompletedWinners == 0, "unpublished bracket"); return; }
        int level = Enumerable.Range(0, 6).Last(i => (c.Stages & (1u << i)) != 0);
        int[] totals = { 0, 8, 16, 20, 22, 23 };
        Need(c.CompletedWinners == totals[level] && c.Winners.Skip(c.CompletedWinners).All(x => x == 0), "winner prefix mismatch");
        int[] ranked = c.Bracket.Skip(2).Take(36).ToArray();
        Need(ranked.ToHashSet().SetEquals(c.Slots) && ranked.Distinct().Count() == 36
            && c.Bracket.SequenceEqual(BuildBracket(c.Uid, ranked, c.PairBits)), "invalid frozen bracket");
        for (int tie = 0; tie < c.CompletedWinners; tie++)
        { var sides = Sides(c, tie); Need(c.Winners[tie] == sides.Home || c.Winners[tie] == sides.Away, "foreign winner"); }
    }

    private static int[] BuildBracket(int uid, int[] ranked, int bits)
    {
        var result = new int[223]; result[0] = 1; result[1] = uid;
        ranked.CopyTo(result, 2); result[38] = bits;
        int Rank(int first, int side) => first + (((bits >> ((first - 1) / 2)) & 1) ^ side);
        void Tie(int at, int round, int slot, int legs, int hk, int hv, int ak, int av, int seed)
        { new[] { round, slot, legs, hk, hv, ak, av, seed }.CopyTo(result, 39 + at * 8); }
        int[] seeded = { 11, 13, 9, 15 }, unseeded = { 21, 19, 23, 17 }, byes = { 5, 3, 7, 1 };
        for (int side = 0; side < 2; side++)
        {
            for (int k = 0; k < 4; k++)
            {
                int at = side * 4 + k, bye = Rank(byes[k], side);
                Tie(at, 0, at, 2, 1, ranked[Rank(unseeded[k], side) - 1], 1, ranked[Rank(seeded[k], side) - 1], 0);
                Tie(8 + at, 1, at, 2, 2, at, 1, ranked[bye - 1], bye);
            }
            for (int k = 0; k < 3; k++)
            {
                int left = k < 2 ? 8 + side * 4 + k * 2 : 16 + side * 2;
                int right = left + 1, at = k < 2 ? 16 + side * 2 + k : 20 + side;
                int high = result[39 + left * 8 + 7] < result[39 + right * 8 + 7] ? left : right;
                Tie(at, k < 2 ? 2 : 3, k < 2 ? side * 2 + k : side, 2, 2, high == left ? right : left,
                    2, high, result[39 + high * 8 + 7]);
            }
        }
        Tie(22, 4, 0, 1, 2, 20, 2, 21, 0); return result;
    }

    internal static (int Home, int Away) Sides(UefaNativeCup c, int tie)
    {
        int at = 39 + tie * 8;
        int Resolve(int kind, int value) => kind == 1 ? value : value < c.CompletedWinners ? c.Winners[value] : 0;
        return (Resolve(c.Bracket[at + 3], c.Bracket[at + 4]), Resolve(c.Bracket[at + 5], c.Bracket[at + 6]));
    }

    internal UefaNativeCheckpoint Checkpoint(int season) => new(1, season, Epoch, Watermark,
        Convert.ToHexString(SHA256.HashData(Bytes)).ToLowerInvariant(), Bytes.ToArray());

    internal static UefaNativeRuntimeImage FromCheckpoint(UefaNativeCheckpoint saved)
    {
        Need(saved.Schema == 1 && saved.Season is >= 1900 and <= 2200 && saved.Image is not null
            && saved.Sha256 is not null && saved.Sha256.Equals(Convert.ToHexString(SHA256.HashData(saved.Image)),
                StringComparison.OrdinalIgnoreCase), "checkpoint digest/schema mismatch");
        var image = Read(saved.Image);
        if (saved.NativeSaveDate is uint date) {
            int year = (int)(date >> 16), day = (int)(date & 0xFFFF);
            Need(year is >= 1900 and <= 2200 && day < (DateTime.IsLeapYear(year) ? 366 : 365), "invalid native save date");
        }
        Need(image.Epoch == saved.SourceEpoch && image.Watermark == saved.EventWatermark, "checkpoint epoch/watermark mismatch");
        return image;
    }

    // Re-projecting the same immutable native image is idempotent. Fixtures'
    // actual scores are preserved; completion alone never invents a result.
    internal UefaDomainState Project(UefaDomainState state, int season, uint? nativeSaveDate = null)
    {
        Need(state.Runs.World.CompetitionUids.SequenceEqual(Uids.Order()), "wrong three-cup world");
        var stages = state.Runs.Stages.ToDictionary(s => s.Key);
        bool Covered(UefaStageKey key) => key.Season == season && key.Stage == 0 && Uids.Contains(key.CompetitionUid);
        var totals = state.Discipline.Totals.Where(t => !Covered(t.Stage)).ToList();
        var applied = state.Discipline.AppliedFixtures.Where(k => !Covered(k.Stage)).ToHashSet();
        var fixtures = state.Draws.Fixtures.Select(f => Covered(f.Key.Stage) ? f with { NativeCompleted = false } : f).ToDictionary(f => f.Key);
        var bindings = state.Draws.Bindings.Where(b => b.Target.Season != season || !Uids.Contains(b.Target.CompetitionUid)).ToList();
        foreach (var c in Cups)
        {
            var phase = new UefaStageKey(c.Uid, season, 0);
            var pairs = state.Draws.PairTables.SingleOrDefault(p => p.Stage == phase);
            Need(pairs is not null && pairs.Matchdays == c.Games && pairs.SlotTeamUids.SequenceEqual(c.Slots), "missing frozen pair table");
            var frozenCoefficients = state.Seeding.Tables.Where(t => t.Purpose == UefaRankingPurpose.Draw
                && t.Entity == UefaRankingEntity.Club && t.CalculationSeason == season).SelectMany(t => t.Rows).ToArray();
            foreach (var row in c.Seeds)
                Need(frozenCoefficients.Count(r => r.EntityUid == row[0] && r.CoefficientMilli == row[9]) == 1,
                    "native coefficient does not match frozen seeding");
            for (int t = 0; t < 36; t++)
            {
                int[] opponents = Enumerable.Range(0, c.Games).Select(day => c.Slots[Math.Abs(pairs!.Opponents[day * 36 + t]) - 1]).ToArray();
                Need(c.Seeds.Single(r => r[0] == c.Slots[t]).Skip(11).Take(c.Games).ToHashSet().SetEquals(opponents), "draw/seed opponent mismatch");
                int yellow = 0, second = 0, direct = 0;
                foreach (var e in c.Events)
                { int side = e.A == c.Slots[t] ? 0 : e.B == c.Slots[t] ? 1 : -1; if (side < 0) continue;
                    yellow += e.Cards[side]; second += e.Cards[4 + side]; direct += e.Cards[2 + side]; }
                totals.Add(new(phase, c.Slots[t], yellow, second, direct) { PenaltyPoints = c.Points[t],
                    Extra = state.Discipline.Totals.SingleOrDefault(v => v.Stage == phase && v.TeamUid == c.Slots[t])?.Extra });
            }
            var phaseProgress = (c.Stages & 1) != 0 ? UefaStageProgress.Completed
                : c.Events.Length > 0 ? UefaStageProgress.Playing : UefaStageProgress.Built;
            stages[phase] = stages.TryGetValue(phase, out var oldPhase)
                ? oldPhase with { Kind = UefaStageKind.LeaguePhase, Progress = phaseProgress, EntrantUids = c.Slots.ToArray() }
                : new(phase, UefaStageKind.LeaguePhase, phaseProgress, c.Slots.ToArray(), Array.Empty<int>());
            foreach (var e in c.Events)
            {
                var match = fixtures.Values.Where(f => f.Key.Stage == phase && Math.Min(f.HomeUid, f.AwayUid) == e.A
                    && Math.Max(f.HomeUid, f.AwayUid) == e.B).ToArray();
                Need(match.Length == 1, "card event lacks a unique known fixture");
                fixtures[match[0].Key] = match[0] with { NativeCompleted = true }; applied.Add(match[0].Key);
            }
            for (int round = 0; round < 5; round++)
            {
                var key = new UefaStageKey(c.Uid, season, round + 1); var entrants = new List<int>();
                if (c.Stages != 0) for (int i = 0; i < RoundSizes[round]; i++)
                {
                    int tie = RoundStarts[round] + i, at = 39 + tie * 8;
                    var resolved = Sides(c, tie);
                    if (resolved.Home != 0) entrants.Add(resolved.Home); if (resolved.Away != 0) entrants.Add(resolved.Away);
                    for (int side = 0; side < 2; side++)
                    {
                        int kind = c.Bracket[at + 3 + side * 2], value = c.Bracket[at + 4 + side * 2];
                        int sourceStage = kind == 1 ? 0 : c.Bracket[39 + value * 8] + 1;
                        int sourceTie = kind == 1 ? Array.IndexOf(c.Bracket, value, 2, 36) - 2 : c.Bracket[39 + value * 8 + 1];
                        int team = side == 0 ? resolved.Home : resolved.Away;
                        bindings.Add(new(key, 0, i * 2 + side, new(c.Uid, season, sourceStage), 0, sourceTie, false,
                            team == 0 ? null : team) { Extra = state.Draws.Bindings.SingleOrDefault(b => b.Target == key
                                && b.TargetRound == 0 && b.TargetSeat == i * 2 + side)?.Extra });
                    }
                }
                var progress = (c.Stages & (1u << (round + 1))) != 0 ? UefaStageProgress.Completed
                    : entrants.Count == RoundSizes[round] * 2 ? UefaStageProgress.Built : UefaStageProgress.Unbuilt;
                stages[key] = stages.TryGetValue(key, out var oldStage)
                    ? oldStage with { Kind = UefaStageKind.Knockout, Progress = progress, EntrantUids = entrants.Distinct().ToArray() }
                    : new(key, UefaStageKind.Knockout, progress, entrants.Distinct().ToArray(), Array.Empty<int>());
            }
        }
        return state with {
            Runs = state.Runs with { Stages = stages.Values.OrderBy(s => s.Key.CompetitionUid).ThenBy(s => s.Key.Season).ThenBy(s => s.Key.Stage).ToArray(),
                NativeCheckpoint = state.Runs.NativeCheckpoint is { } old && old.Season == season
                    && FromCheckpoint(old).LogicalSha256 == LogicalSha256
                    ? old with { NativeSaveDate = nativeSaveDate ?? old.NativeSaveDate }
                    : Checkpoint(season) with { Extra = state.Runs.NativeCheckpoint?.Extra,
                        NativeSaveDate = nativeSaveDate ?? state.Runs.NativeCheckpoint?.NativeSaveDate } },
            Draws = state.Draws with { Fixtures = fixtures.Values.OrderBy(f => f.Key.Stage.CompetitionUid).ThenBy(f => f.Key.Stage.Season).ThenBy(f => f.Key.Stage.Stage).ThenBy(f => f.Key.Round).ThenBy(f => f.Key.Slot).ThenBy(f => f.Key.Leg).ToArray(), Bindings = bindings.ToArray() },
            Discipline = state.Discipline with { Totals = totals.ToArray(), AppliedFixtures = applied.OrderBy(k => k.Stage.CompetitionUid).ThenBy(k => k.Stage.Season).ThenBy(k => k.Stage.Stage).ThenBy(k => k.Round).ThenBy(k => k.Slot).ThenBy(k => k.Leg).ToArray() }
        };
    }

    internal static void ValidateProjection(UefaDomainState state)
    {
        var saved = state.Runs.NativeCheckpoint!; var image = FromCheckpoint(saved);
        var projected = image.Project(state, saved.Season, saved.NativeSaveDate);
        // The managed and native views must describe the same stage/fixture/card
        // state. Re-encoding here would recurse into the domain validator.
        foreach (var stage in projected.Runs.Stages)
        {
            var actual = state.Runs.Stages.SingleOrDefault(s => s.Key == stage.Key);
            Need(actual is not null && actual.Kind == stage.Kind && actual.Progress == stage.Progress
                && actual.EntrantUids.SequenceEqual(stage.EntrantUids), "managed stage differs from native state");
        }
        foreach (var total in projected.Discipline.Totals)
        {
            var actual = state.Discipline.Totals.SingleOrDefault(t => t.Stage == total.Stage && t.TeamUid == total.TeamUid);
            Need(actual is not null && actual.Yellow == total.Yellow && actual.SecondYellow == total.SecondYellow
                && actual.DirectRed == total.DirectRed && actual.PenaltyPoints == total.PenaltyPoints, "managed cards differ from native state");
        }
        Need(state.Discipline.AppliedFixtures.ToHashSet().SetEquals(projected.Discipline.AppliedFixtures), "native fixture deduplication mismatch");
        foreach (var f in projected.Draws.Fixtures)
            Need(state.Draws.Fixtures.Single(a => a.Key == f.Key).NativeCompleted == f.NativeCompleted, "native fixture completion mismatch");
        Need(state.Draws.Bindings.Select(b => b with { Extra = null }).ToHashSet().SetEquals(
            projected.Draws.Bindings.Select(b => b with { Extra = null })), "managed qualification bindings differ from frozen bracket");
    }
}
