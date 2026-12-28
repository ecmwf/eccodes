#!/bin/sh
# Check what a vendored program without the line in its build.rs does on a
# machine that has another ecCodes installed: every way to the first message,
# through eccodes and through eccodes-compat, must give an error that names both
# versions and the file that was loaded. The library that the program was built
# with must be accepted. Also check that a program starts with a library that is
# too old to tell its features.
#
# Usage: ./check-wrong-library.sh
#
# For Linux. The machine needs a C compiler and an installed ecCodes that a
# vendored build must not use: an older one, or one without memfs, such as the
# package libeccodes-dev of Debian.
set -eu

example=$(cd "$(dirname "$0")" && pwd -P)
crates=$(cd "$example/../../crates" && pwd -P)
sample=$(cd "$example/../../../samples" && pwd -P)/GRIB2.tmpl
built=$(cat "$example/../../../VERSION")

tmp=$(mktemp -d "${TMPDIR:-/tmp}/eccodes-check-wrong-library.XXXXXX")
tmp=$(cd "$tmp" && pwd -P)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

fail() {
    echo "check-wrong-library: FAIL: $*" >&2
    exit 1
}

[ "$(uname)" = Linux ] || fail "this check is for Linux"

# A program of its own, without a build.rs.
mkdir -p "$tmp/program/src/bin"
cat >"$tmp/program/Cargo.toml" <<EOF
[package]
name = "check-wrong-library"
version = "0.0.0"
edition = "2024"

[dependencies]
eccodes = { path = '$crates/eccodes' }
eccodes-compat = { path = '$crates/eccodes-compat', default-features = false, features = ["vendored"] }

[workspace]
EOF
cat >"$tmp/program/src/bin/read.rs" <<'EOF'
use std::fmt::Display;
use std::process::ExitCode;

use eccodes::{GribFile, GribMessage, GribMultiField, Index, Library};
use eccodes_compat::{CodesFile, FallibleIterator, ProductKind};

fn report<T, E: Display>(failed: &mut bool, way: &str, result: Result<T, E>) {
    match result {
        Ok(_) => println!("accepted {way}"),
        Err(err) => {
            println!("rejected {way}: {err}");
            *failed = true;
        }
    }
}

fn main() -> ExitCode {
    let path = std::env::args().nth(1).expect("the path of a GRIB file");
    let bytes = std::fs::read(&path).expect("read the GRIB file");
    let failed = &mut false;

    println!("version {}", Library::version());
    report(failed, "samples", GribMessage::from_sample("GRIB2"));
    let file = GribFile::open(&path).and_then(|file| file.messages()?.next().transpose());
    report(failed, "file", file);
    let reader = GribFile::messages_from(&bytes[..]).next().transpose();
    report(failed, "reader", reader);
    report(failed, "bytes", GribMessage::from_bytes(&bytes));
    report(failed, "index of a file", Index::from_file(&path, ["shortName"]));
    report(failed, "empty index", Index::new(["shortName"]));
    // Not an index: an accepted library says so, the others must not get there.
    report(failed, "saved index", Index::open(&path));
    report(failed, "multi-field", GribMultiField::new());
    let compat = CodesFile::new_from_file(&path, ProductKind::GRIB)
        .and_then(|mut file| file.ref_message_iter().next().map(drop));
    report(failed, "compat file", compat);
    let compat = CodesFile::new_from_memory(bytes, ProductKind::GRIB)
        .and_then(|mut file| file.ref_message_iter().next().map(drop));
    report(failed, "compat memory", compat);

    if *failed {
        ExitCode::FAILURE
    } else {
        ExitCode::SUCCESS
    }
}
EOF
cat >"$tmp/program/src/bin/features.rs" <<'EOF'
use eccodes::Library;

fn main() {
    println!("version {}", Library::version());
    println!("MEMFS {}", Library::has_feature("MEMFS"));
}
EOF

build() {
    (
        cd "$tmp/program"
        CARGO_TARGET_DIR="$tmp/target" CARGO_BUILD_BUILD_DIR="$tmp/target" \
            cargo build --bin "$1"
    )
}

build read || fail "the program does not build"

# Nothing may help the loader to find a library.
for name in $(env | awk -F= '/^_?(ECCODES|GRIB)_[A-Za-z0-9_]*=/ { print $1 }'); do
    unset "$name"
done
unset LD_LIBRARY_PATH LD_PRELOAD

# The name the program asks the loader for, and the file the loader picks.
needed=$(ldd "$tmp/target/debug/read" | awk '$1 ~ /^libeccodes\./ { print $1; exit }')
library=$(ldd "$tmp/target/debug/read" |
    sed -n 's/^[[:space:]]*libeccodes\.[^ ]* => \(.*\) (0x[0-9a-f]*)$/\1/p')
[ -n "$needed" ] || fail "the program does not need libeccodes"
[ -n "$library" ] || fail "no other ecCodes is installed, and this check needs one"
echo "check-wrong-library: built with ecCodes $built, the loader picks $library"

status=0
"$tmp/target/debug/read" "$sample" >"$tmp/output" || status=$?
cat "$tmp/output"
loaded=$(sed -n 's/^version //p' "$tmp/output")
[ -n "$loaded" ] || fail "the program did not tell the version of its library"
if grep -q '^accepted ' "$tmp/output"; then
    fail "the program used ecCodes $loaded from $library"
fi
[ "$status" -eq 1 ] || fail "the program ended with status $status"
[ "$(grep -c '^rejected ' "$tmp/output")" -eq 10 ] || fail "not every way was tried"

for part in "$built" "$loaded" "$library" "bindman_utils::install_runtime_libs()"; do
    if grep '^rejected ' "$tmp/output" | grep -vF -- "$part"; then
        fail "an error does not name: $part"
    fi
done
if grep '^rejected ' "$tmp/output" | grep -vE 'is older|memfs'; then
    fail "an error does not say what the library lacks"
fi

# A library without `codes_is_feature_enabled`, which ecCodes has since 2.38.0.
mkdir "$tmp/old"
cat >"$tmp/old.c" <<'EOF'
long codes_get_api_version(void)
{
    return 23700;
}
EOF
${CC:-cc} -shared -fPIC -Wl,-soname,"$needed" -o "$tmp/old/$needed" "$tmp/old.c" ||
    fail "cannot build the old library"

build features || fail "the program that asks for features does not build"

output=$("$tmp/target/debug/features") || fail "the program that asks for features failed"
echo "$output"
[ "$(echo "$output" | sed -n 's/^version //p')" = "$loaded" ] ||
    fail "the program that asks for features loads another library"

# The library that the program was built with has memfs and is accepted.
vendored=$(find "$tmp/target" -path '*/out/install/eccodes/lib*/libeccodes.so')
[ -f "$vendored" ] || fail "the build folder holds no libeccodes"
output=$(LD_LIBRARY_PATH="${vendored%/*}" "$tmp/target/debug/features")
echo "$output"
[ "$output" = "version $built
MEMFS true" ] || fail "unexpected answer with the library of the build"
# The index is not one, so that way fails, but not for the library.
LD_LIBRARY_PATH="${vendored%/*}" "$tmp/target/debug/read" "$sample" >"$tmp/output" || true
cat "$tmp/output"
[ "$(grep -c '^accepted ' "$tmp/output")" -eq 9 ] || fail "the library of the build is not accepted"
if grep -F UnsuitableLibrary "$tmp/output"; then
    fail "the library of the build is refused"
fi

output=$(LD_LIBRARY_PATH="$tmp/old" "$tmp/target/debug/features") ||
    fail "the program does not run with a library without codes_is_feature_enabled"
echo "$output"
[ "$output" = "version 2.37.0
MEMFS false" ] || fail "unexpected answer with the old library"

# The same when eccodes does not ask for the vendored build, but another
# dependency of the program asks eccodes-sys for it. The features of eccodes-sys
# are those of the program above, so its C library is not built again.
mkdir -p "$tmp/sys-vendored/src"
cat >"$tmp/sys-vendored/Cargo.toml" <<EOF
[package]
name = "check-sys-vendored"
version = "0.0.0"
edition = "2024"

[dependencies]
eccodes = { path = '$crates/eccodes', default-features = false }
eccodes-sys = { path = '$crates/eccodes-sys', default-features = false, features = ["vendored", "aec", "eccodes-threads"] }

[workspace]
EOF
cp "$tmp/program/Cargo.lock" "$tmp/sys-vendored/"
cat >"$tmp/sys-vendored/src/main.rs" <<'EOF'
use std::process::ExitCode;

fn main() -> ExitCode {
    match eccodes::GribMessage::from_sample("GRIB2") {
        Ok(_) => {
            println!("accepted samples");
            ExitCode::SUCCESS
        }
        Err(err) => {
            println!("rejected samples: {err}");
            ExitCode::FAILURE
        }
    }
}
EOF
(
    cd "$tmp/sys-vendored"
    CARGO_TARGET_DIR="$tmp/target" CARGO_BUILD_BUILD_DIR="$tmp/target" cargo build
) || fail "the program that asks eccodes-sys for the vendored build does not build"
status=0
"$tmp/target/debug/check-sys-vendored" >"$tmp/output" || status=$?
cat "$tmp/output"
[ "$status" -eq 1 ] ||
    fail "with eccodes-sys/vendored alone, the program used ecCodes $loaded from $library"
for part in UnsuitableLibrary "$built" "$loaded" "$library"; do
    grep -qF -- "$part" "$tmp/output" || fail "the error does not name: $part"
done

echo "check-wrong-library: OK"
