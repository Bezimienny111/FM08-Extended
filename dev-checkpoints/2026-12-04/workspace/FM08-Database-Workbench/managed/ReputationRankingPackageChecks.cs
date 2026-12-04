using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

// Read-only admission checks in the exact copied controller. Never launches FM.
internal static class ReputationRankingPackageChecks
{
    static int Main(string[] args)
    {
        if(args.Length!=3)throw new ArgumentException("package database-root new-result");
        string root=Path.GetFullPath(args[0]),db=Path.GetFullPath(args[1]);int checks=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        using var outer=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(root,"UefaLauncherPackage.json")));
        using var dep=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(root,"uefa-deployment.json")));
        var o=outer.RootElement;var d=dep.RootElement;
        string rules=o.GetProperty("RulesSha256").GetString()!;
        const string old="be3569c66bea24488514224cc0f92f483a0670983d1c8fb5c5f7454a485813d7";
        Need(rules!=old&&rules==d.GetProperty("RulesSha256").GetString(),"New rule identity;old saves remain distinct");
        Need(UefaLauncherPackage.ReadOptional(root)!=null,"Actual whole-module package parser");
        string path=Path.Combine(root,o.GetProperty("Catalog").GetProperty("Path").GetString()!);
        string pin=o.GetProperty("Catalog").GetProperty("Sha256").GetString()!;
        var on=GameDatabaseCatalog.Read(path,pin,db,true,rules);
        Need(!on.ExcludeMatches&&on.XmlPaths.Count==1,"Exactly one reviewed EXT database");
        Need(Path.GetFileName(Path.GetDirectoryName(on.XmlPaths[0]))=="TEST_X54EXT","Existing X54EXT selected;no new DB edits");
        var off=GameDatabaseCatalog.Read(path,pin,db,false,null);
        Need(off.ExcludeMatches&&off.XmlPaths.Contains(on.XmlPaths[0]),"OFF still excludes modern source");
        bool refused=false;
        try{_=GameDatabaseCatalog.Read(path,pin,db,true,old);}catch(InvalidDataException){refused=true;}
        Need(refused,"Old rules cannot silently admit new ranking catalog");
        string exe=Path.GetFullPath(Path.Combine(root,d.GetProperty("Game").GetProperty("Path").GetString()!));
        Need(Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(exe))).Equals(o.GetProperty("GameSha256").GetString(),StringComparison.OrdinalIgnoreCase),"Original game unchanged");
        var report=new{Status="PASS_ACTUAL_CONTROLLER_RANKING_TRIAL_PACKAGE_CATALOG_NOT_FM",Checks=checks,
            Database="TEST_X54EXT",RulesSha256=rules,OldRulesRefused=true,GameStarted=false,DatabaseWrites=0,SaveWrites=0};
        using var stream=new FileStream(args[2],FileMode.CreateNew);
        JsonSerializer.Serialize(stream,report,new JsonSerializerOptions{WriteIndented=true});
        Console.WriteLine(JsonSerializer.Serialize(report));return 0;
    }
}
