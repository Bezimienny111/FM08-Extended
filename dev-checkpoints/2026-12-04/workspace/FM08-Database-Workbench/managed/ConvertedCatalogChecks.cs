using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.Json.Nodes;
using FmLauncher;

internal static class ConvertedCatalogChecks
{
    static string Hash(byte[] bytes)=>Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant();
    static int Main(string[] args){try{
        string catalog=Path.GetFullPath(args[0]),root=Path.GetFullPath(args[1]),outdir=Path.GetFullPath(args[2]);Directory.CreateDirectory(outdir);int checks=0,negative=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        void Refuse(Action action){try{action();}catch(InvalidDataException){negative++;return;}throw new InvalidDataException("bad catalog accepted");}
        byte[] raw=File.ReadAllBytes(catalog);string digest=Hash(raw);var doc=JsonNode.Parse(raw)!;
        string rules=doc["Databases"]![0]!["RulesSha256"]!.GetValue<string>(),name=doc["Databases"]![0]!["Directory"]!.GetValue<string>();
        string expected=Path.Combine(root,name,name+".xml");
        var on=GameDatabaseCatalog.Read(catalog,digest,root,true,rules);
        Need(on.Mode=="EXT"&&!on.ExcludeMatches&&on.XmlPaths.SequenceEqual(new[]{expected},StringComparer.OrdinalIgnoreCase),"ON exact reviewed EXT path only");
        var off=GameDatabaseCatalog.Read(catalog,digest,root,false,null);
        Need(off.Mode=="CLASSIC"&&off.ExcludeMatches&&off.XmlPaths.SequenceEqual(new[]{expected},StringComparer.OrdinalIgnoreCase),"OFF modern-only deny list;not classic allow list");
        Refuse(()=>GameDatabaseCatalog.Read(catalog,new string('0',64),root,true,rules));
        Refuse(()=>GameDatabaseCatalog.Read(catalog,digest,root,true,new string('0',64)));
        string bad=Path.Combine(outdir,"bad-file-hash.candidate.json");doc["Databases"]![0]!["Files"]![0]!["Sha256"]=new string('0',64);byte[] wrong=System.Text.Encoding.UTF8.GetBytes(doc.ToJsonString());
        using(var stream=new FileStream(bad,FileMode.CreateNew))stream.Write(wrong);
        Refuse(()=>GameDatabaseCatalog.Read(bad,Hash(wrong),root,true,rules));
        var stillOff=GameDatabaseCatalog.Read(bad,Hash(wrong),root,false,null);
        Need(stillOff.ExcludeMatches&&stillOff.XmlPaths.SequenceEqual(new[]{expected},StringComparer.OrdinalIgnoreCase),"OFF must not validate old EXT hashes");
        Need(doc["Databases"]![0]!["Files"]!.AsArray().Count==46,"all final database pins");
        string result=JsonSerializer.Serialize(new{Status="PASS_ACTUAL_CONTROLLER_CONVERTED_CATALOG_ON_ALLOW_OFF_DENY_NOT_FM",Checks=checks,NegativeCases=negative,DatabaseFiles=46,GameStarted=false,ProcessMemoryAccess=false,ActiveCatalogChanged=false});
        using(var stream=new FileStream(Path.Combine(outdir,"RESULT.json"),FileMode.CreateNew))stream.Write(System.Text.Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;}}
}
