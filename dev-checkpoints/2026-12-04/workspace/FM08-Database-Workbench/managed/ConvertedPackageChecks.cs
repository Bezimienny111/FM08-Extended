using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class ConvertedPackageChecks
{
    static string Hash(string path)=>Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path)));
    static int Main(string[] args){try{
        string root=Path.GetFullPath(args[0]),data=Path.GetFullPath(args[1]);int checks=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        var store=new ConfigurationStore(Path.Combine(root,"FmLauncher.config.json"));
        if(args[3]=="prepare"){
            Need(!File.Exists(store.IniPath)&&!File.Exists(Path.Combine(root,"FmLauncher.config.json")),"Never overwrite existing configuration");
            var fresh=LauncherConfiguration.CreateDefault(Path.Combine(root,"game","stock","fm.exe"),new Resolution(1280,720));
            fresh.Language="pl";fresh.UserDataPath=data;fresh.ModernUefaEnabled=true;
            fresh.DisplayMode=DisplayMode.Window;fresh.MatchRulesEnabled=false;fresh.PanelInformationEnabled=false;
            fresh.PositionHighlightsEnabled=false;fresh.HiddenAttributesEnabled=false;fresh.TeamTalkReactionsEnabled=false;
            fresh.PaEnabled=false;fresh.NewgenPositionalShapingEnabled=false;fresh.LeagueReputationEnabled=false;
            fresh.LeagueDiagnosticsEnabled=false;fresh.LeagueChangesEnabled=false;fresh.AgingDelayEnabled=false;
            store.Save(fresh);
        }
        var config=store.Load()??throw new InvalidDataException("Configuration missing");ConfigurationValidator.Validate(config);
        Need(config.ModernUefaEnabled&&config.UserDataPath==data,"Whole module ON/native data path");
        Need(config.GamePath==Path.Combine(root,"game","stock","fm.exe"),"Owned stock game selected");
        Need(config.SchemaVersion==1&&config.Rules.Count==29&&!config.PaEnabled&&!config.NewgenPositionalShapingEnabled,"Existing schema/rules/PA retained");
        Need(!config.PanelInformationEnabled&&!config.TeamTalkReactionsEnabled&&!config.MatchRulesEnabled&&!config.LeagueChangesEnabled&&!config.LeagueReputationEnabled&&!config.LeagueDiagnosticsEnabled&&!config.AgingDelayEnabled,"No unrelated panel/runtime dependencies");
        Need(config.DisplayMode==DisplayMode.Window&&config.DisplayOverride,"Windowed test");
        using var outer=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(root,"UefaLauncherPackage.json")));
        var o=outer.RootElement;string catalog=Path.Combine(root,o.GetProperty("Catalog").GetProperty("Path").GetString()!);
        string digest=o.GetProperty("Catalog").GetProperty("Sha256").GetString()!,rules=o.GetProperty("RulesSha256").GetString()!;
        Need(UefaLauncherPackage.ReadOptional(root)!=null,"Actual package loader accepts relative pinned manifest");
        var on=GameDatabaseCatalog.Read(catalog,digest,Path.Combine(data,"db"),true,rules);
        var off=GameDatabaseCatalog.Read(catalog,digest,Path.Combine(data,"db"),false,null);
        Need(!on.ExcludeMatches&&on.XmlPaths.Count==1,"ON exactly one converted source");
        Need(off.ExcludeMatches&&off.XmlPaths.Any(p=>p==on.XmlPaths[0]),"OFF hides converted database;other classic entries untouched");
        Need(Hash(config.GamePath).Equals(o.GetProperty("GameSha256").GetString(),StringComparison.OrdinalIgnoreCase),"Stock game hash");
        Need(Hash(Path.Combine(root,"game","stock","data","updates","update-802","data","comps.efa")).Equals(o.GetProperty("ClassicResourcesSha256").GetString(),StringComparison.OrdinalIgnoreCase),"Original stock resources");
        var entry=typeof(LauncherConfiguration).Assembly.EntryPoint;
        Need(entry!=null&&entry.DeclaringType!.FullName=="FmLauncher.Program"&&entry.GetCustomAttributes(typeof(STAThreadAttribute),false).Length==1,"Existing GUI entry;never invoked");
        string result=JsonSerializer.Serialize(new{Status="PASS_ACTUAL_CONTROLLER_PACKAGE_CONFIG_AND_CATALOG_NOT_FM",Checks=checks,Schema=1,Rules=29,GameStarted=false,GuiOpened=false,ProcessMemoryAccess=false});
        using(var stream=new FileStream(args[2],FileMode.CreateNew))stream.Write(System.Text.Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
