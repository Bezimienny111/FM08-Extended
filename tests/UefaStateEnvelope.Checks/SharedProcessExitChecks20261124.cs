using System.Diagnostics;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Text.Json;
using FmLauncher;

// A naturally exiting dotnet child exercises the actual GameLauncher ->
// OwnedSession -> ProcessOwner disposal chain. Only unused remote-handle
// fields are replaced by local streams; no FM is launched, attached or killed.
internal static class SharedProcessExitChecks20261124
{
    private sealed class Handles
    {
        internal readonly MemoryStream thread = new();
        internal readonly MemoryStream process = new();
    }
    private static void Set(object target, string field, object? value) =>
        target.GetType().GetField(field, BindingFlags.Instance | BindingFlags.NonPublic)!.SetValue(target, value);

    internal static int Main(string[] args)
    {
        if (args.Length == 1 && args[0] == "--owned-child-exit") return 0;
        string root = Path.GetFullPath(args[0]);
        if (Directory.Exists(root)) throw new IOException("Fresh output required");
        Directory.CreateDirectory(root);
        bool old = args.Length > 1 && args[1] == "--expect-old-error";
        var start = new ProcessStartInfo("dotnet") { UseShellExecute = false, CreateNoWindow = true };
        start.ArgumentList.Add(typeof(SharedProcessExitChecks20261124).Assembly.Location);
        start.ArgumentList.Add("--owned-child-exit");
        using var child = Process.Start(start) ?? throw new Exception("Owned child did not start");
        if (!child.WaitForExit(10000) || child.ExitCode != 0) throw new Exception("Owned child did not exit naturally");
        File.WriteAllText(Path.Combine(root, "retained-marker.txt"), "No files are deleted by this test");
        using var gameLock = File.OpenRead(Path.Combine(root, "retained-marker.txt"));
        using var moduleLock = File.OpenRead(Path.Combine(root, "retained-marker.txt"));
        var helper = new Handles();
        var owner = (UefaPrivateProcessOwner)RuntimeHelpers.GetUninitializedObject(typeof(UefaPrivateProcessOwner));
        Set(owner, "instance", child); Set(owner, "armed", true);
        Set(owner, "helper", helper); Set(owner, "helperType", typeof(Handles));
        Set(owner, "gameLock", gameLock); Set(owner, "moduleLock", moduleLock);
        var controller = (UefaPrivateController)RuntimeHelpers.GetUninitializedObject(typeof(UefaPrivateController));
        // Dispose of a load monitor with no retained source lock performs no
        // native operation. No other uninitialized controller method is used.
        Set(controller, "loads", RuntimeHelpers.GetUninitializedObject(typeof(UefaPrivateLoadMonitor)));
        using var log = new StreamWriter(new MemoryStream());
        var session = new UefaPrivateProgram.OwnedSession(controller, owner, log);
        var launcher = new GameLauncher();
        Set(launcher, "process", child); Set(launcher, "modernSession", session);
        int checks = 0; string? reproduced = null;
        try
        {
            if (!launcher.CheckExited()) throw new Exception("Actual exit was not returned");
            checks++;
            if (old) throw new Exception("Old build unexpectedly did not reproduce the disposal fault");
            if (launcher.IsRunning || launcher.MustKeepControllerAlive || launcher.GameProcessId != 0)
                throw new Exception("Exit did not clear ordinary/session ownership");
            checks++;
            if (helper.thread.CanRead || helper.process.CanRead || gameLock.CanRead || moduleLock.CanRead)
                throw new Exception("Session resources were not disposed");
            checks++;
            launcher.Dispose(); launcher.Dispose();
            if (launcher.CheckExited()) throw new Exception("Exit was reported twice");
            checks++;
        }
        catch (InvalidOperationException error) when (old && error.Message.Contains("No process is associated", StringComparison.OrdinalIgnoreCase))
        { reproduced = error.Message; checks++; }
        finally
        {
            // Remove only local test references before repeat disposal of the
            // deliberately broken old build. Files/child process are untouched.
            Set(launcher, "process", null); Set(launcher, "modernSession", null);
            launcher.Dispose(); session.Dispose();
        }
        var report = new { Status = old ? "REPRODUCED_OLD_SHARED_PROCESS_DISPOSAL_ERROR" : "PASS_REAL_MANAGED_SHARED_PROCESS_EXIT_CHAIN_NOT_FM",
            Checks = checks, Error = reproduced, ChildExitedNaturally = true, GameLaunches = 0, RemoteCalls = 0, FilesDeleted = 0 };
        File.WriteAllText(Path.Combine(root, "RESULT.json"), JsonSerializer.Serialize(report, new JsonSerializerOptions { WriteIndented = true }));
        Console.WriteLine(JsonSerializer.Serialize(report)); return 0;
    }
}
