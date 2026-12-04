using System.Security.Cryptography;

namespace FmLauncher;

internal static class NewgenNativeModule
{
    internal const string InstallExport = "fm08_newgen_factory_observer_install_before_entry";
    internal const string EventsExport = "fm08_newgen_factory_events";
    private const string ModuleHash = "1936A22005F3ADE31861889777FB8E451AE4CB00561AF690F48A60BF64AB9B81";

    internal static FileStream Open(string gameHash)
    {
        if (gameHash != UefaPrivateProcessOwner.GameSha256) throw new LauncherException("UnsupportedGame");
        var path = Path.Combine(AppContext.BaseDirectory, "native", "Fm08Newgen.dll");
        var file = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        try
        {
            if (file.Length != 92672) throw new InvalidDataException("Unverified youth intake module length");
            var bytes = new byte[checked((int)file.Length)];
            file.ReadExactly(bytes);
            if (Convert.ToHexString(SHA256.HashData(bytes)) != ModuleHash)
                throw new InvalidDataException("Unverified youth intake module hash");
            var image = new UefaPrivatePeImage(bytes, true);
            _ = image.ExportRva(InstallExport);
            _ = image.ExportRva(EventsExport);
            return file;
        }
        catch
        {
            file.Dispose();
            throw;
        }
    }
}
