param([string]$Workspace='J:\FM08dev',[string]$Fixture='J:\FM08dev\FmLauncher\data\research\UEFA_UI_20261124\domestic-rules-model-1005\RULES_BASE.bin')
$ErrorActionPreference='Stop';$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$test=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeDomesticRulesChecks.c'
$output=Join-Path $Workspace ('FmLauncher\data\research\UEFA_UI_20261124\domestic-rules-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $output | Out-Null
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$sources=@((Join-Path $module 'Fm08UefaDomesticRulesImage.c'),(Join-Path $module 'Fm08UefaDomesticRules.c'),$test);$pins=[ordered]@{}
foreach($path in $sources+@($Fixture,$PSCommandPath,(Join-Path $module 'Fm08UefaDomesticRules.h'),(Join-Path $module 'Fm08UefaDomesticRulesImage.h'))){$pins[$path]=(Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant()}
$compiled=& "$msvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$module) ('/Fo'+$output+'\') ('/Fe'+$output+'\Checks.exe') $sources 2>&1
$code=$LASTEXITCODE;$compiled | Set-Content (Join-Path $output 'COMPILE.log') -Encoding UTF8
if($code -ne 0){throw ('Domestic Rules compile failed: '+$output)}
$checks=& (Join-Path $output 'Checks.exe') $Fixture 2>&1;$code=$LASTEXITCODE
$checks | Set-Content (Join-Path $output 'CHECKS.log') -Encoding UTF8;$checks | Write-Output
if($code -ne 0){throw ('Domestic Rules checks failed: '+$output)}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -ne $pins[$path]){throw ('Source changed during checks: '+$path)}}
[ordered]@{Status='PASS_OWNED_X86_NOT_FM';SourcePins=$pins;Runtime='NOT_STARTED';Policy='Base counts with explicit conditions, no guaranteed final league row ranges';OriginalState='No sporting/RNG/financial writes'} | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $output 'RESULT.json') -Encoding UTF8
$output
