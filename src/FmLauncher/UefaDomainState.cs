using System;
using System.Collections.Generic;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace FmLauncher;

// Schema-owned state, independent of FM07/FM08 allocation/vtable layouts.
// UIDs are game identities. Stage/match coordinates are mod-owned identities,
// never process pointers. Dates use the engine calendar without a year shift.
internal abstract record UefaExtensibleState
{
    [JsonExtensionData] public Dictionary<string, JsonElement>? Extra { get; init; }
}

[JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
internal sealed record UefaStageKey(int CompetitionUid, int Season, int Stage);
// Round is a matchday in league phases, a round index in knockout stages.
// Slot and Leg remain stable when Date changes after a postponement.
[JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
internal sealed record UefaMatchKey(UefaStageKey Stage, int Round, int Slot, int Leg);
internal enum UefaStageKind { League, Group, LeaguePhase, Knockout }
internal enum UefaStageProgress { Unbuilt, Built, Playing, Completed }
internal enum UefaRankingPurpose { Access, Draw, Eps, CompletedDomesticTable }
internal enum UefaRankingEntity { Nation, Club }
internal enum UefaLedgerKind { MatchCoefficient, StageBonus, SeasonCoefficientStore, Payment }

// Native token alone is not globally unique. Restore also requires the exact
// native-byte companion binding, mod career GUID and this verified world key.
internal sealed record UefaWorldKey(uint Token, ushort CreatedDay, ushort CreatedYear,
    byte Marker, string DatabaseSha256, int[] CompetitionUids) : UefaExtensibleState;
internal sealed record UefaStageState(UefaStageKey Key, UefaStageKind Kind,
    UefaStageProgress Progress, int[] EntrantUids, int[] CompletedChainOperations) : UefaExtensibleState;
internal sealed record UefaRunBook(UefaWorldKey World, UefaStageState[] Stages) : UefaExtensibleState
{
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaNativeCheckpoint? NativeCheckpoint { get; init; }
}
// Versioned pointer-free transport: schemas1..3 embed the image in the run book;
// schema4 keeps metadata there and exact native bytes in required section6.
// World/save/rules identities remain the envelope/session controller's job.
internal sealed record UefaNativeCheckpoint(int Schema, int Season, uint SourceEpoch,
    ulong EventWatermark, string Sha256, byte[] Image) : UefaExtensibleState
{
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public uint? NativeSaveDate { get; init; }
}

// Opponent[d*n+t] is +/- (opponent slot+1), positive when t is at home.
// The frozen slot->club map is persisted with the matrix, not regenerated.
internal sealed record UefaPairTable(UefaStageKey Stage, int[] SlotTeamUids,
    int Matchdays, int[] Opponents) : UefaExtensibleState;
internal sealed record UefaScore(int Home, int Away) : UefaExtensibleState;
internal sealed record UefaFixtureState(UefaMatchKey Key, int HomeUid, int AwayUid,
    DateOnly Date, UefaScore? Result) : UefaExtensibleState
{
    // A verified final-match callback can prove completion before a score
    // reader is bound. Never fabricate a score just to persist card events.
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingDefault)]
    public bool NativeCompleted { get; init; }
}
internal sealed record UefaQualifierBinding(UefaStageKey Target, int TargetRound, int TargetSeat,
    UefaStageKey Source, int SourceRound, int SourceTie, bool TakeLoser,
    int? ResolvedTeamUid) : UefaExtensibleState;
internal sealed record UefaExtraDraw(UefaStageKey Source, int Round, int[] PickedTies) : UefaExtensibleState;
internal sealed record UefaDrawBook(UefaPairTable[] PairTables, UefaFixtureState[] Fixtures,
    UefaQualifierBinding[] Bindings, UefaExtraDraw[] ExtraDraws) : UefaExtensibleState;

// These are separate event counts; the ranking policy applies their weighting.
// No assumption that the FM07 raw card sum is the official UEFA penalty score.
internal sealed record UefaCardTotal(UefaStageKey Stage, int TeamUid,
    int Yellow, int SecondYellow, int DirectRed) : UefaExtensibleState
{
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public int? PenaltyPoints { get; init; }
}
internal sealed record UefaDisciplineBook(UefaCardTotal[] Totals,
    UefaMatchKey[] AppliedFixtures) : UefaExtensibleState;

internal sealed record UefaRankingRow(int Rank, int EntityUid, long CoefficientMilli) : UefaExtensibleState;
internal sealed record UefaFrozenTable(Guid Id, UefaRankingPurpose Purpose, UefaRankingEntity Entity,
    int CalculationSeason, int FromSeason, int ToSeason, UefaRankingRow[] Rows) : UefaExtensibleState;
internal sealed record UefaHeldSize(UefaStageKey Stage, int Round, int Teams, int NewEntries,
    int Transfers, bool Released) : UefaExtensibleState;
internal sealed record UefaSeatedEntrant(int CompetitionUid, int Season, int Seed, int TeamUid) : UefaExtensibleState;
internal sealed record UefaTitleholder(int CompetitionUid, int Season, int TeamUid) : UefaExtensibleState;
// A clearly labelled project fallback, never a claimed native final table.
// Draws are retained so a save/load or second allocation cannot reroll a nation.
internal sealed record UefaDomesticFallbackRow(int TeamUid,int Reputation,int FactorPercent) : UefaExtensibleState;
internal sealed record UefaDomesticFallbackTable(int NationUid,int Season,int LeagueUid,
    UefaDomesticFallbackRow[] Rows) : UefaExtensibleState
{
    // Explicit country-only selection when no usable domestic division exists.
    // LeagueUid0 is not a fabricated COMP. Omitted/false preserves old files.
    [System.Text.Json.Serialization.JsonIgnore(Condition=System.Text.Json.Serialization.JsonIgnoreCondition.WhenWritingDefault)]
    public bool CountryPool {get;init;}
}
internal sealed record UefaAnnualClubScore(int TeamUid,long CoefficientTenths) : UefaExtensibleState;
// A missing block read as mu_score0 during allocation may subsequently be
// created by pinned native C600B0(club,1,0) before the selected cohort's draw.
// This receipt preserves that ordering; it never reprices/reselects the seats.
internal sealed record UefaNativeCoefficientInitialization(string SourceSnapshotSha256,int ConstructorNationUid);
// An already-qualified club skips one early round because actual association
// units were absent. This is not a new entrant or a historical match result.
internal sealed record UefaAnnualBye(UefaQualifyingCup Cup,int TeamUid,int NationUid,int FromSeed,int ToSeed,
    long CoefficientMilli,long[] RecentSeasonMilli,int MissingAssociationUnits);
// RecentSeasonMilli is latest first, up to the eight entries used by OpenFM
// D.8. An empty array explicitly means no retained native season entries.
internal sealed record UefaQualifyingClubMetadata(int TeamUid,int NationUid,long CoefficientMilli,
    long[] RecentSeasonMilli) : UefaExtensibleState
{
    // Optional exact source float at the native coefficient block+0. Keep it
    // distinct from block+14's scaled/truncated integer and mu_score tenths.
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public float? NativeCoefficientPoints {get;init;}
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaNativeCoefficientInitialization? Initialization {get;init;}
}
// Prepared annual access state is independent of the native current-season
// image: May can prepare the next season while this year's finals still belong
// to the old native phase book. No process pointers or invented result dates.
internal sealed record UefaAnnualAccessPlan(int Schema,int Season,bool IncludeEps,
    UefaAssociationAccessInput[] Ranking,UefaDomesticSeasonInput[] Domestic,
    UefaRebalanceHolder[] Holders,UefaQualifyingShape Shape,UefaSeatedEntrant[] Entrants,
    UefaAnnualClubScore[] Scores,UefaAccessMove[] Moves) : UefaExtensibleState
{
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaQualifyingClubMetadata[]? DrawClubs {get;init;}
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaAnnualBye[]? Byes {get;init;}
}
// Explicit semantic-to-native-stage bindings plus frozen draws/native results.
// A binding is a planned identity, not evidence that FM built that stage.
internal sealed record UefaQualifyingRoundState(UefaQualifyingKey Key,int NativeStage,
    int[]? Pairs,UefaQualifyingTieOutcome[]? Results) : UefaExtensibleState
{
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingDefault)]
    public bool AssociationException {get;init;}
}
internal sealed record UefaQualifyingSeasonState(int Schema,int Season,
    UefaQualifyingRoundState[] Rounds,int[]? ClQ1ExtraDraw) : UefaExtensibleState
{
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaQualifyingKey? FailedDraw {get;init;}
}
internal sealed record UefaSeedingBook(UefaFrozenTable[] Tables, UefaHeldSize[] HeldSizes,
    UefaSeatedEntrant[] Seated, UefaTitleholder[] Titleholders) : UefaExtensibleState
{
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaDomesticFallbackTable[]? DomesticFallbacks { get; init; }
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaAnnualAccessPlan[]? AnnualAccessPlans { get; init; }
    [JsonIgnore(Condition = JsonIgnoreCondition.WhenWritingNull)]
    public UefaQualifyingSeasonState[]? QualifyingSeasons { get; init; }
}

internal sealed record UefaClubPoints(int Season, int TeamUid, int NationUid,
    long MatchMilli, long BonusMilli, int Matches) : UefaExtensibleState;
internal sealed record UefaNationPoints(int Season, int NationUid,
    long PointsMilli, int EntrantDenominator) : UefaExtensibleState;
// A semantic key prevents processing the same match/bonus/payment twice.
// RuleCode identifies a versioned ruleset entry, not a display translation.
[JsonUnmappedMemberHandling(JsonUnmappedMemberHandling.Disallow)]
internal sealed record UefaLedgerKey(UefaLedgerKind Kind, UefaStageKey Stage,
    UefaMatchKey? Match, int TeamUid, string RuleCode);
internal sealed record UefaLedgerEntry(UefaLedgerKey Key, long CoefficientMilli,
    long MoneyMinor, string Currency) : UefaExtensibleState;
internal sealed record UefaAccountingBook(UefaClubPoints[] Clubs, UefaNationPoints[] Nations,
    UefaLedgerEntry[] AppliedEvents) : UefaExtensibleState;

internal sealed record UefaDomainState(UefaRunBook Runs, UefaDrawBook Draws,
    UefaDisciplineBook Discipline, UefaSeedingBook Seeding, UefaAccountingBook Accounting)
{
    internal IReadOnlyDictionary<int, byte[]> UnknownSections { get; init; } = new Dictionary<int, byte[]>();
}
