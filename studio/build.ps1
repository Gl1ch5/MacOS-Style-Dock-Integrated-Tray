$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$SdkDir = Join-Path $Root "third_party\webview2"
$BuildDir = Join-Path $Root "build"
$InstallDir = Join-Path $env:LOCALAPPDATA "MacOSDock"

if (-not (Test-Path (Join-Path $SdkDir "build\native\include\WebView2.h"))) {
    Write-Host "[1/3] Downloading Microsoft.Web.WebView2 NuGet SDK..."
    New-Item -ItemType Directory -Force -Path $SdkDir | Out-Null
    $Nupkg = Join-Path $SdkDir "webview2.zip"
    Invoke-WebRequest -Uri "https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/1.0.2903.40" -OutFile $Nupkg
    Expand-Archive -Path $Nupkg -DestinationPath $SdkDir -Force
    Remove-Item $Nupkg -Force
}

Write-Host "[2/3] Configuring & building dock-settings.exe (Release)..."
cmake -S $Root -B $BuildDir -A x64 "-DWEBVIEW2_DIR=$SdkDir"
cmake --build $BuildDir --config Release

$ExePath = Join-Path $BuildDir "Release\dock-settings.exe"
if (-not (Test-Path $ExePath)) {
    throw "Build succeeded but dock-settings.exe was not found at $ExePath"
}

Write-Host "[3/3] Installing to $InstallDir\dock-settings.exe..."
New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null
Copy-Item -Path $ExePath -Destination (Join-Path $InstallDir "dock-settings.exe") -Force

Write-Host "Done! Installed: $InstallDir\dock-settings.exe"
