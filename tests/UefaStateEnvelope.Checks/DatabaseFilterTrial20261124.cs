using System.Text.Json;
using System.Reflection;
using System.Security.Cryptography;
using FmLauncher;

// Private NEW-CAREER selection trial. Not the public launcher switch, not a
// release, and never attaches to an existing game. The complete UEFA session
// remains the sole process owner and save/load/annual/money controller.
internal static class DatabaseFilterTrial20261124
{
    public static int Main(string[] args)
    {
        try
        {
            bool preflight=args.Length==5&&args[0]=="--preflight";
            if(preflight)args=args.Skip(1).ToArray();
            if(args.Length!=4)throw new ArgumentException("manifest catalog catalog-sha256 database-root");
            string manifest=Path.GetFullPath(args[0]);
            using var deployment=JsonDocument.Parse(File.ReadAllBytes(manifest));
            string rules=deployment.RootElement.GetProperty("RulesSha256").GetString()!;
            var databases=GameDatabaseCatalog.Read(args[1],args[2],args[3],true,rules);
            if(databases.XmlPaths.Count==0)throw new InvalidDataException("No explicitly compatible EXT database; no FM started");
            string helperPath=deployment.RootElement.GetProperty("Helper").GetProperty("Path").GetString()!;
            string helperHash=deployment.RootElement.GetProperty("Helper").GetProperty("Sha256").GetString()!;
            if(!Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(helperPath))).Equals(helperHash,StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Helper assembly changed");
            var helper=Assembly.LoadFrom(helperPath);
            string actualHelperHash=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(helper.Location)));
            if(!actualHelperHash.Equals(helperHash,StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Assembly binding selected a different helper than the pinned file");
            var type=helper.GetType("FmLauncher.SuspendedGameProcess",true)!;
            const BindingFlags flags=BindingFlags.Instance|BindingFlags.NonPublic;
            if(type.GetConstructor(flags,null,new[]{typeof(string),typeof(string),typeof(bool)},null) is null)
                throw new InvalidDataException("Owned helper constructor ABI differs");
            foreach(string name in new[]{"Read","Write","Allocate","Protect","Flush","Resume"})
                if(type.GetMethod(name,flags) is null)throw new InvalidDataException("Missing owned helper method: "+name);
            foreach(string name in new[]{"thread","process"})
                if(type.GetField(name,flags) is null)throw new InvalidDataException("Missing owned helper handle: "+name);
            using var runtimeProof=JsonDocument.Parse(File.ReadAllBytes(deployment.RootElement.GetProperty("ModernMoney").GetProperty("RuntimeProof").GetProperty("Path").GetString()!));
            if(!runtimeProof.RootElement.GetProperty("ControllerSha256").GetString()!.Equals(
                Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(typeof(UefaPrivateProgram).Assembly.Location))),StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Pinned controller differs from the actually loaded session assembly");
            if(preflight)
            {
                Console.WriteLine(JsonSerializer.Serialize(new{Status="PASS_SELECTOR_PACKAGE_PRELAUNCH_NO_GAME_START",databases,
                    HelperLoadedFrom=helper.Location,HelperSha256=actualHelperHash,GameProcessesStarted=0}));
                return 0;
            }
            using var session=UefaPrivateProgram.Start(manifest,prepareNativeEntry:owner=>
            {
                var installed=GameDatabaseFilterPatch.Install(databases.XmlPaths,owner.Read,owner.Write,
                    owner.Allocate,owner.Protect,owner.Flush,owner.Install);
                string proof=Path.Combine(Path.GetDirectoryName(manifest)!,"database-filter-installed-"+DateTime.UtcNow.ToString("yyyyMMdd-HHmmssfff")+".json");
                using var file=new FileStream(proof,FileMode.CreateNew,FileAccess.Write,FileShare.Read);
                JsonSerializer.Serialize(file,new{Status="INSTALLED_BEFORE_FM_ENTRY_RUNTIME_SELECTION_PENDING",
                    owner.ProcessId,databases.Mode,databases.CatalogSha256,databases.XmlPaths,installed,
                    EnumerationSite=GameDatabaseFilterPatch.EnumerationCall,PreferredSite=GameDatabaseFilterPatch.PreferredCall});
                Console.WriteLine("NEW-CAREER database filter armed: "+databases.Mode+", paths="+databases.XmlPaths.Count+", state="+installed.DataAddress.ToString("X8"));
            });
            session.Run();return 0;
        }
        catch(Exception error){Console.Error.WriteLine(error.GetBaseException().ToString());return 1;}
    }
}
