# Builds a single-file exe by appending a zip payload and a footer to a prebuilt launcher.
# Needs only PowerShell (no compiler). Format: see README.md in this folder.
param(
    [Parameter(Mandatory = $true)] [string]$Zip,
    [Parameter(Mandatory = $true)] [string]$CacheId,
    [Parameter(Mandatory = $true)] [string]$ExeRel,
    [Parameter(Mandatory = $true)] [string]$Launcher,
    [Parameter(Mandatory = $true)] [string]$Out,
    # The app exe whose version resource the single-file exe shows (Properties > Details).
    [Parameter(Mandatory = $true)] [string]$VersionFrom
)
$ErrorActionPreference = "Stop"

if (-not (Test-Path $Launcher)) {
    throw "Launcher not found: $Launcher (rebuild it with tools\sfx\build_launcher.ps1)"
}
if ($CacheId -match '[\\/:|]' -or $ExeRel -match '\.\.|\|') {
    throw "Unsafe CacheId or ExeRel"
}
# .NET resolves relative paths against the process directory, not the PowerShell location.
$Zip = (Resolve-Path $Zip).Path
$Launcher = (Resolve-Path $Launcher).Path
$Out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)

# The launcher only starts ExeRel; fail here instead of on the user's PC when it is not in the zip.
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead($Zip)
try {
    $wanted = $ExeRel.Replace('\', '/')
    $found = $archive.Entries | Where-Object { $_.FullName.Replace('\', '/') -eq $wanted }
} finally { $archive.Dispose() }
if (-not $found) { throw "$ExeRel is not inside $Zip" }

# Content hash in the cache dir name: a rebuilt payload never reuses a stale extraction.
$hash = (Get-FileHash -Algorithm SHA256 $Zip).Hash.Substring(0, 12).ToLower()
$cfg = [Text.Encoding]::UTF8.GetBytes("$CacheId-$hash|$ExeRel")
$zipLen = (Get-Item $Zip).Length
# The version resource goes into a copy of the launcher before the payload is appended
# (rewriting resources would drop data appended after the PE image).
$launcherCopy = "$Out.launcher.tmp"
Copy-Item -Force -LiteralPath $Launcher -Destination $launcherCopy
try {
    & (Join-Path $PSScriptRoot "copy_version_resource.ps1") -From $VersionFrom -To $launcherCopy
    $stream = [IO.File]::Create($Out)
    try {
        foreach ($src in $launcherCopy, $Zip) {
            $reader = [IO.File]::OpenRead($src)
            try { $reader.CopyTo($stream) } finally { $reader.Dispose() }
        }
        $stream.Write($cfg, 0, $cfg.Length)
        $stream.Write([BitConverter]::GetBytes([uint32]$cfg.Length), 0, 4)
        $stream.Write([BitConverter]::GetBytes([uint64]$zipLen), 0, 8)
        $stream.Write([Text.Encoding]::ASCII.GetBytes("NMR5SFX1"), 0, 8)
    } finally { $stream.Dispose() }
} finally {
    Remove-Item -Force -LiteralPath $launcherCopy -ErrorAction SilentlyContinue
}
Write-Output ("{0}: {1:N1} MB" -f $Out, ((Get-Item $Out).Length / 1MB))
