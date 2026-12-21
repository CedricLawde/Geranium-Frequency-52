[CmdletBinding()]
param([string]$BuildDirectory = 'build-windows')
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
& "$PSScriptRoot/build.ps1" -BuildDirectory $BuildDirectory
Push-Location $PSScriptRoot
try {
    $version = '0.3.1'
    $destination = Join-Path 'release' "$version-Windows-x64"
    New-Item -ItemType Directory -Force -Path $destination | Out-Null
    $plugin = Join-Path $BuildDirectory 'GF52_artefacts/Release/VST3/Geranium Frequency 52.vst3'
    if (-not (Test-Path -LiteralPath $plugin)) { throw 'Missing VST3 bundle.' }
    Copy-Item -LiteralPath $plugin -Destination $destination -Recurse -Force
    Copy-Item -LiteralPath 'WINDOWS.md' -Destination $destination -Force
    $archive = "Geranium-Frequency-52-$version-VST3-Windows-x64.zip"
    Compress-Archive -Path "$destination/*" -DestinationPath $archive -Force
    Write-Output (Join-Path $PSScriptRoot $archive)
} finally {
    Pop-Location
}
