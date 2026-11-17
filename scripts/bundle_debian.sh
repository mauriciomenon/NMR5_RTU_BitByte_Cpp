#!/usr/bin/env bash
# Builds the self-contained Debian app folder (the NORMAL product): the install tree plus the Qt
# libraries, plugins and QML modules it needs, bin/qt.conf and the nmr5-rtu-bitbyte-cpp launcher. Then checks that
# the bundle resolves and loads only its own Qt.
# Usage: bundle_debian.sh <install_dir> <bundle_dir>
set -Eeuo pipefail

install_dir="${1:?usage: bundle_debian.sh <install_dir> <bundle_dir>}"
bundle_dir="${2:?usage: bundle_debian.sh <install_dir> <bundle_dir>}"
root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

qt_plugins="$(qtpaths6 --query QT_INSTALL_PLUGINS)"
qt_qml="$(qtpaths6 --query QT_INSTALL_QML)"
scanner="$(qtpaths6 --query QT_INSTALL_LIBEXECS)/qmlimportscanner"

# Left to the host, on purpose: glibc and the gcc runtime, plus what the host GPU drivers and font
# setup load themselves (GL, X11/Wayland core, fontconfig/freetype and their zlib/expat). A bundled
# copy of those would shadow the host one through LD_LIBRARY_PATH and can break a newer driver.
host_libs='^(ld-linux.*|libc|libm|libdl|libpthread|librt|libresolv|libutil|libstdc\+\+|libgcc_s'
host_libs+='|libGL|libGLX|libEGL|libOpenGL|libGLdispatch|libGLESv2|libdrm|libgbm'
host_libs+='|libX11|libX11-xcb|libxcb|libxcb-(dri2|dri3|glx|present|randr|shm|sync|xfixes)'
host_libs+='|libwayland-(client|server|egl|cursor)|libfontconfig|libfreetype|libz|libexpat)\.so'

# Explicit list: a build host with a desktop installed has many unrelated plugins in these folders.
plugins=(
    platforms/libqxcb.so
    platforms/libqoffscreen.so
    platforms/libqwayland-egl.so
    platforms/libqwayland-generic.so
    xcbglintegrations/libqxcb-egl-integration.so
    xcbglintegrations/libqxcb-glx-integration.so
    platforminputcontexts/libcomposeplatforminputcontextplugin.so
    platforminputcontexts/libibusplatforminputcontextplugin.so
    imageformats/libqgif.so
    imageformats/libqico.so
    imageformats/libqjpeg.so
    wayland-shell-integration/libxdg-shell.so
    wayland-graphics-integration-client/libqt-plugin-wayland-egl.so
    wayland-decoration-client/libbradient.so
)

# Prints "soname path" for every shared library the bundle's ELF files resolve; fails on "not found".
bundle_ldd() {
    find "$bundle_dir/bin/nmr5-rtu-bitbyte-cpp" "$bundle_dir/plugins" "$bundle_dir/qml" "$bundle_dir/lib" \
        -type f \( -name '*.so' -o -name '*.so.*' -o -name nmr5-rtu-bitbyte-cpp \) -print0 |
        xargs -0 ldd |
        awk '/not found/ { print "unresolved: " $0 > "/dev/stderr"; bad = 1 }
             $2 == "=>" && $3 ~ /^\// { print $1, $3 }
             END { exit bad }' |
        sort -u
}

rm -rf "$bundle_dir"
mkdir -p "$bundle_dir/lib"
# Physical path: /proc/<pid>/maps and ldd print resolved paths.
bundle_dir="$(cd "$bundle_dir" && pwd -P)"
cp -a "$install_dir/." "$bundle_dir/"
install -m 755 "$root_dir/tools/sfx/bundle_launcher.sh" "$bundle_dir/nmr5-rtu-bitbyte-cpp"
install -m 644 "$root_dir/tools/sfx/bundle_qt.conf" "$bundle_dir/bin/qt.conf"
install -m 644 "$root_dir/LICENSE" "$bundle_dir/LICENSE"

for plugin in "${plugins[@]}"; do
    install -D -m 644 "$qt_plugins/$plugin" "$bundle_dir/plugins/$plugin"
done

# QML modules: what the app's QML imports, as reported by Qt's own scanner (same tool windeployqt uses).
# The app forces the Fusion style (src/main.cpp); the other optional styles are left out.
"$scanner" -rootPath "$root_dir/qml" -importPath "$qt_qml" |
    sed -n 's/^ *"path": "\(.*\)",\{0,1\}$/\1/p' |
    { grep -Ev '/Controls/(Material|Imagine|Universal)(/|$)' || true; } |
    while IFS= read -r module_dir; do
        if [[ "$module_dir" != "$qt_qml"/* ]]; then
            echo "QML module outside the Qt import path: $module_dir" >&2
            exit 1
        fi
        target="$bundle_dir/qml/${module_dir#"$qt_qml"/}"
        mkdir -p "$target"
        # Sub-modules are separate scanner entries, so copy this folder's own files only.
        find "$module_dir" -maxdepth 1 ! -type d -exec cp -L -t "$target" {} +
    done
if [[ ! -f "$bundle_dir/qml/QtQuick/Controls/Fusion/qmldir" ]]; then
    echo "QML import scan found no QtQuick.Controls.Fusion under $qt_qml" >&2
    exit 1
fi

# One pass is enough: ldd already prints the transitive closure.
bundle_ldd | while read -r soname path; do
    [[ "$soname" =~ $host_libs ]] || cp -L "$path" "$bundle_dir/lib/$soname"
done

# Check 1 (static): with the launcher's library path, everything resolves inside the bundle or is a
# host library named above.
outside="$(LD_LIBRARY_PATH="$bundle_dir/lib" bundle_ldd | while read -r soname path; do
    [[ "$path" == "$bundle_dir"/* || "$soname" =~ $host_libs ]] || echo "$soname => $path"
done)"
if [[ -n "$outside" ]]; then
    printf 'Bundle check failed, libraries resolved outside the bundle:\n%s\n' "$outside" >&2
    exit 1
fi

# Check 2 (runtime): start the bundled app in a clean environment and look at what it mapped. Any Qt
# or ICU library, plugin or QML module from the system means the bundle is not self-contained.
env -i HOME="$HOME" PATH=/usr/bin:/bin LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen "$bundle_dir/nmr5-rtu-bitbyte-cpp" &
app_pid=$!
sleep 4
if ! kill -0 "$app_pid" 2>/dev/null; then
    echo "Bundle check failed: the bundled app exited during the offscreen smoke run" >&2
    exit 1
fi
mapped_qt="$(grep -E "/(libQt6|libicu)[^/]*$|^.* ($qt_plugins|$qt_qml)/" "/proc/$app_pid/maps" || true)"
kill "$app_pid"
wait "$app_pid" 2>/dev/null || true
system_qt="$(printf '%s\n' "$mapped_qt" | grep -vF " $bundle_dir/" || true)"
if [[ -z "$mapped_qt" || -n "$system_qt" ]]; then
    printf 'Bundle check failed, the running app mapped Qt from outside the bundle (or none at all):\n%s\n' "$system_qt" >&2
    exit 1
fi
echo "Bundle check OK: $(find "$bundle_dir/lib" -type f | wc -l) libraries bundled, app ran with bundled Qt only."
