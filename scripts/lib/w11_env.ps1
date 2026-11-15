# Dot-source this file. Locates and verifies the Windows toolchain so the build scripts work from a
# plain PowerShell window. Every pinned version, URL and SHA-256 comes from tools\versions.env.
# Changes PATH and environment of the current process only. Compatible with Windows PowerShell 5.1
# and PowerShell 7.

$script:Nmr5RootDir = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

function Get-Nmr5Manifest {
    # tools\versions.env: KEY=VALUE lines (value optionally in double quotes) and # comments.
    $map = @{}
    foreach ($line in Get-Content (Join-Path $script:Nmr5RootDir "tools\versions.env")) {
        if ($line -match '^([A-Z0-9_]+)="?([^"]*)"?\s*$') { $map[$Matches[1]] = $Matches[2] }
    }
    return $map
}

function Exit-Bootstrap {
    # A tool is missing or has the wrong version: print the exact fix and exit 3.
    param([Parameter(Mandatory = $true)][string[]]$Lines)
    [Console]::Error.WriteLine("Bootstrap failed:")
    foreach ($line in $Lines) { [Console]::Error.WriteLine("  $line") }
    exit 3
}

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
    # Loads the MSVC environment (cl, link, rc, VCINSTALLDIR) for the target architecture and checks
    # it against the pinned Visual Studio major version and minimum MSVC toolset.
    param([Parameter(Mandatory = $true)][ValidateSet("amd64", "arm64")][string]$TargetArch)

    $manifest = Get-Nmr5Manifest
    $vsMajor = [int]$manifest.W11_VS_MAJOR
    $names = @{ amd64 = "x64"; arm64 = "arm64" }
    $target = $names[$TargetArch]
    $component = if ($TargetArch -eq "arm64") { "Microsoft.VisualStudio.Component.VC.Tools.ARM64" } else { "Microsoft.VisualStudio.Component.VC.Tools.x86.x64" }
    $install = @(
        "Visual Studio major version $vsMajor with the C++ desktop workload (MSVC toolset >= $($manifest.W11_MSVC_TOOLSET_MIN), component $component) is required. Install it with:",
        "  winget install -e --id Microsoft.VisualStudio.Community --override `"--passive --wait --add Microsoft.VisualStudio.Workload.NativeDesktop --add $component --includeRecommended`"",
        "If it is already installed, update it: open 'Visual Studio Installer' and choose Update."
    )

    if (-not ($env:VSCMD_ARG_TGT_ARCH -eq $target -and (Get-Command cl.exe -ErrorAction SilentlyContinue))) {
        $hostName = $names[(Get-HostArch)]
        $vcArch = if ($hostName -eq $target) { $target } else { "${hostName}_$target" }

        $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
        if (-not (Test-Path $vswhere)) { Exit-Bootstrap (@("vswhere.exe not found: $vswhere") + $install) }
        $vsPath = & $vswhere -latest -products * -version "[$vsMajor.0,$($vsMajor + 1).0)" -requires $component -property installationPath
        if ($LASTEXITCODE -or -not $vsPath) { Exit-Bootstrap $install }
        $vcvarsall = Join-Path $vsPath "VC\Auxiliary\Build\vcvarsall.bat"
        if (-not (Test-Path $vcvarsall)) { Exit-Bootstrap (@("vcvarsall.bat not found: $vcvarsall") + $install) }

        # The VS 18 vcvars scripts call vswhere.exe by name.
        $env:PATH = (Split-Path $vswhere -Parent) + ";" + $env:PATH
        $lines = & $env:ComSpec /d /s /c "`"$vcvarsall`" $vcArch && set"
        if ($LASTEXITCODE) { throw "vcvarsall.bat $vcArch failed ($LASTEXITCODE)" }
        foreach ($line in $lines) {
            if ($line -match '^([^=]+)=(.*)$') {
                Set-Item -Path "Env:$($Matches[1])" -Value $Matches[2]
            }
        }
    }

    $cl = Get-Command cl.exe -ErrorAction SilentlyContinue
    if (-not $cl) { Exit-Bootstrap (@("cl.exe is not available for $target after loading the Visual Studio environment.") + $install) }
    if ([int]([version]$env:VisualStudioVersion).Major -ne $vsMajor -or [version]$env:VCToolsVersion -lt [version]$manifest.W11_MSVC_TOOLSET_MIN) {
        Exit-Bootstrap (@("Found Visual Studio $env:VisualStudioVersion with MSVC toolset $env:VCToolsVersion.") + $install)
    }
    Write-Output ("  tool {0,-8} {1,-14} {2}" -f "vs", $env:VisualStudioVersion, $env:VSINSTALLDIR)
    Write-Output ("  tool {0,-8} {1,-14} {2}" -f "msvc", $env:VCToolsVersion, $cl.Source)
    Write-Output ("  tool {0,-8} {1,-14} {2}" -f "winsdk", "$env:WindowsSDKVersion".TrimEnd("\"), $env:WindowsSdkDir)
}

function Get-ToolVersion {
    # First x.y or x.y.z in the tool's version output; empty when the tool does not run.
    param([string]$Exe, [string]$Flag = "--version")
    if (-not ($Exe -and (Test-Path $Exe))) { return "" }
    $text = (& $Exe $Flag 2>$null | Select-Object -First 1)
    if ("$text" -match '(\d+\.\d+(\.\d+)?)') { return $Matches[1] }
    return ""
}

function Resolve-PinnedTool {
    # Returns @{ Exe; Source } for a pinned tool, in this order: repo cache .tools\<name>-<version>,
    # official download verified by SHA-256 (unpacked into the cache), then an installed copy with
    # exactly the pinned version. Otherwise exit 3 with the install command.
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][string]$Version,
        [Parameter(Mandatory = $true)][string]$Url,
        [Parameter(Mandatory = $true)][string]$Sha256,
        [Parameter(Mandatory = $true)][string]$ExeRel,
        [Parameter(Mandatory = $true)][string[]]$Installed,
        [Parameter(Mandatory = $true)][string]$WingetId,
        [string]$VersionFlag = "--version"
    )

    $toolsDir = Join-Path $script:Nmr5RootDir ".tools"
    $toolDir = Join-Path $toolsDir "$Name-$Version"
    $exe = Join-Path $toolDir $ExeRel
    if (Test-Path $exe) {
        # The folder name alone proves nothing: a cache that does not report the pinned version is replaced.
        $cached = Get-ToolVersion $exe $VersionFlag
        if ($cached -eq $Version) { return @{ Exe = $exe; Source = ".tools cache" } }
        # Write-Host: this function returns a value, and Write-Warning prints a localized prefix.
        Write-Host "WARNING: $toolDir reports version '$cached', not the pinned $Version; downloading it again."
        Remove-Item -Recurse -Force $toolDir
    }

    $zip = Join-Path $toolsDir "$Name-$Version.zip"
    $unpack = "$toolDir.unpack"
    New-Item -ItemType Directory -Force -Path $toolsDir | Out-Null
    $downloadError = ""
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $oldProgress = $ProgressPreference
        $ProgressPreference = "SilentlyContinue"
        # SourceForge (NSIS) answers the default browser-like user agent with an HTML page, not the file.
        try { Invoke-WebRequest -UseBasicParsing -UserAgent "curl/8.0" -Uri $Url -OutFile $zip } finally { $ProgressPreference = $oldProgress }
    } catch {
        $downloadError = $_.Exception.Message
    }

    if (-not $downloadError) {
        $actual = (Get-FileHash -Algorithm SHA256 $zip).Hash.ToLowerInvariant()
        if ($actual -ne $Sha256.ToLowerInvariant()) {
            Remove-Item -Force $zip
            throw "SHA-256 mismatch for $Url`n  expected $Sha256`n  actual   $actual`nNothing was unpacked. Check tools\versions.env against the publisher."
        }
        if (Test-Path $unpack) { Remove-Item -Recurse -Force $unpack }
        New-Item -ItemType Directory -Force -Path $unpack | Out-Null
        & (Join-Path $env:SystemRoot "System32\tar.exe") -xf $zip -C $unpack
        if ($LASTEXITCODE) { throw "tar.exe failed to unpack $zip ($LASTEXITCODE)" }
        # Archives with a single top-level folder (CMake) are flattened; flat ones (Ninja) are kept.
        $items = @(Get-ChildItem -Force $unpack)
        if ($items.Count -eq 1 -and $items[0].PSIsContainer) {
            Move-Item $items[0].FullName $toolDir
            Remove-Item -Recurse -Force $unpack
        } else {
            Move-Item $unpack $toolDir
        }
        Remove-Item -Force $zip
        if (-not (Test-Path $exe)) { throw "$ExeRel not found in $Url" }
        return @{ Exe = $exe; Source = "downloaded, SHA-256 verified" }
    }

    foreach ($candidate in $Installed) {
        if ((Get-ToolVersion $candidate $VersionFlag) -eq $Version) { return @{ Exe = $candidate; Source = "installed copy, exact version" } }
    }
    Exit-Bootstrap @(
        "$Name $Version is not in $toolDir, the download failed and no installed copy has that exact version.",
        "Download error: $downloadError",
        "Either unpack $Url (SHA-256 $Sha256) so that $exe exists, or install it with:",
        "  winget install -e --id $WingetId --version $Version"
    )
}

function Add-QtToPath {
    # Verifies the pinned Qt kit and puts Qt plus the pinned CMake, Ninja and NSIS first on this process's PATH.
    param([Parameter(Mandatory = $true)][ValidateSet("amd64", "arm64")][string]$TargetArch)

    $manifest = Get-Nmr5Manifest
    $qtVersion = $manifest.W11_QT_VERSION
    $kit = if ($TargetArch -eq "arm64") { "msvc2022_arm64" } else { "msvc2022_64" }
    $qtRoot = if ($env:QT_ROOT) { $env:QT_ROOT } else { "C:\Qt\$qtVersion\$kit" }
    $qtCore = Join-Path $qtRoot "bin\Qt6Core.dll"
    $found = if (Test-Path $qtCore) { (Get-Item $qtCore).VersionInfo.ProductVersion } else { "nothing" }
    if ($found -notlike "$qtVersion*" -or -not (Test-Path (Join-Path $qtRoot "bin\windeployqt.exe"))) {
        $package = "qt.qt6.$($qtVersion -replace '\.', '').win64_$kit"
        Exit-Bootstrap @(
            "Qt $qtVersion ($kit) is required at $qtRoot; found $found.",
            "Qt cannot be downloaded unattended (the Qt Online Installer needs a Qt account). Install it with:",
            "  curl.exe -L -o `"$env:TEMP\qt-online-installer.exe`" https://download.qt.io/official_releases/online_installers/qt-online-installer-windows-x64-online.exe",
            "  & `"$env:TEMP\qt-online-installer.exe`" --root C:\Qt --accept-licenses --default-answer --confirm-command install $package",
            "(it asks for the Qt account login). If the kit is installed elsewhere, point QT_ROOT at it:",
            "  `$env:QT_ROOT = `"D:\Qt\$qtVersion\$kit`""
        )
    }
    Write-Output ("  tool {0,-8} {1,-14} {2}" -f "qt", $found, $qtRoot)

    $suffix = $TargetArch.ToUpperInvariant()
    $qtTools = Join-Path (Split-Path (Split-Path $qtRoot -Parent) -Parent) "Tools"
    $pinned = @(
        @{ Name = "cmake"; ExeRel = "bin\cmake.exe"; Winget = "Kitware.CMake"; QtTools = "CMake_64\bin\cmake.exe" },
        @{ Name = "ninja"; ExeRel = "ninja.exe"; Winget = "Ninja-build.Ninja"; QtTools = "Ninja\ninja.exe" },
        # NSIS builds the installer; its manifest keys have no architecture suffix (one x86 zip).
        @{ Name = "nsis"; ExeRel = "makensis.exe"; Winget = "NSIS.NSIS"; QtTools = "NSIS\makensis.exe"; Flag = "/VERSION" }
    )
    $paths = @(Join-Path $qtRoot "bin")
    foreach ($tool in $pinned) {
        $key = "W11_" + $tool.Name.ToUpperInvariant()
        $flag = if ($tool.Flag) { $tool.Flag } else { "--version" }
        $url = if ($manifest["${key}_URL"]) { $manifest["${key}_URL"] } else { $manifest["${key}_URL_$suffix"] }
        $sha256 = if ($manifest["${key}_SHA256"]) { $manifest["${key}_SHA256"] } else { $manifest["${key}_SHA256_$suffix"] }
        $installed = @(Join-Path $qtTools $tool.QtTools)
        $onPath = Get-Command $tool.ExeRel.Split("\")[-1] -ErrorAction SilentlyContinue
        if ($onPath) { $installed += $onPath.Source }
        $resolved = Resolve-PinnedTool -Name $tool.Name -Version $manifest["${key}_VERSION"] -Url $url `
            -Sha256 $sha256 -ExeRel $tool.ExeRel -Installed $installed -WingetId $tool.Winget -VersionFlag $flag
        Write-Output ("  tool {0,-8} {1,-14} {2} ({3})" -f $tool.Name, (Get-ToolVersion $resolved.Exe $flag), $resolved.Exe, $resolved.Source)
        $paths += Split-Path $resolved.Exe -Parent
    }
    $env:CMAKE_PREFIX_PATH = $qtRoot
    $env:PATH = ($paths -join ";") + ";" + $env:PATH

    # Overrides read by build_w11.ps1 and package_w11.ps1: the product no longer comes from the pinned tools.
    $overrides = @(
        @{ Var = "CPP_CMAKE_CMD"; Pinned = "CMake $($manifest.W11_CMAKE_VERSION) (W11_CMAKE_VERSION)" },
        @{ Var = "NMR5_CMAKE_GENERATOR"; Pinned = "generator Ninja $($manifest.W11_NINJA_VERSION) (W11_NINJA_VERSION)" },
        @{ Var = "WINDEPLOYQT"; Pinned = "$(Join-Path $qtRoot 'bin\windeployqt.exe') of Qt $qtVersion (W11_QT_VERSION)" }
    )
    foreach ($override in $overrides) {
        $value = [Environment]::GetEnvironmentVariable($override.Var)
        if ($value) { Write-Output "WARNING: $($override.Var)=$value replaces the pinned $($override.Pinned) from tools\versions.env." }
    }
}

function Initialize-Nmr5Toolchain {
    # Bootstrap: resolve and verify every tool, print path + version (the build log is the provenance).
    param([Parameter(Mandatory = $true)][ValidateSet("amd64", "arm64")][string]$TargetArch)
    if ($env:NMR5_TOOLCHAIN_READY -eq $TargetArch) { return }
    Write-Output "Bootstrap (tools\versions.env):"
    Import-VcEnvironment -TargetArch $TargetArch
    Add-QtToPath -TargetArch $TargetArch
    $env:NMR5_TOOLCHAIN_READY = $TargetArch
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
