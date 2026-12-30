#!/bin/sh
# Check that the example works with the installed ecCodes and without eckit:
# build and run it with the feature `system`, and look for eckit-sys in its
# dependencies.
#
# Usage: ./check-system.sh
#
# Set CMAKE_PREFIX_PATH or eccodes_DIR when CMake does not find your ecCodes.
set -eu

example=$(cd "$(dirname "$0")" && pwd -P)

tmp=$(mktemp -d "${TMPDIR:-/tmp}/eccodes-check-system.XXXXXX")
tmp=$(cd "$tmp" && pwd -P)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

fail() {
    echo "check-system: FAIL: $*" >&2
    exit 1
}

cd "$example"

CARGO_TARGET_DIR="$tmp/target" CARGO_BUILD_BUILD_DIR="$tmp/target" \
    cargo run --no-default-features --features system --bin eccodes-example ||
    fail "the example does not build or run with the installed ecCodes"

tree=$(cargo tree --no-default-features --features system --prefix none) ||
    fail "cargo tree failed"
if echo "$tree" | grep '^eckit-sys '; then
    fail "the example depends on eckit-sys"
fi

echo "check-system: OK"
