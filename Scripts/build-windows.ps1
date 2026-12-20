<#
.SYNOPSIS
    Configures and builds LaTete on Windows.

.DESCRIPTION
    Run from a Developer PowerShell for Visual Studio so that MSVC is on PATH.

    Presets:
      release  Ninja + MSVC, Release build (VST3 + Standalone)   [default]
      dev      Ninja + MSVC, Debug build with preview tool and tests
      windows  Visual Studio 17 2022 solution, Release build

.EXAMPLE
    .\Scripts\build-windows.ps1
    .\Scripts\build-windows.ps1 -Preset dev
    .\Scripts\build-windows.ps1 -Preset windows
    .\Scripts\build-windows.ps1 -Preset release -JuceDir C:\JUCE
#>
param(
    [ValidateSet("dev", "release", "windows")]
    [string]$Preset = "release",

    [string]$JuceDir = $env:JUCE_DIR
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

if ([string]::IsNullOrWhiteSpace($JuceDir)) {
    if (Test-Path "$HOME\JUCE") {
        $JuceDir = "$HOME\JUCE"
    }
}

$env:JUCE_DIR = $JuceDir

Write-Host "==> Configuring preset '$Preset' (JUCE_DIR=$(if ($JuceDir) { $JuceDir } else { 'FetchContent' }))"
cmake --preset $Preset
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "==> Building"
if ($Preset -eq "windows") {
    cmake --build --preset windows --config Release --parallel
} else {
    cmake --build --preset $Preset --parallel
}
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if ($Preset -eq "dev") {
    Write-Host "==> Running tests"
    ctest --preset dev --output-on-failure
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host "==> Done. Artefacts live in build\$Preset\LaTete_artefacts\"
