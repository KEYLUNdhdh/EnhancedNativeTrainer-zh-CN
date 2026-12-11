param([string]$VisualStudioPath)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $taskRoot
if(-not $VisualStudioPath){
    $locator=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $VisualStudioPath=& $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if(-not $VisualStudioPath){throw 'MSVC x64 tools required'}
$testDir=Join-Path $taskRoot 'build\tests'
$vcvars=Join-Path $VisualStudioPath 'VC\Auxiliary\Build\vcvars64.bat'
$source=Join-Path $taskRoot 'tests\rope_trace_file_test.cpp'
$sink=Join-Path $taskRoot 'build\source\EnhancedNativeTrainer\src\features\rope_gun_trace.cpp'
$cmdFile=Join-Path $testDir 'compile-rope-trace.cmd'
@"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cd /d "$testDir"
cl /nologo /O2 /DENT_ROPE_DIAGNOSTICS=1 /std:c++17 /EHsc /utf-8 /W4 /WX "$source" "$sink" /Fe"$testDir\rope_trace_file_test.exe" /link user32.lib
"@ | Set-Content -LiteralPath $cmdFile -Encoding ascii
& $env:ComSpec /d /c $cmdFile
if($LASTEXITCODE -ne 0){throw 'Windows trace sink test failed to compile'}
python scripts/check_rope_trace_flush.py
if($LASTEXITCODE -ne 0){throw 'Windows trace sink durability verification failed'}
