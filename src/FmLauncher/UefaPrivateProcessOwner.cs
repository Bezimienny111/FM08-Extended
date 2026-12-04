using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Threading;

namespace FmLauncher;

// PRIVATE prototype controller. No production launcher/config/skin installation
// runs. Reuses the existing suspended-process helper from the protected R23 DLL.
// Callbacks are installed while EXE entry waits; Continue is written only when
// the caller's complete save/load monitor has been armed successfully.
internal sealed class UefaPrivateProcessOwner : IDisposable
{
    internal const string GameSha256 = "157F484BE2EAD4AB27006D1002C2C666A7228197B88B14C8D026E76F31B1D62D";
    private static readonly BindingFlags Flags = BindingFlags.Instance | BindingFlags.NonPublic;
    private readonly object helper;
    private readonly Type helperType;
    private readonly FileStream gameLock, moduleLock;
    private readonly UefaPrivatePeImage gameImage, moduleImage;
    private readonly Action<string> log;
    private Process? instance;
    private bool armed, disposed;
    internal int ProcessId { get; }
    internal uint BootstrapState { get; }
    internal uint ModuleBase { get; private set; }
    internal Process Process => instance ?? throw new InvalidOperationException("Private FM was not resumed");

    private UefaPrivateProcessOwner(string game, string module, string moduleHash,
        string seedFile, string seedHash, string helperAssembly, string? arguments, Action<string> report,
        Action<object>? prepareOwnedSuspended, bool dpiAware, string? intakeModule)
    {
        log = report;
        foreach (var existing in System.Diagnostics.Process.GetProcessesByName("fm"))
            using (existing) if (!existing.HasExited) throw new InvalidOperationException("FM is already running; close it manually before the private prototype");
        gameLock = new FileStream(game, FileMode.Open, FileAccess.Read, FileShare.Read);
        moduleLock = new FileStream(module, FileMode.Open, FileAccess.Read, FileShare.Read);
        if (!Convert.ToHexString(SHA256.HashData(gameLock)).Equals(GameSha256, StringComparison.OrdinalIgnoreCase)
            || !Convert.ToHexString(SHA256.HashData(moduleLock)).Equals(moduleHash, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Unverified game or private UEFA module; no process started");
        gameLock.Position = 0; moduleLock.Position = 0;
        gameImage = new(ReadAll(gameLock), false); moduleImage = new(ReadAll(moduleLock), true);
        if (intakeModule is not null && moduleImage.FindExportRva(NewgenNativeModule.EventsExport) is not null)
            throw new InvalidDataException("The UEFA module already contains a youth intake observer");
        byte[] seed = File.ReadAllBytes(seedFile);
        if (seed.Length != 8256 || !Convert.ToHexString(SHA256.HashData(seed)).Equals(seedHash, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Unverified frozen UEFA seed; no process started");
        if (gameImage.PreferredBase != 0x400000 || gameImage.ImageSize != 0x1804000
            || gameImage.PreferredBase + gameImage.EntryPoint != UefaPrivateBootstrapPatch.Entry
            || !gameImage.AtAddress(UefaPrivateBootstrapPatch.Entry, 7).SequenceEqual(UefaPrivateBootstrapPatch.Original))
            throw new InvalidDataException("Unexpected FM entry; no process started");
        foreach (string name in new[] { "fm08_uefa_private_install", "fm08_uefa_private_capture",
            "fm08_uefa_private_transport", "fm08_uefa_runtime_restore", "fm08_uefa_private_load_begin",
            "fm08_uefa_private_load_open", "fm08_uefa_private_load_end", "fm08_uefa_private_load_control" })
            _ = moduleImage.ExportRva(name);
        byte[] declaredHelperHash=SHA256.HashData(File.ReadAllBytes(helperAssembly));
        var loadedHelper=Assembly.LoadFrom(helperAssembly);
        if(!CryptographicOperations.FixedTimeEquals(declaredHelperHash,SHA256.HashData(File.ReadAllBytes(loadedHelper.Location))))
            throw new InvalidDataException("Assembly binding selected a different owned-process helper; no process started");
        helperType = loadedHelper.GetType("FmLauncher.SuspendedGameProcess", true)!;
        var constructor = helperType.GetConstructor(Flags, null, new[] { typeof(string), typeof(string), typeof(bool) }, null)!;
        helper = constructor.Invoke(new object?[] { Path.GetFullPath(game), arguments, dpiAware });
        ProcessId = (int)helperType.GetProperty("ProcessId", Flags)!.GetValue(helper)!;
        // From this point any failure is reported with the fresh child's PID.
        // No automatic TerminateProcess/WM_CLOSE or old FM attachment occurs.
        log("Owned suspended FM created: PID " + ProcessId);
        BootstrapState = UefaPrivateBootstrapPatch.Arm(Path.GetFullPath(module), "fm08_uefa_private_install",
            seed, intakeModule, Allocate, Write, Protect, Flush, Install);
        // The optional ordinary-feature callback receives ONLY this owner's
        // newly created helper, before its first Resume. The caller must not
        // launch a second child or dispose this helper. Legacy private starts
        // omit the callback and retain their original bootstrap ordering.
        prepareOwnedSuspended?.Invoke(helper);
        instance = (Process)Invoke("Resume")!;
    }

    internal static UefaPrivateProcessOwner Start(string game, string module, string moduleHash,
        string seedFile, string seedHash, string helperAssembly, string? arguments,
        Action<UefaPrivateProcessOwner> armCompleteSaveLoadMonitor, Action<string> report,
        Action<object>? prepareOwnedSuspended = null, bool dpiAware = false, string? intakeModule = null)
    {
        ArgumentNullException.ThrowIfNull(armCompleteSaveLoadMonitor);
        var owner = new UefaPrivateProcessOwner(game, module, moduleHash, seedFile, seedHash, helperAssembly, arguments, report, prepareOwnedSuspended, dpiAware, intakeModule);
        var timer = Stopwatch.StartNew();
        while (timer.Elapsed < TimeSpan.FromSeconds(30)) {
            if (owner.Process.HasExited) throw new InvalidOperationException("Private FM exited during bootstrap");
            byte[] state = owner.Read(owner.BootstrapState, UefaPrivateBootstrapPatch.StateSize);
            int status = BitConverter.ToInt32(state, UefaPrivateBootstrapPatch.Status);
            if (status < 0) throw new InvalidOperationException("Private FM startup is blocked, PID " + owner.ProcessId
                + ", bootstrap=" + status + ", native=" + BitConverter.ToInt32(state, UefaPrivateBootstrapPatch.InstallResult)
                + ", intake=" + BitConverter.ToInt32(state, UefaPrivateBootstrapPatch.IntakeInstallResult)
                + ", Windows=" + BitConverter.ToUInt32(state, UefaPrivateBootstrapPatch.LastError));
            if (status == 1) {
                owner.ModuleBase = BitConverter.ToUInt32(state, UefaPrivateBootstrapPatch.Module);
                if (owner.ModuleBase < 0x10000) throw new InvalidDataException("Invalid loaded UEFA module address");
                if (intakeModule is not null && (BitConverter.ToUInt32(state, UefaPrivateBootstrapPatch.IntakeModule) < 0x10000
                    || BitConverter.ToInt32(state, UefaPrivateBootstrapPatch.IntakeInstallResult) != 1))
                    throw new InvalidDataException("Youth intake startup was not acknowledged");
                armCompleteSaveLoadMonitor(owner);
                owner.armed = true;
                owner.Write(owner.BootstrapState + UefaPrivateBootstrapPatch.Continue, BitConverter.GetBytes(1));
                owner.log("Private module installed; save/load monitor armed; FM entry released");
                return owner;
            }
            Thread.Sleep(10);
        }
        throw new TimeoutException("Private FM bootstrap is waiting, PID " + owner.ProcessId + "; no automatic termination");
    }

    internal uint Export(string name) => checked(ModuleBase + moduleImage.ExportRva(name));
    internal byte[] Read(uint address, int size) => (byte[])Invoke("Read", address, size)!;
    internal void Write(uint address, byte[] bytes) => Invoke("Write", address, bytes);
    internal uint Allocate(int size) => (uint)Invoke("Allocate", size)!;
    internal void Protect(uint address, int size, uint protection) => Invoke("Protect", address, size, protection);
    internal void Flush(uint address, int size) => Invoke("Flush", address, size);
    internal void Install(uint address, byte[] original, byte[] replacement)
    {
        if (original.Length != replacement.Length)throw new InvalidDataException("Private hook length mismatch");
        AssertOriginal(address,original);
        uint prior = (uint)Invoke("Protect", address, replacement.Length, 0x40u)!;
        Write(address, replacement); Protect(address, replacement.Length, prior); Flush(address, replacement.Length);
        if (!Read(address, replacement.Length).SequenceEqual(replacement)) throw new InvalidDataException("Private hook readback failed");
    }
    internal void AssertOriginal(uint address,byte[] original)
    {
        if(!gameImage.AtAddress(address,original.Length).SequenceEqual(original)||!Read(address,original.Length).SequenceEqual(original))
            throw new InvalidDataException("Unexpected private hook site "+address.ToString("X"));
    }
    private object? Invoke(string method, params object[] values)
        => helperType.GetMethod(method, Flags)!.Invoke(helper, values);
    private static byte[] ReadAll(Stream stream)
    { using var memory = new MemoryStream(); stream.CopyTo(memory); return memory.ToArray(); }
    public void Dispose()
    {
        if (disposed) return; disposed = true;
        if (!armed && instance is not null && !instance.HasExited)
            log("Startup is blocked; FM PID " + ProcessId + " must be closed manually");
        // Close handles only. The general helper's unresumed Dispose terminates
        // its child, so this private owner deliberately does not call it.
        foreach (string name in new[] { "thread", "process" })
            ((IDisposable)helperType.GetField(name, Flags)!.GetValue(helper)!).Dispose();
        instance?.Dispose(); moduleLock.Dispose(); gameLock.Dispose();
    }
}
