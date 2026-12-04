param([string]$Workspace='J:\FM08dev')
$ErrorActionPreference='Stop'
$module=Join-Path $Workspace 'FmLauncher\native\UefaModern'
$tests=Join-Path $Workspace 'FmLauncher\tests\UefaStateEnvelope.Checks'
$finance=Join-Path $Workspace 'FmLauncher\data\research\UEFA_MODERN_FINANCE_20261120'
$fixtureRoot=(Get-Content -LiteralPath (Join-Path $finance 'ACTIVE_PICKER_VIEW_CHECKS.txt') -Raw).Trim()
$fixture=Join-Path $fixtureRoot 'xml-stages.txt'
$previous=Get-Content -LiteralPath (Join-Path $fixtureRoot 'RESULT.json') -Raw | ConvertFrom-Json
foreach($item in $previous.Xml.PSObject.Properties){if((Get-FileHash -LiteralPath $item.Name).Hash -ne $item.Value){throw 'XML fixture changed'}}
$output=Join-Path $finance ('picker-binding-owned-'+(Get-Date -Format 'yyyyMMdd-HHmmssfffffff'))
New-Item -ItemType Directory -Path $output | Out-Null
Copy-Item -LiteralPath $fixture -Destination (Join-Path $output 'xml-stages.txt')
$msvc='V:\SDK\VS\VC\Tools\MSVC\14.41.34120';$sdk='C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE="$msvc\include;$sdk\Include\10.0.22621.0\ucrt;$sdk\Include\10.0.22621.0\shared;$sdk\Include\10.0.22621.0\um"
$env:LIB="$msvc\lib\x86;$sdk\Lib\10.0.22621.0\ucrt\x86;$sdk\Lib\10.0.22621.0\um\x86"
$compiler=Join-Path $msvc 'bin\Hostx64\x86\cl.exe';$linker=Join-Path $msvc 'bin\Hostx64\x86\link.exe'
$sources=@((Join-Path $module 'Fm08UefaPickerView.c'),(Join-Path $module 'Fm08UefaPickerLabels.c'),(Join-Path $module 'Fm08UefaPickerBinding.c'),(Join-Path $tests 'NativePickerBindingChecks.c'))
$pins=[ordered]@{};$objects=@()
foreach($path in ($sources+@((Join-Path $module 'Fm08UefaPickerView.h'),(Join-Path $module 'Fm08UefaPickerLabels.h'),(Join-Path $module 'Fm08UefaPickerBinding.h'),(Join-Path $module 'Fm08UefaPickerTransport.h')))){$pins[$path]=(Get-FileHash -LiteralPath $path).Hash}
foreach($path in $sources){
    $obj=Join-Path $output ([IO.Path]::GetFileNameWithoutExtension($path)+'.obj');$objects+=$obj
    & $compiler /nologo /c /TC /O2 /MT /W4 /WX /D_CRT_SECURE_NO_WARNINGS ('/I'+$module) ('/Fo'+$obj) $path
    if($LASTEXITCODE -ne 0){throw ('Compile failed: '+$path)}
}
& $linker /NOLOGO /MACHINE:X86 /INCREMENTAL:NO /SUBSYSTEM:CONSOLE ('/OUT:'+(Join-Path $output 'Binding.exe')) $objects kernel32.lib
if($LASTEXITCODE -ne 0){throw 'Picker binding link failed'}
$result=& (Join-Path $output 'Binding.exe') (Join-Path $output 'xml-stages.txt') 2>&1
$code=$LASTEXITCODE;$result | Set-Content -LiteralPath (Join-Path $output 'checks.log') -Encoding UTF8;$result | Write-Output
if($code -ne 0){throw 'Picker binding owned checks failed'}
foreach($path in $pins.Keys){if((Get-FileHash -LiteralPath $path).Hash -ne $pins[$path]){throw 'Source changed during check'}}
[ordered]@{Status='PASS_OWNED_X86_PICKER_NATIVE_LAYOUT_BINDING_NOT_FM';Sources=$pins;FixtureRoot=$fixtureRoot;FixtureSha256=(Get-FileHash -LiteralPath $fixture).Hash;Checks=([regex]::Match(($result -join "`n"),'PASS (\d+)').Groups[1].Value);FMProcessAccess=$false;HooksInstalled=$false;Limit='Read-only native-layout binding on owned objects. Actual owner snapshot callback, instruction-site installer and loaded new aliases remain separate pending work.'} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $output 'RESULT.json') -Encoding UTF8
$output | Set-Content -LiteralPath (Join-Path $finance 'ACTIVE_PICKER_BINDING_CHECKS.txt') -Encoding UTF8
$output
