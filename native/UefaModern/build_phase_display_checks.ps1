param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$test=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativePhaseDisplayChecks.c'
$output=Join-Path $Workspace ('FmLauncher\data\research\UEFA_UI_20261124\phase-display-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $output | Out-Null
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$pins=[ordered]@{}
foreach($path in @($PSCommandPath,$test,(Join-Path $module 'Fm08UefaPhaseDisplay.c'),(Join-Path $module 'Fm08UefaPhaseDisplay.h'))){
    $pins[$path]=(Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant()
}
$compiled=& "$msvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$module) ('/Fo'+$output+'\') ('/Fe'+$output+'\Checks.exe') (Join-Path $module 'Fm08UefaPhaseDisplay.c') $test 2>&1
$exitCode=$LASTEXITCODE;$compiled | Set-Content -LiteralPath (Join-Path $output 'COMPILE.log') -Encoding UTF8
if($exitCode -ne 0){throw ('Phase display compile failed: '+$output)}
$checks=& (Join-Path $output 'Checks.exe') 2>&1
$exitCode=$LASTEXITCODE;$checks | Set-Content -LiteralPath (Join-Path $output 'CHECKS.log') -Encoding UTF8
$checks | Write-Output
if($exitCode -ne 0){throw ('Phase display checks failed: '+$output)}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -ne $pins[$path]){throw ('Source changed during checks: '+$path)}}
[ordered]@{Status='PASS_OWNED_X86_NOT_FM';Checks=[int]([regex]::Match(($checks -join "`n"),'PASS (\d+)').Groups[1].Value);SourcePins=$pins;CanonicalData='Settings, stages and NAME records byte-exact unchanged';Runtime='NOT_STARTED'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output
