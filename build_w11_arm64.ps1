# Windows 11 arm64: clean, build Release, test and create all distributables in dist\w11\arm64.
# Runs from a plain PowerShell window: finds Visual Studio (vswhere) and Qt ($env:QT_ROOT or the pinned default).
$ErrorActionPreference = "Stop"
& (Join-Path $PSScriptRoot "scripts\build_w11_shortcut.ps1") -Arch arm64
exit $LASTEXITCODE
