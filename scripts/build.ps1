param([string]$PlatformToolset = 'v143', [switch]$SkipTests, [switch]$RopeDiagnostics)
$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
Set-Location -LiteralPath $taskRoot
$pin = 'd1356bcbb96c61ea39e775bd286e51c8adb01ae2'
$upstreamDir = Join-Path $taskRoot 'upstream-ent'
$sourceDir = Join-Path $taskRoot 'build\source'
if (-not (Test-Path -LiteralPath $upstreamDir)) {
    git clone https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer.git $upstreamDir
    if ($LASTEXITCODE -ne 0) { throw 'Upstream clone failed' }
    git -C $upstreamDir checkout --detach $pin
    if ($LASTEXITCODE -ne 0) { throw 'Pinned upstream checkout failed' }
}
if (-not (Test-Path -LiteralPath $sourceDir)) {
    New-Item -ItemType Directory -Path (Join-Path $taskRoot 'build') -Force | Out-Null
    git -C $upstreamDir worktree add --detach $sourceDir $pin
    if ($LASTEXITCODE -ne 0) { throw 'Isolated source checkout failed' }
}
if ((git -C $sourceDir rev-parse HEAD) -ne $pin) { throw 'Unexpected build/source HEAD' }
python scripts/integrate.py
if ($LASTEXITCODE -ne 0) { throw 'Localization generation failed' }
$locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vsPath = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) { throw 'MSVC x64 build tools and Windows SDK are required' }
$msbuild = Join-Path $vsPath 'MSBuild\Current\Bin\MSBuild.exe'
$priorCl = $env:CL
try {
    $candidateOptions = @()
    if ($RopeDiagnostics) {
        $env:CL = "$priorCl /DENT_ROPE_DIAGNOSTICS=1"
        $candidateRoot = Join-Path $taskRoot 'build\candidates\rope-light'
        $candidateOptions += "/p:OutDir=$candidateRoot\bin\"
        $candidateOptions += "/p:IntDir=$candidateRoot\obj\"
    }
    & $msbuild (Join-Path $sourceDir 'EnhancedNativeTrainer\EnhancedNativeTrainer.vcxproj') /p:Configuration=Release /p:Platform=x64 "/p:PlatformToolset=$PlatformToolset" @candidateOptions /m:2 /v:minimal /nologo '/flp:logfile=build\localized-build.log;verbosity=minimal'
    if ($LASTEXITCODE -ne 0) { throw 'ASI build failed; inspect build/localized-build.log' }
} finally { $env:CL = $priorCl }
if (-not $SkipTests) { & (Join-Path $PSScriptRoot 'test.ps1') -VisualStudioPath $vsPath }
