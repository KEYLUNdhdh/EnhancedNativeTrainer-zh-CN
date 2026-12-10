param([string]$VisualStudioPath)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $taskRoot
python scripts/check_rope_gun.py
if($LASTEXITCODE -ne 0){throw 'Rope integration check failed'}
if(-not $VisualStudioPath){
    $locator=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $VisualStudioPath=& $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if(-not $VisualStudioPath){throw 'MSVC x64 tools required'}
$testDir=Join-Path $taskRoot 'build\tests'
$vcvars=Join-Path $VisualStudioPath 'VC\Auxiliary\Build\vcvars64.bat'
$source=Join-Path $taskRoot 'tests\rope_gun_test.cpp'
$cmdFile=Join-Path $testDir 'compile-rope.cmd'
@"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cl /nologo /DENT_ROPE_DIAGNOSTICS=1 /std:c++17 /EHsc /utf-8 /W4 /WX /I"$testDir" "$source" /Fo"$testDir\rope_gun_test.obj" /Fe"$testDir\rope_gun_test.exe"
if errorlevel 1 exit /b 1
cl /nologo /DNDEBUG /DENT_ROPE_DIAGNOSTICS=0 /std:c++17 /EHsc /utf-8 /W4 /WX /I"$testDir" "$source" /Fo"$testDir\rope_gun_release_test.obj" /Fe"$testDir\rope_gun_release_test.exe"
"@ | Set-Content -LiteralPath $cmdFile -Encoding ascii
& $env:ComSpec /d /c $cmdFile
if($LASTEXITCODE -ne 0){throw 'Rope production tests failed to compile'}
$releaseResult=& (Join-Path $testDir 'rope_gun_release_test.exe')
if($LASTEXITCODE -ne 0){throw 'Rope Release tests failed'}
$releaseResult
$result=& (Join-Path $testDir 'rope_gun_test.exe')
if($LASTEXITCODE -ne 0){throw 'Rope production tests failed'}
$result
$paths=@('tests/rope_gun_test.cpp','scripts/check_rope_gun.py','scripts/test_rope_gun.ps1','scripts/integrate_rope_gun.py','scripts/integrate.py','scripts/integrate_bodyguard_drive.py')
$paths+=@('tests/rope_trace_cases.h','scripts/check_rope_trace.py')
$paths+=@('scripts/check_localization.py','scripts/check_vehicle_teleport_gun.py','scripts/check_bodyguard_sdk.ps1','scripts/record_bodyguard_validation.py','scripts/test.ps1')
foreach($name in @('rope_gun.cpp','rope_gun_keys.cpp','rope_gun_menu.cpp','rope_gun_trace.cpp','rope_gun_trace.h','rope_gun_trace_file.h','rope_gun.h','rope_gun_policy.h')){
    $paths+='features/rope_gun/'+$name
    $paths+='build/source/EnhancedNativeTrainer/src/features/'+$name
}
foreach($name in @('hotkeys.h','hotkeys.cpp','script.cpp','weapons.cpp','misc.cpp','../io/config_io.cpp')){$paths+='build/source/EnhancedNativeTrainer/src/features/'+$name}
$hashes=@{}
foreach($p in $paths){$hashes[$p]=(Get-FileHash -LiteralPath (Join-Path $taskRoot $p) -Algorithm SHA256).Hash.ToLowerInvariant()}
@{status='passed';result=$result;release_result=$releaseResult;files=$hashes;game_validation='not_run'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $taskRoot 'build\rope-test.json') -Encoding utf8
