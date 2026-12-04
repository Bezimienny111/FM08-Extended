using System.ComponentModel;
using System.Diagnostics;
using System.Buffers.Binary;

namespace FmLauncher;

public sealed class GameLauncher : IDisposable
{
    private Process? process;
    private Mutex? launchLock;
    private GameDisplayController? display;
    private uint paState;
    private uint panelState;
    private RuleDisplayInstallation? ruleDisplayInstallation;
    private long nextRuleAudit;
    private TeamTalkUiController? teamTalk;
    private string teamTalkStatus="";
    private UefaPrivateProgram.OwnedSession? modernSession;
    private Thread? modernMonitor;
    private Exception? modernMonitorFailure;
    private bool modernFailureReported, standardFeaturesFaulted;
    internal bool MustKeepControllerAlive => modernSession is not null
        && (process is not null && !process.HasExited || modernMonitor?.IsAlive == true);
    internal AppliedRuleSnapshot? AppliedRules { get; private set; }
    internal bool RuleDisplayReady { get; private set; }
    public bool IsRunning => process is not null && !process.HasExited || MustKeepControllerAlive;
    public bool IsDisplayReady => display is null || display.Ready;
    internal IntPtr GameWindow => display?.Window ?? IntPtr.Zero;
    internal int GameProcessId => process?.Id ?? 0;
    internal DisplayMode? ViewerDisplayMode => display is { Ready: true } ? display.Mode : null;
    internal Resolution? RenderResolution => display?.RenderResolution;
    internal PaStatistics? PaStatistics { get; private set; }
    internal PanelStatistics? PanelStatistics { get; private set; }
    internal GamePaJournal PaJournal { get; } = new();
    internal LaunchJournal LaunchJournal { get; } = new();
    internal LeagueDiagnostics LeagueDiagnostics { get; } = new();
    internal LeagueChanges LeagueChanges { get; } = new();

    public void Launch(string path) => Launch(path, null);

    public void Launch(LauncherConfiguration config, Localizer? localizer = null)
        => LaunchConfigured(config, localizer, null, null);

    // Explicit internal delivery path until the complete GUI package is ready.
    // Catalog validation precedes any child; all ordinary patches and UEFA
    // consumers share this launcher's ONE newly created suspended helper.
    internal void LaunchPreparedUefa(LauncherConfiguration config, string deployment,
        string catalog, string catalogHash, string databaseRoot, string rulesHash, Localizer? localizer = null)
    {
        if (!config.ModernUefaEnabled) throw new LauncherException("ModernUefaBackendUnavailable");
        var selection = GameDatabaseCatalog.Read(catalog, catalogHash, databaseRoot, true, rulesHash);
        if (selection.XmlPaths.Count == 0) throw new LauncherException("ModernUefaNoCompatibleDatabase");
        LaunchConfigured(config, localizer, deployment, selection);
    }

    internal void LaunchPreparedClassic(LauncherConfiguration config, string catalog,
        string catalogHash, string databaseRoot, Localizer? localizer = null)
    {
        if (config.ModernUefaEnabled) throw new LauncherException("ModernUefaBackendUnavailable");
        var selection = GameDatabaseCatalog.Read(catalog, catalogHash, databaseRoot, false, null);
        LaunchConfigured(config, localizer, null, selection);
    }

    private void LaunchConfigured(LauncherConfiguration config, Localizer? localizer,
        string? modernDeployment, GameDatabaseCatalog.Selection? databaseSelection)
    {
        ConfigurationValidator.Validate(config);
        // Do not silently start classic FM when a saved whole-module request
        // cannot yet be fulfilled by this build. Storage remains compatible.
        if (config.ModernUefaEnabled != (modernDeployment is not null && databaseSelection?.Mode == "EXT"))
            throw new LauncherException("ModernUefaBackendUnavailable");
        if (config.DisplayOverride)
            ConfigurationValidator.ValidateDisplay(config, DisplayService.Detect(config.DisplayMode));
        var settings = config.DisplayOverride
            ? new DisplayLaunchSettings(config.DisplayMode, config.Resolution, DisplayService.DesktopBounds())
            {
                WorkArea = (Screen.PrimaryScreen ?? throw new LauncherException("NoDisplay")).WorkingArea
            } : null;
        var profileOptions = PlayerProfilePanelOptions.From(config);
        if (profileOptions.PositionHighlightsEnabled && !PositionHighlightModel.IntegrationReady)
            throw new LauncherException("PositionHighlightsUnavailable");
        var skinsPath = SkinGuidePage.InitialSkinDirectory(config.GamePath, config.UserDataPath);
        SkinPanelInstaller.ValidateProfileReadiness(skinsPath, profileOptions);

        var talkLanguage=config.TeamTalkReactionsEnabled?GameLanguageResolver.CreatePanelLocalizer(localizer):null;
        Localizer? panels = null;
        if (config.PanelInformationEnabled || profileOptions.HiddenAttributesEnabled || profileOptions.PositionHighlightsEnabled)
        {
            panels = GameLanguageResolver.CreatePanelLocalizer(localizer);
        }
        var requiredPanelLanguage=panels??talkLanguage;
        if(requiredPanelLanguage is not null)
            SkinPanelInstaller.ValidatePanelLanguage(skinsPath,requiredPanelLanguage);
        if(config.TeamTalkReactionsEnabled)TeamTalkSkinInstaller.Validate(config.GamePath,skinsPath);
        Launch(config.GamePath, config.MatchRulesEnabled ? config.Rules : null, settings, config.PaEnabled ? PaGrowthPolicy.Default : null, panels,
            config.LeagueDiagnosticsEnabled || config.LeagueChangesEnabled, config.AgingDelayEnabled,
            config.LeagueChangesEnabled, profileOptions, config.PanelInformationEnabled,
            config.TeamTalkReactionsEnabled,talkLanguage?.Code=="pl",modernDeployment,databaseSelection,
            config.NewgenPositionalShapingEnabled);
    }

    private void Launch(string path, IReadOnlyList<RuleSettings>? rules, DisplayLaunchSettings? settings = null,
        PaGrowthPolicy? paPolicy = null, Localizer? panels = null, bool leagueDiagnostics = false, bool agingDelay = false,
        bool leagueChanges = false, PlayerProfilePanelOptions? profileOptions = null, bool legacyPanelInformation = true,
        bool teamTalkEnabled = false,bool teamTalkPolish = false,
        string? modernDeployment = null, GameDatabaseCatalog.Selection? databaseSelection = null,
        bool newgenEnabled = false)
    {
        if (IsRunning) throw new LauncherException("AlreadyRunning");
        Release();
        var effectiveRules = EffectiveRuleResolver.Compile(rules);
        LaunchJournal.Begin(rules);
        PaStatistics = null;
        PanelStatistics = null;
        PaJournal.Reset();
        LeagueDiagnostics.Reset();
        uint talkData=0;
        if (!Path.IsPathFullyQualified(path) || !File.Exists(path)
            || !string.Equals(Path.GetExtension(path), ".exe", StringComparison.OrdinalIgnoreCase))
        {
            var error = new LauncherException("InvalidGamePath", path);
            LaunchJournal.Failed(error);
            throw error;
        }
        launchLock = new Mutex(false, @"Local\FmLauncher.GameStart");
        bool acquired;
        try { acquired = launchLock.WaitOne(0); }
        catch (AbandonedMutexException) { acquired = true; }
        if (!acquired)
        {
            launchLock.Dispose();
            launchLock = null;
            var error = new LauncherException("AlreadyRunning");
            LaunchJournal.Failed(error);
            throw error;
        }
        try
        {
            // Treat inaccessible same-name processes conservatively; never risk a second start.
            var candidates = Process.GetProcessesByName(Path.GetFileNameWithoutExtension(path));
            try
            {
                if (candidates.Any(candidate => !candidate.HasExited))
                    throw new LauncherException("AlreadyRunning");
            }
            finally { foreach (var candidate in candidates) candidate.Dispose(); }
            if (modernDeployment is not null)
            {
                if (databaseSelection is not { Mode: "EXT" } || databaseSelection.XmlPaths.Count == 0)
                    throw new LauncherException("ModernUefaBackendUnavailable");
                using var verified = MatchRulePatch.OpenVerifiedGame(path, out var imageHash);
                using var intake = newgenEnabled ? NewgenNativeModule.Open(imageHash) : null;
                SuspendedGameProcess? prepared = null;
                modernSession = UefaPrivateProgram.Start(modernDeployment, helper =>
                {
                    prepared = helper as SuspendedGameProcess
                        ?? throw new InvalidDataException("UEFA owner loaded a different ordinary-feature helper");
                    talkData = InstallStandardFeatures(prepared, verified, imageHash, rules, effectiveRules,
                        settings, paPolicy, panels, leagueDiagnostics, agingDelay, leagueChanges,
                        profileOptions, legacyPanelInformation, teamTalkEnabled, teamTalkPolish, sharedUefaLoad: true);
                }, dpiAware: settings is not null, prepareNativeEntry: owner =>
                {
                    owner.AssertOriginal(GameDatabaseFilterPatch.EnumerationCall, GameDatabaseFilterPatch.EnumerationOriginal.ToArray());
                    owner.AssertOriginal(GameDatabaseFilterPatch.PreferredCall, GameDatabaseFilterPatch.PreferredOriginal.ToArray());
                    _ = GameDatabaseFilterPatch.Install(databaseSelection.XmlPaths, owner.Read, owner.Write, owner.Allocate,
                        owner.Protect, owner.Flush, owner.Install);
                }, loadObservers: () => prepared is null ? default
                    : (prepared.LeagueLoadBeginObserver, prepared.LeagueLoadReturnObserver),
                    argumentsOverride: settings is null ? "" : GameDisplayPatch.Arguments(settings.Mode),
                    intakeModule: intake?.Name);
                process = modernSession.Process;
                var session = modernSession;
                var ownedGame = process;
                modernMonitor = new Thread(() =>
                {
                    try { session.Run(); }
                    catch (Exception error)
                    {
                        Interlocked.Exchange(ref modernMonitorFailure, error);
                        // Retain the session; the user closes a blocked game.
                        // No retry, attachment, shutdown or silent abandonment.
                        while (!ownedGame.HasExited) Thread.Sleep(100);
                    }
                }) { Name = "FM08 UEFA session monitor", IsBackground = true };
                modernMonitor.Start();
                if (talkData != 0) teamTalk = new TeamTalkUiController(process, talkData, teamTalkPolish);
            }
            else if (databaseSelection is not null || teamTalkEnabled || agingDelay || leagueDiagnostics || panels is not null || settings is not null || paPolicy is not null || newgenEnabled
                || Enum.GetValues<RuleLimit>().Any(effectiveRules.HasOverrides))
            {
                using var verified = MatchRulePatch.OpenVerifiedGame(path, out var imageHash);
                using var intake = newgenEnabled ? NewgenNativeModule.Open(imageHash) : null;
                // Panel readiness was checked without writing skins before process creation.
                var suspended = new SuspendedGameProcess(path,
                    settings is null ? null : GameDisplayPatch.Arguments(settings.Mode), dpiAware: settings is not null);
                try
                {
                    if (databaseSelection is not null) _ = suspended.ApplyDatabaseSelection(databaseSelection, verified, imageHash);
                    talkData = InstallStandardFeatures(suspended, verified, imageHash, rules, effectiveRules,
                        settings, paPolicy, panels, leagueDiagnostics, agingDelay, leagueChanges,
                        profileOptions, legacyPanelInformation, teamTalkEnabled, teamTalkPolish);
                    uint intakeState = intake is null ? 0 : suspended.ArmNewgen(intake.Name);
                    process = suspended.Resume();
                    if (intakeState != 0) suspended.CompleteNewgenStartup(process, intakeState);
                    if (talkData != 0) teamTalk = new TeamTalkUiController(process, talkData, teamTalkPolish);
                }
                catch (Exception error)
                {
                    throw new LauncherException("IntegrationError", "FM PID " + suspended.ProcessId,
                        error.Message + "; close this fresh process manually if it remains open");
                }
                finally { suspended.ReleaseHandlesOnly(); }
            }
            else
            {
                process = Process.Start(new ProcessStartInfo
                {
                    FileName = path,
                    WorkingDirectory = Path.GetDirectoryName(path)!,
                    UseShellExecute = false
                }) ?? throw new LauncherException("ProcessStartError", path);
            }
            LaunchJournal.Add("LaunchLogResumed");
        }
        catch (Exception ex) when (ex is Win32Exception or InvalidOperationException or IOException or UnauthorizedAccessException)
        {
            Release();
            LaunchJournal.Failed(ex);
            throw new LauncherException("ProcessStartError", ex.Message);
        }
        catch (LauncherException ex)
        {
            Release();
            LaunchJournal.Failed(ex);
            throw;
        }
    }

    // Shared preparation for one fresh suspended child. This method does not
    // create, resume, attach to, close or terminate a game. The owning start
    // path releases entry only after every selected module has been armed.
    private uint InstallStandardFeatures(SuspendedGameProcess suspended, FileStream verified, string imageHash,
        IReadOnlyList<RuleSettings>? rules, EffectiveRulePolicy effectiveRules,
        DisplayLaunchSettings? settings, PaGrowthPolicy? paPolicy, Localizer? panels,
        bool leagueDiagnostics, bool agingDelay, bool leagueChanges,
        PlayerProfilePanelOptions? profileOptions, bool legacyPanelInformation,
        bool teamTalkEnabled, bool teamTalkPolish, bool sharedUefaLoad = false)
    {
        uint talkData = 0;
        suspended.ApplyTransferRefreshGuard(verified);
        if (rules is not null)
        {
            AppliedRules = suspended.ApplyRuleLimits(effectiveRules, verified,
                suspended.CreateRuleSession(imageHash), LaunchJournal.Rule);
            ruleDisplayInstallation = suspended.ApplyRuleDisplay(AppliedRules, verified, imageHash);
            RuleDisplayReady = ruleDisplayInstallation is not null;
            if (Enum.GetValues<RuleLimit>().Any(effectiveRules.HasOverrides))
                LaunchJournal.Add(RuleDisplayReady ? "LaunchLogRulesDisplayVerified" : "LaunchLogRulesDisplayUnsupported");
        }
        if (agingDelay) suspended.ApplyAgingDelay(verified);
        if (settings is not null) display = new GameDisplayController(suspended.ApplyDisplay(settings, verified), settings);
        if (paPolicy is not null)
        {
            paState = suspended.ApplyPaGrowth(paPolicy, verified);
            PaStatistics = new PaStatistics(0, 0, 0);
        }
        if (panels is not null)
        {
            panelState = suspended.ApplyPanelInformation(verified, panels, profileOptions, legacyPanelInformation);
            PanelStatistics = new PanelStatistics(0, 0, 0, 0);
        }
        if(teamTalkEnabled)
        {
            talkData=suspended.ApplyTeamTalkUi(verified,teamTalkPolish);
            LaunchJournal.Add("LaunchLogTeamTalkInstalled");
        }
        if (leagueDiagnostics)
        {
            var state = suspended.ApplyLeagueDiagnostics(verified, leagueChanges, sharedUefaLoad);
            LeagueDiagnostics.Begin(state,
                (address, size) => SuspendedGameProcess.ReadMemory(
                    (process ?? throw new LauncherException("LeagueGameRequired")).SafeHandle, address, size),
                Path.Combine(AppContext.BaseDirectory, "league-diagnostics"), suspended.ProcessId);
            if (leagueChanges)
                LeagueChanges.Begin(suspended.LeagueChangesState,
                    (address, size) => SuspendedGameProcess.ReadMemory(
                        (process ?? throw new LauncherException("LeagueGameRequired")).SafeHandle, address, size),
                    (address, bytes) => SuspendedGameProcess.WriteMemory(
                        (process ?? throw new LauncherException("LeagueGameRequired")).SafeHandle, address, bytes),
                    LeagueDiagnostics, Path.Combine(AppContext.BaseDirectory, "league-changes"), suspended.ProcessId);
        }
        return talkData;
    }

    public bool CheckExited()
    {
        if (process is null) return false;
        if (process.HasExited)
        {
            if (modernMonitor?.IsAlive == true) return false;
            var startupFailed = display is not null && !display.HasInitialized;
            var exitCode = process.ExitCode;
            LaunchJournal.Add("LaunchLogExited", exitCode);
            Release();
            if (startupFailed) throw new LauncherException("DisplayStartupExited", exitCode);
            return true;
        }
        string? modernProblem = modernSession?.Problem
            ?? Volatile.Read(ref modernMonitorFailure)?.GetBaseException().Message;
        if (!modernFailureReported && modernProblem is not null)
        {
            modernFailureReported = true;
            var error = new LauncherException("IntegrationError", "UEFA monitor", modernProblem);
            LaunchJournal.Failed(error);
            throw error;
        }
        if (standardFeaturesFaulted) return false;
        UpdateAppliedRules();
        if(teamTalk is not null)
        {
            teamTalk.Update();var talk=teamTalk.Status;string signature=talk.State+"/"+talk.Rows;
            if(signature!=teamTalkStatus)
            {
                teamTalkStatus=signature;
                if(talk.State=="current")LaunchJournal.Add("LaunchLogTeamTalkCurrent",talk.Rows);
                else if(talk.State=="unavailable")LaunchJournal.Add("LaunchLogTeamTalkUnavailable",talk.Error??"");
                else LaunchJournal.Add("LaunchLogTeamTalkWaiting");
            }
        }
        LeagueDiagnostics.Update();
        LeagueChanges.Update();
        if (display is not null || paState != 0 || panelState != 0)
        {
            try
            {
                display?.Update(process);
                if (panelState != 0)
                {
                    var state = SuspendedGameProcess.ReadMemory(process.SafeHandle, panelState, GamePanelPatch.StateSize);
                    PanelStatistics = new PanelStatistics(BinaryPrimitives.ReadUInt32LittleEndian(state),
                        BinaryPrimitives.ReadUInt32LittleEndian(state.AsSpan(4)),
                        BinaryPrimitives.ReadUInt32LittleEndian(state.AsSpan(8)),
                        BinaryPrimitives.ReadUInt32LittleEndian(state.AsSpan(12)));
                }
                if (paState != 0)
                {
                    try
                    {
                        PaJournal.Update(paState,
                            (address, size) => SuspendedGameProcess.ReadMemory(process.SafeHandle, address, size),
                            (address, bytes) => SuspendedGameProcess.WriteMemory(process.SafeHandle, address, bytes));
                    }
                    catch (LauncherException ex)
                    {
                        PaJournal.Error = ex;
                    }
                    var state = SuspendedGameProcess.ReadMemory(process.SafeHandle, paState, GamePaPatch.StateSize);
                    var confirmed = SuspendedGameProcess.ReadMemory(process.SafeHandle, paState + 4, 12);
                    if (state.AsSpan(4, 12).SequenceEqual(confirmed))
                        PaStatistics = new PaStatistics(BinaryPrimitives.ReadUInt32LittleEndian(confirmed),
                            BinaryPrimitives.ReadUInt32LittleEndian(confirmed.AsSpan(4)),
                            BinaryPrimitives.ReadUInt32LittleEndian(confirmed.AsSpan(8)));
                }
            }
            catch (LauncherException) when (process.HasExited)
            {
                var startupFailed = display is not null && !display.HasInitialized;
                var exitCode = process.ExitCode;
                LaunchJournal.Add("LaunchLogExited", exitCode);
                Release();
                if (startupFailed) throw new LauncherException("DisplayStartupExited", exitCode);
                return true;
            }
            catch (LauncherException ex)
            {
                if (modernSession is not null)
                {
                    // A diagnostic/display fault cannot close FM or discard
                    // the independent UEFA persistence monitor.
                    standardFeaturesFaulted = true;
                    LaunchJournal.Failed(ex);
                    throw;
                }
                try
                {
                    if (!process.HasExited)
                    {
                        process.Kill();
                        if (!process.WaitForExit(5000)) throw new LauncherException("DisplayStopTimeout");
                    }
                }
                finally
                {
                    Release();
                    LaunchJournal.Failed(ex);
                }
                throw;
            }
        }
        return false;
    }

    private void UpdateAppliedRules()
    {
        if (AppliedRules is null || process is null || Environment.TickCount64 < nextRuleAudit) return;
        nextRuleAudit = Environment.TickCount64 + 1000;
        var before = AppliedRules;
        try
        {
            var actual = new RuleHookSession(process.Id, process.StartTime.ToUniversalTime().Ticks,
                before.Session.ImageSha256);
            AppliedRules = before.Revalidate(actual, !process.HasExited,
                (address, size) => SuspendedGameProcess.ReadMemory(process.SafeHandle, address, size));
            if (RuleDisplayReady && (!RuleDisplayInstallation.SupportsAppliedState(AppliedRules)
                || ruleDisplayInstallation is null || !ruleDisplayInstallation.MatchesFreshRead(
                    (address, size) => SuspendedGameProcess.ReadMemory(process.SafeHandle, address, size))))
            {
                RuleDisplayReady = false;
                LaunchJournal.Add("LaunchLogRulesDisplayLost");
            }
        }
        catch (Exception ex) when (ex is Win32Exception or InvalidOperationException or LauncherException)
        {
            // Diagnostic loss must not close a user's game or pretend that desired rules are applied.
            AppliedRules = before.WithSessionLost();
            if (RuleDisplayReady)
            {
                RuleDisplayReady = false;
                LaunchJournal.Add("LaunchLogRulesDisplayLost");
            }
        }
        foreach (var limit in Enum.GetValues<RuleLimit>())
            if (before.Status(limit) == AppliedRuleStatus.Verified
                && AppliedRules.Status(limit) == AppliedRuleStatus.Lost)
                LaunchJournal.Rule(limit, RuleHookStatus.Lost);
    }

    private void Release()
    {
        if (MustKeepControllerAlive) return;
        teamTalk?.Dispose();teamTalk=null;teamTalkStatus="";
        // The owned UEFA session and ordinary launcher borrow the SAME Process
        // wrapper. Stop every ordinary consumer while that wrapper is valid;
        // owner.Dispose closes it, so HasExited must never be read afterwards.
        LeagueChanges.End(process is not null && !process.HasExited);
        LeagueDiagnostics.End();
        modernSession?.Dispose(); modernSession = null;
        modernMonitor = null; modernMonitorFailure = null;
        modernFailureReported = standardFeaturesFaulted = false;
        process?.Dispose();
        process = null;
        display = null;
        paState = 0;
        panelState = 0;
        AppliedRules = null;
        ruleDisplayInstallation = null;
        RuleDisplayReady = false;
        nextRuleAudit = 0;
        if (launchLock is not null)
        {
            launchLock.ReleaseMutex();
            launchLock.Dispose();
            launchLock = null;
        }

    }

    public void Dispose() => Release();

    internal LeagueSnapshot CaptureLeagueSnapshot(Process candidate)
    {
        if (LeagueDiagnostics.Installed)
        {
            if (process is null || process.HasExited || candidate.Id != process.Id)
                throw new LauncherException("LeagueGameRequired");
            return LeagueDiagnostics.Capture(() =>
            {
                byte[] Read(uint address, int size) => SuspendedGameProcess.ReadMemory(candidate.SafeHandle, address, size);
                var identity = LeagueChanges.Installed ? CareerIdentity.Read(Read) : null;
                var snapshot = LeagueMemoryReader.Capture(candidate);
                if (identity is not null && identity != CareerIdentity.Read(Read))
                    throw new LauncherException("LeagueHistoryChanged");
                return snapshot with { Identity = identity };
            });
        }
        return LeagueMemoryReader.Capture(candidate);
    }

    internal LeagueSnapshot CaptureCurrentLeagueSnapshot() =>
        CaptureLeagueSnapshot(process is not null && !process.HasExited ? process
            : throw new LauncherException("LeagueGameRequired"));

    internal (CareerIdentity Identity, DateOnly Date) CaptureCurrentCareer() =>
        LeagueDiagnostics.CaptureStable(() =>
        {
            if (process is null || process.HasExited) throw new LauncherException("LeagueGameRequired");
            byte[] Read(uint address, int size) => SuspendedGameProcess.ReadMemory(process.SafeHandle, address, size);
            var identity = CareerIdentity.Read(Read);
            var calendar = Read(0x1B1EE14, 4);
            var day = BinaryPrimitives.ReadUInt16LittleEndian(calendar);
            var year = BinaryPrimitives.ReadUInt16LittleEndian(calendar.AsSpan(2));
            if (year is < 1900 or > 9998 || day >= (DateTime.IsLeapYear(year) ? 366 : 365))
                throw new LauncherException("LeagueInvalidData");
            if (identity != CareerIdentity.Read(Read) || !calendar.SequenceEqual(Read(0x1B1EE14, 4)))
                throw new LauncherException("LeagueHistoryChanged");
            return (identity, new DateOnly(year, 1, 1).AddDays(day));
        });
}

internal sealed record PanelStatistics(uint Reads, uint Hidden, uint Invalid, uint TrainingUpdates);
