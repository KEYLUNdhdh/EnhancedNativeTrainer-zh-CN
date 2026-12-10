$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
$locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vsPath = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) { throw 'MSVC x64 tools required' }
$testDir = Join-Path $taskRoot 'build\tests'
New-Item -ItemType Directory -Force -Path $testDir | Out-Null
$vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
$source = Join-Path $taskRoot 'build\source\EnhancedNativeTrainer\src\features\bodyguard_drive.cpp'
$units = @('bodyguard_drive.cpp','vehicle_seats.cpp','vehicle_teleport_gun.cpp','vehicle_teleport_targeting.cpp','vehicle_teleport_seat_policy.cpp','rope_gun.cpp','rope_gun_keys.cpp','rope_gun_menu.cpp','rope_gun_trace.cpp','time_stop.cpp','time_stop_controller.cpp','time_stop_memory.cpp','time_stop_menu.cpp','time.cpp','weapons.cpp','vehicles.cpp','bodyguards.cpp','drive_to_marker.cpp','teleportation.cpp','script.cpp','hotkeys.cpp','misc.cpp','../io/config_io.cpp')
$commands = foreach ($unit in $units) {
    $unitPath = Join-Path $taskRoot ('build\source\EnhancedNativeTrainer\src\features\' + $unit)
    'cl /nologo /Zs /std:c++17 /EHsc /W3 /wd4996 /wd4267 /DWIN32 /DNDEBUG /D_WINDOWS /D_USRDLL /DNativeTrainer_EXPORTS "' + $unitPath + '"'
    'if errorlevel 1 exit /b 1'
}
$checks = $commands -join "`r`n"
$commandFile = Join-Path $testDir 'syntax-driving.cmd'
@"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cd /d "$testDir"
$checks
"@ | Set-Content -LiteralPath $commandFile -Encoding ascii
$output = & $env:ComSpec /d /c $commandFile 2>&1
$output
if ($LASTEXITCODE -ne 0) { throw 'Production SDK syntax check failed' }
$hashes=@{}
foreach ($unit in ($units + @('bodyguard_drive.h','vehicle_seats.h','vehicle_ride_state.h','vehicle_teleport_gun.h','vehicle_teleport_geometry.h','vehicle_teleport_targeting.h','vehicle_teleport_seat_policy.h','rope_gun_trace.h','rope_gun_trace_file.h'))) {
    $relative='build/source/EnhancedNativeTrainer/src/features/'+$unit
    $hashes[$relative]=(Get-FileHash -LiteralPath (Join-Path $taskRoot $relative) -Algorithm SHA256).Hash.ToLowerInvariant()
}
@{status='passed'; units=$units; files=$hashes; kind='MSVC x64 syntax only, no linking or ASI'; source_sha256=(Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant(); output=($output -join "`n")} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $taskRoot 'build\bodyguard-sdk.json') -Encoding utf8
