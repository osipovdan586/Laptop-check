$ErrorActionPreference = "Stop"

$QtPrefix = "F:\Qt\6.10.3\mingw_64"
$MingwBin = "F:\Qt\Tools\mingw1310_64\bin"
$CMakeBin = "F:\build-tools\cmake-4.5.2-windows-x86_64\bin"
$NinjaDir = "F:\build-tools"
$BuildDir = "F:\build-temp\LaptopCheck"

$env:PATH = "$MingwBin;$QtPrefix\bin;$CMakeBin;$NinjaDir;" + $env:PATH

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

cmake -S $PSScriptRoot -B $BuildDir -G Ninja `
    -DCMAKE_PREFIX_PATH="$QtPrefix" `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_CXX_COMPILER="$MingwBin\g++.exe"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

cmake --build $BuildDir
if ($LASTEXITCODE -ne 0) { throw "CMake build failed" }

& "$QtPrefix\bin\windeployqt.exe" --release --no-translations "$BuildDir\LaptopCheck.exe"
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

Write-Host "Build complete: $BuildDir\LaptopCheck.exe"
