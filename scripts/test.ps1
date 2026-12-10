param([string]$VisualStudioPath)
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $taskRoot
python review-data/check_review.py
if ($LASTEXITCODE -ne 0) { throw 'Review validation failed' }
python scripts/check_localization.py
if ($LASTEXITCODE -ne 0) { throw 'Localization validation failed' }
if (-not $VisualStudioPath) {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $VisualStudioPath = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $VisualStudioPath) { throw 'MSVC x64 build tools are required' }
$testDir = Join-Path $taskRoot 'build\tests'
$testSource = Join-Path $taskRoot 'tests\translation_test.cpp'
$vcvars = Join-Path $VisualStudioPath 'VC\Auxiliary\Build\vcvars64.bat'
$testExe = Join-Path $testDir 'translation_test.exe'
$testObject = Join-Path $testDir 'translation_test.obj'
$commandFile = Join-Path $testDir 'compile.cmd'
@"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX /I"$testDir" "$testSource" /Fo"$testObject" /Fe"$testExe"
"@ | Set-Content -LiteralPath $commandFile -Encoding ascii
& $env:ComSpec /d /c $commandFile
if ($LASTEXITCODE -ne 0) { throw 'Production translation loader test failed to compile' }
$sandbox = Join-Path $testDir ('run-' + [guid]::NewGuid().ToString('N'))
$testOutput = & $testExe $sandbox (Join-Path $taskRoot 'localization\translation.ini')
if ($LASTEXITCODE -ne 0) { throw 'Production translation loader test failed' }
$testOutput
$testOutput | Set-Content -LiteralPath (Join-Path $taskRoot 'build\runtime-test.txt') -Encoding utf8
$testedFiles = @(
    'build/source/EnhancedNativeTrainer/src/io/translation.cpp',
    'build/source/EnhancedNativeTrainer/src/io/translation.h',
    'tests/translation_test.cpp',
    'localization/translation.ini'
)
$testedHashes = @{}
foreach ($path in $testedFiles) {
    $testedHashes[$path] = (Get-FileHash -LiteralPath (Join-Path $taskRoot $path) -Algorithm SHA256).Hash.ToLowerInvariant()
}
@{status='passed'; files=$testedHashes} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $taskRoot 'build\runtime-test.json') -Encoding utf8
& (Join-Path $PSScriptRoot 'test_bodyguard_drive.ps1') -VisualStudioPath $VisualStudioPath
& (Join-Path $PSScriptRoot 'test_rope_gun.ps1') -VisualStudioPath $VisualStudioPath
# Internal time-stop tests are archived, not part of the active ENT workflow.
# Original ZaWarudo V1.3 + SHVDNE is now the gameplay baseline.
