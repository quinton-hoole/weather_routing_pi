#!/usr/bin/env bash
#
# Build and run the plugin unit tests (gtest) in a separate build directory,
# so the packaging build (make tarball / flatpak) is left untouched.
#
# Usage: ci/run-unit-tests.sh [extra cmake args...]
#   Run from anywhere; dependencies must already be installed.
#   BUILD_TEST_DIR overrides the build directory (default: <repo>/build-test).

set -euo pipefail

here=$(cd "$(dirname "$0")"; pwd)
src=$(cd "$here/.."; pwd)
build_dir=${BUILD_TEST_DIR:-$src/build-test}
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-$( (nproc || sysctl -n hw.ncpu || echo 2) 2>/dev/null)}

echo "Running unit tests: source=$src build=$build_dir jobs=$jobs"

rm -rf "$build_dir"
cmake -S "$src" -B "$build_dir" \
    -DOCPN_BUILD_TEST=ON \
    -DCMAKE_BUILD_TYPE=Debug \
    "$@"
cmake --build "$build_dir" --target weather_routing_pi_tests weather_routing_e2e \
    -j "$jobs"
ctest --test-dir "$build_dir" --output-on-failure --timeout 300 \
    --output-junit "$build_dir/ctest-results.xml"
