param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$test=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeHistoryChecks.c'
$output=Join-Path $Workspace ('FmLauncher\data\research\UEFA_UI_20261124\history-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $output | Out-Null
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$pins=[ordered]@{}
foreach($path in @($PSCommandPath,$test,(Join-Path $module 'Fm08UefaHistory.c'),(Join-Path $module 'Fm08UefaHistory.h'))){$pins[$path]=(Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant()}
$compiled=& "$msvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$module) ('/Fo'+$output+'\') ('/Fe'+$output+'\Checks.exe') (Join-Path $module 'Fm08UefaHistory.c') $test 2>&1
$code=$LASTEXITCODE;$compiled | Set-Content -LiteralPath (Join-Path $output 'COMPILE.log') -Encoding UTF8
if($code -ne 0){throw ('History compile failed: '+$output)}
$checks=& (Join-Path $output 'Checks.exe') 2>&1
$code=$LASTEXITCODE;$checks | Set-Content -LiteralPath (Join-Path $output 'CHECKS.log') -Encoding UTF8
$checks | Write-Output
if($code -ne 0){throw ('History checks failed: '+$output)}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -ne $pins[$path]){throw ('Source changed during checks: '+$path)}}
[ordered]@{Status='PASS_OWNED_X86_NOT_FM';Checks=[int]([regex]::Match(($checks -join "`n"),'PASS (\d+)').Groups[1].Value);SourcePins=$pins;Runtime='NOT_STARTED';NativeFinalCommit=$true;Behaviour='Actual final pair plus idempotent verified native D74EF0/DB37E0 commit; no closure flag clearing or load repair'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output
