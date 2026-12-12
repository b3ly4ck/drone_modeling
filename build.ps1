# Configure and build with CMake (MSYS2 g++ + make), then run both programs.
# Run from PowerShell:  .\build.ps1
$ErrorActionPreference = "Stop"
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;" + $env:PATH
Set-Location $PSScriptRoot

cmake -S . -B build -G "MSYS Makefiles" -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe
if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }
cmake --build build -j 8
if ($LASTEXITCODE -ne 0) { throw "build failed" }

New-Item -ItemType Directory -Force output\maps, output\flight | Out-Null
.\build\sweep.exe output\maps
if ($LASTEXITCODE -ne 0) { throw "sweep failed" }
.\build\flight.exe output\flight
if ($LASTEXITCODE -ne 0) { throw "flight failed" }
