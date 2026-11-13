# Windows 11 amd64: clean, build Release, test and create all distributables in dist\w11\amd64.
# Runs from a plain PowerShell window: finds Visual Studio (vswhere) and Qt ($env:QT_ROOT or the pinned default).
$ErrorActionPreference = "Stop"
& (Join-Path $PSScriptRoot "scripts\build_w11_shortcut.ps1") -Arch amd64
exit $LASTEXITCODE
