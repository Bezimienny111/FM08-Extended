param([string]$Workspace='J:\FM08dev',[Parameter(Mandatory=$true)][string]$PhaseFixture,[switch]$ModernCapture,[switch]$ModernLoad,[switch]$AiDiagnostics)
$ErrorActionPreference='Stop'
if($ModernCapture -and $ModernLoad){throw 'Choose modern capture OR modern load checks'}
if($AiDiagnostics -and !$ModernLoad){throw 'AI diagnostics require the modern load protocol fixture'}
$modulePath=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$referencePath=Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\src'
$researchPath=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_FINANCE_20261120'
$prefix=if($ModernLoad){'native-modern-load-'}elseif($ModernCapture){'native-modern-capture-'}else{'native-world4-'}
$outputPath=Join-Path $researchPath ($prefix+(Get-Date -Format 'yyyyMMdd-HHmmssfffffff'))
$msvcPath='V:\SDK\VS\VC\Tools\MSVC\14.41.34120'
$sdkPath='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvcPath\include;$sdkPath\Include\10.0.22621.0\ucrt;$sdkPath\Include\10.0.22621.0\shared;$sdkPath\Include\10.0.22621.0\um"
$env:LIB="$msvcPath\lib\x86;$sdkPath\Lib\10.0.22621.0\ucrt\x86;$sdkPath\Lib\10.0.22621.0\um\x86"
$compilerPath=Join-Path $msvcPath 'bin\Hostx64\x86\cl.exe'
$linkerPath=Join-Path $msvcPath 'bin\Hostx64\x86\link.exe'
New-Item -ItemType Directory -Path $outputPath | Out-Null
$sources=@('Fm08UefaWorld4.c','Fm08UefaWorld.c','Fm08UefaFinance2.c','Fm08UefaQualifying.c','Fm08UefaFinanceState.c','Fm08UefaFinance.c') | ForEach-Object {Join-Path $modulePath $_}
if($ModernCapture){$sources+=Join-Path $modulePath 'Fm08UefaPrivateTransport4.c'}
if($ModernLoad){$sources+=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeModernLoadPublicationUnit.c'}
$checkName=if($ModernLoad){'NativeModernLoadChecks'}elseif($ModernCapture){'NativeModernTransportChecks'}else{'NativeWorld4Checks'}
$sources+=Join-Path $Workspace ('FmLauncher\tests\UefaStateEnvelope.Checks\'+$checkName+'.c')
if($AiDiagnostics){
    $sources+=@('DecisionCollector.c','DecisionWrapper.c','DecisionInstall.c') | ForEach-Object { Join-Path $Workspace ('FmLauncher\native\AiDecisionDiagnostics\'+$_) }
}
$objects=@()
foreach($source in $sources){
    $name=[IO.Path]::GetFileNameWithoutExtension($source)
    $objectPath=Join-Path $outputPath ($name+'.obj');$objects+=,$objectPath
    $compileArgs=@('/nologo','/c','/TC','/O2','/Gy','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',('/I'+$modulePath),('/I'+$referencePath),('/Fo'+$objectPath),$source)
    if($AiDiagnostics){$compileArgs+='/DFM08_PRIVATE_AI_OBSERVATION'}
    $lines=& $compilerPath @compileArgs 2>&1
    $code=$LASTEXITCODE
    $lines | Set-Content -LiteralPath (Join-Path $outputPath ($name+'.build.log')) -Encoding UTF8
    if($code -ne 0){throw ($lines -join "`n")}
}
$executable=Join-Path $outputPath ($checkName+'.exe')
$lines=& $linkerPath /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /OPT:REF /SUBSYSTEM:CONSOLE ('/OUT:'+$executable) @objects kernel32.lib 2>&1
$code=$LASTEXITCODE
$lines | Set-Content -LiteralPath (Join-Path $outputPath 'link.log') -Encoding UTF8
if($code -ne 0){throw ($lines -join "`n")}
$outputName=if($ModernLoad){'modern-load.bin'}elseif($ModernCapture){'modern-capture.bin'}else{'world4-bootstrap.bin'}
$lines=& $executable $PhaseFixture (Join-Path $outputPath $outputName) 2>&1
$code=$LASTEXITCODE
$lines | Set-Content -LiteralPath (Join-Path $outputPath 'checks.log') -Encoding UTF8
if($code -ne 0){throw ($lines -join "`n")}
$result=($lines -join "`n") | ConvertFrom-Json
$hashes=@{}
if($ModernLoad){
    $nativeLoadSource=Join-Path $modulePath 'Fm08UefaPrivateLoad4.c'
    $hashes[$nativeLoadSource]=(Get-FileHash -LiteralPath $nativeLoadSource -Algorithm SHA256).Hash.ToLowerInvariant()
}
foreach($path in @($sources+$PhaseFixture+(Join-Path $modulePath 'Fm08UefaWorld4.h')+(Join-Path $modulePath 'Fm08UefaWorld.h')+(Join-Path $modulePath 'Fm08UefaFinance2.h')+$PSCommandPath+$executable)){
    $hashes[$path]=(Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
}
if($ModernCapture -or $ModernLoad){
    $header=Join-Path $modulePath 'Fm08UefaPrivateTransport.h'
    $hashes[$header]=(Get-FileHash -LiteralPath $header -Algorithm SHA256).Hash.ToLowerInvariant()
    $header=Join-Path $modulePath 'Fm08UefaPrivateLoad.h'
    $hashes[$header]=(Get-FileHash -LiteralPath $header -Algorithm SHA256).Hash.ToLowerInvariant()
}
[ordered]@{Status=$result.Status;Checks=$result;Hashes=$hashes;Source='Direct compiled C implementation; no FM process opened or modified'} |
    ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $outputPath 'RESULT.json') -Encoding UTF8
$pointer=if($ModernLoad){'ACTIVE_MODERN_NATIVE_LOAD_CHECK.txt'}elseif($ModernCapture){'ACTIVE_MODERN_NATIVE_CAPTURE_CHECK.txt'}else{'ACTIVE_WORLD4_NATIVE_CHECK.txt'}
$outputPath | Set-Content -LiteralPath (Join-Path $researchPath $pointer) -Encoding UTF8
$result | ConvertTo-Json -Compress
