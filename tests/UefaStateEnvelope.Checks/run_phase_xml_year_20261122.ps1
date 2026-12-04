param([Parameter(Mandatory=$true)][string]$NativeBuild)
$ErrorActionPreference='Stop'
$pyRoot='J:\FM08dev'
$pyMsvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$pySdk='C:\Program Files (x86)\Windows Kits\10'
$pyChecks=Join-Path $pyRoot 'FmLauncher\tests\UefaStateEnvelope.Checks'
$pyOut=Join-Path $pyRoot ('FmLauncher\data\research\UEFA_MODERN_PORT_20261117\phase-xml-year-checks-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $pyOut | Out-Null
$env:INCLUDE="$pyMsvc\include;$pySdk\Include\10.0.22621.0\ucrt;$pySdk\Include\10.0.22621.0\shared;$pySdk\Include\10.0.22621.0\um"
$env:LIB="$pyMsvc\lib\x86;$pySdk\Lib\10.0.22621.0\ucrt\x86;$pySdk\Lib\10.0.22621.0\um\x86"
$pySource=Join-Path $pyChecks 'NativePhaseXmlYearChecks20261122.c'
$pyPort=Join-Path $pyRoot 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117'
foreach($pyExtractor in @('qualifier-xml-fields-20261119-195600524\proof_static.py','qualifier-xml-integration-20261119-200550066\prepare_proof.py','qualifier-xml-string-integration-20261120-091926298680\append_native_destroy.py')){
    & python (Join-Path $pyPort $pyExtractor) $pyOut
    if($LASTEXITCODE -ne 0){throw 'Pinned primitive extraction failed'}
}
$pyPrimitives=Join-Path $pyOut 'original-primitives-plus-short-and-destroy.bin'
& (Join-Path $pyMsvc 'bin\Hostx64\x86\cl.exe') /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+(Join-Path $pyRoot 'FmLauncher\native\UefaModern')) ('/I'+(Join-Path $pyRoot 'reference\OpenFM2007_20261117\mod\src')) ('/Fo'+(Join-Path $pyOut 'checks.obj')) ('/Fe'+(Join-Path $pyOut 'checks.exe')) $pySource /link /INCREMENTAL:NO kernel32.lib
if($LASTEXITCODE -ne 0){throw 'Phase year check compile failed'}
$pyOutput=& (Join-Path $pyOut 'checks.exe') (Join-Path $NativeBuild 'Fm08UefaDraw.dll') $pyPrimitives 2>&1
$pyExit=$LASTEXITCODE
$pyOutput | Set-Content -LiteralPath (Join-Path $pyOut 'checks.log') -Encoding UTF8
$pyOutput | Write-Output
if($pyExit -ne 0){throw 'Phase year owned checks failed'}
[ordered]@{Status='PASS';Scope='OWNED_X86_ORIGINAL_XML_PRIMITIVES_NOT_FM';Checks=[int]([regex]::Match(($pyOutput -join "`n"),'PASS (\d+)').Groups[1].Value);NativeBuild=$NativeBuild;NativeDllSha256=(Get-FileHash -LiteralPath (Join-Path $NativeBuild 'Fm08UefaDraw.dll') -Algorithm SHA256).Hash.ToLowerInvariant();Source=$pySource;SourceSha256=(Get-FileHash -LiteralPath $pySource -Algorithm SHA256).Hash.ToLowerInvariant();Primitives=$pyPrimitives;PrimitivesSha256=(Get-FileHash -LiteralPath $pyPrimitives -Algorithm SHA256).Hash.ToLowerInvariant()} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $pyOut 'RESULT.json') -Encoding UTF8
$pyOut | Set-Content -LiteralPath (Join-Path $pyRoot 'FmLauncher\data\research\UEFA_MODERN_FINANCE_20261120\ACTIVE_PHASE_XML_YEAR_CHECKS.txt') -Encoding UTF8
$pyOut
