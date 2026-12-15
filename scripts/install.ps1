$ErrorActionPreference = "Stop"

$Prefix = if ($env:PREFIX) { $env:PREFIX } else { Join-Path $env:LOCALAPPDATA "wlang" }
if ([string]::IsNullOrWhiteSpace($Prefix) -or $Prefix -eq "\" -or $Prefix -eq "/") {
    Write-Host "Error: Invalid PREFIX '$Prefix'." -ForegroundColor Red
    exit 1
}

$BinDir = Join-Path $Prefix "bin"
$LibDir = Join-Path $Prefix "lib\wlang"

$RootDir = Split-Path -Parent $PSScriptRoot

if (Test-Path (Join-Path $RootDir "bin\wl.exe")) {
    $WlBin = Join-Path $RootDir "bin\wl.exe"
    $RtwObj = Join-Path $RootDir "lib\wlang\rtw.o"
    $StdDir = Join-Path $RootDir "lib\wlang\std"
} elseif (Test-Path (Join-Path $RootDir "build\wl.exe")) {
    $WlBin = Join-Path $RootDir "build\wl.exe"
    $RtwObj = Join-Path $RootDir "build\rtw.o"
    $StdDir = Join-Path $RootDir "build\std"
} else {
    Write-Host "Error: Could not find compiled 'wl.exe' binary." -ForegroundColor Red
    Write-Host "If you are building from source, run 'cmake -B build && cmake --build build' first."
    exit 1
}

if (-not (Test-Path $RtwObj) -or -not (Test-Path $StdDir)) {
    Write-Host "Error: Incomplete build or package (missing rtw.o or std directory)." -ForegroundColor Red
    exit 1
}

Write-Host "Installing Wlang to $Prefix..."

New-Item -ItemType Directory -Force -Path $BinDir | Out-Null
New-Item -ItemType Directory -Force -Path $LibDir | Out-Null

Copy-Item -Force $WlBin (Join-Path $BinDir "wl.exe")
Copy-Item -Force $RtwObj (Join-Path $LibDir "rtw.o")

$DestStd = Join-Path $LibDir "std"
if (Test-Path $DestStd) {
    Remove-Item -Recurse -Force $DestStd
}
Copy-Item -Recurse -Force $StdDir $DestStd

Write-Host "Wlang installed successfully!" -ForegroundColor Green
Write-Host "  Binary:  $BinDir\wl.exe"
Write-Host "  Runtime: $LibDir\rtw.o"
Write-Host "  Stdlib:  $LibDir\std"

$UserPath = [Environment]::GetEnvironmentVariable("Path", "User")
$PathEntries = if ($UserPath) { $UserPath -split ';' | ForEach-Object { $_.TrimEnd('\') } } else { @() }
$NormalizedBinDir = $BinDir.TrimEnd('\')

if ($PathEntries -notcontains $NormalizedBinDir) {
    $CleanPath = if ($UserPath) { $UserPath.TrimEnd(';') } else { "" }
    $NewPath = if ($CleanPath) { "$CleanPath;$BinDir" } else { $BinDir }
    [Environment]::SetEnvironmentVariable("Path", $NewPath, "User")
    Write-Host ""
    Write-Host "Added '$BinDir' to your User PATH!" -ForegroundColor Cyan
}

$HasAs  = Get-Command "as.exe"  -ErrorAction SilentlyContinue
$HasLd  = Get-Command "ld.exe"  -ErrorAction SilentlyContinue
$HasGcc = Get-Command "gcc.exe" -ErrorAction SilentlyContinue

if (-not $HasAs -or -not $HasLd -or -not $HasGcc) {
    Write-Host ""
    Write-Host "C Toolchain (gcc.exe / as.exe / ld.exe) not found in PATH." -ForegroundColor Yellow

    if (Get-Command "winget" -ErrorAction SilentlyContinue) {
        Write-Host "Installing MinGW-w64 (WinLibs) via winget..." -ForegroundColor Cyan
        winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT --accept-source-agreements --accept-package-agreements
        if ($LASTEXITCODE -eq 0) {
            Write-Host "MinGW-w64 installed successfully!" -ForegroundColor Green
        } else {
            Write-Host "Warning: winget exited with code $LASTEXITCODE. If MinGW-w64 was already installed, restart your terminal." -ForegroundColor Yellow
        }
    } else {
        Write-Host "Warning: 'winget' was not found on this system." -ForegroundColor Red
        Write-Host "Please install MinGW-w64 manually (e.g., from winlibs.com or msys2.org) and add its 'bin' folder to your PATH."
    }
}

Write-Host ""
Write-Host "Please restart your terminal (PowerShell or CMD) to refresh your PATH and start using 'wl'." -ForegroundColor Yellow
