# eccodes

Read and write GRIB and BUFR messages, through ECMWF's
[ecCodes](https://github.com/ecmwf/eccodes) C library.

## Overview

This crate provides a safe API on top of the low-level
[`eccodes-sys`](https://crates.io/crates/eccodes-sys) bindings:

- `GribFile` and `BufrFile` - a file of messages: count it, index it, or
  iterate it. Bytes that are not a file go through `messages_from`, which
  takes any `Read`
- `Message` - one message, with keys read and written by name and typed by
  what you ask for. `GribMessage` adds grids and nearest-point search,
  `BufrMessage` adds `unpack`
- `Index` - select messages by key value without decoding the rest
- `Kind` - what a message actually is; the markers in `kind` make the product
  a type rather than an argument
- `Library` - the C library itself: version, search paths, debug output
- `Error` - ecCodes return codes surfaced as typed Rust errors
- `logging` - routes the C library's own stderr diagnostics through the Rust
  [`log`](https://crates.io/crates/log) crate
- `missing` - absent and missing-coded values, as `Option` and as bitmaps

## Installation

```sh
cargo add eccodes
```

The default `vendored` feature builds the ecCodes C library from source,
which requires CMake, C and C++ compilers and Python 3.

To use an installed ecCodes instead, take the `system` feature:

```sh
cargo add eccodes --no-default-features --features system
```

It needs ecCodes 2.40.0 or newer. On Debian and Ubuntu the package is
`libeccodes-dev`, new enough from Debian 13 and Ubuntu 26.04 on. eckit is not
needed. Only the feature `eckit-geo` of `eccodes-sys` needs it.

## Installing a program

A `vendored` build makes ecCodes as shared libraries in the build folder. A
program that you install must take them along. Put this in the `build.rs` of the
program:

```rust,ignore
fn main() {
    bindman_utils::install_runtime_libs();
}
```

and this in its `Cargo.toml`:

```toml
[build-dependencies]
bindman-utils = "0.2.4"
```

`cargo install` then copies the libraries to `lib/<name of the package>`, next to
the `bin` folder, and the program loads them from there. To install to another
folder, set `CARGO_INSTALL_ROOT`; build scripts do not see `--root`.
`cargo install --debug` does not copy the libraries.

Without this, the program may load another ecCodes that is installed on the
system. A `vendored` build notices it at its first message, index or
`GribMultiField`, and returns an error if that library is older than the one of
the build, or lacks its built-in definitions and samples (memfs).

The check has limits:

- Programs that use only `eccodes-sys` are not checked.
- `LD_LIBRARY_PATH` (on macOS `DYLD_LIBRARY_PATH`) can still select another
  library. It is accepted only when it is new enough and has memfs.
- `system` builds are not checked. `Library::version()` and
  `Library::has_feature("MEMFS")` tell a program what its library can do.

## Licences of other libraries

A `vendored` build also makes libaec (feature `aec`) and OpenJPEG (feature `jpg`).
Both features are on by default. If you give these libraries to others with your
program, their licences (BSD, 2 clauses) ask that you also give their texts. A
program with a `vendored` build of this crate holds both texts, whatever its
features are. `Library::third_party_licenses()` returns them, so that the program
can also show them:

```rust,no_run
println!("{}", eccodes::Library::third_party_licenses());
```

A program that uses only `eccodes-sys` does not hold them. With such a program,
give the files of the folder `licenses` of this crate.

## Definitions and samples

ecCodes needs its definition and sample files to read and write messages. A
`vendored` build contains them in the library `libeccodes_memfs`, so an
installed program does not need the build folder for them. They add about
40 MB to the installed size. A `system` build uses what the installed ecCodes
provides.

Versions of `eccodes-sys` up to 2.51.0 do not have them built in. If your
`Cargo.lock` holds one of these, run `cargo update -p eccodes-sys`.

To use your own definitions, put the changed files in a folder. Then do one of
these:

- Set `ECCODES_EXTRA_DEFINITION_PATH` to the folder. ecCodes looks there
  first.
- In a `vendored` build, call this before you read the first message:
  `Library::set_definitions_path("/my/definitions:/MEMFS/definitions")`.

`set_definitions_path` replaces the whole list of folders. Without
`/MEMFS/definitions` at the end, the built-in definitions are no longer found.

## Usage

```rust,no_run
use eccodes::GribFile;

fn main() -> eccodes::Result<()> {
    let file = GribFile::open("data.grib2")?;
    println!("{} messages", file.count()?);

    for message in &file {
        let message = message?;
        let name: String = message.get("shortName")?;
        let values = message.values()?;
        println!("{name}: {} points", values.len());
    }
    Ok(())
}
```

## Cargo build features

- `vendored` (default) - Build the ecCodes C library from source (forwards
  `eccodes-sys/vendored`). Forces `threads` on: the `Send` impl on messages
  relies on `libeccodes` locking its global context internally. `memfs` is
  always on too.
- `system` - Link against a system-installed ecCodes (forwards
  `eccodes-sys/system`). `threads` is a no-op here — it is on you to link a
  library built with it.
- `aec` (default) - CCSDS packing via libaec (forwards `eccodes-sys/aec`),
  the packing of operational ECMWF GRIB2. Vendored builds compile libaec
  from source; for `system` builds it is a no-op, like `threads`.
- `jpg` (default) - JPEG 2000 packing (forwards `eccodes-sys/jpg`). Vendored
  builds download OpenJPEG and compile it from source. To leave it out, use
  `default-features = false` and name the features that you want, for example
  `vendored` and `aec`. For `system` builds it is a no-op. With an
  `eccodes-sys` that does not build OpenJPEG (up to 2.51.0), the build stops.
- `raw` - Expose the C `codes_handle` pointer behind a `Message`
  (`Message::as_raw`) and re-export `eccodes-sys` as `sys`, to hand a message
  to another library built on the ecCodes C API. Off by default: everything
  done through the raw pointer bypasses the guarantees of the safe API.

See the [`eccodes-sys` README](https://crates.io/crates/eccodes-sys) for the
full set of underlying C build features and environment variables.

## Copyright and License

Copyright 1996- European Centre for Medium-Range Weather Forecasts (ECMWF).

This software is licensed under the terms of the [Apache License, Version 2.0](LICENSE) which can also be obtained at http://www.apache.org/licenses/LICENSE-2.0.

In applying this licence, ECMWF does not waive the privileges and immunities granted to it by virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
