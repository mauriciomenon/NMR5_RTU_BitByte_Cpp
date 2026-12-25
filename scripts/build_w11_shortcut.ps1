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

# Release products come only from committed sources, so the printed commit names exactly what was packaged.
if (Test-Path (Join-Path $RootDir ".git")) {
    $Dirty = & git -C $RootDir status --porcelain --untracked-files=no
    if ($LASTEXITCODE) { throw "git status failed ($LASTEXITCODE)" }
    if ($Dirty) {
        [Console]::Error.WriteLine("Uncommitted changes; commit or stash them before building release products:")
        $Dirty | ForEach-Object { [Console]::Error.WriteLine($_) }
        exit 2
    }
    Write-Output "Source: $(& git -C $RootDir describe --tags --always) ($(& git -C $RootDir rev-parse HEAD))"
    # Commit and date shown in Sobre ("commit <hash> - <date>", read by CMakeLists.txt); only official builds set them.
    $env:NMR5_BUILD_COMMIT = (& git -C $RootDir rev-parse HEAD).Trim()
    $env:NMR5_BUILD_DATE = [DateTime]::UtcNow.ToString("yyyy-MM-dd")
    Write-Output "Build: commit $env:NMR5_BUILD_COMMIT - $env:NMR5_BUILD_DATE"
}

# dist\w11\<arch> is replaced only after build, tests and packaging pass (Publish-Dist in build_w11.ps1).
$Stale = @(Join-Path $RootDir "build"; Join-Path $RootDir "dist\.stage")
$Stale += Get-ChildItem -Directory -Path $RootDir -Filter "build.stage.*" | ForEach-Object FullName
foreach ($Path in $Stale) {
    if (Test-Path $Path) {
        Remove-Item -Recurse -Force $Path
    }
}

$global:LASTEXITCODE = 0
& (Join-Path $PSScriptRoot "build_w11.ps1")
# build_w11.ps1 can end with exit 2/3 (bootstrap) instead of throwing; pass that code on.
exit $LASTEXITCODE
