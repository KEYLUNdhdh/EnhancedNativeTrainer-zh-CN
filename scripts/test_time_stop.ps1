param([string]$VisualStudioPath)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $taskRoot
python scripts/check_time_stop.py
if($LASTEXITCODE -ne 0){throw 'Time-stop integration check failed'}
python scripts/prepare_time_stop_native_test.py
if($LASTEXITCODE -ne 0){throw 'NativeHost test preparation failed'}
if(-not $VisualStudioPath){
    $locator=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $VisualStudioPath=& $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if(-not $VisualStudioPath){throw 'MSVC x64 tools required'}
$testDir=Join-Path $taskRoot 'build\tests\time-stop'
New-Item -ItemType Directory -Force -Path $testDir | Out-Null
$vcvars=Join-Path $VisualStudioPath 'VC\Auxiliary\Build\vcvars64.bat'
$commandFile=Join-Path $testDir 'compile.cmd'
@"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cd /d "$testDir"
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX "$taskRoot\tests\time_stop_test.cpp" "$taskRoot\features\time_stop\time_stop_controller.cpp" /Fe"$testDir\time_stop_test.exe"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX /I"$testDir" "$taskRoot\tests\time_stop_native_test.cpp" "$taskRoot\features\time_stop\time_stop_controller.cpp" /Fe"$testDir\time_stop_native_test.exe"
if errorlevel 1 exit /b 1
rc /nologo /fo "$testDir\known-version.res" "$taskRoot\tests\time_stop_memory_test.rc"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX /I"$testDir" "$taskRoot\tests\time_stop_memory_test.cpp" "$testDir\known-version.res" /Fe"$testDir\time_stop_memory_test.exe"
if errorlevel 1 exit /b 1
rc /nologo /d TEST_BUILD=9999 /d TEST_REVISION=1 /fo "$testDir\unknown-version.res" "$taskRoot\tests\time_stop_memory_test.rc"
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX /I"$testDir" "$taskRoot\tests\time_stop_memory_test.cpp" "$testDir\unknown-version.res" /Fe"$testDir\time_stop_unknown_version_test.exe"
"@ | Set-Content -LiteralPath $commandFile -Encoding ascii
& $env:ComSpec /d /c $commandFile
if($LASTEXITCODE -ne 0){throw 'Time-stop controller test compile failed'}
$result=& (Join-Path $testDir 'time_stop_test.exe')
if($LASTEXITCODE -ne 0){throw 'Time-stop controller tests failed'}
$result
$nativeResult=& (Join-Path $testDir 'time_stop_native_test.exe')
if($LASTEXITCODE -ne 0){throw 'Production NativeHost regression tests failed'}
$nativeResult
$memoryResult=& (Join-Path $testDir 'time_stop_memory_test.exe')
if($LASTEXITCODE -ne 0){throw 'Production frozen-state reader tests failed'}
$memoryResult
$unknownResult=& (Join-Path $testDir 'time_stop_unknown_version_test.exe') unsupported
if($LASTEXITCODE -ne 0){throw 'Unknown executable version was not rejected'}
$unknownResult
$paths=@('tests/time_stop_test.cpp','tests/time_stop_native_test.cpp','tests/time_stop_memory_test.cpp','tests/time_stop_memory_test.rc','scripts/test_time_stop.ps1','scripts/check_time_stop.py','scripts/prepare_time_stop_native_test.py')
$paths+=Get-ChildItem -LiteralPath (Join-Path $taskRoot 'features\time_stop') -File | ForEach-Object { 'features/time_stop/'+$_.Name }
$hashes=@{}
foreach($p in $paths){$hashes[$p]=(Get-FileHash -LiteralPath (Join-Path $taskRoot $p) -Algorithm SHA256).Hash.ToLowerInvariant()}
@{status='passed';result=$result;native_host_result=$nativeResult;memory_result=$memoryResult;unknown_version_result=$unknownResult;files=$hashes;game_validation='not_run';kind='offline test executables only; no ASI build'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $taskRoot 'build\time-stop-test.json') -Encoding utf8
