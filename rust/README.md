# ecCodes Rust bindings

Rust bindings for ECMWF's [ecCodes](https://github.com/ecmwf/eccodes) C
library.

## Overview

ecCodes decodes and encodes the WMO formats ECMWF distributes its data in —
GRIB editions 1 and 2, BUFR editions 3 and 4. These crates make it usable
from Rust: the C library is built from source (or located on the system) at
build time, and its messages, keys, grids and indexes are exposed through a
safe API.

## Installation

Add the safe wrapper to your project:

```sh
cargo add eccodes
```

A program that you install needs one line in its `build.rs`: see
[Installing a program](crates/eccodes/README.md#installing-a-program).

Building from source requires CMake, C and C++ compilers and Python 3. It
downloads ecbuild, libaec (CCSDS packing, feature `aec`), OpenJPEG (JPEG 2000
packing, feature `jpg`) and, outside a checkout of the repository, ecCodes. The
result contains the definitions and samples of ecCodes, which add about 40 MB
to the installed size. To link against an existing ecCodes installation
instead of building from source, use the `system` feature:

```sh
cargo add eccodes --no-default-features --features system
```

It needs ecCodes 2.40.0 or newer. On Debian and Ubuntu the package is
`libeccodes-dev`, new enough from Debian 13 and Ubuntu 26.04 on.

## Crates

- **eccodes**: the safe API. Message files, typed key access, grids,
  nearest-point search, indexes, and ecCodes return codes surfaced as typed
  Rust errors.
- **eccodes-sys**: the low-level FFI layer, generated with bindgen. Builds
  the ecCodes C library from source (`vendored`, default) or links against a
  system installation (`system`). Its Cargo features control which parts of
  the C library are compiled.

Both are versioned to track the ecCodes release they build. The eckit C++
library is needed only with the feature `eckit-geo` of `eccodes-sys`, which
takes it from [`eckit-sys`](https://crates.io/crates/eckit-sys).

## Development

The workspace also holds `examples/eccodes-example`, which is not published:
it exercises the `cargo install` flow. Its script `check-install.sh` checks
that the installed program works after its build folder is gone,
`check-system.sh` that it works with an installed ecCodes and without eckit, and
`check-wrong-library.sh` that a program which loads an unsuitable library says
so.

Inside a checkout of this repository, a `vendored` build compiles the C
sources in the tree rather than cloning the release tag, so changes to `src/`,
`definitions/` and `samples/` take effect without a network round-trip.

## Copyright and License

Copyright 1996- European Centre for Medium-Range Weather Forecasts (ECMWF).

This software is licensed under the terms of the [Apache License, Version 2.0](LICENSE) which can also be obtained at http://www.apache.org/licenses/LICENSE-2.0.

In applying this licence, ECMWF does not waive the privileges and immunities granted to it by virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
