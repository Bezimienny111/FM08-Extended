param([string]$Workspace='J:\FM08dev',[string]$Fixture='J:\FM08dev\FmLauncher\data\research\UEFA_UI_20261124\summary-image-090419\SUMMARY.bin',[string]$Bundle='')
$ErrorActionPreference='Stop'
$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$test=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeSummaryTransportChecks.c'
$output=Join-Path $Workspace ('FmLauncher\data\research\UEFA_UI_20261124\summary-renderer-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $output | Out-Null
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$sources=@((Join-Path $module 'Fm08UefaSummaryImage.c'),(Join-Path $module 'Fm08UefaSummaryTransport.c'),(Join-Path $module 'Fm08UefaSummaryCache.c'),(Join-Path $module 'Fm08UefaDomesticRulesImage.c'),$test)
$pins=[ordered]@{}
foreach($path in $sources+@($Fixture,$PSCommandPath,(Join-Path $module 'Fm08UefaSummaryImage.h'),(Join-Path $module 'Fm08UefaSummaryTransport.h'))){$pins[$path]=(Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant()}
if($Bundle){$pins[$Bundle]=(Get-FileHash -LiteralPath $Bundle).Hash.ToLowerInvariant()}
$compiled=& "$msvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$module) ('/Fo'+$output+'\') ('/Fe'+$output+'\Checks.exe') $sources 2>&1
$code=$LASTEXITCODE;$compiled | Set-Content -LiteralPath (Join-Path $output 'COMPILE.log') -Encoding UTF8
if($code -ne 0){throw ('Summary renderer compile failed: '+$output)}
$checks=if($Bundle){& (Join-Path $output 'Checks.exe') $Fixture $Bundle 2>&1}else{& (Join-Path $output 'Checks.exe') $Fixture 2>&1}
$code=$LASTEXITCODE;$checks | Set-Content -LiteralPath (Join-Path $output 'CHECKS.log') -Encoding UTF8
$checks | Write-Output
if($code -ne 0){throw ('Summary renderer checks failed: '+$output)}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -ne $pins[$path]){throw ('Source changed during checks: '+$path)}}
[ordered]@{Status='PASS_OWNED_X86_NOT_FM';SourcePins=$pins;Runtime='NOT_STARTED';OriginalData='Native panel and root unchanged'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output
