param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
# Explicit stable source manifest retains the deliberately frozen Full/World4
# implementations. Do not activate unrelated pending optimizations by wildcard.
$baseline=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_PORT_20261117\private-controller-20261123-205300831264\UefaPrivate.rsp'
$output=Join-Path $Workspace ('FmLauncher\data\research\UEFA_MODERN_PORT_20261117\private-controller-summary-'+(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
New-Item -ItemType Directory -Path $output | Out-Null
$arguments=@(Get-Content -LiteralPath $baseline | Where-Object {$_ -notmatch '^/out:'})
$arguments+=('/out:"'+(Join-Path $output 'UefaPrivate.dll')+'"')
foreach($name in @('UefaAllocationDisplay','UefaAllocationSummaryImage','UefaPrivateSummaryPublisher','UefaDomesticRulesImage')){
    $arguments+=('"'+(Join-Path $Workspace ('FmLauncher\src\FmLauncher\'+$name+'.cs'))+'"')
}
$sourcePaths=@($arguments | Where-Object {$_ -match '^".*\.(cs|before)"$'} | ForEach-Object {$_.Trim('"')})
$pins=[ordered]@{}
foreach($path in $sourcePaths){$pins[$path]=(Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant()}
$response=Join-Path $output 'UefaPrivate.rsp';$arguments | Set-Content -LiteralPath $response -Encoding UTF8
& 'C:\Program Files\dotnet\dotnet.exe' 'C:\Program Files\dotnet\sdk\8.0.403\Roslyn\bincore\csc.dll' ('@'+$response)
if($LASTEXITCODE -ne 0){throw ('Summary controller compile failed: '+$output)}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash.ToLowerInvariant() -ne $pins[$path]){throw ('Source changed during controller build: '+$path)}}
Copy-Item -LiteralPath (Join-Path (Split-Path $baseline) 'UefaPrivate.runtimeconfig.json') -Destination (Join-Path $output 'UefaPrivate.runtimeconfig.json')
[ordered]@{Status='BUILT_NOT_STARTED';BaselineResponse=$baseline;Sources=@($sourcePaths | ForEach-Object {[ordered]@{Path=$_;Sha256=$pins[$_]}});ControllerSha256=(Get-FileHash -LiteralPath (Join-Path $output 'UefaPrivate.dll')).Hash.ToLowerInvariant()} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'BUILD.json') -Encoding UTF8
$output
