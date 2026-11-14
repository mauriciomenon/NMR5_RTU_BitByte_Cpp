# Driver for the root shortcuts build_w11_<arch>.ps1: check host, clean, then build + test + package.
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("amd64", "arm64")]
    [string]$Arch
)

$ErrorActionPreference = "Stop"

$RootDir = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "lib\w11_env.ps1")
Assert-HostArch -Expected $Arch
# Bootstrap before cleaning: a missing tool must not cost the previous products.
Initialize-Nmr5Toolchain -TargetArch $Arch

$Stale = @(Join-Path $RootDir "build"; Join-Path $RootDir "dist\.stage"; Join-Path $RootDir "dist\w11\$Arch")
$Stale += Get-ChildItem -Directory -Path $RootDir -Filter "build.stage.*" | ForEach-Object FullName
foreach ($Path in $Stale) {
    if (Test-Path $Path) {
        Remove-Item -Recurse -Force $Path
    }
}

& (Join-Path $PSScriptRoot "build_w11.ps1")
exit 0
