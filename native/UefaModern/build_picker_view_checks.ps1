param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$tests=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks'
$finance=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_FINANCE_20261120'
$output=Join-Path $finance ('picker-view-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfffffff'))
New-Item -ItemType Directory -Path $output | Out-Null
$proof=Get-Content -LiteralPath (Join-Path $finance 'STAGE_PICKER_LABEL_COLLISIONS_20261122.json') -Raw | ConvertFrom-Json
$inputRows=@();$xmlPins=[ordered]@{};$aliasPins=[ordered]@{}
foreach($item in $proof.Evidence){
    $path=[string]$item.Path
    if((Get-FileHash -LiteralPath $path).Hash -ne $item.Sha256){throw ('Changed XML: '+$path)}
    [xml]$xml=Get-Content -LiteralPath $path -Raw
    $aliasPath=Join-Path (Join-Path $finance 'stage-names-candidate-20261122-1325') ([IO.Path]::GetFileName($path))
    [xml]$aliases=Get-Content -LiteralPath $aliasPath -Raw
    $stages=@($xml.SelectNodes('/properties/list[@id="stages"]/record'))
    if($stages.Count -ne $item.Stages.Count){throw 'XML stage count differs from reviewed inventory'}
    $inputRows+=([string]$xml.properties.competition+' '+$stages.Count)
    for($i=0;$i -lt $stages.Count;$i++){
        $stage=$stages[$i];$expected=$item.Stages[$i]
        if([int]$stage.index -ne $expected.Index -or [string]$stage.id -ne $expected.Key){throw 'XML key/index differs'}
        $aliasStage=@($aliases.SelectNodes('/properties/list[@id="stages"]/record') | Where-Object {$_.id -eq $stage.id})
        if($aliasStage.Count -ne 1 -or [int]$aliasStage[0].index -ne [int]$stage.index){throw 'Alias key/index mismatch'}
        $aliasName=@($aliasStage[0].SelectNodes('.//integer[@id="stage_name"]'))
        if($aliasName.Count -ne 1){throw 'Ambiguous alias display name'}
        $nativeName=@($stage.SelectNodes('.//integer[@id="stage_name"]'))
        if($nativeName.Count -ne 1){throw 'Ambiguous native sporting name'}
        $inputRows+=([string]$stage.index+' '+[string]$stage.id+' '+[string]$aliasName[0].value+' '+[string]$nativeName[0].value)
    }
    $xmlPins[$path]=(Get-FileHash -LiteralPath $path).Hash
    $aliasPins[$aliasPath]=(Get-FileHash -LiteralPath $aliasPath).Hash
}
[IO.File]::WriteAllLines((Join-Path $output 'xml-stages.txt'),$inputRows,[Text.Encoding]::ASCII)
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$compiler=Join-Path $msvc 'bin\Hostx64\x86\cl.exe';$linker=Join-Path $msvc 'bin\Hostx64\x86\link.exe'
$sources=@((Join-Path $module 'Fm08UefaPickerView.c'),(Join-Path $module 'Fm08UefaPickerLabels.c'),(Join-Path $tests 'NativePickerViewChecks.c'))
$pins=[ordered]@{};$objects=@()
foreach($path in ($sources+@((Join-Path $module 'Fm08UefaPickerView.h'),(Join-Path $module 'Fm08UefaPickerLabels.h')))){$pins[$path]=(Get-FileHash -LiteralPath $path).Hash}
foreach($path in $sources){
    $obj=Join-Path $output ([IO.Path]::GetFileNameWithoutExtension($path)+'.obj');$objects+=$obj
    & $compiler /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$module) ('/Fo'+$obj) $path
    if($LASTEXITCODE -ne 0){throw ('Compile failed: '+$path)}
}
& $linker /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+(Join-Path $output 'Picker.exe')) $objects kernel32.lib
if($LASTEXITCODE -ne 0){throw 'Picker link failed'}
$result=& (Join-Path $output 'Picker.exe') (Join-Path $output 'xml-stages.txt') 2>&1
$code=$LASTEXITCODE;$result | Set-Content -LiteralPath (Join-Path $output 'checks.log') -Encoding UTF8
$result | Write-Output
if($code -ne 0){throw 'Picker view checks failed'}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash -ne $pins[$path]){throw 'Source changed during checks'}}
[ordered]@{Status='PASS_OWNED_XML_BOUND_PICKER_VIEW_AND_LABEL_RESOLVER_NOT_INSTALLED_OR_FM_TESTED';Sources=$pins;Xml=$xmlPins;DisplayAliasCandidateXml=$aliasPins;Checks=([regex]::Match(($result -join "`n"),'PASS (\d+)').Groups[1].Value);OwnedX86NameArrayAndStageLayouts=$true;FMProcessAccess=$false;HooksInstalled=$false;Limit='Coordinate permutation and guarded NAME pointer selection on OWNED layouts. Candidate XML must NOT replace sporting XML. New client/server NAME loading, native callbacks/ABI, request/stream/echo/rules and archive/current selection remain required.'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output | Set-Content -LiteralPath (Join-Path $finance 'ACTIVE_PICKER_VIEW_CHECKS.txt') -Encoding UTF8
$output
