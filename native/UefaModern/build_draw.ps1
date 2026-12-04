param([string]$Workspace = 'J:\FM08dev')
$ErrorActionPreference = 'Stop'
$modulePath = Join-Path $Workspace 'FmLauncher\native\UefaModern'
$referencePath = Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\src'
$checkPath = Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks'
$outputPath = Join-Path $Workspace ('FmLauncher\data\research\UEFA_MODERN_PORT_20261117\native-draw-' + (Get-Date -Format 'yyyyMMdd-HHmmssfff'))
$msvcPath = 'V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdkPath = 'C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE = "$msvcPath\include;$sdkPath\Include\10.0.22621.0\ucrt;$sdkPath\Include\10.0.22621.0\shared;$sdkPath\Include\10.0.22621.0\um"
$env:LIB = "$msvcPath\lib\x86;$sdkPath\Lib\10.0.22621.0\ucrt\x86;$sdkPath\Lib\10.0.22621.0\um\x86"
$compilerPath = Join-Path $msvcPath 'bin\Hostx64\x86\cl.exe'
$linkerPath = Join-Path $msvcPath 'bin\Hostx64\x86\link.exe'
New-Item -ItemType Directory -Path $outputPath | Out-Null
& python (Join-Path $checkPath 'prepare_native_draw_cases.py') (Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\test\ini_generic\openfm07_comps_2024.dat') $outputPath (Join-Path $Workspace 'fm.exe')
if ($LASTEXITCODE -ne 0) { throw 'Draw case preparation failed' }
$nativeSourcePins = [ordered]@{}
$nativeSourceInputs = @((Get-ChildItem -LiteralPath $modulePath -File | Where-Object {
    $_.Extension -in @('.c','.h','.inc','.def')
} | ForEach-Object { $_.FullName }))
# Pin the actual compiled checks, not unrelated parallel work that cannot enter
# this binary. All native coefficient modules below are linked together.
$nativeSourceInputs += @('NativeQualifierDrawChecks.c','NativeQualifierChecks.c','NativeCardChecks.c','NativeRankChecks.c','NativeStageChecks.c','NativeDrawChecks.c','NativeBracketChecks.c','NativeHostChecks.c','NativeAnnualBoundaryChecks.c') | ForEach-Object { Join-Path $checkPath $_ }
$nativeSourceInputs += @($PSCommandPath,(Join-Path $referencePath 'compdraw.c'),(Join-Path $referencePath 'compdraw.h'),(Join-Path $referencePath 'complg.h'))
foreach($nativeSourceFile in $nativeSourceInputs){$nativeSourcePins[$nativeSourceFile]=(Get-FileHash -LiteralPath $nativeSourceFile -Algorithm SHA256).Hash.ToLowerInvariant()}
foreach ($item in @(@('Fm08UefaScore', (Join-Path $modulePath 'Fm08UefaScore.c')), @('Fm08UefaCoefficientInit', (Join-Path $modulePath 'Fm08UefaCoefficientInit.c')), @('Fm08UefaWorld', (Join-Path $modulePath 'Fm08UefaWorld.c')), @('Fm08UefaFinancialWorld', (Join-Path $modulePath 'Fm08UefaFinancialWorld.c')), @('Fm08UefaFinanceState', (Join-Path $modulePath 'Fm08UefaFinanceState.c')), @('Fm08UefaFinance', (Join-Path $modulePath 'Fm08UefaFinance.c')), @('Fm08UefaQualifierDraw', (Join-Path $modulePath 'Fm08UefaQualifierDraw.c')), @('NativeQualifierDrawChecks', (Join-Path $checkPath 'NativeQualifierDrawChecks.c')), @('compdraw', (Join-Path $modulePath 'Fm08UefaPhaseSearch.c')), @('Fm08UefaDraw', (Join-Path $modulePath 'Fm08UefaDraw.c')), @('Fm08UefaBracket', (Join-Path $modulePath 'Fm08UefaBracket.c')), @('Fm08UefaHost', (Join-Path $modulePath 'Fm08UefaHost.c')), @('Fm08UefaQualifying', (Join-Path $modulePath 'Fm08UefaQualifying.c')), @('NativeQualifierChecks', (Join-Path $checkPath 'NativeQualifierChecks.c')), @('Fm08UefaCalendarReader', (Join-Path $modulePath 'Fm08UefaCalendarReader.c')), @('Fm08UefaAnnualBoundary', (Join-Path $modulePath 'Fm08UefaAnnualBoundary.c')), @('Fm08UefaPrivateInstall', (Join-Path $modulePath 'Fm08UefaPrivateInstall.c')), @('Fm08UefaPrivateTransport', (Join-Path $modulePath 'Fm08UefaPrivateTransport.c')), @('Fm08UefaPrivateLoad', (Join-Path $modulePath 'Fm08UefaPrivateLoad.c')), @('Fm08UefaRuntime', (Join-Path $modulePath 'Fm08UefaRuntime.c')), @('Fm08UefaStage', (Join-Path $modulePath 'Fm08UefaStage.c')), @('Fm08UefaRank', (Join-Path $modulePath 'Fm08UefaRank.c')), @('Fm08UefaCards', (Join-Path $modulePath 'Fm08UefaCards.c')), @('NativeCardChecks', (Join-Path $checkPath 'NativeCardChecks.c')), @('NativeRankChecks', (Join-Path $checkPath 'NativeRankChecks.c')), @('NativeStageChecks', (Join-Path $checkPath 'NativeStageChecks.c')), @('NativeDrawChecks', (Join-Path $checkPath 'NativeDrawChecks.c')), @('NativeBracketChecks', (Join-Path $checkPath 'NativeBracketChecks.c')), @('NativeHostChecks', (Join-Path $checkPath 'NativeHostChecks.c')))) {
    & $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I' + $referencePath) ('/I' + $modulePath) ('/I' + $outputPath) ('/Fo' + (Join-Path $outputPath ($item[0] + '.obj'))) $item[1]
    if ($LASTEXITCODE -ne 0) { throw ('Compilation failed: ' + $item[0]) }
}
foreach($coefficientModule in @('Fm08UefaCoefficientProjection','Fm08UefaCoefficientOwner','Fm08UefaCoefficientRollover')){
    & $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$referencePath) ('/I'+$modulePath) ('/I'+$outputPath) ('/Fo'+(Join-Path $outputPath ($coefficientModule+'.obj'))) (Join-Path $modulePath ($coefficientModule+'.c'))
    if($LASTEXITCODE -ne 0){throw ('Native coefficient module compilation failed: '+$coefficientModule)}
}
$pickerObjects=@()
$clubInfoModules=@('Fm08UefaClubInfo','Fm08UefaClubInfoNative')
foreach($clubInfoModule in $clubInfoModules){
    $clubInfoObject=Join-Path $outputPath ($clubInfoModule+'.obj');$pickerObjects+=,$clubInfoObject
    & $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$referencePath) ('/I'+$modulePath) ('/Fo'+$clubInfoObject) (Join-Path $modulePath ($clubInfoModule+'.c'))
    if($LASTEXITCODE -ne 0){throw ('Club information compilation failed: '+$clubInfoModule)}
}
foreach($pickerModule in @('Fm08UefaPickerView','Fm08UefaPickerLabels','Fm08UefaPickerBinding','Fm08UefaPickerTransport','Fm08UefaPickerNative','Fm08UefaAllocationView','Fm08UefaAllocationTransport','Fm08UefaAllocationNative','Fm08UefaPhaseDisplay','Fm08UefaPhaseDisplayNative','Fm08UefaSummaryImage','Fm08UefaSummaryTransport','Fm08UefaSummaryCache','Fm08UefaSummaryNative','Fm08UefaDomesticRulesImage','Fm08UefaDomesticRules','Fm08UefaDomesticRulesNative','Fm08UefaMenu','Fm08UefaMenuNative','Fm08UefaHistory','Fm08UefaHistoryNative','Fm08UefaSuperCup','Fm08UefaSuperCupBinding','Fm08UefaSuperCupNative')){
    $pickerObject=Join-Path $outputPath ($pickerModule+'.obj');$pickerObjects+=,$pickerObject
    & $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$referencePath) ('/I'+$modulePath) ('/I'+$outputPath) ('/Fo'+$pickerObject) (Join-Path $modulePath ($pickerModule+'.c'))
    if($LASTEXITCODE -ne 0){throw ('Native picker module compilation failed: '+$pickerModule)}
}
$modernObjects=@()
foreach($modernModule in @('Fm08UefaFinance2','Fm08UefaWorld4','Fm08UefaFinancialWorld2','Fm08UefaPrivateTransport4','Fm08UefaPrivateLoad4','Fm08UefaPrivateMoney','Fm08UefaPrivateModernOwner')){
    $modernObject=Join-Path $outputPath ($modernModule+'.obj');$modernObjects+=,$modernObject
    & $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$referencePath) ('/I'+$modulePath) ('/I'+$outputPath) ('/Fo'+$modernObject) (Join-Path $modulePath ($modernModule+'.c'))
    if($LASTEXITCODE -ne 0){throw ('Native modern-money module compilation failed: '+$modernModule)}
}
& $linkerPath /NOLOGO /DLL /MACHINE:X86 /INCREMENTAL:NO ('/MAP:' + (Join-Path $outputPath 'Fm08UefaDraw.map')) ('/DEF:' + (Join-Path $modulePath 'Fm08UefaDraw.def')) ('/OUT:' + (Join-Path $outputPath 'Fm08UefaDraw.dll')) ('/IMPLIB:' + (Join-Path $outputPath 'Fm08UefaDraw.lib')) (Join-Path $outputPath 'compdraw.obj') (Join-Path $outputPath 'Fm08UefaDraw.obj') (Join-Path $outputPath 'Fm08UefaBracket.obj') (Join-Path $outputPath 'Fm08UefaHost.obj') (Join-Path $outputPath 'Fm08UefaQualifierDraw.obj') (Join-Path $outputPath 'Fm08UefaQualifying.obj') (Join-Path $outputPath 'Fm08UefaRuntime.obj') (Join-Path $outputPath 'Fm08UefaStage.obj') (Join-Path $outputPath 'Fm08UefaRank.obj') (Join-Path $outputPath 'Fm08UefaCards.obj') (Join-Path $outputPath 'Fm08UefaPrivateInstall.obj') (Join-Path $outputPath 'Fm08UefaPrivateTransport.obj') (Join-Path $outputPath 'Fm08UefaPrivateLoad.obj') (Join-Path $outputPath 'Fm08UefaAnnualBoundary.obj') (Join-Path $outputPath 'Fm08UefaCalendarReader.obj') (Join-Path $outputPath 'Fm08UefaFinance.obj') (Join-Path $outputPath 'Fm08UefaFinanceState.obj') (Join-Path $outputPath 'Fm08UefaFinancialWorld.obj') (Join-Path $outputPath 'Fm08UefaWorld.obj') (Join-Path $outputPath 'Fm08UefaCoefficientInit.obj') (Join-Path $outputPath 'Fm08UefaScore.obj') (Join-Path $outputPath 'Fm08UefaCoefficientProjection.obj') (Join-Path $outputPath 'Fm08UefaCoefficientOwner.obj') (Join-Path $outputPath 'Fm08UefaCoefficientRollover.obj') @modernObjects @pickerObjects kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native draw DLL link failed' }
& $compilerPath /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$modulePath) ('/I'+$referencePath) ('/Fo'+$outputPath+'\') ('/Fe'+$outputPath+'\NativePrivateSeedConfigChecks.exe') (Join-Path $checkPath 'NativePrivateSeedConfigChecks.c') /link (Join-Path $outputPath 'Fm08UefaDraw.lib')
if($LASTEXITCODE -ne 0){throw 'Private startup seed checks compile/link failed'}
$startupSeed=Join-Path $Workspace 'UEFA_Private_20261122_193210239106\runtime-seed.bin'
$startupChecks=& (Join-Path $outputPath 'NativePrivateSeedConfigChecks.exe') $startupSeed 2>&1
$startupExit=$LASTEXITCODE;$startupChecks | Set-Content -LiteralPath (Join-Path $outputPath 'startup-seed-checks.log') -Encoding UTF8;$startupChecks | Write-Output
if($startupExit -ne 0){throw 'Actual installer seed/configuration checks failed'}
& $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$referencePath) ('/I'+$modulePath) ('/I'+$outputPath) ('/Fo'+(Join-Path $outputPath 'NativeAnnualBoundaryChecks.obj')) (Join-Path $checkPath 'NativeAnnualBoundaryChecks.c')
if ($LASTEXITCODE -ne 0) { throw 'Annual owner command checks compilation failed' }
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+(Join-Path $outputPath 'NativeAnnualBoundaryChecks.exe')) (Join-Path $outputPath 'NativeAnnualBoundaryChecks.obj') (Join-Path $outputPath 'Fm08UefaAnnualBoundary.obj') (Join-Path $outputPath 'Fm08UefaPrivateLoad.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Annual owner command checks link failed' }
$boundaryHistory=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117\COMPANION\native-bridge-20261119-135540693\regression\annual-native\two-year-history'
$boundaryInitial=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117\initial-qualifying-20261119-164020\owned-20261119-164658708\initial-success'
foreach($boundaryMode in @('mock','initial-mock')){
    $boundaryFolder=Join-Path $outputPath ('boundary-'+$boundaryMode)
    New-Item -ItemType Directory -Path $boundaryFolder | Out-Null
    $boundarySource=if($boundaryMode -eq 'mock'){Join-Path $boundaryHistory 'closed-2008-native.bin'}else{Join-Path $boundaryInitial 'initial-pending.bin'}
    $boundaryNext=if($boundaryMode -eq 'mock'){Join-Path $boundaryHistory 'prepared-2009-allocation.bin'}else{Join-Path $boundaryInitial 'initial-prepared.bin'}
    $boundaryMetadata=if($boundaryMode -eq 'mock'){Join-Path $boundaryHistory 'metadata-2009.bin'}else{Join-Path $boundaryInitial 'initial-metadata.bin'}
    $boundaryOutput=& (Join-Path $outputPath 'NativeAnnualBoundaryChecks.exe') $boundaryMode $boundarySource $boundaryNext $boundaryMetadata $boundaryFolder next 2>&1
    $boundaryExit=$LASTEXITCODE
    $boundaryOutput | Set-Content -LiteralPath (Join-Path $boundaryFolder 'checks.log') -Encoding UTF8
    $boundaryOutput | Write-Output
    if($boundaryExit -ne 0){throw ('Annual owner command checks failed: '+$boundaryMode)}
}
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeDrawChecks.exe')) (Join-Path $outputPath 'NativeDrawChecks.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native draw checks link failed' }
$testOutput = & (Join-Path $outputPath 'NativeDrawChecks.exe') (Join-Path $outputPath 'draw-input.bin') 2>&1
$testExit = $LASTEXITCODE
$testOutput | Set-Content -LiteralPath (Join-Path $outputPath 'checks.log') -Encoding UTF8
$testOutput | Write-Output
if ($testExit -ne 0) { throw 'Native draw checks failed' }
$drawCount = [int]([regex]::Match(($testOutput -join "`n"), 'PASS (\d+)').Groups[1].Value)
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeBracketChecks.exe')) (Join-Path $outputPath 'NativeBracketChecks.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native bracket checks link failed' }
$bracketOutput = & (Join-Path $outputPath 'NativeBracketChecks.exe') 2>&1
$bracketExit = $LASTEXITCODE
$bracketOutput | Set-Content -LiteralPath (Join-Path $outputPath 'bracket-checks.log') -Encoding UTF8
$bracketOutput | Write-Output
if ($bracketExit -ne 0) { throw ('Native bracket checks failed: ' + $bracketExit) }
$bracketCount = [int]([regex]::Match(($bracketOutput -join "`n"), 'PASS (\d+)').Groups[1].Value)
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeHostChecks.exe')) (Join-Path $outputPath 'NativeHostChecks.obj') (Join-Path $outputPath 'Fm08UefaPrivateLoad.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native host checks link failed' }
$hostOutput = & (Join-Path $outputPath 'NativeHostChecks.exe') enhanced $outputPath 2>&1
$hostExit = $LASTEXITCODE
$hostOutput | Set-Content -LiteralPath (Join-Path $outputPath 'host-checks.log') -Encoding UTF8
$hostOutput | Write-Output
if ($hostExit -ne 0) { throw ('Native host checks failed: ' + $hostExit) }
$hostCount = [int]([regex]::Match(($hostOutput -join "`n"), 'PASS (\d+)').Groups[1].Value)
foreach ($worldMode in @('classic', 'bad-marker', 'missing-team', 'wrong-team')) {
    $worldOutput = & (Join-Path $outputPath 'NativeHostChecks.exe') $worldMode 2>&1
    $worldExit = $LASTEXITCODE
    $worldOutput | Set-Content -LiteralPath (Join-Path $outputPath ($worldMode + '-checks.log')) -Encoding UTF8
    $worldOutput | Write-Output
    if ($worldExit -ne 0) { throw ('Native world protection checks failed: ' + $worldMode) }
}
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeStageChecks.exe')) (Join-Path $outputPath 'NativeStageChecks.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native stage checks link failed' }
$stageOutput = & (Join-Path $outputPath 'NativeStageChecks.exe') 2>&1
$stageExit = $LASTEXITCODE
$stageOutput | Set-Content -LiteralPath (Join-Path $outputPath 'stage-checks.log') -Encoding UTF8
$stageOutput | Write-Output
if ($stageExit -ne 0) { throw ('Native stage checks failed: ' + $stageExit) }
$stageCount = [int]([regex]::Match(($stageOutput -join "`n"), 'PASS (\d+)').Groups[1].Value)
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeRankChecks.exe')) (Join-Path $outputPath 'NativeRankChecks.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native rank checks link failed' }
$rankOutput = & (Join-Path $outputPath 'NativeRankChecks.exe') 2>&1
$rankExit = $LASTEXITCODE
$rankOutput | Set-Content -LiteralPath (Join-Path $outputPath 'rank-checks.log') -Encoding UTF8
$rankOutput | Write-Output
if ($rankExit -ne 0) { throw ('Native rank checks failed: ' + $rankExit) }
$rankCount = [int]([regex]::Match(($rankOutput -join "`n"), 'PASS (\d+)').Groups[1].Value)
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeCardChecks.exe')) (Join-Path $outputPath 'NativeCardChecks.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native card checks link failed' }
$cardOutput = & (Join-Path $outputPath 'NativeCardChecks.exe') 2>&1
$cardExit = $LASTEXITCODE
$cardOutput | Set-Content -LiteralPath (Join-Path $outputPath 'card-checks.log') -Encoding UTF8
$cardOutput | Write-Output
if ($cardExit -ne 0) { throw ('Native card checks failed: ' + $cardExit) }
$cardCount = [int]([regex]::Match(($cardOutput -join "`n"), 'PASS (\d+)').Groups[1].Value)
& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeQualifierChecks.exe')) (Join-Path $outputPath 'NativeQualifierChecks.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if ($LASTEXITCODE -ne 0) { throw 'Native qualifier checks link failed' }
$qualifyingOutput = & (Join-Path $outputPath 'NativeQualifierChecks.exe') 2>&1
$qualifyingExit = $LASTEXITCODE
$qualifyingOutput | Set-Content -LiteralPath (Join-Path $outputPath 'qualifier-checks.log') -Encoding UTF8
$qualifyingOutput | Write-Output
if ($qualifyingExit -ne 0) { throw 'Native qualifier checks failed' }
$qualifyingCount = [int]([regex]::Match(($qualifyingOutput -join "`n"), 'PASS (\d+)').Groups[1].Value)
& $linkerPath /NOLOGO /MACHINE:X86 /DYNAMICBASE:NO /FIXED /BASE:0x00400000 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:' + (Join-Path $outputPath 'NativeQualifierDrawChecks.exe')) (Join-Path $outputPath 'NativeQualifierDrawChecks.obj') (Join-Path $outputPath 'Fm08UefaDraw.lib') kernel32.lib
if($LASTEXITCODE -ne 0){throw 'Seeded qualifying draw test link failed'}
$qualifierDrawOutput=& (Join-Path $outputPath 'NativeQualifierDrawChecks.exe') (Join-Path $outputPath 'rng-engine-input.bin') 2>&1
$qualifierDrawExit=$LASTEXITCODE
$qualifierDrawOutput | Set-Content -LiteralPath (Join-Path $outputPath 'qualifier-draw-checks.log') -Encoding UTF8
$qualifierDrawOutput | Write-Output
if($qualifierDrawExit -ne 0){throw 'Seeded qualifying draw checks failed'}
$qualifierDrawCount=[int]([regex]::Match(($qualifierDrawOutput -join "`n"),'PASS (\d+)').Groups[1].Value)
$annualFailureFolder=Join-Path $outputPath 'annual-failure'
New-Item -ItemType Directory -Path $annualFailureFolder | Out-Null
Copy-Item -LiteralPath (Join-Path $outputPath 'draw-input.bin') -Destination (Join-Path $annualFailureFolder 'draw-input.bin')
$annualFailureOutput = & (Join-Path $outputPath 'NativeHostChecks.exe') annual-draw-failure $annualFailureFolder 2>&1
$annualFailureExit=$LASTEXITCODE
$annualFailureOutput | Set-Content -LiteralPath (Join-Path $outputPath 'annual-failure-checks.log') -Encoding UTF8
$annualFailureOutput | Write-Output
if($annualFailureExit -ne 0){throw 'Annual third-draw failure checks failed'}
$forecastFolder=Join-Path $outputPath 'annual-forecast'
New-Item -ItemType Directory -Path $forecastFolder | Out-Null
Copy-Item -LiteralPath (Join-Path $outputPath 'draw-input.bin') -Destination (Join-Path $forecastFolder 'draw-input.bin')
$forecastOutput=& (Join-Path $outputPath 'NativeHostChecks.exe') annual-forecast $forecastFolder 2>&1
$forecastExit=$LASTEXITCODE
$forecastOutput | Set-Content -LiteralPath (Join-Path $forecastFolder 'checks.log') -Encoding UTF8
$forecastOutput | Write-Output
if($forecastExit -ne 0){throw 'Runtime forecast qualifier draw/result checks failed'}
$seededFolder=Join-Path $outputPath 'annual-seeded'
New-Item -ItemType Directory -Path $seededFolder | Out-Null
Copy-Item -LiteralPath (Join-Path $outputPath 'draw-input.bin') -Destination (Join-Path $seededFolder 'draw-input.bin')
$seededOutput=& (Join-Path $outputPath 'NativeHostChecks.exe') annual-seeded $seededFolder 2>&1
$seededExit=$LASTEXITCODE
$seededOutput | Set-Content -LiteralPath (Join-Path $seededFolder 'checks.log') -Encoding UTF8
$seededOutput | Write-Output
if($seededExit -ne 0){throw 'Actual seeded runtime adapter checks failed'}
$fullRestoreChecks=[ordered]@{}
foreach($nextFixture in @('full-next-finals-2008.bin','full-next-prepared-2009.bin','full-next-drawn-2009.bin')){
    $restoreFolder=Join-Path $seededFolder ('restore-' + [IO.Path]::GetFileNameWithoutExtension($nextFixture))
    New-Item -ItemType Directory -Path $restoreFolder | Out-Null
    $restoreOutput=& (Join-Path $outputPath 'NativeHostChecks.exe') restore-full (Join-Path $seededFolder $nextFixture) $restoreFolder 2>&1
    $restoreExit=$LASTEXITCODE
    $restoreOutput | Set-Content -LiteralPath (Join-Path $restoreFolder 'checks.log') -Encoding UTF8
    $restoreOutput | Write-Output
    if($restoreExit -ne 0){throw ('Second annual cycle restore failed: ' + $nextFixture)}
    $fullRestoreChecks['next-' + $nextFixture]=[int]([regex]::Match(($restoreOutput -join "`n"),'PASS (\d+)').Groups[1].Value)
}
$seededRestoreFolder=Join-Path $seededFolder 'restore-seeded-active-2008'
New-Item -ItemType Directory -Path $seededRestoreFolder | Out-Null
$seededRestoreOutput=& (Join-Path $outputPath 'NativeHostChecks.exe') restore-seeded (Join-Path $seededFolder 'full-new-phases-2008.bin') $seededRestoreFolder (Join-Path $seededFolder 'qualifier-metadata.bin') 2>&1
$seededRestoreExit=$LASTEXITCODE
$seededRestoreOutput | Set-Content -LiteralPath (Join-Path $seededRestoreFolder 'checks.log') -Encoding UTF8
$seededRestoreOutput | Write-Output
if($seededRestoreExit -ne 0){throw 'Activated phase restore failed frozen qualifier metadata validation'}
$fullRestoreChecks['seeded-active-2008']=[int]([regex]::Match(($seededRestoreOutput -join "`n"),'PASS (\d+)').Groups[1].Value)
foreach($fullFixture in @('full-final-2007.bin','full-prepared-2008.bin','full-mid-qualifying-2008.bin','full-qualified-2008.bin','full-new-phases-2008.bin','full-failed-draw-2008.bin')){
    $fullSource=Join-Path $(if($fullFixture -eq 'full-failed-draw-2008.bin'){$annualFailureFolder}else{$outputPath}) $fullFixture
    $restoreFolder=Join-Path $outputPath ('restore-' + [IO.Path]::GetFileNameWithoutExtension($fullFixture))
    New-Item -ItemType Directory -Path $restoreFolder | Out-Null
    $fullRestoreOutput=& (Join-Path $outputPath 'NativeHostChecks.exe') restore-full $fullSource $restoreFolder 2>&1
    $fullRestoreExit=$LASTEXITCODE
    $fullRestoreOutput | Set-Content -LiteralPath (Join-Path $restoreFolder 'checks.log') -Encoding UTF8
    $fullRestoreOutput | Write-Output
    if($fullRestoreExit -ne 0){throw ('Full annual restore checks failed: ' + $fullFixture)}
    $fullRestoreChecks[$fullFixture]=[int]([regex]::Match(($fullRestoreOutput -join "`n"),'PASS (\d+)').Groups[1].Value)
}
foreach($forecastFixture in @('full-predrawn-2008.bin','full-mid-qualifying-2008.bin','full-qualified-2008.bin','full-new-phases-2008.bin')){
    $restoreFolder=Join-Path $forecastFolder ('restore-' + [IO.Path]::GetFileNameWithoutExtension($forecastFixture))
    New-Item -ItemType Directory -Path $restoreFolder | Out-Null
    $restoreOutput=& (Join-Path $outputPath 'NativeHostChecks.exe') restore-full (Join-Path $forecastFolder $forecastFixture) $restoreFolder 2>&1
    $restoreExit=$LASTEXITCODE
    $restoreOutput | Set-Content -LiteralPath (Join-Path $restoreFolder 'checks.log') -Encoding UTF8
    $restoreOutput | Write-Output
    if($restoreExit -ne 0){throw ('Forecast full restore failed: ' + $forecastFixture)}
    $fullRestoreChecks['forecast-' + $forecastFixture]=[int]([regex]::Match(($restoreOutput -join "`n"),'PASS (\d+)').Groups[1].Value)
}
$hashes = [ordered]@{}
$hashes[(Join-Path $checkPath 'NativePrivateSeedConfigChecks.c')]=(Get-FileHash -LiteralPath (Join-Path $checkPath 'NativePrivateSeedConfigChecks.c')).Hash.ToLowerInvariant()
$hashes[$startupSeed]=(Get-FileHash -LiteralPath $startupSeed).Hash.ToLowerInvariant()
foreach($nativeSourceFile in $nativeSourceInputs){
    $nativeCurrentHash=(Get-FileHash -LiteralPath $nativeSourceFile -Algorithm SHA256).Hash.ToLowerInvariant()
    if($nativeCurrentHash -ne $nativeSourcePins[$nativeSourceFile]){throw ('Source changed during native checks; outputs preserved, PASS withheld: '+$nativeSourceFile)}
    $hashes[$nativeSourceFile]=$nativeCurrentHash
}
foreach ($checkSource in @('NativeHostChecks.c', 'NativeDrawChecks.c', 'NativeBracketChecks.c', 'NativeStageChecks.c', 'NativeRankChecks.c', 'NativeCardChecks.c', 'NativeQualifierChecks.c', 'NativeQualifierDrawChecks.c')) {
    $path = Join-Path $checkPath $checkSource
    $hashes[$path] = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
}
$hashes[$PSCommandPath] = (Get-FileHash -LiteralPath $PSCommandPath -Algorithm SHA256).Hash.ToLowerInvariant()
foreach($proofPath in @((Join-Path $checkPath 'prepare_native_draw_cases.py'),(Join-Path $outputPath 'rng-engine-input.bin'),(Join-Path $outputPath 'rng-engine-input.json'),(Join-Path $outputPath 'NativeQualifierDrawChecks.exe'))){
    $hashes[$proofPath]=(Get-FileHash -LiteralPath $proofPath -Algorithm SHA256).Hash.ToLowerInvariant()
}
foreach ($path in @((Join-Path $modulePath 'Fm08UefaCalendarReader.c'), (Join-Path $modulePath 'Fm08UefaCalendarReader.h'), (Join-Path $modulePath 'Fm08UefaAnnualBoundary.c'), (Join-Path $modulePath 'Fm08UefaAnnualBoundary.h'), (Join-Path $modulePath 'Fm08UefaQualifierDraw.c'), (Join-Path $modulePath 'Fm08UefaQualifierDraw.h'), (Join-Path $modulePath 'Fm08UefaQualifying.c'), (Join-Path $modulePath 'Fm08UefaQualifying.h'), (Join-Path $modulePath 'Fm08UefaPrivateLoad.c'), (Join-Path $modulePath 'Fm08UefaPrivateLoad.h'), (Join-Path $modulePath 'Fm08UefaPrivateTransport.c'), (Join-Path $modulePath 'Fm08UefaPrivateTransport.h'), (Join-Path $modulePath 'Fm08UefaPrivateInstall.c'), (Join-Path $modulePath 'Fm08UefaPrivateInstall.h'), (Join-Path $modulePath 'Fm08UefaCards.c'), (Join-Path $modulePath 'Fm08UefaCards.h'), (Join-Path $modulePath 'Fm08UefaRank.c'), (Join-Path $modulePath 'Fm08UefaRank.h'), (Join-Path $modulePath 'Fm08UefaRuntime.c'), (Join-Path $modulePath 'Fm08UefaRuntime.h'), (Join-Path $modulePath 'Fm08UefaStage.c'), (Join-Path $modulePath 'Fm08UefaStage.h'), (Join-Path $referencePath 'compdraw.c'), (Join-Path $referencePath 'compdraw.h'), (Join-Path $referencePath 'complg.h'), (Join-Path $modulePath 'Fm08UefaDraw.c'), (Join-Path $modulePath 'Fm08UefaDraw.h'), (Join-Path $modulePath 'Fm08UefaBracket.c'), (Join-Path $modulePath 'Fm08UefaBracket.h'), (Join-Path $modulePath 'Fm08UefaHost.c'), (Join-Path $modulePath 'Fm08UefaHost.h'), (Join-Path $modulePath 'Fm08UefaDraw.def'), (Join-Path $outputPath 'Fm08UefaDraw.dll'), (Join-Path $outputPath 'Fm08UefaPhasePlans.h'))) {
    $hashes[$path] = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
}
[ordered]@{ Status='PASS'; Architecture='x86'; NativeDllChecks=$drawCount; NativeBracketChecks=$bracketCount; NativeHostChecks=$hostCount; NativeStageChecks=$stageCount; NativeRankChecks=$rankCount; NativeCardChecks=$cardCount; NativeQualifierChecks=$qualifyingCount; NativeQualifierDrawChecks=$qualifierDrawCount; NativeForecastHostChecks=[int]([regex]::Match(($forecastOutput -join "`n"),'PASS (\d+)').Groups[1].Value); NativeSeededHostChecks=[int]([regex]::Match(($seededOutput -join "`n"),'PASS (\d+)').Groups[1].Value); FullRestoreChecks=$fullRestoreChecks; BracketPairDecisionCases=4096; Scope='Real native DLL: reference solver, modern bracket, generic factory/entry ABI; synthetic objects, no FM injection'; Sources=$hashes } | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $outputPath 'RESULT.json') -Encoding UTF8
$outputPath

