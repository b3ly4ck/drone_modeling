# Build research_video.exe (SFML) and research.exe (console). Run from PowerShell: .\build.ps1
$ErrorActionPreference = "Stop"
$msys = "C:\msys64\ucrt64\bin"
$env:PATH = "$msys;" + $env:PATH
Set-Location $PSScriptRoot
foreach ($p in "research_video") {
    if (-not (Test-Path "$p.cpp")) { continue }
    & "$msys\g++.exe" -O2 -Wall -o "$p.exe" "$p.cpp" -lsfml-graphics -lsfml-window -lsfml-system
    if ($LASTEXITCODE -ne 0) { throw "build of $p failed" }
    # copy SFML dlls next to the exe
    foreach ($line in & C:\msys64\usr\bin\ldd.exe "$p.exe") {
        if ($line -match "=> (/ucrt64/bin/\S+\.dll)") {
            Copy-Item ("C:\msys64" + $Matches[1].Replace("/", "\")) . -Force
        }
    }
    Write-Host "OK: $p.exe"
}
# research: console program, no SFML
if (Test-Path "research.cpp") {
    & "$msys\g++.exe" -O2 -Wall -static -o research.exe research.cpp
    if ($LASTEXITCODE -ne 0) { throw "build of research failed" }
    Write-Host "OK: research.exe"
}
