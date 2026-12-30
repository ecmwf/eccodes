#!/bin/sh
# Check that the installed example works when its build folder is gone:
# install it, delete the build folder, move the installation and run it
# without any variable that could help it to find files.
#
# Usage: ./check-install.sh
set -eu

example=$(cd "$(dirname "$0")" && pwd -P)

tmp=$(mktemp -d "${TMPDIR:-/tmp}/eccodes-check-install.XXXXXX")
tmp=$(cd "$tmp" && pwd -P)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

fail() {
    echo "check-install: FAIL: $*" >&2
    exit 1
}

(
    cd "$example"
    CARGO_INSTALL_ROOT="$tmp/install" CARGO_TARGET_DIR="$tmp/target" \
        CARGO_BUILD_BUILD_DIR="$tmp/target" cargo install --path .
)

# Packages that build on ecCodes (metkit, for one) read the definitions from the build folder.
boot=$(find "$tmp/target" -path '*eccodes-sys*/out/install/eccodes/share/eccodes/definitions/boot.def')
[ -f "$boot" ] || fail "the build folder holds no ecCodes definitions"
[ -f "${boot%boot.def}grib2/paramId.def" ] ||
    fail "the build folder holds no GRIB2 definitions"

rm -rf "$tmp/target"
mv "$tmp/install" "$tmp/moved"
program="$tmp/moved/bin/eccodes-example"

for name in $(env | awk -F= '/^_?(ECCODES|GRIB)_[A-Za-z0-9_]*=/ { print $1 }'); do
    unset "$name"
done
unset LD_LIBRARY_PATH DYLD_LIBRARY_PATH DYLD_FALLBACK_LIBRARY_PATH
unset LD_PRELOAD DYLD_INSERT_LIBRARIES

# The ecCodes and OpenJPEG libraries that the dynamic loader picks for the
# program, one path a line. A path can hold spaces.
if [ "$(uname)" = Darwin ]; then
    loaded=$(DYLD_PRINT_LIBRARIES=1 "$program" 2>&1 >/dev/null |
        sed -nE 's#^[^/]*(/.*/lib(eccodes|openjp2)[^/]*\.dylib)$#\1#p')
else
    loaded=$(ldd "$program" |
        sed -nE 's/^[[:space:]]*lib(eccodes|openjp2)[^ ]* => (.*) \(0x[0-9a-f]*\)$/\2/p')
fi
echo "check-install: loaded libraries:"
echo "$loaded"

"$program" || fail "the installed program failed"

for name in libeccodes libopenjp2; do
    echo "$loaded" | grep -q "/$name\.[^/]*\$" || fail "no $name is loaded"
done
while IFS= read -r library; do
    case "$library" in
    "$tmp/moved/"*) ;;
    *) fail "not the installed library: $library" ;;
    esac
done <<EOF
$loaded
EOF

# The licences of libaec and OpenJPEG ask that their texts come with the libraries.
# Every program holds them, also `version`, which uses next to nothing of ecCodes.
for owner in "Mathis Rosenhauer" "Universite catholique de Louvain"; do
    for name in eccodes-example grib_ls version; do
        LC_ALL=C grep -aq "$owner" "$tmp/moved/bin/$name" ||
            fail "$name does not hold the licence of $owner"
    done
done

echo "check-install: OK"
