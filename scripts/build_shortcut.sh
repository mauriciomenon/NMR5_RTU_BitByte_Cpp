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
# WSL on the Windows checkout (/mnt/c, also through a symlink) would mix build/dist with the Windows
# build, and DrvFs shows every file as 777, which dpkg-deb rejects. Linux builds need a Linux-disk clone.
if [[ "$(uname -s)" == "Linux" ]]; then
    case "$(stat -f -c %T "$root_dir")" in
        v9fs | 9p | drvfs)
            echo "$(cd "$root_dir" && pwd -P) is on a Windows drive. Build from a clone on the Linux disk:" >&2
            echo "  git clone <repo-url> ~/<dir> && cd ~/<dir> && ./build_${os}_${want_arch}.sh" >&2
            exit 2
            ;;
    esac
fi

if [[ "$os" == "debian" ]]; then
    bootstrap_debian
elif [[ "$os" == "macos" && -n "${QT_ROOT:-}" ]]; then
    # Same convention as the Windows shortcut: QT_ROOT names the Qt kit to build and package with.
    export PATH="$QT_ROOT/bin:$PATH"
fi

dist_dir="$root_dir/dist/$os/$want_arch"
rm -rf "$root_dir/build" "$root_dir"/build.stage.* "$root_dir/dist/.stage" "$dist_dir"

"$root_dir/scripts/build_$os.sh"

echo "Products in $dist_dir:"
(cd "$dist_dir" && du -sh -- *)
