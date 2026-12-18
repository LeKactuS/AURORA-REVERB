# Builds Aurora Reverb (VST3 + Standalone + DSP tests) in Release.
# Usage:  .\build.ps1            (incremental)
#         .\build.ps1 -Clean     (fresh build directory)
#         .\build.ps1 -Debug     (debug build)
param([switch]$Clean, [switch]$Debug)

$ErrorActionPreference = "Stop"
$root   = $PSScriptRoot
$build  = Join-Path $root "build"
$config = if ($Debug) { "Debug" } else { "Release" }

# Find cmake (PATH first, then the winget install location)
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $cmake = Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Kitware.CMake*" -Recurse -Filter cmake.exe -ErrorAction SilentlyContinue |
             Select-Object -First 1 -ExpandProperty FullName
}
if (-not $cmake) { throw "CMake not found. Install it with: winget install Kitware.CMake" }

if (-not (Test-Path (Join-Path $root "libs\JUCE\CMakeLists.txt"))) {
    Write-Host "Fetching JUCE..." -ForegroundColor Cyan
    git clone --depth 1 --branch 9.0.7 https://github.com/juce-framework/JUCE.git (Join-Path $root "libs\JUCE")
}

if ($Clean -and (Test-Path $build)) { Remove-Item -Recurse -Force $build }

& $cmake -S $root -B $build -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

& $cmake --build $build --config $config --parallel
if ($LASTEXITCODE -ne 0) { throw "Build failed (if FL Studio is open, close it: it locks the .vst3)" }

Write-Host ""
Write-Host "Done." -ForegroundColor Green
Write-Host "  VST3       : $root\dist\VST3\Aurora Reverb.vst3"
Write-Host "  Standalone : $build\AuroraReverb_artefacts\$config\Standalone\Aurora Reverb.exe"
Write-Host "  DSP tests  : $build\$config\AuroraDspTests.exe"
