using System.Diagnostics;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Explicit, fresh-process CLASSIC selector trial. Original resources only;
// no UEFA module, attachment, skin/database edits or automatic game shutdown.
internal static class ClassicDatabaseSelectionTrial20261124
{
    [STAThread]
    internal static int Main(string[] args)
    {
        SuspendedGameProcess? child = null;
        Process? game = null;
        try
        {
            if (args.Length != 5) throw new ArgumentException("game, catalog, catalog SHA, database root, new evidence directory required");
            string image = Path.GetFullPath(args[0]);
            string evidence = Path.GetFullPath(args[4]);
            if (Directory.Exists(evidence) || File.Exists(evidence)) throw new IOException("Fresh evidence directory required");
            var selected = GameDatabaseCatalog.Read(args[1], args[2], args[3], false, null);
            if (selected.Mode != "CLASSIC" || selected.XmlPaths.Count == 0) throw new InvalidDataException("No explicitly compatible CLASSIC database");
            string resources = Path.Combine(Path.GetDirectoryName(image)!, "data", "updates", "update-802", "data", "comps.efa");
            string resourcesHash = Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(resources)));
            if (!resourcesHash.Equals("d5aed6f0058c10a1c4688474e1b2c9c819c052ccdf785d54e368409259473d78", StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("CLASSIC trial requires the verified original competition resources");
            using var verified = MatchRulePatch.OpenVerifiedGame(image, out var imageHash);
            foreach (var candidate in Process.GetProcessesByName("fm"))
                using (candidate) if (!candidate.HasExited) throw new InvalidOperationException("FM is running; close it manually first");
            Directory.CreateDirectory(evidence);
            child = new SuspendedGameProcess(image, "--windowed");
            Console.WriteLine("Owned CLASSIC FM created: PID " + child.ProcessId);
            var filter = child.ApplyDatabaseSelection(selected, verified, imageHash);
            File.WriteAllText(Path.Combine(evidence, "installation.json"), JsonSerializer.Serialize(new
            {
                Status = "CLASSIC_SELECTOR_ARMED_BEFORE_FIRST_RESUME_NOT_YET_USER_UI_PROOF",
                Pid = child.ProcessId, Game = image, ImageSha256 = imageHash,
                OriginalResources = resources, OriginalResourcesSha256 = resourcesHash,
                Selection = selected, Filter = filter,
                UefaModuleInstalled = false, AutomaticGameShutdown = false
            }, new JsonSerializerOptions { WriteIndented = true }));
            game = child.Resume();
            Console.WriteLine("CLASSIC entry released; choose New Game only, no career required");
            game.WaitForExit();
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error.GetBaseException());
            if (child is not null)
                Console.Error.WriteLine("Fresh FM PID " + child.ProcessId + " remains user-owned; close it manually if still present");
            return 1;
        }
        finally
        {
            game?.Dispose();
            child?.ReleaseHandlesOnly();
        }
    }
}
