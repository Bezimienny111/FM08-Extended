using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;

namespace FmLauncher;

internal sealed class MatchViewerSession : IDisposable
{
    private Process? bridge;
    private Uri? viewerAddress;
    private int gamePid;

    public async Task OpenAsync(int pid, string? logoDirectory = null, DisplayMode? verifiedMode = null)
    {
        var folder = Path.Combine(AppContext.BaseDirectory, "MatchViewer");
        var script = Path.Combine(folder, "pkm_playback_29", "live_replay.py");
        ValidateResources(folder);

        try
        {
            ValidateGameWindow(pid, verifiedMode);
            var browser = FindBrowser();
            if (pid != gamePid || bridge is null || bridge.HasExited || viewerAddress is null)
            {
                Dispose();
                await CheckRequirementsAsync();
                var bundledPython = Path.Combine(folder, "Python", "python.exe");
                var bundled = File.Exists(bundledPython);
                var start = new ProcessStartInfo(bundled ? bundledPython : "py.exe")
                {
                    UseShellExecute = false,
                    CreateNoWindow = true,
                    RedirectStandardOutput = true,
                    WorkingDirectory = folder
                };
                if (!bundled) start.ArgumentList.Add("-3");
                foreach (var argument in new[] { "-B", script, "--pid", pid.ToString(System.Globalization.CultureInfo.InvariantCulture) })
                    start.ArgumentList.Add(argument);
                if (verifiedMode == DisplayMode.Borderless) start.ArgumentList.Add("--allow-borderless");
                start.ArgumentList.Add("--ui-language");
                start.ArgumentList.Add(GameLanguageResolver.Resolve().PanelLanguage);
                if (Directory.Exists(logoDirectory))
                {
                    start.ArgumentList.Add("--club-logos");
                    start.ArgumentList.Add(logoDirectory);
                }
                var process = Process.Start(start) ?? throw new LauncherException("MatchViewerStartError", "Python");
                bridge = process;
                gamePid = pid;
                using var timeout = new CancellationTokenSource(TimeSpan.FromSeconds(5));
                var address = await process.StandardOutput.ReadLineAsync(timeout.Token);
                if (bridge != process) return;
                if (!Uri.TryCreate(address, UriKind.Absolute, out var parsed) ||
                    parsed.Scheme != Uri.UriSchemeHttp || parsed.Host != "127.0.0.1" ||
                    parsed.Port < 1024 || parsed.Query.Length != 0 || parsed.Fragment.Length != 0 ||
                    parsed.Segments.Length != 2 || !parsed.AbsolutePath.EndsWith('/'))
                    throw new LauncherException("MatchViewerStartError", "Invalid loopback address");
                viewerAddress = parsed;
            }

            var window = new ProcessStartInfo(browser) { UseShellExecute = false };
            window.ArgumentList.Add("--app=" + viewerAddress.AbsoluteUri);
            using var browserProcess = Process.Start(window);
        }
        catch (LauncherException)
        {
            Dispose();
            throw;
        }
        catch (Exception error) when (error is Win32Exception or InvalidOperationException or IOException or OperationCanceledException or ArgumentException)
        {
            Dispose();
            throw new LauncherException("MatchViewerStartError", error.Message);
        }
    }

    internal static bool SupportsGameWindow(uint style, DisplayMode? verifiedMode) =>
        (style & 0x00C00000) == 0x00C00000 ||
        (verifiedMode == DisplayMode.Borderless && (style & 0x80000000) != 0 && (style & 0x00C00000) == 0);

    private static void ValidateGameWindow(int pid, DisplayMode? verifiedMode)
    {
        using var game = Process.GetProcessById(pid);
        var window = game.MainWindowHandle;
        if (window == IntPtr.Zero) throw new LauncherException("MatchViewerWindowRequired");
        GetWindowThreadProcessId(window, out var owner);
        if (owner != pid || !SupportsGameWindow(unchecked((uint)GetWindowLong(window, -16)), verifiedMode))
            throw new LauncherException("MatchViewerWindowRequired");
    }

    [DllImport("user32.dll", EntryPoint = "GetWindowLongW")]
    private static extern int GetWindowLong(IntPtr window, int index);
    [DllImport("user32.dll")]
    private static extern uint GetWindowThreadProcessId(IntPtr window, out uint processId);

    internal static void ValidateResources(string folder)
    {
        string[] files = ["capture_replay.py", "live_replay.py", "replay_3d.html", "match_webgl.js", "match_skeletal.js", "viewer_ui.js",
            "skeletal-contact-preview/cmu-kicks.js", "skeletal-contact-preview/cmu-shot.json",
            "skeletal-contact-preview/three/build/three.module.js", "skeletal-contact-preview/three/build/three.core.js",
            "skeletal-contact-preview/three/examples/jsm/loaders/GLTFLoader.js",
            "skeletal-contact-preview/three/examples/jsm/utils/BufferGeometryUtils.js",
            "skeletal-contact-preview/assets/tpose_sculpted.glb", "skeletal-contact-preview/assets/clips.glb"];
        var missing = files.Where(file => !File.Exists(Path.Combine(folder, "pkm_playback_29", file))).ToList();
        foreach (var id in new[] { "10_01", "10_02", "10_03", "10_05", "10_06", "11_01" })
        {
            var file = "skeletal-contact-preview/assets/alternatives/cmu-soccer-kicks/" + id + ".bvh";
            if (!File.Exists(Path.Combine(folder, "pkm_playback_29", file))) missing.Add(file);
        }
        if (!File.Exists(Path.Combine(folder, "commentary_event_inventory.json"))) missing.Add("commentary_event_inventory.json");
        if (missing.Count > 0) throw new LauncherException("MatchViewerFilesMissing", string.Join(Environment.NewLine, missing.Take(6)));
    }

    internal static async Task<string> CheckRequirementsAsync(string? viewerFolder = null)
    {
        var folder = viewerFolder ?? Path.Combine(AppContext.BaseDirectory, "MatchViewer");
        ValidateResources(folder);
        _ = FindBrowser();
        var bundled = Path.Combine(folder, "Python", "python.exe");
        var start = new ProcessStartInfo(File.Exists(bundled) ? bundled : "py.exe")
        {
            UseShellExecute = false, CreateNoWindow = true,
            RedirectStandardOutput = true, RedirectStandardError = true
        };
        if (!File.Exists(bundled)) start.ArgumentList.Add("-3");
        start.ArgumentList.Add("-B");
        start.ArgumentList.Add("-c");
        start.ArgumentList.Add("import sys,ctypes,http.server,json,xml.etree.ElementTree;print('.'.join(map(str,sys.version_info[:3])));sys.exit(0 if sys.version_info >= (3,10) else 2)");
        Process? probe = null;
        try
        {
            probe = Process.Start(start) ?? throw new LauncherException("MatchViewerPythonMissing");
            using var timeout = new CancellationTokenSource(TimeSpan.FromSeconds(5));
            var output = probe.StandardOutput.ReadToEndAsync(timeout.Token);
            var errors = probe.StandardError.ReadToEndAsync(timeout.Token);
            await probe.WaitForExitAsync(timeout.Token);
            var version = (await output).Trim();
            var detail = (await errors).Trim();
            if (probe.ExitCode != 0 || !Version.TryParse(version, out var parsed) || parsed < new Version(3, 10))
                throw new LauncherException("MatchViewerPythonInvalid", (version + " " + detail).Trim());
            return version;
        }
        catch (Win32Exception) { throw new LauncherException("MatchViewerPythonMissing"); }
        catch (OperationCanceledException)
        {
            try { if (probe is not null && !probe.HasExited) probe.Kill(); }
            catch (InvalidOperationException) { }
            catch (Win32Exception) { }
            throw new LauncherException("MatchViewerPythonTimeout");
        }
        finally { probe?.Dispose(); }
    }

    private static string FindBrowser()
    {
        string[] roots = [
            Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),
            Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData)
        ];
        foreach (var root in roots)
        {
            if (root.Length == 0) continue;
            foreach (var relative in new[] { @"Microsoft\Edge\Application\msedge.exe", @"Google\Chrome\Application\chrome.exe" })
            {
                var browser = Path.Combine(root, relative);
                if (File.Exists(browser)) return browser;
            }
        }
        throw new LauncherException("MatchViewerBrowserMissing");
    }

    public void Dispose()
    {
        var process = bridge;
        bridge = null;
        viewerAddress = null;
        gamePid = 0;
        if (process is null) return;
        try
        {
            if (!process.HasExited) process.Kill(entireProcessTree: true);
        }
        catch (InvalidOperationException) { }
        catch (Win32Exception) { }
        finally { process.Dispose(); }
    }
}
