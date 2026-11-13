# Dot-source this file. Locates the Windows toolchain so the build scripts work from a plain
# PowerShell window. Compatible with Windows PowerShell 5.1 and PowerShell 7.

# Qt pinned for Windows builds; override with $env:QT_ROOT (full path to the kit folder).
$script:Nmr5QtVersion = "6.12.0"

function Get-HostArch {
    # OSArchitecture stays correct when PowerShell itself runs emulated.
    $osArch = [System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString()
    switch ($osArch) {
        "X64" { return "amd64" }
        "Arm64" { return "arm64" }
        default { throw "Unsupported host architecture: $osArch" }
    }
}

function Assert-HostArch {
    param([Parameter(Mandatory = $true)][string]$Expected)
    $hostOs = if ($env:OS -eq "Windows_NT") { "w11" } else { "non-windows" }
    $hostArch = Get-HostArch
    if ($hostOs -ne "w11" -or $hostArch -ne $Expected) {
        [Console]::Error.WriteLine("This shortcut builds w11/$Expected only; host is $hostOs/$hostArch. No cross builds.")
        exit 2
    }
}

function Import-VcEnvironment {
    # Loads the MSVC environment (cl, link, rc, VCINSTALLDIR) for the target architecture.
    param([Parameter(Mandatory = $true)][ValidateSet("amd64", "arm64")][string]$TargetArch)

    $names = @{ amd64 = "x64"; arm64 = "arm64" }
    $target = $names[$TargetArch]
    if ($env:VSCMD_ARG_TGT_ARCH -eq $target -and (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        return
    }
    $hostName = $names[(Get-HostArch)]
    $vcArch = if ($hostName -eq $target) { $target } else { "${hostName}_$target" }

    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) {
        throw "vswhere.exe not found; install Visual Studio (or Build Tools) with the C++ workload"
    }
    $vsPath = & $vswhere -latest -products * -property installationPath
    if ($LASTEXITCODE -or -not $vsPath) { throw "vswhere found no Visual Studio installation" }
    $vcvarsall = Join-Path $vsPath "VC\Auxiliary\Build\vcvarsall.bat"
    if (-not (Test-Path $vcvarsall)) { throw "vcvarsall.bat not found: $vcvarsall (C++ workload missing?)" }

    $lines = & $env:ComSpec /d /s /c "`"$vcvarsall`" $vcArch && set"
    if ($LASTEXITCODE) { throw "vcvarsall.bat $vcArch failed ($LASTEXITCODE)" }
    foreach ($line in $lines) {
        if ($line -match '^([^=]+)=(.*)$') {
            Set-Item -Path "Env:$($Matches[1])" -Value $Matches[2]
        }
    }
    if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        throw "cl.exe not on PATH after vcvarsall.bat $vcArch (MSVC $target tools missing?)"
    }
}

function Add-QtToPath {
    # Puts Qt (and the CMake/Ninja shipped with the Qt installer, when none is on PATH) on PATH.
    param([Parameter(Mandatory = $true)][ValidateSet("amd64", "arm64")][string]$TargetArch)

    $kit = if ($TargetArch -eq "arm64") { "msvc2022_arm64" } else { "msvc2022_64" }
    $qtRoot = if ($env:QT_ROOT) { $env:QT_ROOT } else { "C:\Qt\$script:Nmr5QtVersion\$kit" }
    if (-not (Test-Path (Join-Path $qtRoot "bin\windeployqt.exe"))) {
        throw "Qt kit not found at $qtRoot; install Qt $script:Nmr5QtVersion ($kit) or set QT_ROOT"
    }
    $env:CMAKE_PREFIX_PATH = $qtRoot
    $env:PATH = (Join-Path $qtRoot "bin") + ";" + $env:PATH

    $qtTools = Join-Path (Split-Path (Split-Path $qtRoot -Parent) -Parent) "Tools"
    $fallbacks = @{ "cmake.exe" = "CMake_64\bin"; "ninja.exe" = "Ninja" }
    foreach ($tool in $fallbacks.Keys) {
        if (Get-Command $tool -ErrorAction SilentlyContinue) { continue }
        $dir = Join-Path $qtTools $fallbacks[$tool]
        if (-not (Test-Path (Join-Path $dir $tool))) { throw "$tool not found on PATH or in $dir" }
        $env:PATH = $dir + ";" + $env:PATH
    }
}

function Write-ProductList {
    param([Parameter(Mandatory = $true)][string]$DistDir)
    Write-Output "Products in ${DistDir}:"
    Get-ChildItem $DistDir | ForEach-Object {
        $bytes = if ($_.PSIsContainer) {
            (Get-ChildItem -Recurse -File $_.FullName | Measure-Object -Property Length -Sum).Sum
        } else { $_.Length }
        $suffix = if ($_.PSIsContainer) { "\" } else { "" }
        Write-Output ("  {0,8:N1} MB  {1}{2}" -f ($bytes / 1MB), $_.Name, $suffix)
    }
}
