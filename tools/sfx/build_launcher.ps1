# Rebuilds the prebuilt single-file launcher bin\nmr5_sfx_launcher-<arch>.exe with MSVC.
# Only needed when sfx_launcher.cpp, app.rc or nmr5_rtu.ico change. arm64 can be cross-built on amd64.
param(
    [ValidateSet("amd64", "arm64")]
    [string]$Arch = ""
)
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\..\scripts\lib\w11_env.ps1")
if (-not $Arch) { $Arch = Get-HostArch }
Import-VcEnvironment -TargetArch $Arch

$work = Join-Path ([IO.Path]::GetTempPath()) "nmr5_sfx_build_${Arch}_$PID"
New-Item -ItemType Directory -Force $work | Out-Null
try {
    $obj = Join-Path $work "sfx_launcher.obj"
    $res = Join-Path $work "app.res"
    $binDir = Join-Path $PSScriptRoot "bin"
    $out = Join-Path $binDir "nmr5_sfx_launcher-$Arch.exe"
    New-Item -ItemType Directory -Force $binDir | Out-Null

    # /MT: static CRT, the launcher must start on a PC with no VC++ runtime. /Brepro: same bytes on rebuild.
    & cl /nologo /std:c++20 /O2 /MT /EHsc /W4 /WX /guard:cf /Brepro /DUNICODE /D_UNICODE /c (Join-Path $PSScriptRoot "sfx_launcher.cpp") "/Fo$obj"
    if ($LASTEXITCODE) { throw "cl failed ($LASTEXITCODE)" }
    & rc /nologo /i $PSScriptRoot /fo $res (Join-Path $PSScriptRoot "app.rc")
    if ($LASTEXITCODE) { throw "rc failed ($LASTEXITCODE)" }
    & link /nologo /SUBSYSTEM:WINDOWS /guard:cf /Brepro "/OUT:$out" $obj $res user32.lib
    if ($LASTEXITCODE) { throw "link failed ($LASTEXITCODE)" }
    Write-Output ("{0}: {1:N0} KB" -f $out, ((Get-Item $out).Length / 1KB))
} finally {
    Remove-Item -Recurse -Force $work
}
