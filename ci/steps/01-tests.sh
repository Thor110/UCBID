#!/usr/bin/env bash
# Every test, by area (tests/CMakeLists.txt). Usage: ci/steps/01-tests.sh <build folder>
set -euo pipefail
build="${1:-build}"
ctest --test-dir "$build" --output-on-failure
