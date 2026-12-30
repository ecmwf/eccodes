# eccodes-sys

Raw FFI bindings to ECMWF's [ecCodes](https://github.com/ecmwf/eccodes) C
library.

The bindings are generated with [bindgen](https://rust-lang.github.io/rust-bindgen/)
against a curated allowlist of the `codes_*` API. For a safe API, use the
higher-level [`eccodes`](https://crates.io/crates/eccodes) crate.

## Installation

```sh
cargo add eccodes-sys
```

The crate version tracks the ecCodes release it builds.

## Installing a program

The build script of a program that uses this crate must call
`bindman_utils::install_runtime_libs()`, so that an installed program finds the
libraries of a `vendored` build. This crate does not check at run time which
library is loaded; the [`eccodes`](https://crates.io/crates/eccodes) crate does.

## Cargo build features

These flags control what the underlying ecCodes C library is compiled with.
Defaults mirror the ecCodes CMake defaults, except that `netcdf` is off (it
needs an external library) and that `vendored` switches `memfs` on.

### Build strategy (mutually exclusive)

- `vendored` (default) - Clone and build ecCodes, ecbuild, (with `aec`)
  libaec and (with `jpg`) OpenJPEG from source. The ecCodes tag cloned is the
  crate version; inside a checkout of the ecCodes repository the in-tree sources
  are built instead, so changes of a branch take effect without a new tag. It
  needs CMake, C and C++ compilers and Python 3. It always switches `memfs` on.
- `system` - Link against a system-installed ecCodes, located via CMake
  `find_package(eccodes)` (2.40.0 or newer). Honours `eccodes_DIR` and
  `CMAKE_PREFIX_PATH`. On Debian and Ubuntu the package is
  `libeccodes-dev`, new enough from Debian 13 and Ubuntu 26.04 on. The binding
  `codes_handle_new_from_stream` is there only with ecCodes 2.46.0 or newer.

ecCodes needs eckit only with the feature `eckit-geo`. Without that feature,
eckit is not built or searched for. With it, eckit comes from
[`eckit-sys`](https://crates.io/crates/eckit-sys), which follows the same
strategy.

### Format support (on by default)

- `product-grib` - GRIB encoding and decoding.
- `product-bufr` - BUFR encoding and decoding.

### Geospatial

- `geography` (default) - Geoiterator and nearest-neighbour support.
- `eckit-geo` - Use the `eckit::geo` Geoiterator backend (implies
  `geography`, and eckit's `eckit-geo`, `eckit-codec`, `eckit-spec`). This is
  the only feature that needs eckit.

### Compression codecs

- `jpg` (default) - JPEG 2000 packing. `vendored` builds download
  [OpenJPEG](https://github.com/uclouvain/openjpeg) 2.5.4 and build it from
  source. They do not use an OpenJPEG or a JasPer of the machine. A `system`
  build has what the installed ecCodes has.
- `aec` (default) - Adaptive Entropy Coding, the CCSDS packing of operational
  ECMWF GRIB2; builds libaec from source.
- `png` - PNG packing.

### Optional

- `netcdf` - NetCDF support; requires a system NetCDF.
- `memfs` - Build `definitions/` and `samples/` into the library. Always on in
  `vendored` builds; no effect on `system` builds.

### Threading (mutually exclusive, off by default)

- `eccodes-threads` - POSIX-threads locking inside `libeccodes`.
- `eccodes-omp-threads` - OpenMP locking inside `libeccodes`.

## Environment variables

- `eccodes_DIR` - Install prefix of an ecCodes build, used by `system` mode.
  CMake reads the variable in this spelling only; `ECCODES_DIR` is ignored.
- `CMAKE_PREFIX_PATH` - Additional CMake search paths.
- `DOCS_RS` - When set, the native build is skipped and the bindings are
  generated from the headers under `docs-headers/` (for docs.rs).

## Definitions and samples

A `vendored` build contains the `definitions/` and `samples/` of ecCodes, in
the library `libeccodes_memfs`. An installed program does not need the build
folder for them. They add about 40 MB to the installed size. The definitions
also stay in the build folder, for packages that build on ecCodes.

A `system` build uses what the installed ecCodes provides.

To use your own definitions, set `ECCODES_EXTRA_DEFINITION_PATH` to their
folder. ecCodes looks there first, so the folder only needs the files that you
changed. See the [`eccodes` README](https://crates.io/crates/eccodes) for how
to do this in code.

## Licences of other libraries

A `vendored` build also makes libaec (feature `aec`) and OpenJPEG (feature `jpg`).
If you give these libraries to others with your program, their licences (BSD,
2 clauses) ask that you also give their texts. A program that uses the crate
`eccodes` holds them already. With a program that uses only `eccodes-sys`, give the
two files of the folder `licenses` of the crate `eccodes`.

## Copyright and License

Copyright 1996- European Centre for Medium-Range Weather Forecasts (ECMWF).

This software is licensed under the terms of the [Apache License, Version 2.0](LICENSE) which can also be obtained at http://www.apache.org/licenses/LICENSE-2.0.

In applying this licence, ECMWF does not waive the privileges and immunities granted to it by virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
