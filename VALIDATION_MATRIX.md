# NMR5 RTU BitByte (C++) validation matrix

This file records what was actually validated for the C++/Qt app and what is
still pending on each target platform. All commands run from the repository
root.

## Artifact types

- `build_<os>_<arch>`: root shortcut. Checks host OS/arch, cleans, then build,
  tests and packaging.
- `scripts/build_<os>`: same build, tests and packaging without the host check.
- `scripts/variants/build_run_<os>`: same as `scripts/build_<os>`, then starts the generated executable.
- Final artifacts live under `dist/<os>/<arch>/`. `<version>` below is the
  content of `scripts/VERSION`.

## Current status

| Platform | Build | Tests | Runtime smoke | Package | Notes |
| --- | --- | --- | --- | --- | --- |
| macOS arm64 | Pending | Pending | Pending | Pending | 2.0.0 (Qt Widgets): `package_macos.sh` changed without a run. Up to 1.6.0 (QML): 2026-10-05: clean build via `build_macos.sh` with Qt 6.11.0 official installer; dmg checksum verified, packaged binary runtime log OK, visual capture OK. Earlier runs used Homebrew Qt. Not re-run after the 2026-11-13 packaging changes. |
| Windows 11 amd64 | OK | OK | OK | OK | 2026-11-26 (2.0.0, Qt Widgets, commit b7b80ed): `build_w11_amd64.ps1` on Windows 11 Pro 10.0.26300, Visual Studio 18 (MSVC 19.52.37029), Qt 6.12.1 msvc2022_64, Ninja, Release, 114 s with 2 jobs; ctest 10/10 (one QtTest per module of `src/core` plus `nmr5_ui_smoke_tests` offscreen and `nmr5_version_check`). windeployqt copied `styles\qmodernwindowsstyle.dll` (checked by `package_w11.ps1`). Single-file exe captured by PrintWindow (client 1060 x 760) with APPDATA and LOCALAPPDATA isolated, next to the Rust 2.0.0 exe: the five tabs, `Editar` and `Configuracoes > Tema` open, right click on a cell, `--eng 37.5`, converter result and error, search with `Ir` and sort, `Grafico da escala`, `Sobre` and `Guia NMR5`, and `Editar` open in the 7 themes; the 1 px lines measured 0-2 px from the Rust app (table rows 32 px against 31.65). No error log written in 19 runs. The app ends in 0.1 s on WM_CLOSE. Personal-data scan of the extracted zip, single exe and installer (211 files): no user path besides Qt's own build machine (`C:\Users\qt\work`), only the author name and the repository URLs. Real keyboard, real mouse and the installer were not exercised. Earlier: 2026-11-13: `build_w11_amd64.ps1` on Windows 11 Pro 10.0.26300, Visual Studio 18.12.0 (MSVC 19.52.37029), Qt 6.12.0 msvc2022_64, Ninja, Release. ctest 2/2. Single-file exe started cold and cached, window `NMR5 RTU` alive after 6 s, GUI subsystem, no console. 2026-11-15 (1.2.0): same script and toolchain, ctest 2/2 (QtTest 38 passed). App-folder exe driven by UI Automation: `Editar` copy menu on the three tables with the clipboard text checked, both search fields filtering. Real right click, Ctrl/Shift click and keyboard shortcuts were not exercised. 2026-11-15 (1.3.0, build 104, commit 7163c90): same script and toolchain from a clean dist, ctest 2/2 (QtTest 40 passed); the clone path was mapped to a short drive (subst) because makensis cannot open paths over 260 characters. Release single-file exe driven only by UI Automation with PrintWindow captures: Configuracoes > Tema open, Claro and Escuro, theme restored after restart, Ajuda > Sobre with build and date, channel window with full IP, accent-free live search, FORA ESCALA status. Launcher cache cleanup checked on 10 fake cache dirs in a private LOCALAPPDATA (old version, old names, in-use dir, .tmp- dir, other apps). Real keyboard shortcuts (Ctrl+Shift+C, Shift+F10) were not exercised. 2026-11-16 (1.3.1, build 109, commit 37c7389): same script and toolchain through a subst drive, ctest 3/3 (new `nmr5_window_tests`: Main.qml offscreen on a small screen; it failed on the 1.3.0 QML). Release single-file exe copied to a folder with space and accent, started without admin: at 100% on a 1920x1200 screen the window is 1260x931 as in 1.3.0; with QT_SCALE_FACTOR=1.4 (a 1920x1080 laptop at 125%) the window stays inside the work area and the calculator column scrolls to its last row (UIA RangeValue on its scroll bar, PrintWindow captures). PTNO/BitByte boundary cases and the analog calculator in `Medido` mode re-checked through UIA. Personal-data scan of the extracted zip, installer and single exe: 0 user paths (only the author name and Qt time zone names). The input-mode combo box popup is not reachable through UIA; `mA`, `INT16` and `HEX16` are covered by the QtTest cases. The 1.3.1 installer was not run (needs admin); the NSIS script is the one tested with 1.3.0. |
| Windows 11 arm64 | Pending | Pending | Pending | Pending | Needs an arm64 host with Qt `msvc2022_arm64`. Only the launcher `nmr5_sfx_launcher-arm64.exe` was cross-built. |
| Debian 13 amd64 | Pending | Pending | Pending | Pending | 2.0.0 (Qt Widgets): scripts changed without a run. Up to 1.6.0 (QML): 2026-11-13: `build_debian_amd64.sh` in WSL Debian 13 on a fresh clone, g++ 14.2.0, Qt 6.8.2 from apt, Release. ctest 2/2. Single-file executable alive for 8 s with `QT_QPA_PLATFORM=offscreen`. Zip paths relative, `.deb` Depends checked with `dpkg-deb -I`. The `.deb` was not installed. No run on a real display. 2026-11-15 (1.2.0): `build_debian_amd64_wsl.ps1`, ctest 2/2; copy and search not exercised on a display. 2026-11-15 (1.3.0, build 104): `build_debian_amd64_wsl.ps1`, ctest 2/2, bundle check OK; not run on a display. 2026-11-16 (1.3.1, commit 37c7389): `build_debian_amd64_wsl.ps1`, ctest 3/3 (window test offscreen), bundle check OK, sha256 of the 4 products checked after the copy back; personal-data scan 0 user paths; not run on a display. |
| Debian arm64 | Pending | Pending | Pending | Pending | Needs an arm64 host. |
| Artix amd64/arm64 | Pending | Pending | Pending | Pending | Needs distro validation with Qt packages from pacman. |

## Windows 11 command set

Plain PowerShell window; the script finds Visual Studio and Qt:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build_w11_amd64.ps1
```

Expected outputs in `dist\w11\<arch>\`:

- `nmr5-rtu-bitbyte-cpp-<version>-w11-<arch>.exe` (single file)
- `nmr5-rtu-bitbyte-cpp-<version>-w11-<arch>-installer.exe` (NSIS installer, needs admin)
- `nmr5-rtu-bitbyte-cpp-<version>-w11-<arch>.zip`
- `nmr5-rtu-bitbyte-cpp\` (app folder, same content as the zip)

Smoke: start the single-file exe twice (first run extracts to
`%LOCALAPPDATA%\NMR5_RTU_cache`), confirm one `nmr5-rtu-bitbyte-cpp.exe` process with the
`NMR5 RTU BitByte <version> - C++` window after about 6 s and no console window.

## Debian command set

```bash
./build_debian_amd64.sh
QT_QPA_PLATFORM=offscreen timeout 8 dist/debian/amd64/nmr5-rtu-bitbyte-cpp-<version>-debian-amd64.run
unzip -l dist/debian/amd64/nmr5-rtu-bitbyte-cpp-<version>-debian-amd64.zip
dpkg-deb -I dist/debian/amd64/nmr5-rtu-bitbyte-cpp-<version>-debian-amd64.deb
```

Expected outputs in `dist/debian/<arch>/`:

- `nmr5-rtu-bitbyte-cpp-<version>-debian-<arch>.run` (normal product: single file, Qt bundled)
- `nmr5-rtu-bitbyte-cpp-<version>-debian-<arch>.zip` (same app folder: `nmr5-rtu-bitbyte-cpp` launcher,
  `bin/`, `lib/`, `plugins/`, `qml/`, `share/`)
- `nmr5-rtu-bitbyte-cpp-<version>-debian-<arch>-thin` (bare binary, needs the Qt apt packages)
- `nmr5-rtu-bitbyte-cpp-<version>-debian-<arch>.deb` (package-manager variant, system Qt in `Depends`)

The build itself fails unless the bundle passes two checks in
`scripts/bundle_debian.sh`: `ldd` resolves every library inside the bundle (or
to a listed host base library), and the app started offscreen in a clean
environment maps no Qt/ICU file from the system. The GitHub CI job `debian`
only runs shellcheck, a Release build and `ctest` in a Debian 13 container; it
makes no package and does not run the `.run`.

`timeout` exit code 124 means the app was still running, which is the pass
condition.

## macOS command set

```bash
./build_macos_arm64.sh
./scripts/variants/check_runtime_log_macos.sh dist/macos/arm64/nmr5-rtu-bitbyte-cpp /tmp/nmr5-runtime-check.log
./scripts/variants/check_visual_smoke_macos.sh dist/macos/arm64/nmr5-rtu-bitbyte-cpp /tmp/nmr5-visual-smoke.png /tmp/nmr5-visual-smoke.log
```

Expected outputs:

- `dist/macos/<arch>/nmr5-rtu-bitbyte-cpp`
- `dist/macos/<arch>/NMR5 RTU BitByte (C++).app`
- `dist/macos/<arch>/nmr5-rtu-bitbyte-cpp-<version>-macos-<arch>.zip`
- `dist/macos/<arch>/nmr5-rtu-bitbyte-cpp-<version>-macos-<arch>.dmg` when supported by `hdiutil`

## Artix command set

```bash
./build_arch_amd64.sh
```

Expected outputs: `nmr5-rtu-bitbyte-cpp`, `.zip` and installable `.tar.zst` in `dist/arch/<arch>/`.

## Release gate

Before treating a platform as release-ready, record:

- OS version and architecture.
- Qt version and install source.
- Compiler and CMake generator.
- Build, test and package command results.
- Artifact path and size.
- Runtime smoke result from either `scripts/variants/check_runtime_log_macos.sh` or a platform-specific
  equivalent.
