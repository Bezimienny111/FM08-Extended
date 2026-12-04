using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace FmLauncher;

// Release-owned inputs, separate from the backwards-compatible user INI.
// Reading this file neither installs resources nor starts/attaches to FM.
internal sealed class UefaLauncherPackage
{
    private sealed record Pin(string Path, string Sha256);
    private sealed record Manifest(int Schema, Pin Catalog, Pin ModernDeployment,
        string RulesSha256, string GameSha256, string ClassicResourcesSha256);
    private const string ClassicResources = "d5aed6f0058c10a1c4688474e1b2c9c819c052ccdf785d54e368409259473d78";
    private readonly string manifestPath, manifestHash;
    private readonly Manifest inputs;
    private UefaLauncherPackage(string path, string hash, Manifest inputs)
    { manifestPath = path; manifestHash = hash; this.inputs = inputs; }

    internal static UefaLauncherPackage? ReadOptional(string directory)
    {
        string path = Path.Combine(directory, "UefaLauncherPackage.json");
        if (!File.Exists(path)) return null;
        try
        {
            byte[] bytes = File.ReadAllBytes(path);
            var inputs = JsonSerializer.Deserialize<Manifest>(bytes, new JsonSerializerOptions
                { UnmappedMemberHandling = JsonUnmappedMemberHandling.Disallow })
                ?? throw new InvalidDataException("Missing whole-module package");
            if (inputs.Schema != 1 || !IsHash(inputs.RulesSha256)
                || !string.Equals(inputs.GameSha256, MatchRulePatch.SupportedHash, StringComparison.OrdinalIgnoreCase)
                || !string.Equals(inputs.ClassicResourcesSha256, ClassicResources, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Unsupported whole-module package or original game resources");
            var package = new UefaLauncherPackage(path, Hash(bytes), inputs);
            _ = package.Resolve(inputs.Catalog);
            _ = package.Resolve(inputs.ModernDeployment);
            return package;
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException or JsonException or InvalidDataException)
        { throw new LauncherException("ModernUefaPackageInvalid", error.Message); }
    }

    internal void Launch(GameLauncher launcher, LauncherConfiguration config, Localizer localizer)
    {
        ConfigurationValidator.Validate(config);
        try
        {
            if (!string.Equals(Hash(File.ReadAllBytes(manifestPath)), manifestHash, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Whole-module package changed since launcher startup");
            string catalog = Resolve(inputs.Catalog), deployment = Resolve(inputs.ModernDeployment);
            using var game = new FileStream(config.GamePath, FileMode.Open, FileAccess.Read, FileShare.Read);
            if (!Convert.ToHexString(SHA256.HashData(game)).Equals(inputs.GameSha256, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Selected original game differs from this package");
            string resources = Path.Combine(Path.GetDirectoryName(config.GamePath)!, "data", "updates", "update-802", "data", "comps.efa");
            using var original = new FileStream(resources, FileMode.Open, FileAccess.Read, FileShare.Read);
            if (!Convert.ToHexString(SHA256.HashData(original)).Equals(inputs.ClassicResourcesSha256, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("The selected original game has incompatible competition resources");
            string root = Path.GetDirectoryName(SkinGuidePage.InitialSkinDirectory(config.GamePath, config.UserDataPath))!;
            string databases = Path.Combine(root, "db");
            if (config.ModernUefaEnabled)
                launcher.LaunchPreparedUefa(config, deployment, catalog, inputs.Catalog.Sha256, databases, inputs.RulesSha256, localizer);
            else launcher.LaunchPreparedClassic(config, catalog, inputs.Catalog.Sha256, databases, localizer);
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException or JsonException or InvalidDataException)
        { throw new LauncherException("ModernUefaPackageInvalid", error.Message); }
    }

    private string Resolve(Pin pin)
    {
        if (pin is null || !IsHash(pin.Sha256) || string.IsNullOrWhiteSpace(pin.Path) || Path.IsPathFullyQualified(pin.Path))
            throw new InvalidDataException("Package inputs require pinned relative paths");
        string root = Path.GetDirectoryName(manifestPath)!, path = Path.GetFullPath(Path.Combine(root, pin.Path));
        if (!path.StartsWith(Path.TrimEndingDirectorySeparator(root) + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Package input escapes its release directory");
        if (!string.Equals(Hash(File.ReadAllBytes(path)), pin.Sha256, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Whole-module input changed: " + pin.Path);
        return path;
    }
    private static string Hash(byte[] bytes) => Convert.ToHexString(SHA256.HashData(bytes));
    private static bool IsHash(string? value) => value is { Length: 64 } && value.All(Uri.IsHexDigit);
}
