#!/usr/bin/env bash
# "make clean": removes build intermediates. --dist also removes the products in dist/.
set -Eeuo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# Also refuses the Windows checkout under WSL (it would delete the Windows build).
# shellcheck source=scripts/lib/build_common.sh
source "$root_dir/scripts/lib/build_common.sh"

case "${1:-}" in
    "") with_dist=0 ;;
    --dist) with_dist=1 ;;
    *) echo "Usage: $0 [--dist]" >&2; exit 2 ;;
esac

shopt -s nullglob
targets=("$root_dir/build" "$root_dir/dist/.stage" "$root_dir"/build.stage.* "$root_dir"/dist/*/*.previous.*)
if [[ "$with_dist" == 1 ]]; then
    targets+=("$root_dir/dist")
fi
for target in "${targets[@]}"; do
    if [[ -e "$target" ]]; then
        rm -rf -- "$target"
        echo "removed $target"
    fi
done
