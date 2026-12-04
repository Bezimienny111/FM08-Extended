param([string]$Workspace='J:\FM08dev',[string]$NativeQuoteInput)
$ErrorActionPreference='Stop'
$modulePath=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$binding=![string]::IsNullOrEmpty($NativeQuoteInput)
$checkFile=Join-Path $Workspace $(if($binding){'FmLauncher\tests\UefaStateEnvelope.Checks\NativeFinance2NativeChecks.c'}else{'FmLauncher\tests\UefaStateEnvelope.Checks\NativeFinance2Checks.c'})
$researchPath=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_FINANCE_20261120'
$outputPath=Join-Path $researchPath ($(if($binding){'native-credit2-'}else{'native-ledger2-'})+(Get-Date -Format 'yyyyMMdd-HHmmssfffffff'))
$msvcPath='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdkPath='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvcPath\include;$sdkPath\Include\10.0.22621.0\ucrt;$sdkPath\Include\10.0.22621.0\shared;$sdkPath\Include\10.0.22621.0\um"
$env:LIB="$msvcPath\lib\x86;$sdkPath\Lib\10.0.22621.0\ucrt\x86;$sdkPath\Lib\10.0.22621.0\um\x86"
$compilerPath=Join-Path $msvcPath 'bin\Hostx64\x86\cl.exe'
$linkerPath=Join-Path $msvcPath 'bin\Hostx64\x86\link.exe'
New-Item -ItemType Directory -Path $outputPath | Out-Null
$sources=@((Join-Path $modulePath 'Fm08UefaFinance2.c'),$checkFile)
if($binding){$sources+=Join-Path $modulePath 'Fm08UefaFinance.c'}
$objects=@()
foreach($source in $sources){
    $name=[IO.Path]::GetFileNameWithoutExtension($source)
    $objectPath=Join-Path $outputPath ($name+'.obj')
    $objects+=,$objectPath
    $lines=& $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$modulePath) ('/Fo'+$objectPath) $source 2>&1
    $code=$LASTEXITCODE
    $lines | Set-Content -LiteralPath (Join-Path $outputPath ($name+'.build.log')) -Encoding UTF8
    if($code -ne 0){throw ($lines -join "`n")}
}
$executable=Join-Path $outputPath 'NativeFinance2Checks.exe'
$lines=& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+$executable) @objects kernel32.lib 2>&1
$code=$LASTEXITCODE
$lines | Set-Content -LiteralPath (Join-Path $outputPath 'link.log') -Encoding UTF8
if($code -ne 0){throw ($lines -join "`n")}
if($binding){$lines=& $executable $NativeQuoteInput (Join-Path $outputPath 'partial.bin') (Join-Path $outputPath 'complete.bin') 2>&1}
else{$lines=& $executable (Join-Path $outputPath 'year2007.bin') (Join-Path $outputPath 'year2008.bin') 2>&1}
$code=$LASTEXITCODE
$lines | Set-Content -LiteralPath (Join-Path $outputPath 'checks.log') -Encoding UTF8
if($code -ne 0){throw ($lines -join "`n")}
$result=($lines -join "`n") | ConvertFrom-Json
$hashes=@{}
foreach($path in @($sources+(Join-Path $modulePath 'Fm08UefaFinance2.h')+$PSCommandPath+$executable)){
    $hashes[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
}
if($binding){foreach($path in @($NativeQuoteInput,(Join-Path $modulePath 'Fm08UefaFinance.h'),(Join-Path $modulePath 'Fm08UefaFinance2Native.h'))){$hashes[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()}}
[ordered]@{Status=$(if($binding){'PASS_PRODUCTION_NATIVE_ABI_BINDING_WITH_MOCK_GAME_FUNCTIONS_NOT_FM'}else{'PASS_OWNED_X86_MODERN_LEDGER2_NOT_GAME_OR_WORLD4_INTEGRATION'});Checks=$result;Hashes=$hashes;LegacyAbi1Unchanged=$true;Source='Direct compiled C implementation; no FM process opened/read/modified'} |
    ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $outputPath 'RESULT.json') -Encoding UTF8
$outputPath | Set-Content -LiteralPath (Join-Path $researchPath $(if($binding){'ACTIVE_FINANCE2_NATIVE_CREDIT_CHECK.txt'}else{'ACTIVE_LEDGER2_OWNED.txt'})) -Encoding UTF8
$result | ConvertTo-Json -Compress
