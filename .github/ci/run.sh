#!/usr/bin/env bash
# Execute each suite in a separate shell. A failed command must fail the job.
set -euo pipefail
case "$1" in
    regression)
        if (( $# > 1 )); then
            exec python .github/scripts/regression_shards.py "${@:2}"
        fi
        ;;
    rendered|public) ;;
    *) echo "Unknown CI phase: $1" >&2; exit 2 ;;
esac
shopt -s failglob
for suite in .github/ci/"$1"/*.sh; do
    echo "::group::$suite"
    bash -euo pipefail "$suite"
    echo "::endgroup::"
done
