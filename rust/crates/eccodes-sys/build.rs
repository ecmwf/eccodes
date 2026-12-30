//! Build script for eccodes-sys
//!
//! Supports two build modes:
//! - `vendored` (default): Clone and build eccodes from source using ecbuild
//! - `system`: Use `CMake` `find_package` to find system-installed eccodes

use std::env;
use std::path::{Path, PathBuf};

fn main() {
    println!("cargo:rerun-if-changed=build.rs");
    println!("cargo:rerun-if-env-changed=eccodes_DIR");
    println!("cargo:rerun-if-env-changed=CMAKE_PREFIX_PATH");
    println!("cargo:rerun-if-env-changed=DOCS_RS");

    let out_dir = PathBuf::from(env::var("OUT_DIR").expect("OUT_DIR not set"));

    // docs.rs: no C toolchain, so nothing is built — but bindgen still runs,
    // against the headers under `docs-headers/`, so the crate documents its
    // real API and downstream crates still compile there.
    if bindman_utils::is_docs_rs() {
        let headers = docs_source_include();
        configure_version_header(&headers, &out_dir);
        generate_bindings_from(&out_dir, &headers, &[&headers, &out_dir]);
        return;
    }

    bindman_utils::validate_build_mode(cfg!(feature = "system"), cfg!(feature = "vendored"));

    if cfg!(feature = "system") {
        build_system(&out_dir);
    } else {
        build_vendored(&out_dir);
    }
}

/// Install prefix of eckit. ecCodes needs eckit only with `eckit-geo`, so
/// without that feature `eckit-sys` is not a dependency and there is none.
fn eckit_root() -> Option<String> {
    cfg!(feature = "eckit-geo").then(|| {
        env::var("DEP_ECKIT_SYS_ROOT").expect(
            "the feature `eckit-geo` needs eckit, but DEP_ECKIT_SYS_ROOT is not set: \
             eckit-sys did not report where eckit is installed",
        )
    })
}

/// Header root for docs builds (`DOCS_RS=1`), where the native eccodes build
/// is skipped. `docs-headers/` mirrors the install include layout with
/// symlinks into this repo's `src/`; `cargo package` embeds the linked files'
/// content.
fn docs_source_include() -> PathBuf {
    PathBuf::from(env::var("CARGO_MANIFEST_DIR").expect("CARGO_MANIFEST_DIR not set"))
        .join("docs-headers")
}

/// Substitute `eccodes_version.h.in` into `out_dir`, as `CMake` does at
/// configure time — the one header of the include chain that is generated
/// rather than tracked. Only `grib_api.h`'s `#include` needs it; no
/// allowlisted symbol comes from it.
fn configure_version_header(headers: &Path, out_dir: &Path) {
    let template = std::fs::read_to_string(headers.join("eccodes_version.h.in"))
        .expect("Failed to read docs-headers/eccodes_version.h.in");
    let version = env::var("CARGO_PKG_VERSION").expect("CARGO_PKG_VERSION not set");
    let mut parts = version.split('.');
    let (major, minor, patch) = (
        parts.next().unwrap_or("0"),
        parts.next().unwrap_or("0"),
        parts.next().unwrap_or("0"),
    );
    let configured = template
        .replace("@eccodes_VERSION_STR@", &version)
        .replace("@eccodes_VERSION_MAJOR@", major)
        .replace("@eccodes_VERSION_MINOR@", minor)
        .replace("@eccodes_VERSION_PATCH@", patch);
    std::fs::write(out_dir.join("eccodes_version.h"), configured)
        .expect("Failed to write eccodes_version.h");
}

/// Build using system-installed eccodes via `CMake` `find_package`
#[cfg(feature = "system")]
fn build_system(out_dir: &Path) {
    let (root, include, lib_dir) = find_system_eccodes(out_dir);

    println!("cargo:rustc-link-search=native={}", lib_dir.display());
    println!("cargo:rustc-link-lib=dylib=eccodes");

    // Rpaths for this crate's own test binaries only — `rustc-link-arg` does
    // not propagate downstream; leaf binaries still call `emit_rpaths()`.
    println!("cargo:rustc-link-arg=-Wl,-rpath,{}", lib_dir.display());
    bindman_utils::emit_rpaths();

    // Export for downstream crates. With `eckit-geo`, `eckit_root` surfaces as
    // `DEP_ECCODES_SYS_ECKIT_ROOT` so leaf apps get an rpath even for a
    // non-standard system eckit prefix (`DEP_*` vars don't propagate past
    // direct dependents on their own).
    println!("cargo:root={}", root.display());
    println!("cargo:include={}", include.display());
    if let Some(eckit_root) = eckit_root() {
        println!("cargo:eckit_root={eckit_root}");
    }

    // Generate bindings
    generate_bindings(out_dir, &include);
}

/// Find the installed eccodes with `CMake` `find_package`, and return its
/// install prefix, header directory and library directory.
///
/// Not `bindman_utils::cmake_find_package`, because of how Debian and Ubuntu
/// install eccodes. Its project enables no language, so `CMake` does not search
/// `lib/<multiarch>`, where the package files are. And the package names
/// `include` for the headers, which are in `include/<multiarch>`.
#[cfg(feature = "system")]
fn find_system_eccodes(out_dir: &Path) -> (PathBuf, PathBuf, PathBuf) {
    use std::fs;
    use std::process::Command;

    // 2.40.0: the oldest release with every allowlisted symbol, apart from
    // those in `ADDED_IN_NEWER_RELEASES`.
    const PROJECT: &str = r#"cmake_minimum_required(VERSION 3.12)
project(find_eccodes LANGUAGES C)
find_package(eccodes 2.40.0 REQUIRED)
get_target_property(include eccodes INTERFACE_INCLUDE_DIRECTORIES)
get_target_property(location eccodes LOCATION)
get_filename_component(lib_dir "${location}" DIRECTORY)
find_path(header_dir eccodes.h HINTS ${include}
    PATH_SUFFIXES ${CMAKE_LIBRARY_ARCHITECTURE} NO_DEFAULT_PATH)
message(STATUS "FOUND_ROOT=${eccodes_BASE_DIR}")
message(STATUS "FOUND_INCLUDE=${header_dir}")
message(STATUS "FOUND_LIBDIR=${lib_dir}")
"#;

    let project_dir = out_dir.join("cmake_find_eccodes");
    let build_dir = project_dir.join("build");
    // `CMakeCache.txt` would keep the eccodes that an earlier run found.
    if build_dir.exists() {
        fs::remove_dir_all(&build_dir).expect("Failed to remove the old cmake build directory");
    }
    fs::create_dir_all(&build_dir).expect("Failed to create the cmake build directory");
    fs::write(project_dir.join("CMakeLists.txt"), PROJECT).expect("Failed to write CMakeLists.txt");

    let mut cmd = Command::new("cmake");
    cmd.current_dir(&build_dir).arg(&project_dir);
    if let Ok(prefix_path) = env::var("CMAKE_PREFIX_PATH") {
        cmd.arg(format!("-DCMAKE_PREFIX_PATH={prefix_path}"));
    }
    let output = cmd.output().expect("Failed to run cmake");
    assert!(
        output.status.success(),
        "CMake failed to find eccodes:\n\n{}\n\
         Install eccodes 2.40.0 or newer (the package libeccodes-dev), or set\n\
         CMAKE_PREFIX_PATH or eccodes_DIR to your installation.",
        String::from_utf8_lossy(&output.stderr)
    );

    let stdout = String::from_utf8_lossy(&output.stdout);
    let found = |key: &str| {
        stdout
            .lines()
            .find_map(|line| line.strip_prefix("-- ")?.strip_prefix(key))
            .filter(|path| !path.is_empty() && !path.ends_with("-NOTFOUND"))
            .map_or_else(
                || panic!("CMake found eccodes, but reported no {key}path"),
                PathBuf::from,
            )
    };
    (
        found("FOUND_ROOT="),
        found("FOUND_INCLUDE="),
        found("FOUND_LIBDIR="),
    )
}

#[cfg(not(feature = "system"))]
fn build_system(_out_dir: &Path) {
    unreachable!("build_system called without system feature");
}

#[cfg(feature = "vendored")]
fn build_libaec_if_enabled(
    src_dir: &Path,
    build_dir: &Path,
    install_dir: &Path,
    num_jobs: &str,
) -> Option<PathBuf> {
    const AEC_REPO: &str = "https://gitlab.dkrz.de/k202009/libaec.git";
    const AEC_TAG: &str = "v1.1.4";
    if !cfg!(feature = "aec") {
        return None;
    }
    let aec_src = bindman_utils::git_clone(AEC_REPO, AEC_TAG, &src_dir.join("libaec"));
    Some(build_shared_library(
        "libaec",
        &aec_src,
        &[],
        build_dir,
        install_dir,
        num_jobs,
    ))
}

/// The release of `OpenJPEG` that is built, and the folder below `include` that it
/// installs its header in.
#[cfg(feature = "vendored")]
const OPENJPEG_TAG: &str = "v2.5.4";
#[cfg(feature = "vendored")]
const OPENJPEG_HEADERS: &str = "openjpeg-2.5";

/// The JPEG 2000 library of the feature `jpg`: the shared library alone, without
/// its programs and tests.
#[cfg(feature = "vendored")]
fn build_openjpeg_if_enabled(
    src_dir: &Path,
    build_dir: &Path,
    install_dir: &Path,
    num_jobs: &str,
) -> Option<PathBuf> {
    const OPENJPEG_REPO: &str = "https://github.com/uclouvain/openjpeg.git";
    if !cfg!(feature = "jpg") {
        return None;
    }
    let openjpeg_src =
        bindman_utils::git_clone(OPENJPEG_REPO, OPENJPEG_TAG, &src_dir.join("openjpeg"));
    Some(build_shared_library(
        "openjpeg",
        &openjpeg_src,
        &[
            "-DBUILD_STATIC_LIBS=OFF",
            "-DBUILD_CODEC=OFF",
            "-DBUILD_TESTING=OFF",
        ],
        build_dir,
        install_dir,
        num_jobs,
    ))
}

/// Build the `CMake` project in `source` as a shared library, install it and
/// return its install prefix.
#[cfg(feature = "vendored")]
fn build_shared_library(
    name: &str,
    source: &Path,
    options: &[&str],
    build_dir: &Path,
    install_dir: &Path,
    num_jobs: &str,
) -> PathBuf {
    use std::fs;
    use std::process::Command;

    let library_build_dir = build_dir.join(name);
    let library_install_dir = install_dir.join(name);
    fs::create_dir_all(&library_build_dir)
        .unwrap_or_else(|err| panic!("Failed to create {name} build directory: {err}"));

    let mut cmd = Command::new("cmake");
    cmd.current_dir(&library_build_dir)
        .arg(format!(
            "-DCMAKE_INSTALL_PREFIX={}",
            library_install_dir.display()
        ))
        .arg(format!(
            "-DCMAKE_BUILD_TYPE={}",
            bindman_utils::cmake_build_type()
        ))
        .arg("-DBUILD_SHARED_LIBS=ON")
        .args(options);

    #[cfg(target_os = "macos")]
    cmd.arg("-DCMAKE_INSTALL_NAME_DIR=@rpath");

    cmd.arg(source);
    bindman_utils::run_command(&mut cmd, &format!("cmake configure {name}"));

    bindman_utils::run_command(
        Command::new("cmake")
            .args(["--build", ".", "--parallel", num_jobs])
            .current_dir(&library_build_dir),
        &format!("cmake build {name}"),
    );

    bindman_utils::run_command(
        Command::new("cmake")
            .args(["--install", "."])
            .current_dir(&library_build_dir),
        &format!("cmake install {name}"),
    );

    library_install_dir
}

/// Install prefixes of the codec libraries that are built beside ecCodes,
/// `None` for one whose feature is off.
#[cfg(feature = "vendored")]
struct CodecDirs<'a> {
    aec: Option<&'a Path>,
    openjpeg: Option<&'a Path>,
}

/// The JPEG 2000 options of ecCodes.
#[cfg(feature = "vendored")]
fn set_jpeg_options(cmd: &mut std::process::Command, openjpeg_install_dir: Option<&Path>) {
    cmd.arg(format!(
        "-DENABLE_JPG={}",
        bindman_utils::on_off(cfg!(feature = "jpg"))
    ));
    // JasPer would be taken from the machine when it has it.
    cmd.arg("-DENABLE_JPG_LIBJASPER=OFF");
    // The OpenJPEG of this build, whatever the machine has. `CMAKE_PREFIX_PATH`
    // would not do: cmake/FindOpenJPEG.cmake looks in `OPENJPEG_PATH` and
    // `OPENJPEG_DIR` first.
    if let Some(p) = openjpeg_install_dir {
        cmd.arg(format!(
            "-DOPENJPEG_INCLUDE_DIR={}",
            p.join("include").join(OPENJPEG_HEADERS).display()
        ));
        cmd.arg(format!(
            "-DOPENJPEG_LIBRARY={}",
            bindman_utils::resolve_lib_dir(p)
                .join(format!(
                    "{}openjp2{}",
                    env::consts::DLL_PREFIX,
                    env::consts::DLL_SUFFIX
                ))
                .display()
        ));
    }
}

#[cfg(feature = "vendored")]
fn build_eccodes_impl(
    build_dir: &Path,
    install_dir: &Path,
    eccodes_src: &Path,
    ecbuild_bin: &Path,
    eckit_root: Option<&str>,
    codecs: &CodecDirs,
    num_jobs: &str,
) -> PathBuf {
    use std::fs;
    use std::process::Command;

    let eccodes_build_dir = build_dir.join("eccodes");
    let eccodes_install_dir = install_dir.join("eccodes");

    // CMakeCache.txt pins the source path the build dir was configured with;
    // cmake hard-errors if it changes (e.g. switching between cloned and
    // in-tree sources). Wipe the build dir when the cached path is stale.
    if let Ok(cache) = fs::read_to_string(eccodes_build_dir.join("CMakeCache.txt")) {
        let cached_src = cache
            .lines()
            .find_map(|l| l.strip_prefix("CMAKE_HOME_DIRECTORY:INTERNAL="));
        if cached_src != eccodes_src.to_str() {
            fs::remove_dir_all(&eccodes_build_dir)
                .expect("Failed to remove stale eccodes build directory");
        }
    }

    fs::create_dir_all(&eccodes_build_dir).expect("Failed to create eccodes build directory");

    // `CMake` skips the empty entry of a dependency that is not used.
    let aec_root = codecs
        .aec
        .map_or_else(String::new, |p| p.display().to_string());
    let cmake_prefix_path = format!("{};{aec_root}", eckit_root.unwrap_or_default());

    let mut cmd = Command::new(ecbuild_bin);
    cmd.current_dir(&eccodes_build_dir)
        .arg(format!("--prefix={}", eccodes_install_dir.display()))
        .arg("--")
        .arg(eccodes_src)
        .arg(format!("-DCMAKE_PREFIX_PATH={cmake_prefix_path}"))
        .arg(format!(
            "-DCMAKE_BUILD_TYPE={}",
            bindman_utils::cmake_build_type()
        ))
        // Always disabled (no features)
        .arg("-DENABLE_TESTS=OFF")
        .arg("-DENABLE_EXAMPLES=OFF")
        .arg("-DENABLE_FORTRAN=OFF")
        .arg("-DENABLE_PYTHON=OFF")
        .arg("-DENABLE_BUILD_TOOLS=OFF");

    // Feature-gated options
    cmd.arg(format!(
        "-DENABLE_PRODUCT_GRIB={}",
        bindman_utils::on_off(cfg!(feature = "product-grib"))
    ));
    cmd.arg(format!(
        "-DENABLE_PRODUCT_BUFR={}",
        bindman_utils::on_off(cfg!(feature = "product-bufr"))
    ));
    cmd.arg(format!(
        "-DENABLE_GEOGRAPHY={}",
        bindman_utils::on_off(cfg!(feature = "geography"))
    ));
    cmd.arg(format!(
        "-DENABLE_ECKIT_GEO={}",
        bindman_utils::on_off(cfg!(feature = "eckit-geo"))
    ));
    cmd.arg(format!(
        "-DENABLE_AEC={}",
        bindman_utils::on_off(cfg!(feature = "aec"))
    ));
    set_jpeg_options(&mut cmd, codecs.openjpeg);
    cmd.arg(format!(
        "-DENABLE_PNG={}",
        bindman_utils::on_off(cfg!(feature = "png"))
    ));
    cmd.arg(format!(
        "-DENABLE_NETCDF={}",
        bindman_utils::on_off(cfg!(feature = "netcdf"))
    ));
    cmd.arg(format!(
        "-DENABLE_MEMFS={}",
        bindman_utils::on_off(cfg!(feature = "memfs"))
    ));
    // With memfs, `CMake` no longer installs the definitions by default. Packages
    // that build on ecCodes, such as metkit, still read them from the install
    // folder when they are configured.
    cmd.arg("-DENABLE_INSTALL_ECCODES_DEFINITIONS=ON");
    cmd.arg(format!(
        "-DENABLE_ECCODES_THREADS={}",
        bindman_utils::on_off(cfg!(feature = "eccodes-threads"))
    ));
    cmd.arg(format!(
        "-DENABLE_ECCODES_OMP_THREADS={}",
        bindman_utils::on_off(cfg!(feature = "eccodes-omp-threads"))
    ));

    // Install names / RPATH: the dylib's install path is `@rpath/libeccodes.dylib`
    // on macOS and `$ORIGIN:$ORIGIN/../lib` on Linux. The leaf binary then sets
    // rpaths via bindman_utils::emit_rpaths() so it can find libeccodes (and,
    // with `eckit-geo`, libeckit).
    #[cfg(target_os = "macos")]
    cmd.arg("-DCMAKE_INSTALL_NAME_DIR=@rpath");

    #[cfg(target_os = "linux")]
    {
        cmd.arg("-DCMAKE_INSTALL_RPATH=$ORIGIN:$ORIGIN/../lib");
        cmd.arg("-DCMAKE_BUILD_WITH_INSTALL_RPATH=ON");
    }

    bindman_utils::run_command(&mut cmd, "ecbuild configure eccodes");

    bindman_utils::run_command(
        Command::new("cmake")
            .args(["--build", ".", "--parallel", num_jobs])
            .current_dir(&eccodes_build_dir),
        "cmake build eccodes",
    );

    bindman_utils::run_command(
        Command::new("cmake")
            .args(["--install", "."])
            .current_dir(&eccodes_build_dir),
        "cmake install eccodes",
    );

    eccodes_install_dir
}

/// Emit link directives pointing at the install dirs. The dylibs were built
/// with `CMAKE_INSTALL_NAME_DIR=@rpath` (macOS) / `CMAKE_INSTALL_RPATH=$ORIGIN`
/// (Linux) so the loader resolves them via rpath at runtime. The leaf binary
/// is responsible for adding the rpath entries via `bindman_utils::emit_rpaths()`.
#[cfg(feature = "vendored")]
fn emit_link_directives(eccodes_install_dir: &Path, codecs: &CodecDirs) {
    let eccodes_lib_dir = bindman_utils::resolve_lib_dir(eccodes_install_dir);
    println!(
        "cargo:rustc-link-search=native={}",
        eccodes_lib_dir.display()
    );
    println!("cargo:rustc-link-lib=dylib=eccodes");
    for (name, prefix) in [("aec", codecs.aec), ("openjp2", codecs.openjpeg)] {
        if let Some(p) = prefix {
            let lib_dir = bindman_utils::resolve_lib_dir(p);
            println!("cargo:rustc-link-search=native={}", lib_dir.display());
            println!("cargo:rustc-link-lib=dylib={name}");
            println!("cargo:rustc-link-arg=-Wl,-rpath,{}", lib_dir.display());
        }
    }

    // Rpaths for this crate's own test binaries only — `rustc-link-arg` does
    // not propagate downstream; leaf binaries still call `emit_rpaths()`.
    println!(
        "cargo:rustc-link-arg=-Wl,-rpath,{}",
        eccodes_lib_dir.display()
    );
    bindman_utils::emit_rpaths();

    // Export for downstream crates. The extra `*_root` keys surface as
    // `DEP_ECCODES_SYS_*_ROOT`, so direct dependents' `emit_rpaths()` /
    // `install_runtime_libs()` see the whole vendored chain — `DEP_*` vars
    // don't propagate past direct dependents on their own.
    println!("cargo:root={}", eccodes_install_dir.display());
    println!(
        "cargo:include={}",
        eccodes_install_dir.join("include").display()
    );
    // `DEP_ECCODES_SYS_VENDORED`: the library was built here.
    println!("cargo:vendored=1");
    // `DEP_ECCODES_SYS_MEMFS`: the definitions and samples are in the library.
    if cfg!(feature = "memfs") {
        println!("cargo:memfs=1");
    }
    if let Some(p) = codecs.aec {
        println!("cargo:aec_root={}", p.display());
    }
    if let Some(p) = codecs.openjpeg {
        println!("cargo:openjpeg_root={}", p.display());
    }
    if let Some(eckit_root) = eckit_root() {
        println!("cargo:eckit_root={eckit_root}");
    }
}

/// Stop when ecCodes was built without JPEG 2000. `CMake` only says so in a line
/// of its output, and the program would fail when it meets such a message.
#[cfg(feature = "vendored")]
fn require_jpeg2000(eccodes_install_dir: &Path) {
    let header = eccodes_install_dir.join("include/eccodes_config.h");
    let text = std::fs::read_to_string(&header)
        .unwrap_or_else(|err| panic!("cannot read {}: {err}", header.display()));
    for name in ["HAVE_JPEG", "HAVE_LIBOPENJPEG"] {
        assert!(
            text.lines()
                .any(|line| line.split_whitespace().eq(["#define", name, "1"])),
            "the feature `jpg` asks for JPEG 2000, but ecCodes was built without it: \
             {name} is not 1 in {}",
            header.display()
        );
    }
}

/// Remove the C files that `memfs.py` wrote in an earlier build. `CMake` writes
/// them again only when `memfs.py` itself changes, so a changed definition or
/// sample would not reach the library.
#[cfg(feature = "vendored")]
fn remove_generated_memfs(build_dir: &Path) {
    // No such directory before the first build.
    let Ok(entries) = std::fs::read_dir(build_dir.join("eccodes/memfs")) else {
        return;
    };
    for entry in entries {
        let entry = entry.expect("Failed to list the memfs build directory");
        let name = entry.file_name();
        let name = name.to_string_lossy();
        if name.starts_with("memfs_gen_") && name.ends_with(".c") {
            std::fs::remove_file(entry.path()).expect("Failed to remove a generated memfs file");
        }
    }
}

/// Locate the eccodes C sources. When the crate lives inside the eccodes
/// repository (path dependency, or a git dependency — cargo checks out the
/// whole repo), the sources are three levels up from the crate and we build
/// them directly: branch changes take effect and no tag/network is required.
/// Cloning the release tag is the fallback for the packaged (crates.io) case,
/// where the crate ships without the C tree.
#[cfg(feature = "vendored")]
fn resolve_eccodes_src(src_dir: &Path) -> PathBuf {
    const ECCODES_REPO: &str = "https://github.com/ecmwf/eccodes.git";
    const ECCODES_TAG: &str = env!("CARGO_PKG_VERSION");

    let manifest_dir =
        PathBuf::from(env::var("CARGO_MANIFEST_DIR").expect("CARGO_MANIFEST_DIR not set"));
    if let Some(root) = manifest_dir.ancestors().nth(3)
        && root.join("CMakeLists.txt").exists()
        && root.join("VERSION").exists()
        && root.join("definitions").is_dir()
    {
        eprintln!(
            "eccodes-sys: building in-tree sources at {}",
            root.display()
        );

        // Retrigger on edits of the C sources and of what memfs builds into
        // the library.
        for input in [
            "src",
            "CMakeLists.txt",
            "VERSION",
            "definitions",
            "samples",
            "ifs_samples",
            "memfs",
            "memfs.py",
        ] {
            println!("cargo:rerun-if-changed={}", root.join(input).display());
        }

        // Diverging is legitimate mid-development (unreleased C changes are
        // the point of in-tree builds), but should never go unnoticed. The
        // crate-version test enforces equality at release time.
        let tree_version = std::fs::read_to_string(root.join("VERSION"))
            .map(|s| s.trim().to_string())
            .unwrap_or_default();
        if tree_version != ECCODES_TAG {
            println!(
                "cargo:warning=eccodes-sys {ECCODES_TAG} is building in-tree eccodes {tree_version} (versions differ)"
            );
        }

        return root.to_path_buf();
    }
    bindman_utils::git_clone(ECCODES_REPO, ECCODES_TAG, &src_dir.join("eccodes"))
}

/// Build eccodes from source using ecbuild
#[cfg(feature = "vendored")]
fn build_vendored(out_dir: &Path) {
    use std::fs;

    const ECBUILD_REPO: &str = "https://github.com/ecmwf/ecbuild.git";
    const ECBUILD_TAG: &str = "3.13.1";

    let src_dir = out_dir.join("src");
    let build_dir = out_dir.join("build");
    let install_dir = out_dir.join("install");

    fs::create_dir_all(&src_dir).expect("Failed to create src directory");

    // Get eckit paths from dependency
    let eckit_root = eckit_root();

    // Clone ecbuild (always external); eccodes comes from the in-tree checkout
    // when available, falling back to a clone of the release tag.
    let ecbuild_src = bindman_utils::git_clone(ECBUILD_REPO, ECBUILD_TAG, &src_dir.join("ecbuild"));
    let eccodes_src = resolve_eccodes_src(&src_dir);

    let ecbuild_bin = ecbuild_src.join("bin/ecbuild");
    let num_jobs = bindman_utils::build_parallelism();

    // Build libaec (only when the `aec` feature is enabled)
    let aec_install_dir = build_libaec_if_enabled(&src_dir, &build_dir, &install_dir, &num_jobs);

    // Build OpenJPEG (only when the `jpg` feature is enabled)
    let openjpeg_install_dir =
        build_openjpeg_if_enabled(&src_dir, &build_dir, &install_dir, &num_jobs);

    let codecs = CodecDirs {
        aec: aec_install_dir.as_deref(),
        openjpeg: openjpeg_install_dir.as_deref(),
    };

    // Build eccodes
    remove_generated_memfs(&build_dir);
    let eccodes_install_dir = build_eccodes_impl(
        &build_dir,
        &install_dir,
        &eccodes_src,
        &ecbuild_bin,
        eckit_root.as_deref(),
        &codecs,
        &num_jobs,
    );
    if cfg!(feature = "jpg") {
        require_jpeg2000(&eccodes_install_dir);
    }

    // Link directly against the install dir. The dylibs were built with
    // `@rpath` install names (macOS) / `$ORIGIN` rpath (Linux), so the leaf
    // binary's `bindman_utils::emit_rpaths()` is what resolves them at runtime.
    emit_link_directives(&eccodes_install_dir, &codecs);

    // Generate bindings
    generate_bindings(out_dir, &eccodes_install_dir.join("include"));
}

#[cfg(not(feature = "vendored"))]
fn build_vendored(_out_dir: &Path) {
    unreachable!("build_vendored called without vendored feature");
}

// Curated API surface

const ALLOWED_FUNCTIONS: &[&str] = &[
    // -- libc stdio (used by codes_handle_new_from_file etc.) --
    "fopen",
    "fclose",
    // -- Version / info --
    "codes_get_api_version",
    "codes_get_git_sha1",
    "codes_get_git_branch",
    "codes_get_build_date",
    "codes_get_package_name",
    "codes_get_error_message",
    "codes_get_type_name",
    // -- Context --
    "codes_context_get_default",
    "codes_context_delete",
    "codes_context_set_definitions_path",
    "codes_context_set_samples_path",
    // -- Counting --
    "codes_count_in_file",
    "codes_count_in_filename",
    // -- Handle creation --
    "codes_handle_new_from_file",
    "codes_handle_new_from_stream",
    "codes_grib_handle_new_from_file",
    "codes_bufr_handle_new_from_file",
    "codes_handle_new_from_message",
    "codes_handle_new_from_message_copy",
    "codes_grib_handle_new_from_multi_message",
    "codes_handle_new_from_samples",
    "codes_grib_handle_new_from_samples",
    "codes_bufr_handle_new_from_samples",
    "codes_handle_clone",
    "codes_handle_clone_headers_only",
    // -- Handle deletion --
    "codes_handle_delete",
    // -- Get scalar --
    "codes_get_long",
    "codes_get_double",
    "codes_get_float",
    "codes_get_string",
    "codes_get_bytes",
    // -- Get array --
    "codes_get_long_array",
    "codes_get_double_array",
    "codes_get_float_array",
    "codes_get_string_array",
    // -- Get element --
    "codes_get_double_element",
    "codes_get_float_element",
    "codes_get_double_elements",
    "codes_get_float_elements",
    // -- Get metadata --
    "codes_get_size",
    "codes_get_length",
    "codes_get_offset",
    "codes_get_native_type",
    "codes_is_missing",
    "codes_is_defined",
    "codes_get_product_kind",
    // -- Set scalar --
    "codes_set_long",
    "codes_set_double",
    "codes_set_string",
    "codes_set_bytes",
    "codes_set_missing",
    // -- Set array --
    "codes_set_long_array",
    "codes_set_double_array",
    "codes_set_float_array",
    "codes_set_string_array",
    // -- Set force --
    "codes_set_force_double_array",
    "codes_set_force_float_array",
    // -- Write --
    "codes_write_message",
    "codes_get_message",
    "codes_get_message_copy",
    "codes_get_message_offset",
    "codes_get_message_size",
    // -- Keys iterator --
    "codes_keys_iterator_new",
    "codes_keys_iterator_next",
    "codes_keys_iterator_get_name",
    "codes_keys_iterator_delete",
    "codes_keys_iterator_rewind",
    // -- Geo iterator --
    "codes_grib_iterator_new",
    "codes_grib_iterator_next",
    "codes_grib_iterator_previous",
    "codes_grib_iterator_has_next",
    "codes_grib_iterator_reset",
    "codes_grib_iterator_delete",
    "codes_grib_get_data",
    // -- Nearest --
    "codes_grib_nearest_new",
    "codes_grib_nearest_find",
    "codes_grib_nearest_delete",
    "codes_grib_nearest_find_multiple",
    // -- Index --
    "codes_index_new",
    "codes_index_new_from_file",
    "codes_index_add_file",
    "codes_index_read",
    "codes_index_write",
    "codes_index_delete",
    "codes_index_get_size",
    "codes_index_get_long",
    "codes_index_get_double",
    "codes_index_get_string",
    "codes_index_select_long",
    "codes_index_select_double",
    "codes_index_select_string",
    "codes_handle_new_from_index",
    // -- Multi handle --
    "codes_grib_multi_handle_new",
    "codes_grib_multi_handle_append",
    "codes_grib_multi_handle_delete",
    "codes_grib_multi_handle_write",
    // -- Copy / Namespace --
    "codes_copy_namespace",
    // -- BUFR --
    "codes_bufr_copy_data",
    // -- Context config --
    "codes_context_set_debug",
    "codes_context_set_logging_proc",
    "codes_grib_multi_support_on",
    "codes_grib_multi_support_off",
    "codes_grib_multi_support_reset_file",
    "codes_samples_path",
    // -- Utilities --
    "codes_get_gaussian_latitudes",
    "codes_datetime_to_julian",
    "codes_julian_to_datetime",
    "codes_julian_to_date",
    "codes_date_to_julian",
    "codes_dump_content",
    "codes_key_is_computed",
    "codes_extract_offsets_malloc",
];

/// Functions of [`ALLOWED_FUNCTIONS`] that releases newer than the oldest one
/// of a `system` build added. Such a build does without them when the installed
/// ecCodes has none; a vendored build requires every symbol.
const ADDED_IN_NEWER_RELEASES: &[&str] = &[
    // Since 2.46.0.
    "codes_handle_new_from_stream",
];

const ALLOWED_TYPES: &[&str] = &[
    "codes_handle",
    "codes_context",
    "codes_log_proc",
    "codes_keys_iterator",
    "codes_iterator",
    "codes_nearest",
    "codes_index",
    "codes_multi_handle",
    "codes_bufr_header",
    "ProductKind",
    "FILE",
];

const ALLOWED_VARS: &[&str] = &[
    // Log levels
    "CODES_LOG_INFO",
    "CODES_LOG_WARNING",
    "CODES_LOG_ERROR",
    "CODES_LOG_FATAL",
    "CODES_LOG_DEBUG",
    // Type constants
    "CODES_TYPE_UNDEFINED",
    "CODES_TYPE_LONG",
    "CODES_TYPE_DOUBLE",
    "CODES_TYPE_STRING",
    "CODES_TYPE_BYTES",
    "CODES_TYPE_SECTION",
    "CODES_TYPE_LABEL",
    "CODES_TYPE_MISSING",
    // Error codes
    "CODES_SUCCESS",
    "CODES_END_OF_FILE",
    "CODES_INTERNAL_ERROR",
    "CODES_BUFFER_TOO_SMALL",
    "CODES_NOT_IMPLEMENTED",
    "CODES_7777_NOT_FOUND",
    "CODES_ARRAY_TOO_SMALL",
    "CODES_FILE_NOT_FOUND",
    "CODES_CODE_NOT_FOUND_IN_TABLE",
    "CODES_WRONG_ARRAY_SIZE",
    "CODES_NOT_FOUND",
    "CODES_IO_PROBLEM",
    "CODES_INVALID_MESSAGE",
    "CODES_DECODING_ERROR",
    "CODES_ENCODING_ERROR",
    "CODES_NO_MORE_IN_SET",
    "CODES_GEOCALCULUS_PROBLEM",
    "CODES_OUT_OF_MEMORY",
    "CODES_READ_ONLY",
    "CODES_INVALID_ARGUMENT",
    "CODES_NULL_HANDLE",
    "CODES_INVALID_SECTION_NUMBER",
    "CODES_VALUE_CANNOT_BE_MISSING",
    "CODES_WRONG_LENGTH",
    "CODES_INVALID_TYPE",
    "CODES_WRONG_STEP",
    "CODES_WRONG_STEP_UNIT",
    "CODES_INVALID_FILE",
    "CODES_INVALID_GRIB",
    "CODES_INVALID_INDEX",
    "CODES_INVALID_ITERATOR",
    "CODES_INVALID_KEYS_ITERATOR",
    "CODES_INVALID_NEAREST",
    "CODES_INVALID_ORDERBY",
    "CODES_MISSING_KEY",
    "CODES_OUT_OF_AREA",
    "CODES_CONCEPT_NO_MATCH",
    "CODES_HASH_ARRAY_NO_MATCH",
    "CODES_NO_DEFINITIONS",
    "CODES_WRONG_TYPE",
    "CODES_END",
    "CODES_NO_VALUES",
    "CODES_WRONG_GRID",
    "CODES_END_OF_INDEX",
    "CODES_NULL_INDEX",
    "CODES_PREMATURE_END_OF_FILE",
    "CODES_INTERNAL_ARRAY_TOO_SMALL",
    "CODES_MESSAGE_TOO_LARGE",
    "CODES_CONSTANT_FIELD",
    "CODES_SWITCH_NO_MATCH",
    "CODES_UNDERFLOW",
    "CODES_MESSAGE_MALFORMED",
    "CODES_CORRUPTED_INDEX",
    "CODES_INVALID_BPV",
    "CODES_DIFFERENT_EDITION",
    "CODES_VALUE_DIFFERENT",
    "CODES_INVALID_KEY_VALUE",
    "CODES_STRING_TOO_SMALL",
    "CODES_WRONG_CONVERSION",
    "CODES_MISSING_BUFR_ENTRY",
    "CODES_NULL_POINTER",
    "CODES_ATTRIBUTE_CLASH",
    "CODES_TOO_MANY_ATTRIBUTES",
    "CODES_ATTRIBUTE_NOT_FOUND",
    "CODES_UNSUPPORTED_EDITION",
    "CODES_OUT_OF_RANGE",
    "CODES_WRONG_BITMAP_SIZE",
    "CODES_FUNCTIONALITY_NOT_ENABLED",
    // Keys iterator flags
    "CODES_KEYS_ITERATOR_ALL_KEYS",
    "CODES_KEYS_ITERATOR_SKIP_READ_ONLY",
    "CODES_KEYS_ITERATOR_SKIP_OPTIONAL",
    "CODES_KEYS_ITERATOR_SKIP_EDITION_SPECIFIC",
    "CODES_KEYS_ITERATOR_SKIP_CODED",
    "CODES_KEYS_ITERATOR_SKIP_COMPUTED",
    "CODES_KEYS_ITERATOR_SKIP_DUPLICATES",
    "CODES_KEYS_ITERATOR_SKIP_FUNCTION",
    "CODES_KEYS_ITERATOR_DUMP_ONLY",
    // Nearest flags
    "CODES_NEAREST_SAME_GRID",
    "CODES_NEAREST_SAME_DATA",
    "CODES_NEAREST_SAME_POINT",
    // Geoiterator flags
    "CODES_GEOITERATOR_NO_VALUES",
    // Missing value sentinels
    "CODES_MISSING_LONG",
    "CODES_MISSING_DOUBLE",
];

fn generate_bindings(out_dir: &Path, include_dir: &Path) {
    generate_bindings_from(out_dir, include_dir, &[include_dir]);
}

/// Generate the bindings for `include_dir/eccodes.h`, searching every path in
/// `search` for the headers it includes.
fn generate_bindings_from(out_dir: &Path, include_dir: &Path, search: &[&Path]) {
    let header = include_dir.join("eccodes.h");
    let mut builder =
        bindgen::Builder::default().header(header.to_str().expect("Invalid header path"));

    for dir in search {
        builder = builder.clang_arg(format!("-I{}", dir.display()));
    }

    for name in ALLOWED_FUNCTIONS {
        builder = builder.allowlist_function(name);
    }
    for name in ALLOWED_TYPES {
        builder = builder.allowlist_type(name);
    }
    for name in ALLOWED_VARS {
        builder = builder.allowlist_var(name);
    }

    let bindings = builder.generate().expect("Failed to generate bindings");

    let bindings_path = out_dir.join("bindings.rs");
    bindings
        .write_to_file(&bindings_path)
        .expect("Failed to write bindings");

    verify_coverage(&bindings_path);
}

/// Detect API drift: assert every allowlisted symbol made it into the
/// generated bindings. Bindgen silently drops allowlist entries that
/// don't match any symbol in `eccodes.h`, so without this check a
/// renamed/removed function would vanish from the bindings without
/// any build error.
///
/// Parses the generated `bindings.rs` with `syn` and walks the AST so the
/// check is immune to comment/whitespace noise and category confusion.
fn verify_coverage(bindings_path: &Path) {
    use std::collections::HashSet;
    use syn::{File, ForeignItem, Item};

    let src = std::fs::read_to_string(bindings_path).expect("Failed to read generated bindings");
    let ast: File = syn::parse_file(&src).expect("Failed to parse bindings.rs");

    let mut fns: HashSet<String> = HashSet::new();
    let mut types: HashSet<String> = HashSet::new();
    let mut vars: HashSet<String> = HashSet::new();

    for item in &ast.items {
        match item {
            Item::Const(c) => {
                vars.insert(c.ident.to_string());
            }
            Item::Static(s) => {
                vars.insert(s.ident.to_string());
            }
            Item::Struct(s) => {
                types.insert(s.ident.to_string());
            }
            Item::Enum(e) => {
                types.insert(e.ident.to_string());
            }
            Item::Type(t) => {
                types.insert(t.ident.to_string());
            }
            Item::Union(u) => {
                types.insert(u.ident.to_string());
            }
            Item::ForeignMod(fm) => {
                for fi in &fm.items {
                    if let ForeignItem::Fn(f) = fi {
                        fns.insert(f.sig.ident.to_string());
                    }
                }
            }
            _ => {}
        }
    }

    let optional = |name: &str| cfg!(feature = "system") && ADDED_IN_NEWER_RELEASES.contains(&name);
    let missing: Vec<&str> = ALLOWED_FUNCTIONS
        .iter()
        .filter(|n| !fns.contains(**n) && !optional(n))
        .chain(ALLOWED_TYPES.iter().filter(|n| !types.contains(**n)))
        .chain(ALLOWED_VARS.iter().filter(|n| !vars.contains(**n)))
        .copied()
        .collect();

    assert!(
        missing.is_empty(),
        "Allowlisted symbols missing from generated bindings (API drift in eccodes.h?): {missing:?}",
    );
}
