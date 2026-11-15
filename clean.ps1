# "make clean": removes build intermediates. -Dist also removes the products in dist\.
# .tools\ (pinned CMake/Ninja/NSIS downloads) is kept; delete it by hand to force a new download.
param([switch]$Dist)
$ErrorActionPreference = "Stop"

$Root = $PSScriptRoot
$Targets = @(Join-Path $Root "build"; Join-Path $Root "dist\.stage")
$Targets += Get-ChildItem -Directory -Path $Root -Filter "build.stage.*" | ForEach-Object FullName
if (Test-Path (Join-Path $Root "dist")) {
    # Leftover of an interrupted publish step: dist\<os>\<arch>.previous.<pid>
    $Targets += Get-ChildItem -Directory -Path (Join-Path $Root "dist") | Get-ChildItem -Directory -Filter "*.previous.*" | ForEach-Object FullName
}
if ($Dist) { $Targets += Join-Path $Root "dist" }
foreach ($Target in $Targets) {
    if (Test-Path -LiteralPath $Target) {
        Remove-Item -Recurse -Force -LiteralPath $Target
        Write-Output "removed $Target"
    }
}
