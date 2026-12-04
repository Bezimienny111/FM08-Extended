param([string]$Workspace='J:\FM08dev',[string]$NativeBuild='J:\FM08dev\FmLauncher\data\research\UEFA_MODERN_PORT_20261117\native-draw-20261119-135523898')
$ErrorActionPreference='Stop'
$modulePath=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$checkPath=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks'
$referencePath=Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\src'
$researchPath=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117'
$outputPath=Join-Path $researchPath ('annual-boundary-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
$historyPath=Join-Path $researchPath 'COMPANION\native-bridge-20261119-135540693\regression\annual-native\two-year-history'
$msvcPath='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdkPath='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvcPath\include;$sdkPath\Include\10.0.22621.0\ucrt;$sdkPath\Include\10.0.22621.0\shared;$sdkPath\Include\10.0.22621.0\um"
$env:LIB="$msvcPath\lib\x86;$sdkPath\Lib\10.0.22621.0\ucrt\x86;$sdkPath\Lib\10.0.22621.0\um\x86"
$compilerPath=Join-Path $msvcPath 'bin\Hostx64\x86\cl.exe'
$linkerPath=Join-Path $msvcPath 'bin\Hostx64\x86\link.exe'
New-Item -ItemType Directory -Path $outputPath | Out-Null
foreach($name in @('Fm08UefaAnnualBoundary','NativeAnnualBoundaryChecks')) {
    $source=if($name -eq 'NativeAnnualBoundaryChecks'){Join-Path $checkPath ($name+'.c')}else{Join-Path $modulePath ($name+'.c')}
    & $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$referencePath) ('/I'+$modulePath) ('/I'+$NativeBuild) ('/Fo'+(Join-Path $outputPath ($name+'.obj'))) $source
    if($LASTEXITCODE -ne 0){throw "Compilation failed: $name"}
}
Copy-Item -LiteralPath (Join-Path $NativeBuild 'Fm08UefaDraw.dll') -Destination (Join-Path $outputPath 'Fm08UefaDraw.dll')
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+(Join-Path $outputPath 'NativeAnnualBoundaryChecks.exe')) (Join-Path $outputPath 'NativeAnnualBoundaryChecks.obj') (Join-Path $outputPath 'Fm08UefaAnnualBoundary.obj') (Join-Path $NativeBuild 'Fm08UefaPrivateLoad.obj') (Join-Path $NativeBuild 'Fm08UefaDraw.lib') kernel32.lib
if($LASTEXITCODE -ne 0){throw 'Link failed'}
$counts=@{}
foreach($mode in @('mock','runtime-first','runtime-next','runtime-fallback-first','runtime-fallback-next')){
    $folder=Join-Path $outputPath $mode
    New-Item -ItemType Directory -Path $folder | Out-Null
    $first=$mode -eq 'runtime-first' -or $mode -eq 'runtime-fallback-first'
    $source=if($first){Join-Path $NativeBuild 'annual-seeded\full-final-2007.bin'}else{Join-Path $historyPath 'closed-2008-native.bin'}
    $next=if($first){Join-Path $NativeBuild 'annual-seeded\full-prepared-2008.bin'}else{Join-Path $historyPath 'prepared-2009-allocation.bin'}
    $metadata=if($first){Join-Path $historyPath 'metadata-2008.bin'}else{Join-Path $historyPath 'metadata-2009.bin'}
    $kind=if($mode -eq 'mock'){'mock'}elseif($mode.StartsWith('runtime-fallback')){'runtime-fallback'}else{'runtime'}
    $yearKind=if($first){'first'}else{'next'}
    $lines=& (Join-Path $outputPath 'NativeAnnualBoundaryChecks.exe') $kind $source $next $metadata $folder $yearKind 2>&1
    $code=$LASTEXITCODE
    $lines | Set-Content -LiteralPath (Join-Path $folder 'checks.log') -Encoding UTF8
    $lines | Write-Output
    if($code -ne 0){throw "Boundary checks failed: $mode ($code)"}
    $counts[$mode]=[int]([regex]::Match(($lines -join "`n"),'PASS (\d+)').Groups[1].Value)
}
$hashes=@{}
foreach($path in @((Join-Path $modulePath 'Fm08UefaAnnualBoundary.c'),(Join-Path $modulePath 'Fm08UefaAnnualBoundary.h'),(Join-Path $modulePath 'build_boundary_checks.ps1'),(Join-Path $checkPath 'NativeAnnualBoundaryChecks.c'),(Join-Path $checkPath 'NativeHostChecks.c'),(Join-Path $outputPath 'NativeAnnualBoundaryChecks.exe'),(Join-Path $outputPath 'Fm08UefaDraw.dll'),(Join-Path $NativeBuild 'annual-seeded\full-final-2007.bin'),(Join-Path $NativeBuild 'annual-seeded\full-prepared-2008.bin'),(Join-Path $historyPath 'closed-2008-native.bin'),(Join-Path $historyPath 'prepared-2009-allocation.bin'),(Join-Path $historyPath 'metadata-2008.bin'),(Join-Path $historyPath 'metadata-2009.bin'))){$hashes[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()}
[ordered]@{Status='PASS';Evidence='SOURCE/OWNED x86; no FM process opened/read/modified';ControlAbi=1;ControlBytes=140964;HeaderBytes=64;FullAbiBytes=64372;SampleCountOffset=132764;SampleSerialOffset=132768;SamplesOffset=132772;SampleCapacity=8192;SampleBound=31;Checks=$counts;PinnedFmSha256='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d';NativeBuild=$NativeBuild;HistorySource=$historyPath;Hashes=$hashes} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $outputPath 'RESULT.json') -Encoding UTF8
Write-Output $outputPath
