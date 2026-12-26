# SPDX-License-Identifier: GPL-3.0-or-later
# Windows packaging: build -> windeployqt -> bundle ffmpeg -> zip (+ optional NSIS).
# Usage: pwsh -File scripts/package_win.ps1 [-QtDir C:\Qt\6.8.3\msvc2022_64]
param(
    [string]$QtDir = $env:QT_DIR,
    [string]$BuildType = "Release"
)
$ErrorActionPreference = "Stop"
Set-Location (Split-Path $PSScriptRoot -Parent)

if (-not $QtDir) {
    $cand = Get-ChildItem "C:\Qt" -Directory -ErrorAction SilentlyContinue |
            ForEach-Object { Get-ChildItem $_.FullName -Directory -Filter "msvc*_64" -ErrorAction SilentlyContinue } |
            Select-Object -First 1
    if ($cand) { $QtDir = $cand.FullName }
}
if (-not $QtDir) { throw "Qt not found. Pass -QtDir or set QT_DIR (e.g. C:\Qt\6.8.3\msvc2022_64)." }
$env:PATH = "$QtDir\bin;$env:PATH"
Write-Host "==> Qt: $QtDir"

$build = "build-win"
# NMake single-config avoids Ninja single/multi-config rule mismatch on runners
cmake -S . -B $build -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=$BuildType -DCMAKE_PREFIX_PATH="$QtDir"
if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }
cmake --build $build
if ($LASTEXITCODE -ne 0) { throw "cmake build failed" }

$exe = Join-Path $build "xInstaEasyExport.exe"
if (Test-Path (Join-Path $build $BuildType)) { $exe = Join-Path $build "$BuildType\xInstaEasyExport.exe" }
if (-not (Test-Path $exe)) { throw "executable not found: $exe" }
$exeDir = Split-Path $exe -Parent

Write-Host "==> windeployqt"
& "$QtDir\bin\windeployqt.exe" --release --qmldir src\ui --compiler-runtime $exe
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

Write-Host "==> bundle ffmpeg/ffprobe"
foreach ($t in @("ffmpeg", "ffprobe")) {
    $cmd = Get-Command "$t.exe" -ErrorAction SilentlyContinue
    if ($cmd) { Copy-Item $cmd.Source $exeDir -Force }
    else { Write-Warning "$t.exe not on PATH; install ffmpeg (choco install ffmpeg) for a self-contained package." }
}

New-Item -ItemType Directory -Force -Path dist | Out-Null
$zip = "dist\xInstaEasyExport-windows-x64.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path (Join-Path $exeDir "*") -DestinationPath $zip
Write-Host "==> artifact: $zip"

# Optional NSIS installer when makensis is available
$makensis = Get-Command makensis -ErrorAction SilentlyContinue
if ($makensis -and (Test-Path "packaging\installer.nsi")) {
    & makensis /DOUTDIR="$PWD\dist" /DSRCDIR="$exeDir" packaging\installer.nsi
    Write-Host "==> NSIS installer produced in dist\"
}