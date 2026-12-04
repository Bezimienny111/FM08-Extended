using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class WholeModulePackageUiChecks20261124
{
    [STAThread]
    internal static int Main(string[] args)
    {
        string root = Path.GetFullPath(args[0]);
        if (Directory.Exists(root)) throw new IOException("Fresh output required");
        Directory.CreateDirectory(root);
        int checks = 0;
        void Need(bool value, string reason) { if (!value) throw new Exception(reason); checks++; }
        void Reject(Action action, string reason)
        {
            try { action(); } catch (LauncherException error) when (error.Key == "ModernUefaPackageInvalid") { checks++; return; }
            throw new Exception("Expected package refusal: " + reason);
        }
        const string original = "d5aed6f0058c10a1c4688474e1b2c9c819c052ccdf785d54e368409259473d78";
        string Hash(string value) => Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(value)));
        string Prepare(string scenario, Action<Dictionary<string, object>>? change = null)
        {
            string dir = Path.Combine(root, scenario); Directory.CreateDirectory(dir);
            File.WriteAllText(Path.Combine(dir, "catalog.json"), "{\"Schema\":1}");
            File.WriteAllText(Path.Combine(dir, "modern.json"), "{\"Schema\":3}");
            var data = new Dictionary<string, object>
            {
                ["Schema"] = 1, ["Catalog"] = new { Path = "catalog.json", Sha256 = Hash(Path.Combine(dir, "catalog.json")) },
                ["ModernDeployment"] = new { Path = "modern.json", Sha256 = Hash(Path.Combine(dir, "modern.json")) },
                ["RulesSha256"] = new string('a', 64), ["GameSha256"] = MatchRulePatch.SupportedHash,
                ["ClassicResourcesSha256"] = original
            };
            change?.Invoke(data);
            File.WriteAllText(Path.Combine(dir, "UefaLauncherPackage.json"), JsonSerializer.Serialize(data));
            return dir;
        }
        Need(UefaLauncherPackage.ReadOptional(root) is null, "Missing package retains the legacy source host");
        string good = Prepare("good");
        var package = UefaLauncherPackage.ReadOptional(good)!;
        Need(package is not null, "Pinned release metadata accepted without starting FM");
        foreach (var (name, change) in new (string, Action<Dictionary<string, object>>)[] {
            ("schema", d => d["Schema"] = 99),
            ("game", d => d["GameSha256"] = new string('0',64)),
            ("resources", d => d["ClassicResourcesSha256"] = new string('0',64)),
            ("rules", d => d["RulesSha256"] = "missing"),
            ("absolute", d => d["Catalog"] = new { Path = Path.Combine(root,"outside.json"), Sha256 = new string('a',64) }),
            ("traversal", d => d["Catalog"] = new { Path = "../outside.json", Sha256 = new string('a',64) }),
            ("hash", d => d["Catalog"] = new { Path = "catalog.json", Sha256 = new string('0',64) }),
            ("unknown", d => d["FutureRequiredInput"] = true),
            ("null-pin", d => d["Catalog"] = null!) })
        {
            string dir = Prepare(name, change);
            Reject(() => UefaLauncherPackage.ReadOptional(dir), name);
        }
        var config = LauncherConfiguration.CreateDefault(@"J:\FM08dev\fm.exe", new Resolution(1920,1080));
        config.DisplayOverride = false;
        var localizer = new Localizer(args[1]);
        Need(localizer.Warning is null, "Complete language resource loaded");
        foreach (bool modern in new[] { true })
        {
            string dir = Prepare("zero-compatible-" + modern);
            File.WriteAllText(Path.Combine(dir, "catalog.json"), "{\"Schema\":1,\"Databases\":[]}");
            string manifest = Path.Combine(dir, "UefaLauncherPackage.json");
            var metadata = JsonSerializer.Deserialize<Dictionary<string, JsonElement>>(File.ReadAllText(manifest))!;
            metadata["Catalog"] = JsonSerializer.SerializeToElement(new { Path = "catalog.json", Sha256 = Hash(Path.Combine(dir, "catalog.json")) });
            File.WriteAllText(manifest, JsonSerializer.Serialize(metadata));
            var empty = UefaLauncherPackage.ReadOptional(dir)!;
            config.ModernUefaEnabled = modern;
            using var launcher = new GameLauncher();
            bool refused = false;
            try { empty.Launch(launcher, config, localizer); }
            catch (LauncherException error) when (error.Key == "ModernUefaNoCompatibleDatabase") { refused = true; }
            Need(refused && !launcher.IsRunning, "Zero compatible " + (modern ? "EXT" : "CLASSIC") + " refused before child or unfiltered fallback");
        }
        config.ModernUefaEnabled = false;
        foreach (string name in new[] { "manifest", "catalog", "modern" })
        {
            string dir = Prepare("mutated-" + name);
            var frozen = UefaLauncherPackage.ReadOptional(dir)!;
            File.AppendAllText(Path.Combine(dir, name == "manifest" ? "UefaLauncherPackage.json" : name + ".json"), " ");
            using var launcher = new GameLauncher();
            Reject(() => frozen.Launch(launcher, config, localizer), "startup pins retained: " + name);
            Need(!launcher.IsRunning, "Changed package rejected before any child");
        }
        string ui = Path.Combine(root, "ui"); Directory.CreateDirectory(ui);
        var store = new ConfigurationStore(Path.Combine(ui, "FmLauncher.config.json"));
        store.Save(config);
        using (var form = new MainForm(ui, localizer, _ => new[] { config.Resolution }, package))
        {
            form.LoadConfiguration();
            var cards = form.Controls.Find("ModernUefaFeature", true);
            Need(cards.Length == 1, "One whole-module card; no component switches");
            var switches = form.Controls.Find("ModernUefaEnabled", true);
            Need(switches.Length == 1 && switches[0] is ToggleSwitch, "One module toggle exists");
            var toggle = (ToggleSwitch)switches[0];
            Need(!toggle.Checked && !form.CaptureConfiguration().ModernUefaEnabled, "Legacy config starts OFF");
            toggle.Checked = true;
            Need(form.CaptureConfiguration().ModernUefaEnabled, "ON captured from the real card");
            form.SaveConfigurationOnClose();
            Need(store.Load()!.ModernUefaEnabled, "ON retained in compatible INI");
            toggle.Checked = false;
            form.SaveConfigurationOnClose();
            Need(!store.Load()!.ModernUefaEnabled, "OFF retained in compatible INI");
        }
        foreach (string language in new[] { "en", "pl" })
        {
            localizer.Select(language);
            foreach (string key in new[] { "ModernUefaTitle", "ModernUefaNotice", "ModernUefaDatabaseNotice", "ModernUefaSessionNotice", "ModernUefaPackageInvalid", "ModernUefaNoCompatibleDatabase" })
                Need(localizer.Text(key, "test") != key, "Whole-module translation " + language + "/" + key);
        }
        var result = new { Status = "PASS_OWNED_WHOLE_MODULE_PACKAGE_AND_UI_NOT_FM", Checks = checks,
            GameLaunches = 0, NativeWrites = 0, FilesDeleted = 0,
            Scope = "Manifest pins, rejected mutations and actual WinForms card/INI capture only; not a launch/coexistence/close-window runtime proof." };
        File.WriteAllText(Path.Combine(root, "RESULT.json"), JsonSerializer.Serialize(result, new JsonSerializerOptions { WriteIndented = true }));
        Console.WriteLine(JsonSerializer.Serialize(result)); return 0;
    }
}
