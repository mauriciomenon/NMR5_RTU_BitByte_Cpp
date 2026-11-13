#!/usr/bin/env bash
# macos arm64: clean, build Release, test and create all distributables in dist/macos/arm64.
set -Eeuo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec "$root_dir/scripts/build_shortcut.sh" macos arm64
