using System.Collections.Generic;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class DatabaseCatalogChecks20261124
{
    public static int Main(string[] args)
    {
        if(args.Length==4)
        {
            var classic=GameDatabaseCatalog.Read(args[0],args[1],args[2],false,null);
            var modern=GameDatabaseCatalog.Read(args[0],args[1],args[2],true,args[3]);
            Console.WriteLine(JsonSerializer.Serialize(new{Status="REAL_CATALOG_FILE_HASHES_AND_EXPLICIT_MODES_VERIFIED_NOT_FM",Classic=classic,Modern=modern}));
            return 0;
        }
        string output=Path.GetFullPath(args[0]);
        if(Directory.Exists(output)||File.Exists(output))throw new IOException("Fresh checks directory required");
        Directory.CreateDirectory(output);int checks=0;
        string rules=new('a',64);
        string[] core={"client_db.dat","lang_db.dat","non_pl_hist_dt.dat","non_pl_hist_id.dat","non_pl_hist_index.dat",
            "people_db.dat","pl_hist_dt.dat","pl_hist_id.dat","pl_hist_index.dat","server_db.dat"};
        object Pin(string root,string relative)=>new{Path=relative,Sha256=Hash(Path.Combine(root,relative))};
        var cases=new[]{"valid","file-tampered","unlisted-input","wrong-manifest-kind","missing-core-pin","wrong-rule-binding","duplicate-directory","escaping-directory","catalog-tampered","zero-compatible","ambiguous-folder-xml"};
        foreach(string scenario in cases)
        {
            string root=Path.Combine(output,scenario);Directory.CreateDirectory(root);
            var dbs=new List<object>();
            foreach(string variant in new[]{"CLASSIC","EXT"})
            {
                // Deliberately do not use the EXT suffix as identity evidence.
                string name=variant=="CLASSIC"?"name-EXT":"ordinary-name";
                string dir=Path.Combine(root,name);Directory.CreateDirectory(dir);
                foreach(string file in core)File.WriteAllText(Path.Combine(dir,file),"owned-small-fixture:"+variant+file);
                File.WriteAllText(Path.Combine(dir,name+".xml"),"<record/>");
                File.WriteAllText(Path.Combine(dir,"manifest.json"),JsonSerializer.Serialize(new{Name=name,
                    Variant=scenario=="wrong-manifest-kind"&&variant=="EXT"?"CLASSIC":variant}));
                var files=new List<object>();
                foreach(string file in core.Concat(new[]{name+".xml","manifest.json"}))
                    if(scenario!="missing-core-pin"||file!="server_db.dat")files.Add(Pin(dir,file));
                dbs.Add(new{Name=name,Directory=scenario=="escaping-directory"?"../outside":
                    scenario=="duplicate-directory"?"same-directory":name,Variant=variant,Xml=name+".xml",
                    RulesSha256=variant=="EXT"?rules:(string?)null,Files=files});
                if(scenario=="file-tampered"&&variant=="EXT")File.AppendAllText(Path.Combine(dir,"people_db.dat"),"changed");
                if(scenario=="unlisted-input"&&variant=="EXT")File.WriteAllText(Path.Combine(dir,"unlisted.ddt"),"not-in-catalog");
                if(scenario=="ambiguous-folder-xml"&&variant=="EXT")File.WriteAllText(Path.Combine(dir,"second.xml"),"<record/>");
            }
            string catalog=Path.Combine(root,"catalog.json");
            if(scenario=="zero-compatible")dbs.Clear();
            if(scenario=="duplicate-directory")
            {
                // Validate alias rejection before reading files by using the
                // mode with no selected entry until the duplicate is reached.
                dbs.Clear();
                dbs.Add(new{Name="a",Directory="same-directory",Variant="EXT",Xml="a.xml",RulesSha256=rules,Files=Array.Empty<object>()});
                dbs.Add(new{Name="b",Directory="same-directory",Variant="CLASSIC",Xml="b.xml",RulesSha256=(string?)null,Files=Array.Empty<object>()});
            }
            File.WriteAllText(catalog,JsonSerializer.Serialize(new{Schema=1,Databases=dbs}));string pin=Hash(catalog);
            if(scenario=="catalog-tampered")File.AppendAllText(catalog," ");
            if(scenario=="valid")
            {
                var classic=GameDatabaseCatalog.Read(catalog,pin,root,false,null);
                var ext=GameDatabaseCatalog.Read(catalog,pin,root,true,rules);
                Need(classic.Mode=="CLASSIC"&&classic.ExcludeMatches&&classic.XmlPaths.Count==1&&classic.XmlPaths[0].Contains("ordinary-name"),"OFF excludes modern identity, not classic suffix");
                Need(ext.Mode=="EXT"&&ext.XmlPaths.Count==1&&ext.XmlPaths[0].Contains("ordinary-name"),"Explicit EXT kind does not require suffix");
            }
            else if(scenario=="zero-compatible"){
                var empty=GameDatabaseCatalog.Read(catalog,pin,root,false,null);
                Need(empty.XmlPaths.Count==1&&empty.ExcludeMatches&&empty.XmlPaths[0].Contains("ordinary-name"),"OFF empty catalog still discovers explicit modern-only metadata");
                Need(GameDatabaseCatalog.Read(catalog,pin,root,true,rules).XmlPaths.Count==0,"ON empty allow-list remains empty");
            }
            else
            {
                try
                {
                    _=GameDatabaseCatalog.Read(catalog,pin,root,true,scenario=="wrong-rule-binding"?new('b',64):rules);
                    throw new Exception("Accepted invalid catalog: "+scenario);
                }
                catch(InvalidDataException){checks++;}
            }
        }
        string discovery=Path.Combine(output,"off-discovery");Directory.CreateDirectory(discovery);
        foreach(var (name,metadata) in new[]{("classic-EXT","{\"Variant\":\"CLASSIC\"}"),
            ("legacy-modern","{\"Variant\":\"UEFA_EXT\"}"),("unknown-ordinary","{}"),
            ("requires-module","{\"RequiresModernUefaModule\":true}")}){
            string dir=Path.Combine(discovery,name);Directory.CreateDirectory(dir);
            File.WriteAllText(Path.Combine(dir,"manifest.json"),metadata);
            File.WriteAllText(Path.Combine(dir,name+".xml"),"<record/>");
        }
        string extraCatalog=Path.Combine(discovery,"catalog.json");
        File.WriteAllText(extraCatalog,JsonSerializer.Serialize(new{Schema=2,Databases=Array.Empty<object>(),ModernOnlyDirectories=new[]{"explicit-old-prototype"}}));
        var discovered=GameDatabaseCatalog.Read(extraCatalog,Hash(extraCatalog),discovery,false,null);
        Need(discovered.ExcludeMatches&&discovered.XmlPaths.Count==3,"OFF combines registry, older manifests and explicit requirement marker");
        Need(!discovered.XmlPaths.Any(p=>p.Contains("classic-EXT")||p.Contains("unknown-ordinary")),"Ordinary and uncataloged bases are not deny-listed");
        Need(GameDatabaseCatalog.Read(extraCatalog,Hash(extraCatalog),discovery,true,rules).XmlPaths.Count==0,"ON does not trust modern-only discovery as compatibility proof");
        string emptyRoot=Path.Combine(output,"off-empty-root");Directory.CreateDirectory(emptyRoot);
        string emptyCatalog=Path.Combine(emptyRoot,"catalog.json");
        File.WriteAllText(emptyCatalog,"{\"Schema\":1,\"Databases\":[]}");
        var noExclusions=GameDatabaseCatalog.Read(emptyCatalog,Hash(emptyCatalog),emptyRoot,false,null);
        Need(noExclusions.ExcludeMatches&&noExclusions.XmlPaths.Count==0,"OFF supports no exclusions without requiring any classic catalog entry");
        Console.WriteLine("PASS "+checks+" catalog/mode/hash/containment assertions; no game process opened");return 0;
        void Need(bool yes,string why){if(!yes)throw new Exception(why);checks++;}
    }
    private static string Hash(string path)=>Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path)));
}
