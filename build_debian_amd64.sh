#!/usr/bin/env bash
# debian amd64: clean, build Release, test and create all distributables in dist/debian/amd64.
set -Eeuo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec "$root_dir/scripts/build_shortcut.sh" debian amd64
