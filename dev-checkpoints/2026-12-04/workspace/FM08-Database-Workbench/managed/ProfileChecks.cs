using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Text;
using System.Text.Json;
using System.Security.Cryptography;
using FmLauncher;

internal static class ProfileChecks {
 static int Main(string[] args) {try {
  if(args.Length!=1)throw new ArgumentException("Expected one target package directory");
  string root=Path.GetFullPath(args[0]);
  if(UefaLauncherPackage.ReadOptional(root) is null)throw new InvalidDataException("Missing whole-module package");
  using var outer=JsonDocument.Parse(File.ReadAllBytes(Path.Combine(root,"UefaLauncherPackage.json")));
  string deployment=Path.GetFullPath(Path.Combine(root,outer.RootElement.GetProperty("ModernDeployment").GetProperty("Path").GetString()!));
  using var doc=JsonDocument.Parse(File.ReadAllBytes(deployment));var d=doc.RootElement;
  string Resolve(JsonElement pin) {
   string path=Path.GetFullPath(Path.Combine(root,pin.GetProperty("Path").GetString()!));
   using var stream=File.OpenRead(path);string hash=Convert.ToHexString(SHA256.HashData(stream));
   if(!hash.Equals(pin.GetProperty("Sha256").GetString(),StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Input pin mismatch");
   return path;
  }
  var annual=d.GetProperty("Annual");var money=d.GetProperty("ModernMoney");
  string referencePath=Resolve(annual.GetProperty("ReferenceData"));byte[] reference=File.ReadAllBytes(referencePath);
  var access=UefaAccessList.Parse(Encoding.UTF8.GetString(reference));
  if(access.SourceRecordSha256!=UefaSeasonAccessPlanner.ReviewedByeAccessRecordSha256)throw new InvalidDataException("Unreviewed access record");
  _=UefaCoefficientPolicy.LoadPinned(reference);
  var registry=annual.GetProperty("CountryRegistry");_=Resolve(registry);
  if(!registry.GetProperty("Sha256").GetString()!.Equals(UefaAnnualInputSnapshot.ReviewedRegistrySha256,StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("Unreviewed53-association registry");
  var draw=annual.GetProperty("FirstDraw");_=new UefaFirstDrawCoefficients(File.ReadAllBytes(Resolve(draw)),draw.GetProperty("Sha256").GetString()!);
  var domestic=annual.GetProperty("InitialDomesticResults");
  var initial=new UefaInitialDomesticResults(File.ReadAllBytes(Resolve(domestic)),domestic.GetProperty("Sha256").GetString()!);
  byte[] supercup=initial.SuperCupInitialInput();
  var rates=money.GetProperty("Rates");var approval=money.GetProperty("Approval");
  _=UefaModernFinancePolicy.Read(File.ReadAllBytes(Resolve(rates)),File.ReadAllBytes(Resolve(approval)),rates.GetProperty("Sha256").GetString()!,approval.GetProperty("Sha256").GetString()!);
  var cups=d.GetProperty("Cups").EnumerateObject().ToDictionary(p=>int.Parse(p.Name),p=>Resolve(p.Value));
  var seed=new UefaPrivateSeedState(Resolve(d.GetProperty("SeedJson")),cups,File.ReadAllBytes(Resolve(d.GetProperty("Seed"))));
  // An in-memory technical key validates the frozen graph, not an FM career.
  _=seed.Create(new UefaWorldKey(1,0,2007,0,new string('a',64),new[]{1301394,1301396,99000001}));
  Console.WriteLine(JsonSerializer.Serialize(new{status="PASS_REUSED_MANAGED_INPUT_VALIDATORS_NOT_FM",wholeModuleManifest=true,reviewedAccessAndCoefficientPolicy=true,
   reviewedCountryRegistry=true,firstDraw=true,initialDomesticAndBothSuperCupSeasons=supercup.Length==72,modernMoney=true,seedJsonBinaryAndXmlGraph=true,
   seedYear=seed.Season,gameStarted=false,processMemoryAccess=false}));return 0;
 }catch(Exception e){Console.Error.WriteLine(e.GetBaseException());return 1;} }
}
