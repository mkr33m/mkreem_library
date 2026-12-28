#!/usr/bin/env bash
# Print a new include directory for comparisons only. The caller owns the scratch directory.
set -euo pipefail
revision=864245a00b00dd008d1abfdc239618fdb7d139da  # atcoder/ac-library v1.6
dir=$(mktemp -d "$1/acl.XXXXXXXX")
git -C "$dir" init -q
git -C "$dir" fetch -q --depth=1 --no-tags https://github.com/atcoder/ac-library.git "$revision"
test "$(git -C "$dir" rev-parse FETCH_HEAD)" = "$revision"
git -C "$dir" checkout -q "$revision" -- atcoder
printf '%s\n' "$dir"
