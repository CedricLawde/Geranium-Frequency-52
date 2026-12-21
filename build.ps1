[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release', 'RelWithDebInfo')]
    [string]$Configuration = 'Release',
    [string]$BuildDirectory = 'build-windows'
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Push-Location $PSScriptRoot
try {
    if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
        throw 'Install CMake 3.22+ and Visual Studio with Desktop development with C++ (including Windows SDK).'
    }
    if (-not (Test-Path -LiteralPath 'JUCE/CMakeLists.txt')) {
        & git submodule update --init --recursive
        if ($LASTEXITCODE -ne 0) { throw 'Could not download JUCE.' }
    }
    & cmake -S . -B $BuildDirectory -A x64
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
    & cmake --build $BuildDirectory --config $Configuration --parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    & ctest --test-dir $BuildDirectory -C $Configuration --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
} finally {
    Pop-Location
}
