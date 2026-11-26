# Packages an already built tree: app folder with Qt and the VC++ runtime, zip of that folder, the
# single-file exe and the NSIS installer. Needs the MSVC environment (VCINSTALLDIR), windeployqt and makensis.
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
$StageInstallDir = Join-Path $StageDir "nmr5-rtu-bitbyte-cpp"
$BaseName = "nmr5-rtu-bitbyte-cpp-$Version-w11-$Arch"
$CMake = if ($env:CPP_CMAKE_CMD) { $env:CPP_CMAKE_CMD } else { "cmake" }

try {
    if (Test-Path $StageDir) {
        Remove-Item -Recurse -Force $StageDir
    }
    New-Item -ItemType Directory -Force -Path $StageInstallDir | Out-Null

    # Native tools do not throw on failure; check every exit code.
    & $CMake --install $BuildDir --prefix $StageInstallDir --config Release
    if ($LASTEXITCODE) { throw "cmake install failed ($LASTEXITCODE)" }

    $ExePath = Join-Path $StageInstallDir "bin\nmr5-rtu-bitbyte-cpp.exe"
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
    & $WinDeployQt --release --no-compiler-runtime $ExePath
    if ($LASTEXITCODE) { throw "windeployqt failed ($LASTEXITCODE)" }
    # The Windows 11 style draws the native menus and fields; without its plugin Qt falls back to another style.
    $StylePlugin = Join-Path (Split-Path $ExePath -Parent) "styles\qmodernwindowsstyle.dll"
    if (-not (Test-Path $StylePlugin)) { throw "windeployqt left out the Windows 11 style: $StylePlugin" }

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
    & (Join-Path $RootDir "tools\sfx\make_single_exe.ps1") -Zip $StageZipPath -CacheId "nmr5-rtu-bitbyte-cpp-$Version" `
        -ExeRel "bin\nmr5-rtu-bitbyte-cpp.exe" -Launcher (Join-Path $RootDir "tools\sfx\bin\nmr5_sfx_launcher-$Arch.exe") -Out $StageSingleExe `
        -VersionFrom (Join-Path $StageInstallDir "bin\nmr5-rtu-bitbyte-cpp.exe")

    # Installer (Program Files, Start menu shortcut, uninstaller) from the same app folder.
    $MakeNsis = Get-Command makensis.exe -ErrorAction SilentlyContinue
    if (-not $MakeNsis) { throw "makensis.exe not found; use build_w11_$Arch.ps1 (it fetches the pinned NSIS) or put NSIS on PATH" }
    $StageInstaller = Join-Path $StageDir "$BaseName-installer.exe"
    & $MakeNsis.Source /V2 "/DAPP_VERSION=$Version" "/DAPP_DIR=$StageInstallDir" "/DOUT_FILE=$StageInstaller" (Join-Path $RootDir "tools\installer\nmr5_rtu.nsi")
    if ($LASTEXITCODE -or -not (Test-Path $StageInstaller)) { throw "makensis failed ($LASTEXITCODE)" }

    $ZipPath = Join-Path $InstallParent "$BaseName.zip"
    $SingleExe = Join-Path $InstallParent "$BaseName.exe"
    $Installer = Join-Path $InstallParent "$BaseName-installer.exe"
    foreach ($Old in $InstallDir, $ZipPath, $SingleExe, $Installer) {
        if (Test-Path $Old) {
            Remove-Item -Recurse -Force $Old
        }
    }
    Move-Item -Force $StageInstallDir $InstallDir
    Move-Item -Force $StageZipPath $ZipPath
    Move-Item -Force $StageSingleExe $SingleExe
    Move-Item -Force $StageInstaller $Installer

    Write-Output "Created $InstallDir"
    Write-Output "Created $ZipPath"
    Write-Output "Created $SingleExe"
    Write-Output "Created $Installer"
} finally {
    if (Test-Path $StageRoot) {
        Remove-Item -Recurse -Force $StageRoot
    }
}
