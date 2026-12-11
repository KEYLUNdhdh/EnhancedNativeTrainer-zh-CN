param([string]$VisualStudioPath)
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $taskRoot
python scripts/check_bodyguard_drive.py
if ($LASTEXITCODE -ne 0) { throw 'Bodyguard integration checks failed' }
if (-not $VisualStudioPath) {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $VisualStudioPath = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $VisualStudioPath) { throw 'MSVC x64 build tools are required' }
$testDir = Join-Path $taskRoot 'build\tests'
$vcvars = Join-Path $VisualStudioPath 'VC\Auxiliary\Build\vcvars64.bat'
$testSource = Join-Path $taskRoot 'tests\bodyguard_drive_test.cpp'
$commandFile = Join-Path $testDir 'compile-driving.cmd'
@"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX /I"$testDir" "$testSource" /Fo"$testDir\bodyguard_drive_test.obj" /Fe"$testDir\bodyguard_drive_test.exe"
"@ | Set-Content -LiteralPath $commandFile -Encoding ascii
& $env:ComSpec /d /c $commandFile
if ($LASTEXITCODE -ne 0) { throw 'Production bodyguard controller test failed to compile' }
$testOutput = & (Join-Path $testDir 'bodyguard_drive_test.exe')
if ($LASTEXITCODE -ne 0) { throw 'Production bodyguard controller test failed' }
$testOutput
$testedHashes = @{}
$testedPaths = @('features\bodyguard_drive\bodyguard_drive.cpp','features\bodyguard_drive\bodyguard_drive.h','features\bodyguard_drive\bodyguard_drive_policy.h','features\bodyguard_drive\tour_points.json','tests\bodyguard_drive_test.cpp','scripts\integrate_bodyguard_drive.py','scripts\integrate.py','scripts\check_bodyguard_drive.py','scripts\test_bodyguard_drive.ps1','features\vehicle_seats\vehicle_seats.cpp','features\vehicle_seats\vehicle_seats.h','scripts\integrate_vehicle_seats.py')
$testedPaths += @('features\vehicle_teleport_gun\vehicle_teleport_gun.cpp','features\vehicle_teleport_gun\vehicle_teleport_gun.h','tests\vehicle_teleport_gun_cases.h','scripts\integrate_vehicle_teleport_gun.py','scripts\check_vehicle_teleport_gun.py')
$testedPaths += @('tests\vehicle_teleport_ray_cases.h','tests\vehicle_teleport_occupancy_cases.h')
$testedPaths += @('tests/vehicle_teleport_input_cases.h')
$testedPaths += @('tests/vehicle_teleport_v2_cases.h','tests/vehicle_teleport_geometry_cases.h','tests/vehicle_teleport_hybrid_cases.h','tests/vehicle_teleport_driver_cases.h','tests/vehicle_teleport_v2_integration_cases.h')
$testedPaths += @('features/vehicle_seats/vehicle_ride_state.h','tests/vehicle_seat_force_cases.h')
$testedPaths += @('tests/vehicle_seat_corpse_cases.h')
$testedPaths += @('features/vehicle_teleport_gun/vehicle_teleport_geometry.h','features/vehicle_teleport_gun/vehicle_teleport_targeting.h','features/vehicle_teleport_gun/vehicle_teleport_targeting.cpp','features/vehicle_teleport_gun/vehicle_teleport_seat_policy.h','features/vehicle_teleport_gun/vehicle_teleport_seat_policy.cpp')
foreach ($name in @('vehicle_teleport_geometry.h','vehicle_teleport_targeting.h','vehicle_teleport_targeting.cpp','vehicle_teleport_seat_policy.h','vehicle_teleport_seat_policy.cpp')) {
    $testedPaths += 'build/source/EnhancedNativeTrainer/src/features/' + $name
}
foreach ($name in @('bodyguard_drive.cpp','bodyguard_drive.h','bodyguard_drive_policy.h','bodyguard_drive_points.h','bodyguards.cpp','drive_to_marker.cpp','teleportation.cpp','vehicles.cpp','vehicle_seats.cpp','vehicle_seats.h','vehicle_ride_state.h','vehicle_teleport_gun.cpp','vehicle_teleport_gun.h','weapons.cpp','script.cpp')) {
    $testedPaths += 'build\source\EnhancedNativeTrainer\src\features\' + $name
}
foreach ($path in $testedPaths) {
    $testedHashes[$path.Replace('\','/')] = (Get-FileHash -LiteralPath (Join-Path $taskRoot $path) -Algorithm SHA256).Hash.ToLowerInvariant()
}
@{status='passed'; result=$testOutput; game_validation='not_run'; files=$testedHashes} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $taskRoot 'build\bodyguard-test.json') -Encoding utf8
