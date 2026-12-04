param([string]$Workspace='J:\FM08dev',
    [string]$ClosedFull=$PSCommandPath,
    [string]$SummerFull=$PSCommandPath,
    [string]$InitialSeed=$PSCommandPath)
$ErrorActionPreference='Stop'
$modulePath=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$testsPath=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks'
$outputPath=Join-Path $Workspace ('FmLauncher\data\research\UEFA_UI_20261124\supercup-source-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfffffff'))
New-Item -ItemType Directory -Path $outputPath | Out-Null
$msvcPath='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdkPath='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvcPath\include;$sdkPath\Include\10.0.22621.0\ucrt;$sdkPath\Include\10.0.22621.0\shared;$sdkPath\Include\10.0.22621.0\um"
$env:LIB="$msvcPath\lib\x86;$sdkPath\Lib\10.0.22621.0\ucrt\x86;$sdkPath\Lib\10.0.22621.0\um\x86"
$sources=@((Join-Path $modulePath 'Fm08UefaSuperCupBinding.c'),(Join-Path $modulePath 'Fm08UefaSuperCupNative.c'),(Join-Path $testsPath 'NativeSuperCupBindingChecks.c'))
$objects=@()
foreach($sourcePath in $sources){
    $sourceName=[IO.Path]::GetFileNameWithoutExtension($sourcePath)
    $objectPath=Join-Path $outputPath ($sourceName+'.obj');$objects+=,$objectPath
    & (Join-Path $msvcPath 'bin\Hostx64\x86\cl.exe') /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$modulePath) ('/I'+(Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\src')) ('/Fo'+$objectPath) $sourcePath
    if($LASTEXITCODE -ne 0){throw 'SuperCup source check compilation failed'}
}
$exePath=Join-Path $outputPath 'SuperCupSource.exe'
& (Join-Path $msvcPath 'bin\Hostx64\x86\link.exe') /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+$exePath) (Join-Path $outputPath 'Fm08UefaSuperCupBinding.obj') (Join-Path $outputPath 'NativeSuperCupBindingChecks.obj') kernel32.lib
if($LASTEXITCODE -ne 0){throw 'SuperCup source check link failed'}
$lines=& $exePath 2>&1
if($LASTEXITCODE -ne 0){throw ($lines -join "`n")}
$lines | Set-Content -LiteralPath (Join-Path $outputPath 'checks.log') -Encoding UTF8
$pins=@{}
foreach($pinPath in @($sources+$ClosedFull+$SummerFull+$InitialSeed+(Join-Path $modulePath 'Fm08UefaSuperCup.h')+$PSCommandPath+$exePath)){
    $pins[$pinPath]=(Get-FileHash -LiteralPath $pinPath -Algorithm SHA256).Hash.ToLowerInvariant()
}
[ordered]@{Status='PASS_OWNED_SCOPED_BINDING_NOT_FM';Result=($lines -join "`n");Hashes=$pins} |
    ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $outputPath 'RESULT.json') -Encoding UTF8
$outputPath | Set-Content -LiteralPath (Join-Path $Workspace 'FmLauncher\data\research\UEFA_UI_20261124\ACTIVE_SUPERCUP_BINDING_CHECK.txt') -Encoding UTF8
$lines | Write-Output
$outputPath
