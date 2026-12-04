using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;

namespace FmLauncher;

// Separate internal entry point. It does not read/write launcher settings or
// install skins and never launches a process until every declared input hashes.
internal static class UefaPrivateProgram
{
    private sealed record Input(string Path,string Sha256);
    private sealed record AnnualInput(Input ReferenceData,Input CountryRegistry,Input FirstDraw,
        Dictionary<int,int> InitialHolderTeams,Input? InitialDomesticResults=null);
    private sealed record ModernMoneyInput(Input Rates,Input Approval,Input RuntimeProof);
    private sealed record Deployment(int Schema,string Status,Input Game,Input Module,Input Seed,
        Input SeedJson,Input Helper,Input Resources,Dictionary<int,Input> Cups,string RulesSha256,
        string DatabaseSourceSha256,string Journals,string? Arguments,AnnualInput? Annual=null,ModernMoneyInput? ModernMoney=null);
    private static string Resolve(string root,Input item)
    {
        string path=System.IO.Path.GetFullPath(System.IO.Path.Combine(root,item.Path));
        using var file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.Read);
        if(!Convert.ToHexString(SHA256.HashData(file)).Equals(item.Sha256,StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Deployment input changed: "+item.Path);
        return path;
    }
    // The session owns the monitor and the one freshly created FM process.
    // A GUI host may keep Run on its dedicated worker; disposing the GUI alone
    // must never end this session while the game still needs companion I/O.
    internal sealed class OwnedSession : IDisposable
    {
        private readonly UefaPrivateController controller;
        private readonly UefaPrivateProcessOwner owner;
        private readonly StreamWriter output;
        private bool disposed;
        internal OwnedSession(UefaPrivateController controller,UefaPrivateProcessOwner owner,StreamWriter output)
        {this.controller=controller;this.owner=owner;this.output=output;}
        internal System.Diagnostics.Process Process=>owner.Process;
        internal string? Problem=>controller.Problem;
        internal void Run()
        {
            ObjectDisposedException.ThrowIf(disposed,this);
            controller.Run();
            if(!owner.Process.HasExited)
            {
                const string problem="UEFA monitor stopped; the game remains open with pending operations blocked. Close FM manually before restarting this session.";
                output.WriteLine(DateTime.UtcNow.ToString("O")+" "+problem);
                Console.Error.WriteLine(problem);
                // Do not retry a failed held transaction or silently discard
                // ownership. The user closes the game; no automatic shutdown.
                while(!owner.Process.HasExited)System.Threading.Thread.Sleep(100);
            }
        }
        public void Dispose()
        {
            if(disposed)return;
            // A live game still depends on its save/load/annual/money monitor.
            // Refuse silent abandonment; do not close or terminate the game.
            if(!owner.Process.HasExited)throw new InvalidOperationException("UEFA session still owns a running FM process; keep its monitor alive");
            disposed=true;
            try{controller.Dispose();}finally{try{owner.Dispose();}finally{output.Dispose();}}
        }
    }

    public static int Main(string[] args)
    {
        try
        {
            if(args.Length!=1)throw new ArgumentException("Usage: dotnet UefaPrivate.dll <private-deployment.json>");
            using var session=Start(args[0]);
            session.Run();return 0;
        }
        catch(Exception error){Console.Error.WriteLine(error.GetBaseException().ToString());return 1;}
    }

    // Validates every deployment input before creating the sole child. The
    // optional callback prepares ordinary features on that SAME fresh helper
    // before its first Resume; no second GameLauncher.Launch call is involved.
    internal static OwnedSession Start(string deploymentPath,Action<object>? prepareOwnedSuspended=null,bool dpiAware=false,
        Action<UefaPrivateProcessOwner>? prepareNativeEntry=null,Func<(uint Begin,uint End)>? loadObservers=null,
        string? argumentsOverride=null, string? intakeModule=null)
    {
        StreamWriter? output=null;UefaPrivateController? controller=null;UefaPrivateProcessOwner? process=null;
        try
        {
            string manifest=System.IO.Path.GetFullPath(deploymentPath),root=System.IO.Path.GetDirectoryName(manifest)!;
            var config=JsonSerializer.Deserialize<Deployment>(File.ReadAllBytes(manifest))??throw new InvalidDataException("Missing deployment");
            if(config.Schema is not (1 or 2 or 3)||config.Status!=(config.Schema==3?"PRIVATE_FULL_QUALIFICATION_MODERN_MONEY_USER_TEST_PACKAGE":
                config.Schema==2?"PRIVATE_FULL_QUALIFICATION_USER_TEST_PACKAGE":"INTERNAL_DIAGNOSTIC_NOT_USER_TEST_PACKAGE")
                ||!config.Cups.Keys.Order().SequenceEqual(new[]{1301394,1301396,99000001}))
                throw new InvalidDataException("Unsupported or incomplete three-cup private deployment");
            if((config.Schema>=2)!=(config.Annual is not null)||(config.Schema==3)!=(config.ModernMoney is not null))
                throw new InvalidDataException("Full qualifying and modern money require their explicit versioned source configuration");
            string game=Resolve(root,config.Game),module=Resolve(root,config.Module),seed=Resolve(root,config.Seed),
                json=Resolve(root,config.SeedJson),helper=Resolve(root,config.Helper);
            _=Resolve(root,config.Resources);
            var cups=config.Cups.ToDictionary(p=>p.Key,p=>Resolve(root,p.Value));
            byte[]? modernRates=null,modernApproval=null;
            if(config.ModernMoney is { } money){
                modernRates=File.ReadAllBytes(Resolve(root,money.Rates));modernApproval=File.ReadAllBytes(Resolve(root,money.Approval));
                _=UefaModernFinancePolicy.Read(modernRates,modernApproval,money.Rates.Sha256,money.Approval.Sha256);
                using var proof=JsonDocument.Parse(File.ReadAllBytes(Resolve(root,money.RuntimeProof)));var verified=proof.RootElement;
                string ReadPin(string key)=>verified.GetProperty(key).GetString()??throw new InvalidDataException("Missing modern runtime proof: "+key);
                string selfHash=Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(typeof(UefaPrivateProgram).Assembly.Location)));
                if(ReadPin("Status")!="PASS_OWNED_MODERN_RUNTIME_BINDINGS_NOT_FM"||ReadPin("NativeDispatch")!="PASS"||ReadPin("ManagedMoneySaveLoad")!="PASS"
                    ||!ReadPin("NativeDllSha256").Equals(config.Module.Sha256,StringComparison.OrdinalIgnoreCase)
                    ||!ReadPin("ControllerSha256").Equals(selfHash,StringComparison.OrdinalIgnoreCase)
                    ||!ReadPin("RatesSha256").Equals(money.Rates.Sha256,StringComparison.OrdinalIgnoreCase)
                    ||!ReadPin("ApprovalSha256").Equals(money.Approval.Sha256,StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Modern runtime proof differs from the actual compiled controller/native/policy pair");
            }
            byte[]? registry=null;UefaAccessList? access=null;UefaCoefficientPolicy? coefficientPolicy=null;UefaFirstDrawCoefficients? firstDraw=null;UefaInitialDomesticResults? initialDomestic=null;
            if(config.Annual is { } annual){
                byte[] reference=File.ReadAllBytes(Resolve(root,annual.ReferenceData));
                registry=File.ReadAllBytes(Resolve(root,annual.CountryRegistry));
                if(!annual.CountryRegistry.Sha256.Equals(UefaAnnualInputSnapshot.ReviewedRegistrySha256,StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Annual source registry is not the reviewed53-association map");
                access=UefaAccessList.Parse(System.Text.Encoding.UTF8.GetString(reference));coefficientPolicy=UefaCoefficientPolicy.LoadPinned(reference);
                firstDraw=new(File.ReadAllBytes(Resolve(root,annual.FirstDraw)),annual.FirstDraw.Sha256);
                if(annual.InitialDomesticResults is null)
                    throw new InvalidDataException("Full qualifying package requires explicitly sourced initial domestic results; universal reputation fallback is not an initial dataset");
                initialDomestic=new(File.ReadAllBytes(Resolve(root,annual.InitialDomesticResults)),annual.InitialDomesticResults.Sha256);
                if(access.SourceRecordSha256!=UefaSeasonAccessPlanner.ReviewedByeAccessRecordSha256
                    ||annual.InitialHolderTeams is null||!annual.InitialHolderTeams.Keys.Order().SequenceEqual(new[]{1301394,1301396,99000001})
                    ||annual.InitialHolderTeams.Values.Any(u=>u<=0)||annual.InitialHolderTeams.Values.Distinct().Count()!=3)
                    throw new InvalidDataException("Missing reviewed access policy or explicit three initial titleholders");
            }
            if(config.RulesSha256.Length!=64||config.DatabaseSourceSha256.Length!=64)
                throw new InvalidDataException("Missing rules/database identity");
            string journal=System.IO.Path.GetFullPath(System.IO.Path.Combine(root,config.Journals));
            Directory.CreateDirectory(journal);
            output=new(new FileStream(System.IO.Path.Combine(journal,"owner-"+DateTime.UtcNow.ToString("yyyyMMdd-HHmmssfff")+".log"),FileMode.CreateNew)){AutoFlush=true};
            void Log(string text){string row=DateTime.UtcNow.ToString("O")+" "+text;output.WriteLine(row);Console.WriteLine(row);}
            Log("Internal three-cup diagnostic; no public launcher settings are changed");
            var baseline=new UefaPrivateSeedState(json,cups,File.ReadAllBytes(seed));
            process=UefaPrivateProcessOwner.Start(game,module,config.Module.Sha256,seed,config.Seed.Sha256,helper,argumentsOverride??config.Arguments,owner=>{
                prepareNativeEntry?.Invoke(owner);
                if(config.Schema==1){controller=UefaPrivateController.Arm(owner,baseline,config.RulesSha256,config.DatabaseSourceSha256,journal,Log,
                    diagnosticObservers:loadObservers?.Invoke()??default);return;}
                if(config.Schema==3){
                    uint at=owner.Export("fm08_uefa_supercup_initial_seed");byte[] template=owner.Read(at,72);
                    if(template.Length!=72||BitConverter.ToUInt32(template)!=1||BitConverter.ToUInt32(template,4)!=72
                        ||template.AsSpan(8).IndexOfAnyExcept((byte)0)>=0)
                        throw new InvalidDataException("Unexpected or already configured Super Cup initial input");
                    byte[] input=initialDomestic!.SuperCupInitialInput();owner.Write(at,input);
                    if(!owner.Read(at,input.Length).AsSpan().SequenceEqual(input))
                        throw new InvalidDataException("Super Cup initial source write/readback differs");
                    Log("Reviewed Super Cup initial source configured for native2006/2025-26 and2007/2026-27 before game entry");
                }
                UefaAnnualNativeOwnerSource? source=null;UefaPrivateCoefficientLoad? loadedCoefficients=null;
                UefaPrivateSummaryPublisher? summary=config.Schema==3?new(owner.Read,owner.Write,
                    owner.Export("fm08_uefa_summary_publication"),access!,UefaPrivateSummaryPublisher.SavedPolish):null;
                UefaAnnualNativeOwnerSource CreateSource()=>new(owner.Read,owner.Write,owner.Export("fm08_uefa_annual_boundary_control"),
                    owner.Export("fm08_uefa_coefficient_owner_control"),registry!,access!,coefficientPolicy!,owner.ProcessId,UefaPrivateProcessOwner.GameSha256,
                    context=>controller!.AssertAnnualContext(context),
                    context=>initialDomestic!.ReadInitialTitleholders(context.Request.TargetYear,config.Annual!.InitialHolderTeams),
                    context=>context.Request.TargetYear-1,
                    retainedTables:context=>controller!.RetainedDomesticTables(context),
                    firstDrawCoefficients:firstDraw,nativeOwnerAbi:2,initialDomesticResults:initialDomestic,
                    domesticSnapshotObserved:snapshot=>controller!.SeedDomesticInput(snapshot));
                bool FinishLoad(UefaDomainState state,byte[] header){
                    if(loadedCoefficients is null)throw new InvalidOperationException("Matched coefficient load source is not armed");
                    if(!loadedCoefficients.Poll(state,header))return false;
                    controller!.AssertLoadedCoefficientContext(state,header);
                    var domestic=UefaAnnualNativeInputReader.ReadSnapshot(owner.Read,registry!,owner.ProcessId,
                        BitConverter.ToUInt32(header,32),UefaPrivateProcessOwner.GameSha256);
                    controller.AssertLoadedCoefficientContext(state,header);
                    controller.SeedDomesticInput(domestic,BitConverter.ToUInt32(header,24));
                    summary?.Publish(state.Seeding,BitConverter.ToUInt32(header,24),BitConverter.ToUInt32(header,28),
                        ()=>controller.AssertLoadedCoefficientContext(state,header));
                    source=CreateSource();Log("Authenticated coefficient cache ready after load; annual source starts a new native lifecycle");return true;
                }
                controller=UefaPrivateController.Arm(owner,baseline,config.RulesSha256,config.DatabaseSourceSha256,journal,Log,
                    context=>(source??throw new InvalidOperationException("Actual annual source is not armed")).Prepare(context),
                    config.Schema==3?7u:3u,FinishLoad,modernRates,modernApproval,config.Schema==3?context=>{
                        controller!.AssertMoneyContext(context.Request);
                        var snapshot=UefaAnnualNativeInputReader.ReadSnapshot(owner.Read,registry!,owner.ProcessId,context.Request.PackedDate,UefaPrivateProcessOwner.GameSha256);
                        controller.AssertMoneyContext(context.Request);return snapshot;
                    }:null,summary is null?null:summary.Publish,loadObservers?.Invoke()??default,annualRankInfo:config.Schema==3);
                source=CreateSource();loadedCoefficients=new(owner.Read,owner.Write,owner.Export(config.Schema==3?
                    "fm08_uefa_private_modern_load_control":"fm08_uefa_private_world_load_control"),
                    owner.Export("fm08_uefa_coefficient_owner_control"),registry!,owner.ProcessId,coefficientPolicy!,controller.AssertLoadedCoefficientContext,config.Schema==3);
                Log("Full first-season/annual qualifiers selected; native FM08 histories retained, external first draw only");
            },Log,prepareOwnedSuspended,dpiAware,intakeModule);
            return new OwnedSession(controller!,process,output);
        }
        catch(Exception error)
        {
            string text=error.GetBaseException().ToString();output?.WriteLine(text);
            // Failed starts are reported, not automatically terminated. After
            // successful Start ownership transfers to the live session above.
            try{controller?.Dispose();}finally{try{process?.Dispose();}finally{output?.Dispose();}}
            throw;
        }
    }
}
