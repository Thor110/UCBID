#!/usr/bin/env bash
# The standard scenario must end in the same state on every platform, compiler and thread count
# (DESIGN.md §16.4). The expected state is the one in tests/golden.hpp.
# Usage: ci/steps/02-same-world.sh <build folder>
set -euo pipefail
build="${1:-build}"
here="$(cd "$(dirname "$0")/../.." && pwd)"
tool="$build/ucbid-headless"
[ -x "$tool" ] || tool="$build/ucbid-headless.exe"

expected="$(sed -n 's/.*kScenarioStateHash = "\(0x[0-9a-f]*\)".*/\1/p' "$here/tests/golden.hpp")"
[ -n "$expected" ] || { echo "no expected state found in tests/golden.hpp"; exit 1; }

status=0
for threads in 1 2 8; do
    got="$("$tool" scenario --threads "$threads" | sed -n 's/^state hash *//p' | tr -d '\r')"
    if [ "$got" = "$expected" ]; then
        echo "- $threads thread(s): $got, as expected"
    else
        echo "- $threads thread(s): $got, but $expected was expected"
        status=1
    fi
done
exit $status
