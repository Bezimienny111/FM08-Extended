using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace FmLauncher;

// A versioned, hash-pinned release catalog. Compatibility is declared by the
// package producer and checked against actual files, never inferred from EXT
// in a directory/display name. This does not claim SI/new-career/season tests.
internal static class GameDatabaseCatalog
{
    private sealed record FilePin(string Path,string Sha256);
    private sealed record Database(string Name,string Directory,string Variant,string Xml,
        string? RulesSha256,FilePin[] Files);
    private sealed record Catalog(int Schema,Database[] Databases,string[]? ModernOnlyDirectories=null);
    internal sealed record Selection(string Mode,IReadOnlyList<string> XmlPaths,string CatalogSha256,bool ExcludeMatches=false);
    private static readonly JsonSerializerOptions Options=new(){UnmappedMemberHandling=JsonUnmappedMemberHandling.Disallow};
    private static readonly string[] Core={"client_db.dat","lang_db.dat","non_pl_hist_dt.dat","non_pl_hist_id.dat",
        "non_pl_hist_index.dat","people_db.dat","pl_hist_dt.dat","pl_hist_id.dat","pl_hist_index.dat","server_db.dat"};
    private static readonly HashSet<string> Relevant=new(StringComparer.OrdinalIgnoreCase){".dat",".xml",".edt",".ddt",".lnc"};

    internal static Selection Read(string catalogPath,string expectedSha256,string databaseRoot,bool modern,string? rulesSha256)
    {
        string root=Path.GetFullPath(databaseRoot);
        byte[] bytes=File.ReadAllBytes(catalogPath);
        string digest=Convert.ToHexString(SHA256.HashData(bytes));
        if(!digest.Equals(expectedSha256,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Database catalog changed");
        var catalog=JsonSerializer.Deserialize<Catalog>(bytes,Options)??throw new InvalidDataException("Missing database catalog");
        if(catalog.Schema is not (1 or 2)||catalog.Databases is null||catalog.Databases.Length>GameDatabaseFilterPatch.MaximumPaths)
            throw new InvalidDataException("Unsupported database catalog");
        string mode=modern?"EXT":"CLASSIC";
        var directories=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var selected=new List<string>();
        foreach(var db in catalog.Databases)
        {
            if(db.Variant is not ("CLASSIC" or "EXT")||string.IsNullOrWhiteSpace(db.Name)||db.Files is null)
                throw new InvalidDataException("Incomplete database identity");
            string directory=Within(root,db.Directory);
            if(!directories.Add(directory))throw new InvalidDataException("Database catalog aliases one directory more than once");
            string xml=Within(directory,db.Xml);
            if(!Path.GetExtension(xml).Equals(".xml",StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Database metadata must be XML");
            if(db.Variant=="CLASSIC"&&db.RulesSha256 is not null)
                throw new InvalidDataException("Classic database cannot require modern competition rules");
            if(db.Variant=="EXT"&&!IsHash(db.RulesSha256))throw new InvalidDataException("Missing EXT rule binding");
            // OFF is a deny-list of modern-only identities. Missing/modified
            // modern files must not stop native stock/uncataloged classic DBs.
            if(!modern){if(db.Variant=="EXT")selected.Add(xml);continue;}
            if(db.Variant!=mode)continue;
            if(modern&&!string.Equals(db.RulesSha256,rulesSha256,StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("EXT database rules differ from this module");
            var pins=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
            foreach(var pin in db.Files)
            {
                string file=Within(directory,pin.Path);
                if(!IsHash(pin.Sha256)||!pins.TryAdd(file,pin.Sha256))throw new InvalidDataException("Invalid or duplicate database file pin");
            }
            foreach(string name in Core)
                if(!pins.ContainsKey(Path.Combine(directory,name)))throw new InvalidDataException("Catalog omits a core database file: "+name);
            if(!System.IO.Directory.EnumerateFiles(directory,"*",SearchOption.TopDirectoryOnly)
                .Where(p=>Path.GetExtension(p).Equals(".xml",StringComparison.OrdinalIgnoreCase))
                .Select(Path.GetFullPath).SequenceEqual(new[]{xml},StringComparer.OrdinalIgnoreCase))
                throw new InvalidDataException("Database folder must have exactly its one declared XML identity");
            if(!pins.ContainsKey(xml)||!pins.ContainsKey(Path.Combine(directory,"manifest.json")))
                throw new InvalidDataException("Catalog omits XML or explicit variant metadata");
            foreach(string file in System.IO.Directory.EnumerateFiles(directory,"*",SearchOption.AllDirectories))
                if(Relevant.Contains(Path.GetExtension(file))&&!pins.ContainsKey(Path.GetFullPath(file)))
                    throw new InvalidDataException("Uncatalogued database input: "+file);
            foreach(var pin in pins)
            {
                using var stream=new FileStream(pin.Key,FileMode.Open,FileAccess.Read,FileShare.Read);
                if(!Convert.ToHexString(SHA256.HashData(stream)).Equals(pin.Value,StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Database input changed: "+pin.Key);
            }
            using var metadata=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(directory,"manifest.json")));
            if(metadata.RootElement.GetProperty("Variant").GetString()!=db.Variant
                ||metadata.RootElement.GetProperty("Name").GetString()!=db.Name)
                throw new InvalidDataException("Database variant/name differs from catalog");
            // Also validate the current native comparison's supported path set.
            _=GameDatabaseFilterPatch.Data(0x10000,new[]{xml});
            selected.Add(xml);
        }
        if(!modern)
        {
            foreach(string relative in catalog.ModernOnlyDirectories??Array.Empty<string>())
                AddModernFolder(Within(root,relative));
            if(System.IO.Directory.Exists(root))
                foreach(string directory in System.IO.Directory.EnumerateDirectories(root))
                    if(DeclaresModernOnly(Path.Combine(directory,"manifest.json")))AddModernFolder(directory);
        }
        var paths=selected.DistinctBy(p=>Path.GetDirectoryName(p)!,StringComparer.OrdinalIgnoreCase).ToArray();
        _=GameDatabaseFilterPatch.Data(0x10000,paths,excludeMatches:!modern);
        return new(mode,paths,digest,!modern);

        void AddModernFolder(string directory)
        {
            // Native comparison uses the folder identity. Its XML basename is
            // immaterial; use the actual metadata when present, otherwise an
            // explicit placeholder path in that SAME known modern-only folder.
            string[] xmls=System.IO.Directory.Exists(directory)
                ?System.IO.Directory.GetFiles(directory,"*",SearchOption.TopDirectoryOnly)
                    .Where(p=>Path.GetExtension(p).Equals(".xml",StringComparison.OrdinalIgnoreCase)).ToArray()
                :Array.Empty<string>();
            string xml=xmls.FirstOrDefault()??Path.Combine(directory,"modern-only.xml");
            _=GameDatabaseFilterPatch.Data(0x10000,new[]{xml},excludeMatches:true);
            selected.Add(xml);
        }
    }

    private static bool DeclaresModernOnly(string path)
    {
        try
        {
            if(!File.Exists(path)||new FileInfo(path).Length>1024*1024)return false;
            using var data=JsonDocument.Parse(File.ReadAllBytes(path));
            var r=data.RootElement;if(r.ValueKind!=JsonValueKind.Object)return false;
            if(r.TryGetProperty("RequiresModernUefaModule",out var required)&&required.ValueKind==JsonValueKind.True)return true;
            return r.TryGetProperty("Variant",out var variant)&&variant.ValueKind==JsonValueKind.String
                &&variant.GetString() is "EXT" or "UEFA_EXT";
        }
        catch(Exception e) when(e is IOException or UnauthorizedAccessException or JsonException){return false;}
    }

    private static bool IsHash(string? text)=>text is {Length:64}&&text.All(Uri.IsHexDigit);
    private static string Within(string root,string relative)
    {
        if(string.IsNullOrWhiteSpace(relative)||Path.IsPathFullyQualified(relative))throw new InvalidDataException("Catalog paths must be relative");
        string result=Path.GetFullPath(Path.Combine(root,relative));
        if(!result.StartsWith(Path.TrimEndingDirectorySeparator(root)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Database catalog path escapes its root");
        return result;
    }
}
