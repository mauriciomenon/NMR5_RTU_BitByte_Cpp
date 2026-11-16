#!/usr/bin/env bash
set -Eeuo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
# shellcheck source=scripts/lib/build_common.sh
source "$root_dir/scripts/lib/build_common.sh"

"$root_dir/scripts/build_macos.sh"
arch="$(normalize_arch)"

app_path="$root_dir/dist/macos/$arch/NMR5 RTU BitByte (C++).app"
if [[ -d "$app_path" ]]; then
    open "$app_path"
else
    "$root_dir/dist/macos/$arch/nmr5-rtu-bitbyte-cpp"
fi
