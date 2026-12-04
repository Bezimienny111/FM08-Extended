param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$research=Join-Path $Workspace 'FmLauncher\data\research\NEWGEN_POSITIONAL_SHAPING_20261125'
$output=Join-Path $research ('native-normalizer-'+(Get-Date -Format 'yyyyMMdd_HHmmss_ffff'))
New-Item -ItemType Directory -Path $output | Out-Null
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$source=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeNewgenNormalizerProbe.c'
$lines=& "$msvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/Fo'+(Join-Path $output 'probe.obj')) ('/Fe'+(Join-Path $output 'Probe.exe')) $source /link /BASE:0x30000000 /DYNAMICBASE:NO /FIXED /INCREMENTAL:NO 2>&1
$exit=$LASTEXITCODE
$lines | Set-Content -LiteralPath (Join-Path $output 'build.log')
if($exit -ne 0){throw ($lines -join "`n")}
[ordered]@{Status='COMPILED_OWNED_NORMALIZER_PROBE_NOT_YET_EXECUTED';Source=$source;SourceSha256=(Get-FileHash -LiteralPath $source).Hash.ToLowerInvariant();ExecutableSha256=(Get-FileHash -LiteralPath (Join-Path $output 'Probe.exe')).Hash.ToLowerInvariant();ScriptSha256=(Get-FileHash -LiteralPath $PSCommandPath).Hash.ToLowerInvariant()} |
    ConvertTo-Json | Set-Content -LiteralPath (Join-Path $output 'BUILD.json') -Encoding UTF8
$output | Set-Content -LiteralPath (Join-Path $research 'CURRENT_NATIVE_PROBE.txt')
Write-Output $output
