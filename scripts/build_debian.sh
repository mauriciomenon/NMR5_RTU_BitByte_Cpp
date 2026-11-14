#!/usr/bin/env bash
set -Eeuo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck source=scripts/lib/build_common.sh
source "$root_dir/scripts/lib/build_common.sh"

version="$(project_version)"
build_dir="$root_dir/build"
stage_build_dir="$root_dir/build.stage.$$"
arch="$(normalize_arch)"
dist_dir="$root_dir/dist/debian/$arch"
stage_dist_parent="$root_dir/dist/.stage"
stage_dist_dir="$stage_dist_parent/debian-$arch-$$"
# shellcheck disable=SC2034
old_dist_dir="$dist_dir.previous.$$"
install_dir="$stage_dist_dir/install"

trap cleanup_failed_build EXIT
prepare_stage
cmake_cmd="$(select_cmake)"
configure_build_and_test "$cmake_cmd"
"$cmake_cmd" --install "$stage_build_dir" --prefix "$install_dir"

base_name="nmr5-rtu-$version-debian-$arch"
bundle_dir="$stage_dist_dir/nmr5_rtu"
# Normal product: self-contained app folder (Qt inside), delivered as a self-extracting .run and a zip.
"$root_dir/scripts/bundle_debian.sh" "$install_dir" "$bundle_dir"
"$root_dir/tools/sfx/make_run.sh" "nmr5-rtu-cpp-$version" "nmr5_rtu/nmr5_rtu" "$stage_dist_dir" nmr5_rtu \
    "$stage_dist_dir/$base_name.run"
zip_app_dir "$bundle_dir" "$stage_dist_dir/$base_name.zip"
# Thin product: the bare binary (QML and CSV tables compiled in); needs the Qt apt packages.
cp "$stage_build_dir/nmr5_rtu" "$stage_dist_dir/$base_name-thin"
chmod +x "$stage_dist_dir/$base_name-thin"
# Package-manager product: the .deb keeps system Qt in Depends, apt installs the runtime.
cpack --config "$stage_build_dir/CPackConfig.cmake" -G DEB -B "$stage_dist_dir"
# Keep only final products in dist.
rm -rf "$install_dir" "$bundle_dir" "$stage_dist_dir/_CPack_Packages"

publish_dist
rm -rf "$build_dir" "$stage_build_dir"
trap - EXIT

echo "Build finished. Products in: $dist_dir"
