#!/usr/bin/env bash
# shellcheck disable=SC2154

: "${root_dir:?root_dir must be set before sourcing build_common.sh}"

# Every Linux build script sources this file. WSL on the Windows checkout (/mnt/c, also through a symlink)
# would mix build/dist with the Windows build, and DrvFs shows every file as 777, which dpkg-deb rejects.
if [[ "$(uname -s)" == "Linux" ]]; then
    case "$(stat -f -c %T "$root_dir")" in
        v9fs | 9p | drvfs)
            echo "$(cd "$root_dir" && pwd -P) is on a Windows drive. Build from a clone on the Linux disk:" >&2
            echo "  git clone <repo-url> ~/<dir> && cd ~/<dir> && ./build_debian_amd64.sh" >&2
            exit 2
            ;;
    esac
fi

# Release shortcuts build only committed sources, so the printed commit names exactly what was packaged.
require_clean_tree() {
    git -C "$root_dir" rev-parse --git-dir >/dev/null 2>&1 || return 0
    if [[ -n "$(git -C "$root_dir" status --porcelain --untracked-files=no)" ]]; then
        echo "Uncommitted changes; commit or stash them before building release products:" >&2
        git -C "$root_dir" status --short --untracked-files=no >&2
        exit 2
    fi
    echo "Source: $(git -C "$root_dir" describe --tags --always) ($(git -C "$root_dir" rev-parse HEAD))"
}

# The bare -thin binary uses the system Qt; the build tree leaves a placeholder RUNPATH that makes the
# loader search the current directory, so remove it (CMake's own file(RPATH_REMOVE), no extra tool).
copy_without_rpath() {
    cp "$2" "$3"
    "$1" -DFILE="$3" -P "$root_dir/scripts/lib/remove_rpath.cmake"
    chmod +x "$3"
}

# shellcheck disable=SC2120
normalize_arch() {
    local raw_arch="${1:-$(uname -m)}"
    case "$raw_arch" in
        arm64|aarch64) printf '%s\n' "arm64" ;;
        x86_64|amd64) printf '%s\n' "amd64" ;;
        *) printf '%s\n' "$raw_arch" ;;
    esac
}

project_version() {
    local version_file="$root_dir/scripts/VERSION"
    tr -d '[:space:]' <"$version_file"
}

# Upstream version of an installed apt package (epoch and Debian revision removed); empty when absent.
apt_upstream_version() {
    # dpkg-query fails for an unknown package; that is the "absent" answer, not a script error.
    { dpkg-query -W -f '${db:Status-Abbrev}${Version}\n' "$1" 2>/dev/null || true; } |
        sed -n -E 's/^ii *//p' | sed -E 's/^[0-9]+://; s/[-+].*$//'
}

# Debian bootstrap: every build tool comes from apt, so verify the packages and the pinned versions in
# tools/versions.env, print what will be used and stop with exit 3 plus the exact apt line otherwise.
bootstrap_debian() {
    # shellcheck source=tools/versions.env
    source "$root_dir/tools/versions.env"
    # Only apt-installed tools, whatever the caller's PATH order is. Valid for this process tree only.
    export PATH="/usr/sbin:/usr/bin:/sbin:/bin"

    local apt_line="sudo apt update && sudo apt install -y $DEBIAN_BUILD_PACKAGES"
    local pkg have want problems=""
    echo "Bootstrap (tools/versions.env): apt packages"
    for pkg in $DEBIAN_BUILD_PACKAGES; do
        have="$(apt_upstream_version "$pkg")"
        case "$pkg" in
            cmake) want="$DEBIAN_CMAKE_VERSION" ;;
            ninja-build) want="$DEBIAN_NINJA_VERSION" ;;
            qt6-* | qml6-*) want="$DEBIAN_QT_VERSION" ;;
            *) want="" ;;
        esac
        printf '  apt  %-34s %s\n' "$pkg" "${have:-MISSING}"
        if [[ -z "$have" ]]; then
            problems+="  missing package: $pkg"$'\n'
        elif [[ -n "$want" && "$have" != "$want" ]]; then
            problems+="  $pkg is $have, this build is pinned to $want"$'\n'
        fi
    done
    have="$(apt_upstream_version g++)"
    if [[ "$have" != "$DEBIAN_GXX_VERSION" ]]; then
        problems+="  g++ is ${have:-MISSING}, this build is pinned to $DEBIAN_GXX_VERSION"$'\n'
    fi
    if [[ -n "$problems" ]]; then
        printf 'Bootstrap failed:\n%s' "$problems" >&2
        printf 'This build is pinned to Debian 13 (trixie). Install the build packages with:\n  %s\n' "$apt_line" >&2
        exit 3
    fi

    local tool
    for tool in g++ cmake ctest cpack ninja qtpaths6 dpkg-shlibdeps; do
        printf '  tool %-14s %s  %s\n' "$tool" "$(command -v "$tool")" "$("$tool" --version | head -n 1)"
    done
    printf '  tool %-14s %s\n' qmlimportscanner "$(qtpaths6 --query QT_INSTALL_LIBEXECS)/qmlimportscanner"
    printf '  Qt %s, plugins %s, QML %s\n' "$(qtpaths6 --query QT_VERSION)" \
        "$(qtpaths6 --query QT_INSTALL_PLUGINS)" "$(qtpaths6 --query QT_INSTALL_QML)"
}

# shellcheck disable=SC2120
select_cmake() {
    local mode="${1:-default}"
    if [[ -n "${CPP_CMAKE_CMD:-}" ]]; then
        printf '%s\n' "$CPP_CMAKE_CMD"
    elif [[ "$mode" == "prefer-qt" ]] && command -v qt-cmake >/dev/null 2>&1; then
        printf '%s\n' "qt-cmake"
    else
        printf '%s\n' "cmake"
    fi
}

cleanup_failed_build() {
    rm -rf "$stage_build_dir" "$stage_dist_dir"
    rmdir "$stage_dist_parent" 2>/dev/null || true
}

prepare_stage() {
    rm -rf "$stage_build_dir" "$stage_dist_dir"
    mkdir -p "$stage_build_dir" "$stage_dist_dir"
}

remove_macos_metadata() {
    local target_path="$1"

    [[ -e "$target_path" ]] || return 0
    if [[ -d "$target_path" ]]; then
        find "$target_path" -name .DS_Store -type f -delete
    fi
    if command -v xattr >/dev/null 2>&1; then
        xattr -cr "$target_path" 2>/dev/null || true
    fi
}

publish_dist() {
    rm -rf "$old_dist_dir"
    if [[ -e "$dist_dir" ]]; then
        mv "$dist_dir" "$old_dist_dir"
    fi
    mkdir -p "$(dirname "$dist_dir")"
    mv "$stage_dist_dir" "$dist_dir"
    remove_macos_metadata "$(dirname "$dist_dir")"
    rm -rf "$old_dist_dir"
    rmdir "$stage_dist_parent" 2>/dev/null || true
}

configure_build_and_test() {
    local cmake_cmd="$1"
    "$cmake_cmd" -S "$root_dir" -B "$stage_build_dir" -G "${NMR5_CMAKE_GENERATOR:-Ninja}" -DCMAKE_BUILD_TYPE=Release
    "$cmake_cmd" --build "$stage_build_dir"
    # --no-tests=error: a build that registered no tests must not pass as tested.
    ctest --test-dir "$stage_build_dir" --output-on-failure --no-tests=error
}

# Zip the contents of an app dir with paths relative to it (no stage path inside the zip).
zip_app_dir() {
    local app_dir="$1"
    local zip_path="$2"
    (cd "$app_dir" && cmake -E tar cf "$zip_path" --format=zip -- *)
}
