param([string]$Workspace='J:\FM08dev',[switch]$MoneyControl,[string]$FixtureRoot='',[string[]]$WorkSnapshots=@())
$ErrorActionPreference='Stop'
if($MoneyControl -and $WorkSnapshots.Count){throw 'Choose one owned check mode'}
$modulePath=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$testPath=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks'
$referencePath=Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\src'
$researchPath=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_FINANCE_20261120'
$prefix=if($MoneyControl){'native-money-control-'}elseif($WorkSnapshots.Count){'native-money-work-'}else{'native-owner4-'}
$outputPath=Join-Path $researchPath ($prefix+(Get-Date -Format 'yyyyMMdd-HHmmssfffffff'))
$fixturePath=if($FixtureRoot){[IO.Path]::GetFullPath($FixtureRoot)}else{Join-Path $Workspace 'FmLauncher\data\research\UEFA_TV_FACT_BINDINGS_20261119\financial-world\owned-20261119-171453163'}
$activeFixture=Join-Path $fixturePath 'financial-world-initial-active.bin'
$completeFixture=Join-Path $fixturePath 'financial-world-complete.bin'
$msvcPath='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdkPath='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvcPath\include;$sdkPath\Include\10.0.22621.0\ucrt;$sdkPath\Include\10.0.22621.0\shared;$sdkPath\Include\10.0.22621.0\um"
$env:LIB="$msvcPath\lib\x86;$sdkPath\Lib\10.0.22621.0\ucrt\x86;$sdkPath\Lib\10.0.22621.0\um\x86"
$compilerPath=Join-Path $msvcPath 'bin\Hostx64\x86\cl.exe'
$linkerPath=Join-Path $msvcPath 'bin\Hostx64\x86\link.exe'
New-Item -ItemType Directory -Path $outputPath | Out-Null
$evidencePath=Join-Path $outputPath 'evidence'
New-Item -ItemType Directory -Path $evidencePath | Out-Null
$sources=@('Fm08UefaFinance','Fm08UefaFinanceState','Fm08UefaFinance2','Fm08UefaWorld','Fm08UefaWorld4','Fm08UefaQualifying','Fm08UefaFinancialWorld','Fm08UefaFinancialWorld2','Fm08UefaBracket') | ForEach-Object {Join-Path $modulePath ($_+'.c')}
if($MoneyControl){$sources+=Join-Path $modulePath 'Fm08UefaPrivateMoney.c'}
$checkName=if($MoneyControl){'NativePrivateMoneyChecks'}elseif($WorkSnapshots.Count){'NativeFinancialWorkChecks'}else{'NativeFinancialWorld2Checks'}
$sources+=Join-Path $testPath ($checkName+'.c')
$dependencies=@($sources)+@(Get-ChildItem -LiteralPath $modulePath -Filter '*.h' | ForEach-Object FullName)+@((Join-Path $testPath 'NativeFinance2NativeChecks.c'),$activeFixture,$completeFixture,$PSCommandPath)
if($MoneyControl){$dependencies+=Join-Path $testPath 'NativeFinancialWorld2Checks.c'}
if($WorkSnapshots.Count){
    $dependencies+=Join-Path $testPath 'NativeFinancialWorld2Checks.c'
    foreach($snapshot in $WorkSnapshots){$dependencies+=Join-Path $snapshot 'full.bin';$dependencies+=Join-Path $snapshot 'finance.bin'}
}
$pins=@{}
foreach($path in $dependencies){$pins[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()}
$pins | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $outputPath 'SOURCES_BEFORE.json') -Encoding UTF8
$objects=@()
foreach($source in $sources){
    $name=[IO.Path]::GetFileNameWithoutExtension($source)
    $objectPath=Join-Path $outputPath ($name+'.obj');$objects+=,$objectPath
    $lines=& $compilerPath /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$modulePath) ('/I'+$referencePath) ('/I'+$testPath) ('/Fo'+$objectPath) $source 2>&1
    $code=$LASTEXITCODE
    $lines | Set-Content -LiteralPath (Join-Path $outputPath ($name+'.build.log')) -Encoding UTF8
    if($code -ne 0){throw ($lines -join "`n")}
}
$executable=Join-Path $outputPath ($checkName+'.exe')
$lines=& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+$executable) @objects kernel32.lib 2>&1
$code=$LASTEXITCODE
$lines | Set-Content -LiteralPath (Join-Path $outputPath 'link.log') -Encoding UTF8
if($code -ne 0){throw ($lines -join "`n")}
if($MoneyControl){
    $caseResults=@()
    foreach($caseName in @('paid','tampered','partial')){
        $casePath=Join-Path $evidencePath $caseName;New-Item -ItemType Directory -Path $casePath | Out-Null
        $lines=& $executable $activeFixture $completeFixture $casePath $caseName 2>&1
        $code=$LASTEXITCODE;$lines | Set-Content -LiteralPath (Join-Path $outputPath ($caseName+'.log')) -Encoding UTF8
        if($code -ne 0){throw ($lines -join "`n")}
        $caseResults+=($lines -join "`n") | ConvertFrom-Json
    }
    $result=[ordered]@{Status='PASS_REAL_NATIVE_OWNER_MONEY_PROTOCOL_MOCK_HOST_FX_PAY_NOT_FM';Cases=$caseResults}
}elseif($WorkSnapshots.Count){
    $caseResults=@()
    foreach($snapshot in $WorkSnapshots){
        $lines=& $executable $snapshot 2>&1
        $code=$LASTEXITCODE
        $lines | Set-Content -LiteralPath (Join-Path $outputPath ('capture-'+$caseResults.Count+'.log')) -Encoding UTF8
        if($code -ne 0){throw ($lines -join "`n")}
        $caseResults+=($lines -join "`n") | ConvertFrom-Json
    }
    $result=[ordered]@{Status='PASS_ACTUAL_CAPTURE_MONEY_WORK_SELECTOR_NOT_FM';Captures=$WorkSnapshots;Cases=$caseResults}
}else{
    $lines=& $executable $activeFixture $completeFixture $evidencePath 2>&1
    $code=$LASTEXITCODE;$lines | Set-Content -LiteralPath (Join-Path $outputPath 'checks.log') -Encoding UTF8
    if($code -ne 0){throw ($lines -join "`n")}
    $result=($lines -join "`n") | ConvertFrom-Json
}
foreach($path in $dependencies){if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -ne $pins[$path]){throw ('Source changed during checks: '+$path)}}
$hashes=@{}
foreach($artifact in (Get-ChildItem -LiteralPath $evidencePath -File -Recurse)){$hashes[$artifact.FullName]=(Get-FileHash -LiteralPath $artifact.FullName -Algorithm SHA256).Hash.ToLowerInvariant()}
$executionStatus=if($MoneyControl -or $WorkSnapshots.Count){$result.Status}else{'PASS_OWNED_MODERN_WORLD4_NATIVE_LIFECYCLE_NOT_FM_OR_PRIVATE_TRANSPORT'}
[ordered]@{Status=$executionStatus;Checks=$result;Sources=$pins;Artifacts=$hashes;Pricing='Lifecycle MOCK amounts/retention predicates, not approved money or game FX';Source='Direct compiled C implementation and retained owned sporting fixtures; no FM process'} |
    ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $outputPath 'RESULT.json') -Encoding UTF8
$pointer=if($MoneyControl){'ACTIVE_NATIVE_MONEY_CONTROL_CHECK.txt'}else{'ACTIVE_WORLD4_OWNER_CHECK.txt'}
$outputPath | Set-Content -LiteralPath (Join-Path $researchPath $pointer) -Encoding UTF8
$result | ConvertTo-Json -Compress
