# Packages an already built tree: app folder with Qt and the VC++ runtime, zip of that folder and
# the single-file exe. Needs the MSVC environment (VCINSTALLDIR) and windeployqt.
param(
    [Parameter(Mandatory = $true)]
    [string]$BuildDir,

    [Parameter(Mandatory = $true)]
    [string]$InstallDir,

    [Parameter(Mandatory = $true)]
    [string]$Version,

    [ValidateSet("amd64", "arm64")]
    [string]$Arch = "amd64"
)

$ErrorActionPreference = "Stop"

$RootDir = Split-Path -Parent $PSScriptRoot
$InstallParent = Split-Path $InstallDir -Parent
$StageRoot = Join-Path $InstallParent ".stage"
$StageDir = Join-Path $StageRoot "package-$PID"
$StageInstallDir = Join-Path $StageDir "nmr5_rtu"
$BaseName = "nmr5-rtu-$Version-w11-$Arch"
$CMake = if ($env:CPP_CMAKE_CMD) { $env:CPP_CMAKE_CMD } else { "cmake" }

try {
    if (Test-Path $StageDir) {
        Remove-Item -Recurse -Force $StageDir
    }
    New-Item -ItemType Directory -Force -Path $StageInstallDir | Out-Null

    # Native tools do not throw on failure; check every exit code.
    & $CMake --install $BuildDir --prefix $StageInstallDir --config Release
    if ($LASTEXITCODE) { throw "cmake install failed ($LASTEXITCODE)" }

    $ExePath = Join-Path $StageInstallDir "bin\nmr5_rtu.exe"
    if (-not (Test-Path $ExePath)) {
        throw "Executable not found: $ExePath"
    }

    $WinDeployQt = $env:WINDEPLOYQT
    if (-not $WinDeployQt) {
        $Command = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
        if ($Command) {
            $WinDeployQt = $Command.Source
        }
    }
    if (-not ($WinDeployQt -and (Test-Path $WinDeployQt))) {
        throw "windeployqt.exe not found; set WINDEPLOYQT or put Qt bin on PATH"
    }
    # --no-compiler-runtime: the VC++ DLLs are copied below; never drop a vc_redist installer into bin.
    & $WinDeployQt --release --no-compiler-runtime --qmldir (Join-Path $RootDir "qml") $ExePath
    if ($LASTEXITCODE) { throw "windeployqt failed ($LASTEXITCODE)" }

    # App-local VC++ runtime so the app starts on PCs without the VC++ Redistributable.
    $RedistDir = $env:VCToolsRedistDir
    if (-not $RedistDir -and $env:VCINSTALLDIR) {
        # VS 18 vcvars does not export VCToolsRedistDir; take the newest versioned redist.
        $RedistDir = Get-ChildItem -Directory (Join-Path $env:VCINSTALLDIR "Redist\MSVC") -ErrorAction SilentlyContinue |
            Where-Object Name -match '^\d+(\.\d+)+$' | Sort-Object { [version]$_.Name } | Select-Object -Last 1 -ExpandProperty FullName
    }
    $RedistArch = if ($Arch -eq "amd64") { "x64" } else { $Arch }
    $CrtDir = if ($RedistDir) { Get-ChildItem -Directory -Path (Join-Path $RedistDir $RedistArch) -Filter "Microsoft.VC*.CRT" -ErrorAction SilentlyContinue | Select-Object -First 1 }
    if (-not $CrtDir) { throw "VC++ CRT redist not found; run from a VS developer shell or use build_w11_$Arch.ps1" }
    Copy-Item -Force (Join-Path $CrtDir.FullName "*.dll") (Split-Path $ExePath -Parent)

    $StageZipPath = Join-Path $StageDir "$BaseName.zip"
    Compress-Archive -Path (Join-Path $StageInstallDir "*") -DestinationPath $StageZipPath

    $StageSingleExe = Join-Path $StageDir "$BaseName.exe"
    & (Join-Path $RootDir "tools\sfx\make_single_exe.ps1") -Zip $StageZipPath -CacheId "nmr5-rtu-cpp-$Version" `
        -ExeRel "bin\nmr5_rtu.exe" -Launcher (Join-Path $RootDir "tools\sfx\bin\nmr5_sfx_launcher-$Arch.exe") -Out $StageSingleExe

    $ZipPath = Join-Path $InstallParent "$BaseName.zip"
    $SingleExe = Join-Path $InstallParent "$BaseName.exe"
    foreach ($Old in $InstallDir, $ZipPath, $SingleExe) {
        if (Test-Path $Old) {
            Remove-Item -Recurse -Force $Old
        }
    }
    Move-Item -Force $StageInstallDir $InstallDir
    Move-Item -Force $StageZipPath $ZipPath
    Move-Item -Force $StageSingleExe $SingleExe

    Write-Output "Created $InstallDir"
    Write-Output "Created $ZipPath"
    Write-Output "Created $SingleExe"
} finally {
    if (Test-Path $StageRoot) {
        Remove-Item -Recurse -Force $StageRoot
    }
}
