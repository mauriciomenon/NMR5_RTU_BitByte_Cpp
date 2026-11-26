#!/usr/bin/env bash
# Driver for the root shortcuts build_<os>_<arch>.sh: check host, clean, then build + test + package.
set -Eeuo pipefail

os="${1:?usage: build_shortcut.sh <debian|arch|macos> <amd64|arm64>}"
want_arch="${2:?usage: build_shortcut.sh <debian|arch|macos> <amd64|arm64>}"

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck source=scripts/lib/build_common.sh
source "$root_dir/scripts/lib/build_common.sh"

host_os() {
    if [[ "$(uname -s)" == "Darwin" ]]; then
        echo "macos"
        return
    fi
    local ids=""
    if [[ -r /etc/os-release ]]; then
        # shellcheck disable=SC1091
        ids="$(. /etc/os-release && echo " ${ID:-} ${ID_LIKE:-} ")"
    fi
    case "$ids" in
        *" debian "*) echo "debian" ;; # Ubuntu and other derivatives set ID_LIKE=debian
        *" arch "* | *" artix "*) echo "arch" ;;
        *) echo "unknown" ;;
    esac
}

have_os="$(host_os)"
have_arch="$(normalize_arch)"
if [[ "$have_os" != "$os" || "$have_arch" != "$want_arch" ]]; then
    echo "This shortcut builds $os/$want_arch only; host is $have_os/$have_arch. No cross builds." >&2
    exit 2
fi
require_clean_tree
# Commit and date shown in Sobre ("commit <hash> - <date>", read by CMakeLists.txt); only official builds set them.
if git -C "$root_dir" rev-parse --git-dir >/dev/null 2>&1; then
    NMR5_BUILD_COMMIT="$(git -C "$root_dir" rev-parse HEAD)"
    NMR5_BUILD_DATE="$(date -u +%Y-%m-%d)"
    export NMR5_BUILD_COMMIT NMR5_BUILD_DATE
    echo "Build: commit $NMR5_BUILD_COMMIT - $NMR5_BUILD_DATE"
fi

if [[ "$os" == "debian" ]]; then
    bootstrap_debian
elif [[ "$os" == "macos" && -n "${QT_ROOT:-}" ]]; then
    # Same convention as the Windows shortcut: QT_ROOT names the Qt kit to build and package with.
    export PATH="$QT_ROOT/bin:$PATH"
fi

dist_dir="$root_dir/dist/$os/$want_arch"
# dist/<os>/<arch> is replaced only after build, tests and packaging pass (publish_dist).
rm -rf "$root_dir/build" "$root_dir"/build.stage.* "$root_dir/dist/.stage"

"$root_dir/scripts/build_$os.sh"

echo "Products in $dist_dir:"
(cd "$dist_dir" && du -sh -- *)
