using System.Diagnostics;
using System.Text.Json;
using FmLauncher;

// File operations use a fresh owned directory and retain every file/backup.
// No game launch, cleanup, deletion or native-memory operation is performed.
internal static class ModernUefaConfigurationChecks20261124
{
    [STAThread]
    internal static int Main(string[] args)
    {
        string output = Path.GetFullPath(args[0]);
        if (Directory.Exists(output) || File.Exists(output)) throw new IOException("Fresh output required");
        Directory.CreateDirectory(output);
        int checks = 0;
        void Need(bool yes, string why) { if (!yes) throw new Exception(why); checks++; }
        void Reject(Action action, string key)
        {
            try { action(); } catch (LauncherException ex) when (ex.Key == key) { checks++; return; }
            throw new Exception("Expected refusal: " + key);
        }
        var hd = new Resolution(1920, 1080);
        LauncherConfiguration Default() => LauncherConfiguration.CreateDefault(@"J:\FM08dev\fm.exe", hd);
        var config = Default();
        Need(!config.ModernUefaEnabled && config.SchemaVersion == 1 && config.Rules.Count == 29,
            "Missing optional setting remains classic; schema and rule meanings unchanged");
        string initial = IniConfiguration.Write(config, "; Keep this comment\n[Future]\nOpaque=preserve\n[Features]\nFutureFeature=true\n");
        string legacy = string.Join('\n', initial.Split('\n').Where(line => !line.StartsWith("ModernUefaEnabled=")
            && !line.StartsWith("NewgenPositionalShapingEnabled=")));
        Need(!IniConfiguration.Read(legacy).ModernUefaEnabled, "Old INI without key defaults to OFF");
        Need(!IniConfiguration.Read(legacy).NewgenPositionalShapingEnabled, "Old INI keeps youth intake profiles OFF");
        config.ModernUefaEnabled = true;
        config.TeamTalkReactionsEnabled = true;
        config.NewgenPositionalShapingEnabled = true;
        string enabled = IniConfiguration.Write(config, initial);
        var loaded = IniConfiguration.Read(enabled);
        Need(loaded.ModernUefaEnabled && loaded.TeamTalkReactionsEnabled, "Both INI-only options roundtrip");
        Need(loaded.NewgenPositionalShapingEnabled && loaded.PaEnabled == config.PaEnabled,
            "Youth intake roundtrip is independent of Dynamic PA");
        Need(enabled.Contains("; Keep this comment") && enabled.Contains("Opaque=preserve")
            && enabled.Contains("FutureFeature=true"), "Unknown sections, keys and comments retained");
        Need(enabled.Split('\n').Count(line => line.StartsWith("ModernUefaEnabled=")) == 1,
            "One canonical module key, no duplicate setting");
        Need(loaded.Rules.Select(r => (r.Code, r.Override, r.BenchOverride, r.Substitutions, r.Bench))
            .SequenceEqual(config.Rules.Select(r => (r.Code, r.Override, r.BenchOverride, r.Substitutions, r.Bench))),
            "All 29 match-rule settings preserved");
        string json = JsonSerializer.Serialize(config, ConfigurationStore.JsonOptions);
        Need(!json.Contains("ModernUefaEnabled") && !json.Contains("TeamTalkReactionsEnabled"),
            "Strict old schema1 JSON mirror contains neither new INI-only member");
        Need(!json.Contains("NewgenPositionalShapingEnabled"), "Youth intake is absent from the strict legacy JSON mirror");
        var oldJson = JsonSerializer.Deserialize<LauncherConfiguration>(json, ConfigurationStore.JsonOptions)!;
        Need(!oldJson.ModernUefaEnabled && oldJson.Rules.Count == 29, "Legacy JSON load remains classic");
        string fingerprint = ConfigurationStore.Fingerprint(config);
        config.ModernUefaEnabled = false;
        Need(ConfigurationStore.Fingerprint(config) != fingerprint, "Module-only change participates in dirty detection");
        config.ModernUefaEnabled = true;
        config.TeamTalkReactionsEnabled = false;
        Need(ConfigurationStore.Fingerprint(config) != fingerprint, "Other INI-only option still participates in dirty detection");
        config.TeamTalkReactionsEnabled = true;
        config.NewgenPositionalShapingEnabled = false;
        Need(ConfigurationStore.Fingerprint(config) != fingerprint, "Youth intake alone participates in dirty detection");
        config.NewgenPositionalShapingEnabled = true;

        string physical = Path.Combine(output, "FmLauncher.config.json");
        var store = new ConfigurationStore(physical);
        store.Save(config);
        File.AppendAllText(store.IniPath, "; physical comment\n[FuturePhysical]\nOpaque=still-here\n");
        Need(store.Load()!.ModernUefaEnabled, "Physical INI takes precedence over legacy JSON mirror");
        config.ModernUefaEnabled = false;
        store.Save(config);
        Need(!store.Load()!.ModernUefaEnabled, "Physical OFF migration persists");
        Need(File.ReadAllText(store.IniPath).Contains("; physical comment")
            && File.ReadAllText(store.IniPath).Contains("Opaque=still-here"), "Physical save preserves unknown data");
        Need(Directory.EnumerateFiles(output, "*.bak").Count() >= 2, "Prior JSON and INI retained as unique backups");

        string legacyDir = Path.Combine(output, "legacy-json-only");
        Directory.CreateDirectory(legacyDir);
        string legacyPath = Path.Combine(legacyDir, "FmLauncher.config.json");
        File.WriteAllText(legacyPath, json);
        Need(!new ConfigurationStore(legacyPath).Load()!.ModernUefaEnabled, "JSON-only migration keeps default OFF");

        string futureDir = Path.Combine(output, "future-schema");
        Directory.CreateDirectory(futureDir);
        string futurePath = Path.Combine(futureDir, "FmLauncher.config.json");
        var future = new ConfigurationStore(futurePath);
        File.WriteAllText(futurePath, json);
        File.WriteAllText(future.IniPath, "[Launcher]\nSchemaVersion=99\nFutureData=do-not-replace\n");
        byte[] jsonBefore = File.ReadAllBytes(futurePath), iniBefore = File.ReadAllBytes(future.IniPath);
        Reject(() => future.Load(), "ConfigReadError");
        Reject(() => future.Save(config), "ConfigSaveError");
        Need(jsonBefore.SequenceEqual(File.ReadAllBytes(futurePath))
            && iniBefore.SequenceEqual(File.ReadAllBytes(future.IniPath)), "Newer schema never overwritten by defaults");

        string uiDir = Path.Combine(output, "ui");
        Directory.CreateDirectory(uiDir);
        var uiStore = new ConfigurationStore(Path.Combine(uiDir, "FmLauncher.config.json"));
        config.ModernUefaEnabled = true;
        uiStore.Save(config);
        string languagePath = args[1];
        var localizer = new Localizer(languagePath);
        Need(localizer.Warning is null, "Matching translation resource available");
        using (var form = new MainForm(uiDir, localizer, _ => new[] { hd }))
        {
            form.LoadConfiguration();
            Need(form.CaptureConfiguration().ModernUefaEnabled, "UI load/capture retains saved module flag");
            Need(form.CaptureConfiguration().NewgenPositionalShapingEnabled, "UI load/capture retains youth intake flag");
            byte[] unchanged = File.ReadAllBytes(uiStore.IniPath);
            form.SaveConfigurationOnClose();
            Need(unchanged.SequenceEqual(File.ReadAllBytes(uiStore.IniPath)), "Unchanged UI close does not rewrite settings");
            var changed = uiStore.Load()!;
            changed.ModernUefaEnabled = false;
            form.Populate(changed, new[] { hd });
            Need(!form.CaptureConfiguration().ModernUefaEnabled, "UI capture carries OFF without stale hidden state");
            form.SaveConfigurationOnClose();
            Need(!uiStore.Load()!.ModernUefaEnabled, "Changing only module flag saves on close");
        }

        int[] RunningGames() => Process.GetProcessesByName("fm").Select(p => { using (p) return p.Id; }).Order().ToArray();
        int[] games = RunningGames();
        using (var launcher = new GameLauncher())
        {
            config.ModernUefaEnabled = true;
            Reject(() => launcher.Launch(config, localizer), "ModernUefaBackendUnavailable");
            Need(!launcher.IsRunning, "Incomplete backend refuses before process creation");
        }
        Need(games.SequenceEqual(RunningGames()), "Existing FM processes unchanged; no second game created");
        // Exercise the reusable start's public input boundary with deliberately
        // invalid manifests. A preparation callback must never be reached.
        int preparations = 0;
        void RefuseDeployment(string name, object manifest, string reason)
        {
            string path = Path.Combine(output, name + ".json");
            File.WriteAllText(path, JsonSerializer.Serialize(manifest));
            try
            {
                using var session = UefaPrivateProgram.Start(path, _ => preparations++);
                throw new Exception("Invalid deployment started a session");
            }
            catch (System.IO.InvalidDataException ex) when (ex.Message == reason) { checks++; }
        }
        var noInputs = new { Path = "not-a-game.exe", Sha256 = new string('0', 64) };
        object Manifest(int schema, string status, int[] cups) => new {
            Schema = schema, Status = status, Game = noInputs, Module = noInputs,
            Seed = noInputs, SeedJson = noInputs, Helper = noInputs, Resources = noInputs,
            Cups = cups.ToDictionary(uid => uid, _ => noInputs), RulesSha256 = new string('0',64),
            DatabaseSourceSha256 = new string('0',64), Journals = "not-created", Arguments = (string?)null
        };
        RefuseDeployment("classic-is-not-modern", Manifest(0, "CLASSIC", Array.Empty<int>()),
            "Unsupported or incomplete three-cup private deployment");
        RefuseDeployment("missing-conference", Manifest(3, "PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE", new[]{1301394,1301396}),
            "Unsupported or incomplete three-cup private deployment");
        RefuseDeployment("missing-annual-money", Manifest(3, "PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE", new[]{1301394,1301396,99000001}),
            "Full qualifying and modern money require their explicit versioned source configuration");
        Need(preparations == 0 && games.SequenceEqual(RunningGames()),
            "Rejected preparations never receive a helper or create a game");
        Need(localizer.Text("ModernUefaBackendUnavailable") != "ModernUefaBackendUnavailable",
            "English refusal is translated");
        localizer.Select("pl");
        Need(localizer.Text("ModernUefaBackendUnavailable") != "ModernUefaBackendUnavailable",
            "Polish refusal is translated");
        var result = new { Status = "PASS_CONFIG_INI_JSON_UI_CARRY_NO_MODERN_BACKEND_OR_GAME_LAUNCH", Checks = checks,
            Schema = 1, Rules = 29, UnknownDataPreserved = true, NoFilesDeleted = true, NativeWrites = 0, GameLaunches = 0 };
        string report = JsonSerializer.Serialize(result, new JsonSerializerOptions { WriteIndented = true });
        File.WriteAllText(Path.Combine(output, "RESULT.json"), report);
        Console.WriteLine(report);
        return 0;
    }
}
