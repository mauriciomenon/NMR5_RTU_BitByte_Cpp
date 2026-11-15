param()

$ErrorActionPreference = "Stop"

$RootDir = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "lib\w11_env.ps1")

$Version = (Get-Content -Raw (Join-Path $RootDir "scripts\VERSION")).Trim()
$BuildDir = Join-Path $RootDir "build"
$StageBuildDir = Join-Path $RootDir "build.stage.$PID"
$Arch = Get-HostArch
$DistDir = Join-Path $RootDir "dist\w11\$Arch"
$StageParent = Join-Path $RootDir "dist\.stage"
$StageDistDir = Join-Path $StageParent "w11-$Arch-$PID"
$OldDistDir = "$DistDir.previous.$PID"
$InstallDir = Join-Path $StageDistDir "nmr5-rtu-bitbyte-cpp"

function Invoke-StageCleanup {
    if (Test-Path $StageBuildDir) {
        Remove-Item -Recurse -Force $StageBuildDir
    }
    if (Test-Path $StageDistDir) {
        Remove-Item -Recurse -Force $StageDistDir
    }
    if (Test-Path $StageParent) {
        Remove-Item -Force $StageParent -ErrorAction SilentlyContinue
    }
}

function Publish-Dist {
    if (Test-Path $OldDistDir) {
        Remove-Item -Recurse -Force $OldDistDir
    }
    if (Test-Path $DistDir) {
        Move-Item -Force $DistDir $OldDistDir
    }
    New-Item -ItemType Directory -Force -Path (Split-Path $DistDir -Parent) | Out-Null
    Move-Item -Force $StageDistDir $DistDir
    if (Test-Path $OldDistDir) {
        Remove-Item -Recurse -Force $OldDistDir
    }
    if (Test-Path $StageParent) {
        Remove-Item -Force $StageParent -ErrorAction SilentlyContinue
    }
}

try {
    Initialize-Nmr5Toolchain -TargetArch $Arch

    Invoke-StageCleanup
    New-Item -ItemType Directory -Force -Path $StageBuildDir, $StageDistDir | Out-Null

    $CMake = if ($env:CPP_CMAKE_CMD) { $env:CPP_CMAKE_CMD } else { "cmake" }
    # Native tools do not throw on failure; check every exit code.
    & $CMake -S $RootDir -B $StageBuildDir -G $(if ($env:NMR5_CMAKE_GENERATOR) { $env:NMR5_CMAKE_GENERATOR } else { "Ninja" }) -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE) { throw "cmake configure failed ($LASTEXITCODE)" }
    & $CMake --build $StageBuildDir --config Release
    if ($LASTEXITCODE) { throw "cmake build failed ($LASTEXITCODE)" }
    # --no-tests=error: a build that registered no tests must not pass as tested.
    & ctest --test-dir $StageBuildDir --output-on-failure --no-tests=error -C Release
    if ($LASTEXITCODE) { throw "ctest failed ($LASTEXITCODE)" }

    # App folder (Qt + VC++ runtime), zip and single-file exe.
    & (Join-Path $PSScriptRoot "package_w11.ps1") -BuildDir $StageBuildDir -InstallDir $InstallDir -Version $Version -Arch $Arch

    Publish-Dist
    if (Test-Path $BuildDir) {
        Remove-Item -Recurse -Force $BuildDir
    }
    if (Test-Path $StageBuildDir) {
        Remove-Item -Recurse -Force $StageBuildDir
    }
    Write-Output "Build finished."
    Write-ProductList -DistDir $DistDir
} catch {
    Invoke-StageCleanup
    throw
}
