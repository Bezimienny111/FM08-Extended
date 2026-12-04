param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$aiOutput=Join-Path $Workspace ('FmLauncher\data\research\AI_DECISION_PREPARATION_20261126\install-'+(Get-Date -Format 'yyyyMMdd_HHmmss_ffff'))
New-Item -ItemType Directory -Path $aiOutput | Out-Null
$aiMsvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$aiSdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$aiMsvc\include;$aiSdk\Include\10.0.22621.0\ucrt;$aiSdk\Include\10.0.22621.0\shared;$aiSdk\Include\10.0.22621.0\um"
$env:LIB="$aiMsvc\lib\x86;$aiSdk\Lib\10.0.22621.0\ucrt\x86;$aiSdk\Lib\10.0.22621.0\um\x86"
$aiSource=Join-Path $Workspace 'FmLauncher\native\AiDecisionDiagnostics'
$aiFiles=@('DecisionCollector.c','DecisionWrapper.c','DecisionInstall.c','DecisionInstallChecks.c')
$aiInputs=$aiFiles | ForEach-Object {Join-Path $aiSource $_}
$aiBuild=& "$aiMsvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX @aiInputs ('/Fo'+$aiOutput+'\') ('/Fe'+(Join-Path $aiOutput 'Checks.exe')) /link /INCREMENTAL:NO 2>&1
$aiBuild | Set-Content -LiteralPath (Join-Path $aiOutput 'build.log')
if($LASTEXITCODE -ne 0){throw ($aiBuild -join "`n")}
$aiPinnedExe=Join-Path $Workspace 'fm.exe'
$aiPinnedHash=(Get-FileHash -LiteralPath $aiPinnedExe).Hash.ToLowerInvariant()
if($aiPinnedHash -ne '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'){throw 'Wrong original executable'}
$aiTest=& (Join-Path $aiOutput 'Checks.exe') $aiPinnedExe 2>&1
$aiTest | Set-Content -LiteralPath (Join-Path $aiOutput 'checks.log')
if($LASTEXITCODE -ne 0){throw ($aiTest -join "`n")}
$aiHashes=[ordered]@{}
foreach($aiName in @('DecisionCollector.c','DecisionCollector.h','DecisionWrapper.c','DecisionWrapper.h','DecisionInstall.c','DecisionInstall.h','DecisionInstallChecks.c')){
    $aiHashes[$aiName]=(Get-FileHash -LiteralPath (Join-Path $aiSource $aiName)).Hash.ToLowerInvariant()
}
[ordered]@{Status='OWNED_PREFLIGHT_AND_NONBLOCKING_GENERATION_PASS_NO_REAL_INSTALL';Output=$aiTest;SourceHashes=$aiHashes;PinnedFMExeSHA256=$aiPinnedHash;OriginalPEMappedPreflight=$true;ExecutableSHA256=(Get-FileHash -LiteralPath (Join-Path $aiOutput 'Checks.exe')).Hash.ToLowerInvariant();LiveGameAccess=$false;InstalledHook=$false} |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $aiOutput 'RESULT.json') -Encoding UTF8
$aiOutput
$aiTest
