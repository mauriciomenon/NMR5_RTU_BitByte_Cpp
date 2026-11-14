#!/usr/bin/env bash
# CI only: installs the pinned Qt kit with aqtinstall (tools/versions.env) where the build shortcuts
# expect it. A developer PC gets Qt from the Qt Online Installer instead.
# Usage: ci_install_qt.sh <w11|macos> <amd64|arm64>
# Exports the kit folder as QT_ROOT to the following GitHub Actions steps.
set -Eeuo pipefail

os="${1:?usage: ci_install_qt.sh <w11|macos> <amd64|arm64>}"
arch="${2:?usage: ci_install_qt.sh <w11|macos> <amd64|arm64>}"
root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck source=tools/versions.env
source "$root_dir/tools/versions.env"

case "$os-$arch" in
    w11-amd64) aqt_host=windows qt_arch=win64_msvc2022_64 kit=msvc2022_64 version="$W11_QT_VERSION" out_dir="C:/Qt" ;;
    w11-arm64) aqt_host=windows_arm64 qt_arch=win64_msvc2022_arm64 kit=msvc2022_arm64 version="$W11_QT_VERSION" out_dir="C:/Qt" ;;
    # One universal kit serves both macOS architectures.
    macos-*) aqt_host=mac qt_arch=clang_64 kit=macos version="$MACOS_QT_VERSION" out_dir="$HOME/Qt" ;;
    *) echo "Unsupported target: $os $arch" >&2; exit 2 ;;
esac

# On Windows "python3" can be the Microsoft Store stub; "python" is the real one.
python_cmd="python3"
[[ "$os" == "macos" ]] || python_cmd="python"
venv_dir="${RUNNER_TEMP:-${TMPDIR:-/tmp}}/nmr5-aqt-venv"
"$python_cmd" -m venv "$venv_dir"
venv_python="$venv_dir/bin/python"
[[ -x "$venv_python" ]] || venv_python="$venv_dir/Scripts/python.exe"
"$venv_python" -m pip install --quiet "$CI_AQT_SOURCE"
"$venv_python" -m aqt install-qt "$aqt_host" desktop "$version" "$qt_arch" --outputdir "$out_dir"

qt_root="$out_dir/$version/$kit"
if [[ ! -d "$qt_root/bin" ]]; then
    echo "aqt finished but $qt_root/bin does not exist" >&2
    exit 1
fi
echo "Qt $version ($qt_arch) installed in $qt_root"
if [[ -n "${GITHUB_ENV:-}" ]]; then
    echo "QT_ROOT=$qt_root" >>"$GITHUB_ENV"
fi
