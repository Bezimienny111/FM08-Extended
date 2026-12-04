using System.Text.Json;
using System.Threading;
using FmLauncher;

// Calls the real launcher's shared start and normal polling. Reads a COPY of
// settings, writes evidence only, and never installs skins or shuts down FM.
internal static class PreparedLauncherUefaTrial20261124
{
    [STAThread]
    internal static int Main(string[] args)
    {
        using var launcher = new GameLauncher();
        try
        {
            if (args.Length != 7) throw new ArgumentException("deployment, catalog, SHA, database root, rules SHA, copied INI, languages required");
            var config = IniConfiguration.Read(File.ReadAllText(args[5]));
            config.ModernUefaEnabled = true;
            var localizer = new Localizer(args[6]);
            if (localizer.Warning is not null) throw localizer.Warning;
            launcher.LaunchPreparedUefa(config, args[0], args[1], args[2], args[3], args[4], localizer);
            File.WriteAllText(Path.Combine(Path.GetDirectoryName(Path.GetFullPath(args[0]))!, "SHARED_LAUNCH_STARTED.json"),
                JsonSerializer.Serialize(new
                {
                    Status = "REAL_GAME_LAUNCHER_SHARED_START_RETURNED_RUNTIME_LOAD_CHECK_PENDING",
                    ProcessId = launcher.GameProcessId, SingleProcessOwner = true,
                    config.MatchRulesEnabled, config.DisplayOverride, config.PaEnabled,
                    config.AgingDelayEnabled, config.LeagueChangesEnabled,
                    config.PanelInformationEnabled, config.PositionHighlightsEnabled,
                    config.HiddenAttributesEnabled, config.TeamTalkReactionsEnabled,
                    RuleDisplayReady = launcher.RuleDisplayReady,
                    RequiresControllerLifetime = launcher.MustKeepControllerAlive
                }, new JsonSerializerOptions { WriteIndented = true }));
            Console.WriteLine("Real launcher shared start returned; FM PID " + launcher.GameProcessId);
            int consumed = 0;
            while (launcher.IsRunning)
            {
                try { if (launcher.CheckExited()) break; }
                catch (LauncherException error) { Console.Error.WriteLine(localizer.Error(error)); }
                while (consumed < launcher.LaunchJournal.Entries.Count)
                    Console.WriteLine(LaunchJournal.Format(launcher.LaunchJournal.Entries[consumed++], localizer));
                Thread.Sleep(50);
            }
            return 0;
        }
        catch (Exception error) { Console.Error.WriteLine(error.GetBaseException()); return 1; }
    }
}
