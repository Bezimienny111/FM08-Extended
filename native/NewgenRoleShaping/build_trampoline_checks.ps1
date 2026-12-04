param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$research=Join-Path $Workspace 'FmLauncher\data\research\NEWGEN_POSITIONAL_SHAPING_20261125'
$output=Join-Path $research ('trampoline-checks-'+(Get-Date -Format 'yyyyMMdd_HHmmss_ffff'))
New-Item -ItemType Directory -Path $output | Out-Null
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$source=Join-Path $Workspace 'FmLauncher\native\NewgenRoleShaping\FactoryObserverTrampoline.c'
$collector=Join-Path $Workspace 'FmLauncher\native\NewgenRoleShaping\FactoryObserver.c'
$test=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeNewgenFactoryTrampolineChecks.c'
$lines=& "$msvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX ('/Fo'+$output+'\') ('/Fe'+(Join-Path $output 'Checks.exe')) $source $collector $test /link /INCREMENTAL:NO 2>&1
$exit=$LASTEXITCODE
$lines | Set-Content -LiteralPath (Join-Path $output 'build.log')
if($exit -ne 0){throw ($lines -join "`n")}
$result=& (Join-Path $output 'Checks.exe') 2>&1
$exit=$LASTEXITCODE
$result | Set-Content -LiteralPath (Join-Path $output 'checks.log')
if($exit -ne 0){throw ($result -join "`n")}
[ordered]@{Status='PASS_OWNED_OBSERVER_TRAMPOLINE_NOT_INSTALLED_SYNTHETIC_FRAME_ONLY';Output=$result;TrampolineSha256=(Get-FileHash -LiteralPath $source).Hash.ToLowerInvariant();CollectorSha256=(Get-FileHash -LiteralPath $collector).Hash.ToLowerInvariant();TestSha256=(Get-FileHash -LiteralPath $test).Hash.ToLowerInvariant();ExecutableSha256=(Get-FileHash -LiteralPath (Join-Path $output 'Checks.exe')).Hash.ToLowerInvariant();ScriptSha256=(Get-FileHash -LiteralPath $PSCommandPath).Hash.ToLowerInvariant();LiveGameWrites=0;LiveGameCalls=0;InstalledHook=$false} |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output | Set-Content -LiteralPath (Join-Path $research 'CURRENT_TRAMPOLINE_CHECKS.txt')
Write-Output $output
