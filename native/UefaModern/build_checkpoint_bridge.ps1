param(
    [string]$Workspace = 'J:\FM08dev',
    [Parameter(Mandatory = $true)][string]$NativeBuild
)
$ErrorActionPreference = 'Stop'
$root = Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117'
$output = Join-Path $root ('COMPANION\native-bridge-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff'))
if (Test-Path -LiteralPath $output) { throw 'Refusing existing bridge output' }
New-Item -ItemType Directory -Path $output | Out-Null
$csc = 'C:\Program Files\dotnet\sdk\8.0.403\Roslyn\bincore\csc.dll'
$references = 'C:\Program Files\dotnet\packs\Microsoft.NETCore.App.Ref\8.0.10\ref\net8.0'
$sources = @('UefaStateEnvelope.cs','UefaDomainState.cs','UefaDomainCodec.cs','UefaStatePublisher.cs','UefaCompanionStore.cs','UefaNativeSaveTracker.cs','UefaSaveSession.cs','UefaNativeRuntimeImage.cs','UefaNativeCheckpointBridge.cs') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\' + $_) }
$sources += @('DomainChecks.cs','PublisherChecks.cs','SaveSessionChecks.cs','NativeCheckpointBridgeChecks.cs') | ForEach-Object { Join-Path $Workspace ('FmLauncher\tests\UefaStateEnvelope.Checks\' + $_) }
$sources += @('NativeCode.cs','UefaCompetitionPatch.cs','UefaPrivateBootstrapPatch.cs') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\' + $_) }
$sources += @('UefaPrivatePeImage.cs','UefaPrivateProcessOwner.cs','UefaPrivateTransportReader.cs') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\' + $_) }
$sources += @('UefaPrivateSeedState.cs','UefaPrivateSaveMonitor.cs') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\' + $_) }
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateWorldIdentity.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateAnnualTransport.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateAnnualMonitor.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateMoneyTransport.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateMoneyMonitor.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\AnnualTransportChecks.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\AnnualOwnerMonitorChecks.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeCalendarImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeCalendarImageChecks.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualInputSnapshot.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualNativeInputReader.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualNativeProvider.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaCoefficientPolicy.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaCoefficientSeasonAccounting.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\AnnualInputSnapshotChecks.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeAnnualProviderChecks.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFinanceImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeCoefficientInitImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeScoreArchiveImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeCoefficientProjectionImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaCoefficientProjectionReceipts.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualNativeOwnerSource.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFinanceStateImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeWorldImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFinance2Image.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeWorld4Image.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaModernFinancePolicy.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaModernFinancialFacts.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaInitialDomesticResults.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeFinanceStateImageChecks.cs'
$sources += @('UefaPrivateLoadPatch.cs','UefaPrivateLoadMonitor.cs','UefaPrivateController.cs') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\' + $_) }
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\PrivateBootstrapCases.cs'
$sources += @('UefaSaveBarrierPatch.cs','UefaSaveProbePatch.cs') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\' + $_) }
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\SaveBarrierCases.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\PrivateSaveMonitorChecks.cs'
$globalUsings = Join-Path $output 'GlobalUsings.cs'
'global using System; global using System.Collections.Generic; global using System.Linq;' | Set-Content -LiteralPath $globalUsings -Encoding UTF8
$sources += $globalUsings
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaQualificationPlan.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeQualifyingImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFullImage.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaDomesticQualification.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAccessList.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAccessRebalancer.cs'
$sources += Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaSeasonAccessPlanner.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\AccessRebalanceChecks.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\SeasonAccessChecks.cs'
$sources += Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\QualificationChecks.cs'
$runtime = '{"runtimeOptions":{"tfm":"net8.0","framework":{"name":"Microsoft.NETCore.App","version":"8.0.10"}}}'
$sourcePins = [ordered]@{}
foreach ($source in ($sources + @($PSCommandPath))) { $sourcePins[$source] = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant() }
$sourcePins | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $output 'SOURCES_BEFORE.json') -Encoding UTF8
foreach ($main in @('NativeCheckpointBridgeChecks','UefaDomainChecks','UefaSaveBarrierCases','NativeAnnualProviderChecks')) {
    $assembly = Join-Path $output ($main + '.dll')
    $arguments = @('/nologo','/target:exe','/langversion:12','/nullable:enable','/warnaserror+',('/main:' + $main),('/out:"' + $assembly + '"'))
    $arguments += Get-ChildItem -LiteralPath $references -Filter '*.dll' | ForEach-Object { '/r:"' + $_.FullName + '"' }
    $arguments += $sources | ForEach-Object { '"' + $_ + '"' }
    $response = Join-Path $output ($main + '.rsp')
    $arguments | Set-Content -LiteralPath $response -Encoding UTF8
    & dotnet $csc ('@' + $response)
    if ($LASTEXITCODE -ne 0) { throw ('Bridge compilation failed: ' + $main) }
    $runtime | Set-Content -LiteralPath (Join-Path $output ($main + '.runtimeconfig.json')) -Encoding UTF8
}
$trace = (Get-Content -LiteralPath (Join-Path $root 'COMPANION\NATIVE_SAVE_F_VERIFICATION.json') -Raw | ConvertFrom-Json).Log
$bridgeOutput = & dotnet (Join-Path $output 'NativeCheckpointBridgeChecks.dll') $NativeBuild (Join-Path $output 'samples') $trace (Join-Path $Workspace 'fm.exe') $root 2>&1
$bridgeExit = $LASTEXITCODE
$bridgeOutput | Set-Content -LiteralPath (Join-Path $output 'bridge-checks.log') -Encoding UTF8
$bridgeOutput | Write-Output
if ($bridgeExit -ne 0) { throw 'Native/managed checkpoint bridge checks failed' }
$regression = & dotnet (Join-Path $output 'UefaDomainChecks.dll') (Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\test\ini_generic\openfm07_comps_2024.dat') (Join-Path $output 'regression') $trace $NativeBuild 2>&1
$regressionExit = $LASTEXITCODE
$regression | Set-Content -LiteralPath (Join-Path $output 'domain-regression.log') -Encoding UTF8
$regression | Write-Output
if ($regressionExit -ne 0) { throw 'Existing domain/publisher/session regression failed' }
$providerRoot = Join-Path $Workspace 'FmLauncher\data\research\UEFA_ANNUAL_INPUT_BINDINGS_20261119'
$initialRoot = Join-Path $root 'initial-qualifying-20261119-164020\owned-20261119-164658708\annual-seeded'
$providerOutput = & dotnet (Join-Path $output 'NativeAnnualProviderChecks.dll') (Join-Path $output 'actual-provider') `
    (Join-Path $providerRoot 'native-managed-reader\OWNED_MEMORY.json') `
    (Join-Path $root 'annual-input-read-20261119-142757423593\SNAPSHOT.json') `
    (Join-Path $providerRoot 'native-role-registry\COUNTRY_ROLE_REGISTRY_53.json') `
    (Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\test\ini_generic\openfm07_comps_2024.dat') `
    (Join-Path $initialRoot 'full-final-2007.bin') (Join-Path $initialRoot 'snapshot-initial.bin') 2>&1
$providerExit = $LASTEXITCODE
$providerOutput | Set-Content -LiteralPath (Join-Path $output 'provider-checks.log') -Encoding UTF8
$providerOutput | Write-Output
if ($providerExit -ne 0) { throw 'Actual provider/approved BYE/initial EPS checks failed' }
$nativeOutput = & (Join-Path $NativeBuild 'NativeHostChecks.exe') restore-file (Join-Path $output 'samples\managed-native-restore.bin') 2>&1
$nativeExit = $LASTEXITCODE
$nativeOutput | Set-Content -LiteralPath (Join-Path $output 'native-roundtrip.log') -Encoding UTF8
$nativeOutput | Write-Output
if ($nativeExit -ne 0) { throw 'Independent x86 restore of managed companion image failed' }
$caseFolder = Join-Path $output 'save-gate-cases'
& dotnet (Join-Path $output 'UefaSaveBarrierCases.dll') $caseFolder
if ($LASTEXITCODE -ne 0) { throw 'Save gate case generation failed' }
$fixtureSource = Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\SaveBarrierFixture.cs'
$fixture = Join-Path $output 'SaveBarrierFixture.exe'
& 'C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe' /nologo /platform:x86 ('/out:' + $fixture) $fixtureSource
if ($LASTEXITCODE -ne 0) { throw 'Owned x86 save gate fixture compilation failed' }
foreach ($case in (Get-ChildItem -LiteralPath $caseFolder -Filter '*.case')) {
    & $fixture $case.FullName
    if ($LASTEXITCODE -ne 0) { throw ('Owned x86 gate execution failed: ' + $case.Name) }
}
$hashes = [ordered]@{}
foreach ($source in ($sources + @($PSCommandPath))) {
    $hashes[$source] = (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($hashes[$source] -ne $sourcePins[$source]) { throw ('Source changed during bridge checks; outputs preserved, PASS withheld: ' + $source) }
}
[ordered]@{ Status='PASS_OWNED_NATIVE_MANAGED_COMPANION_NATIVE_NOT_FM'; NativeBuild=$NativeBuild; Sources=$hashes; Gameplay='NOT_RUN'; Installation='NOT_INSTALLED' } | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output
