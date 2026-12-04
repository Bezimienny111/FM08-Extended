param([Parameter(Mandatory=$true)][string]$NativeBuild,[string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$tests=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks'
$finance=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_FINANCE_20261120'
$output=Join-Path $finance ('stage-dispatch-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfffffff'))
New-Item -ItemType Directory -Path $output | Out-Null
$output | Set-Content -LiteralPath (Join-Path $finance 'ACTIVE_MODERN_STAGE_DISPATCH_CHECK.txt') -Encoding UTF8
$fixture=Get-Content -LiteralPath (Join-Path $tests 'NativeFinancialWorldChecks.c') -Raw
$fixture.Substring(0,$fixture.IndexOf('int main(')) | Set-Content -LiteralPath (Join-Path $output 'OwnedFinancialFixture.inc') -Encoding UTF8
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$compiler=Join-Path $msvc 'bin\Hostx64\x86\cl.exe';$linker=Join-Path $msvc 'bin\Hostx64\x86\link.exe'
Copy-Item -LiteralPath (Join-Path $NativeBuild 'Fm08UefaDraw.dll') -Destination (Join-Path $output 'Fm08UefaDraw.dll')
$pins=[ordered]@{}
foreach($file in @('NativeStagePaymentChecks','NativeStageFallbackChecks')){
    $path=Join-Path $tests ($file+'.c');$pins[$path]=(Get-FileHash -LiteralPath $path).Hash
    & $compiler /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$output) ('/I'+$module) ('/I'+$tests) ('/I'+(Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\src')) ('/Fo'+(Join-Path $output ($file+'.obj'))) $path
    if($LASTEXITCODE -ne 0){throw ('Compile '+$file)}
}
$names=@('Fm08UefaPrivateInstall','Fm08UefaFinancialWorld','Fm08UefaFinance','Fm08UefaFinanceState','Fm08UefaWorld','Fm08UefaQualifying','Fm08UefaBracket','Fm08UefaAnnualBoundary','Fm08UefaCoefficientInit','Fm08UefaCoefficientProjection','Fm08UefaCoefficientOwner','Fm08UefaCoefficientRollover','Fm08UefaScore','Fm08UefaPickerView','Fm08UefaPickerLabels','Fm08UefaPickerBinding','Fm08UefaPickerTransport','Fm08UefaPickerNative','Fm08UefaAllocationView','Fm08UefaAllocationTransport','Fm08UefaAllocationNative','Fm08UefaPhaseDisplay','Fm08UefaPhaseDisplayNative','Fm08UefaSummaryImage','Fm08UefaSummaryTransport','Fm08UefaSummaryCache','Fm08UefaSummaryNative','Fm08UefaDomesticRulesImage','Fm08UefaDomesticRules','Fm08UefaDomesticRulesNative','Fm08UefaMenu','Fm08UefaMenuNative','Fm08UefaHistory','Fm08UefaHistoryNative','Fm08UefaSuperCup','Fm08UefaSuperCupBinding','Fm08UefaSuperCupNative')
$names+=@('Fm08UefaClubInfo','Fm08UefaClubInfoNative')
$objects=$names | ForEach-Object {Join-Path $NativeBuild ($_+'.obj')}
& $linker /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+(Join-Path $output 'Stage.exe')) (Join-Path $output 'NativeStagePaymentChecks.obj') $objects (Join-Path $NativeBuild 'Fm08UefaDraw.lib') kernel32.lib
if($LASTEXITCODE -ne 0){throw 'Stage dispatch link failed'}
& $linker /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+(Join-Path $output 'Scope.exe')) (Join-Path $output 'NativeStageFallbackChecks.obj') kernel32.lib
if($LASTEXITCODE -ne 0){throw 'Scope link failed'}
$initial=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117\initial-qualifying-20261119-164020\owned-20261119-164658708\initial-success'
$closed=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117\native-draw-20261119-154709445\annual-seeded\full-next-finals-2008.bin'
$stage=& (Join-Path $output 'Stage.exe') $closed (Join-Path $initial 'initial-pending.bin') (Join-Path $initial 'initial-qualified.bin') (Join-Path $initial 'initial-active.bin') $output 2>&1
$code=$LASTEXITCODE;$stage | Set-Content -LiteralPath (Join-Path $output 'stage.log') -Encoding UTF8;$stage | Write-Output
if($code -ne 0){throw 'Stage dispatch checks failed'}
$scope=& (Join-Path $output 'Scope.exe') (Join-Path $output 'Fm08UefaDraw.dll') 2>&1
$code=$LASTEXITCODE;$scope | Set-Content -LiteralPath (Join-Path $output 'scope.log') -Encoding UTF8;$scope | Write-Output
if($code -ne 0){throw 'Scope checks failed'}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash -ne $pins[$path]){throw ('Test changed during execution: '+$path)}}
[ordered]@{Status='PASS_OWNED_MODERN_STAGE_DISPATCH_AND_LOAD_SCOPE_NOT_FM';StageChecks=([regex]::Match(($stage -join "`n"),'PASS (\d+)').Groups[1].Value);ScopeChecks=([regex]::Match(($scope -join "`n"),'PASS (\d+)').Groups[1].Value);NativeBuild=$NativeBuild;NativeDllSha256=(Get-FileHash -LiteralPath (Join-Path $output 'Fm08UefaDraw.dll')).Hash;Tests=$pins;Money='Legacy real owner with mock FX/pay; modern endpoints MOCK; load scope synthetic ABI5'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output

