param([string]$Workspace='J:\FM08dev',[Parameter(Mandatory=$true)][string]$Fixture)
$ErrorActionPreference='Stop'
$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$out=Join-Path $Workspace ('FmLauncher\data\research\UEFA_LAUNCHER_INTEGRATION_20261124\club-info-checks-'+(Get-Date -Format 'yyyyMMdd_HHmmss_ffff'))
New-Item -ItemType Directory -Path $out | Out-Null
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$sources=@('Fm08UefaClubInfo.c','Fm08UefaQualifying.c','Fm08UefaQualifierDraw.c') | ForEach-Object {Join-Path $module $_}
$sources+=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks\NativeClubInfoChecks.c'
$pins=[ordered]@{}
foreach($source in $sources){$pins[$source]=(Get-FileHash -LiteralPath $source).Hash.ToLowerInvariant()}
$result=& "$msvc\bin\Hostx64\x86\cl.exe" /nologo /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$module) ('/I'+(Join-Path $Workspace 'reference\OpenFM2007_20261117\mod\src')) ('/Fo'+$out+'\') ('/Fe'+(Join-Path $out 'Checks.exe')) $sources /link /INCREMENTAL:NO 2>&1
$code=$LASTEXITCODE;$result | Set-Content -LiteralPath (Join-Path $out 'build.log');if($code -ne 0){throw ($result -join "`n")}
$timer=[Diagnostics.Stopwatch]::StartNew()
$result=& (Join-Path $out 'Checks.exe') (Join-Path $Fixture 'qualifying.bin') (Join-Path $Fixture 'metadata.bin') 2>&1
$code=$LASTEXITCODE;$timer.Stop();$result | Set-Content -LiteralPath (Join-Path $out 'checks.log');if($code -ne 0){throw ($result -join "`n")}
[ordered]@{Status='OWNED_PROJECTION_AND_INFO_GETTER_CHECKS_NOT_FM_ACCEPTANCE';Output=$result;Seconds=$timer.Elapsed.TotalSeconds;Sources=$pins;Fixture=$Fixture;QualifyingSha256=(Get-FileHash -LiteralPath (Join-Path $Fixture 'qualifying.bin')).Hash;MetadataSha256=(Get-FileHash -LiteralPath (Join-Path $Fixture 'metadata.bin')).Hash;RemoteWrites=0;RemoteCalls=0;InstalledHooks=0} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $out 'RESULT.json') -Encoding UTF8
$out | Set-Content -LiteralPath (Join-Path (Split-Path $out) 'CURRENT_CLUB_INFO_CHECKS.txt') -Encoding UTF8
$result;Write-Output $out
