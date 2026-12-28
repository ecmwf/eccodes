use std::env;
use std::path::Path;

fn main() {
    println!("cargo:rustc-check-cfg=cfg(eccodes_vendored)");

    // Rpaths for this crate's own test/example binaries; apps have their own build.rs.
    bindman_utils::emit_rpaths();

    // Where the libraries are, for the build script of a program that depends
    // only on this crate. Cargo tells it as `DEP_ECCODES_RS_ROOT` and so on,
    // which `bindman_utils::install_runtime_libs()` reads.
    for key in ["root", "aec_root", "openjpeg_root", "eckit_root"] {
        if let Ok(value) = env::var(format!("DEP_ECCODES_SYS_{}", key.to_ascii_uppercase())) {
            println!("cargo:{key}={value}");
        }
    }

    // Whether the C library is built from source. eccodes-sys says it, as
    // another dependency of a program can ask it for that. eccodes-sys up to
    // 2.51.0 does not say it, and then only the feature of this crate tells.
    let vendored = env::var("DEP_ECCODES_SYS_VENDORED").is_ok_and(|value| value == "1")
        || env::var_os("CARGO_FEATURE_VENDORED").is_some();
    // docs.rs builds no C library, so there is no header to read.
    if vendored && !bindman_utils::is_docs_rs() {
        // eccodes-sys up to 2.51.0 takes OpenJPEG from the machine, or does
        // without JPEG 2000 and says nothing.
        assert!(
            env::var_os("CARGO_FEATURE_JPG").is_none()
                || env::var_os("DEP_ECCODES_SYS_OPENJPEG_ROOT").is_some(),
            "the feature `jpg` asks for JPEG 2000, but this eccodes-sys does not build \
             OpenJPEG. Run `cargo update -p eccodes-sys`, or leave out the feature `jpg`."
        );
        // For the tests of this crate.
        println!("cargo:rustc-cfg=eccodes_vendored");
        record_vendored_library();
    }
}

/// Keep the version of the library of a `vendored` build, and whether it has
/// memfs, for the check of the library that is loaded at run time.
fn record_vendored_library() {
    let include = env::var("DEP_ECCODES_SYS_INCLUDE")
        .expect("eccodes-sys did not report its headers (DEP_ECCODES_SYS_INCLUDE)");
    let header = Path::new(&include).join("eccodes_version.h");
    println!("cargo:rerun-if-changed=build.rs");
    println!("cargo:rerun-if-env-changed=DOCS_RS");
    println!("cargo:rerun-if-changed={}", header.display());

    let text = std::fs::read_to_string(&header)
        .unwrap_or_else(|err| panic!("cannot read {}: {err}", header.display()));
    let part = |name: &str| -> u32 {
        text.lines()
            .find_map(|line| {
                let mut words = line.split_whitespace();
                if words.next() != Some("#define") || words.next() != Some(name) {
                    return None;
                }
                words.next()?.parse().ok()
            })
            .unwrap_or_else(|| panic!("no {name} in {}", header.display()))
    };
    // As `codes_get_api_version` packs it: MMmmpp.
    let version = part("ECCODES_MAJOR_VERSION") * 10_000
        + part("ECCODES_MINOR_VERSION") * 100
        + part("ECCODES_REVISION_VERSION");
    println!("cargo:rustc-env=ECCODES_RS_BUILT_VERSION={version}");

    // eccodes-sys up to 2.51.0 does not say it, and may build without memfs.
    if env::var("DEP_ECCODES_SYS_MEMFS").is_ok_and(|value| value == "1") {
        println!("cargo:rustc-env=ECCODES_RS_BUILT_MEMFS=1");
    }
}
