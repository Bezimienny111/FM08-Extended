param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$output=Join-Path $Workspace ('FmLauncher\data\research\UEFA_MODERN_PORT_20261117\private-controller-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $output -ErrorAction Stop | Out-Null
$names=@('NativeCode','UefaStateEnvelope','UefaDomainState','UefaDomainCodec','UefaStatePublisher','UefaCompanionStore','UefaNativeSaveTracker','UefaSaveSession','UefaNativeRuntimeImage','UefaNativeCheckpointBridge','UefaCompetitionPatch','UefaPrivateBootstrapPatch','UefaPrivatePeImage','UefaPrivateProcessOwner','UefaPrivateTransportReader','UefaPrivateSeedState','UefaPrivateSaveMonitor','UefaPrivateWorldIdentity','UefaPrivateLoadPatch','UefaPrivateLoadMonitor','UefaPrivateController','UefaSaveBarrierPatch','UefaSaveProbePatch','UefaPrivateProgram')
$sources=$names | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\'+$_+'.cs') }
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeQualifyingImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFullImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateAnnualTransport.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateAnnualMonitor.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateMoneyTransport.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaPrivateMoneyMonitor.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeCalendarImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualInputSnapshot.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualNativeInputReader.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualNativeProvider.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaCoefficientPolicy.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaCoefficientSeasonAccounting.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFinanceImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeCoefficientInitImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeScoreArchiveImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeCoefficientProjectionImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaCoefficientProjectionReceipts.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaAnnualNativeOwnerSource.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFinanceStateImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeWorldImage.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeFinance2Image.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaNativeWorld4Image.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaModernFinancePolicy.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaModernFinancialFacts.cs'
$sources+=Join-Path $Workspace 'FmLauncher\src\FmLauncher\UefaInitialDomesticResults.cs'
$sources+=@('UefaDomesticTableRetention','UefaAllocationDisplay','UefaAllocationSummaryImage','UefaPrivateSummaryPublisher','UefaDomesticRulesImage') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\'+$_+'.cs') }
$sources+=@('UefaQualificationPlan','UefaDomesticQualification','UefaAccessList','UefaAccessRebalancer','UefaSeasonAccessPlanner') | ForEach-Object { Join-Path $Workspace ('FmLauncher\src\FmLauncher\'+$_+'.cs') }
$usings=Join-Path $output 'GlobalUsings.cs'
'global using System; global using System.Collections.Generic; global using System.Linq;' | Set-Content -LiteralPath $usings -Encoding UTF8
$sources+= $usings
$sourcePins=[ordered]@{}
foreach($source in $sources){$sourcePins[$source]=(Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash}
$arguments=@('/nologo','/target:exe','/langversion:12','/nullable:enable','/warnaserror+','/main:FmLauncher.UefaPrivateProgram',('/out:"'+(Join-Path $output 'UefaPrivate.dll')+'"'))
$arguments+=Get-ChildItem -LiteralPath 'C:\Program Files\dotnet\packs\Microsoft.NETCore.App.Ref\8.0.10\ref\net8.0' -Filter '*.dll' | ForEach-Object { '/r:"'+$_.FullName+'"' }
$arguments+=$sources | ForEach-Object { '"'+$_+'"' }
$response=Join-Path $output 'compile.rsp'
$arguments | Set-Content -LiteralPath $response -Encoding UTF8
& dotnet 'C:\Program Files\dotnet\sdk\8.0.403\Roslyn\bincore\csc.dll' ('@'+$response)
if($LASTEXITCODE -ne 0){throw 'Private controller compilation failed'}
foreach($source in $sources){if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $sourcePins[$source]){throw ('Source changed during controller build; outputs preserved, BUILD withheld: '+$source)}}
'{"runtimeOptions":{"tfm":"net8.0","frameworks":[{"name":"Microsoft.NETCore.App","version":"8.0.10"},{"name":"Microsoft.WindowsDesktop.App","version":"8.0.10"}]}}' | Set-Content -LiteralPath (Join-Path $output 'UefaPrivate.runtimeconfig.json') -Encoding UTF8
[ordered]@{Status='BUILT_NOT_STARTED'; Sources=@($sources | ForEach-Object { [ordered]@{Path=$_;Sha256=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash} })} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'BUILD.json') -Encoding UTF8
$output
