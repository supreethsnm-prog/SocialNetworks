# Builds socialnet.exe with g++ (MinGW). Usage:  .\build.ps1
Set-Location $PSScriptRoot
$sources = Get-ChildItem src -Filter *.cpp | ForEach-Object { $_.FullName }
g++ -std=c++17 -O2 -Wall -Wextra -o socialnet.exe $sources
if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED"; exit 1 }
Write-Host "Built socialnet.exe"
