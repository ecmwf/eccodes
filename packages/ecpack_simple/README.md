<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# ecpack_simple

ecpack_simple is a C++17 library for GRIB simple packing [1]. It chooses the packing parameters
and packs floating-point values Y into integers X of `bitsPerValue` bits:
`Y * 10^D = R + X * 2^E`, with the reference value R, the binary scale factor E and the decimal
scale factor D.

Version 0.0.1 (`ecpack::simple::version()`, `ECPACK_SIMPLE_VERSION` in `ecpack/simple/version.h`). Before
version 1.0.0 the interface may still change.

## Features

- One header, `ecpack/simple.h`, with `ecpack::simple::scaling`, `ecpack::simple::pack`, `ecpack::simple::unpack` and
  `ecpack::simple::Scaling` (reference value, binary and decimal scale factor, bits per value).
- Packing with 1 to 63 bits per value, unpacking with 1 to 64, for `float` and `double`.
- Four ways to choose the scaling, as in ecCodes:
  - `ecpack::simple::Method::bits(n)`: the bits per value are given (`optimizeScaleFactor=0`).
  - `ecpack::simple::Method::bestPrecision(n)`: the best use of n bits (`optimizeScaleFactor=1`).
  - `ecpack::simple::Method::decimals(d)`: the decimal precision is given; the bits follow.
  - `ecpack::simple::Method::bitsAndDecimals(n, d)`: both are given (CCSDS packing).
- Reference values as IEEE (GRIB2) or IBM (GRIB1) 32-bit floats.
- The packed data are byte-identical to legacy ecCodes.
- Errors are exceptions: `std::invalid_argument`, `std::runtime_error`, `std::length_error`.

## Usage

```cpp
#include "ecpack/simple.h"

std::vector<double> values{ 273.15, 280.4, 291.07, 265.9 };
ecpack::simple::Scaling scaling = ecpack::simple::scaling(values, ecpack::simple::Method::bits(16));
std::vector<uint8_t> packed = ecpack::simple::pack(values, scaling);
std::vector<double> back = ecpack::simple::unpack<double>(packed, values.size(), scaling);
```

The packed data contain no parameters. To unpack, you need the scaling and the number of values.
Each value is restored to within one step `2^E * 10^-D`. Floats give the same data as their values
converted to double.

- A constant field has `bitsPerValue == 0` and no packed data.
- An empty `ecpack::simple::Scaling{}` (`bitsPerValue == -1`) is an error.

With your own buffers, and the range computed only once:

```cpp
ecpack::simple::Range<double> r = ecpack::simple::range(values.data(), values.size());
if (std::isnan(r.min)) { /* a value is NaN or infinite: it cannot be packed */ }
ecpack::simple::Scaling scaling = ecpack::simple::scaling(r.min, r.max, ecpack::simple::Method::bestPrecision(24));
std::vector<uint8_t> buffer(ecpack::simple::packedSize(values.size(), scaling));
ecpack::simple::pack(values.data(), values.size(), scaling, buffer.data(), buffer.size());
ecpack::simple::unpack(buffer.data(), buffer.size(), scaling, back.data(), back.size());
```

For GRIB edition 1, use an IBM reference value and the GRIBEX rules:
`ecpack::simple::Method::bits(16).referenceFormat(ecpack::simple::ReferenceFormat::IBM32).gribex()`. The setters return a
modified copy.

Everything in `ecpack/simple/detail` (namespace `ecpack::simple::detail`) is internal.

## Build and test

```sh
cmake -S packages/ecpack_simple -B build -G Ninja
cmake --build build
cd build && ctest
```

Tested on Linux (GCC, Clang and Intel icx; x86-64, AArch64 and s390x) and on Windows with MinGW-w64
GCC (tests run under wine). The code also supports MSVC, but MSVC has not been tested yet. All
integers have fixed widths (`int32_t`, `uint32_t`, `int64_t`, ...), so they are the same on every
platform.

CMake targets: `ecpack::simple` and `ecpack::simple_headers`. Options:
`ECPACK_SIMPLE_BUILD_TESTS`, `ECPACK_SIMPLE_BUILD_FUZZERS` (Clang), `ECPACK_SIMPLE_INSTALL`,
`ECPACK_SIMPLE_NATIVE_ARCH` (`-march=native`, default off: the binaries would run only on CPUs like the
build machine), and the floating-point options below.

`-DECPACK_SIMPLE_BUILD_BENCHMARKS=ON` builds `benchmarks/ecpack_simple_bench`, an overview of the speed of
packing and unpacking (doubles, floats, several threads). It uses synthetic fields, or your own
values (see `ecpack_simple_bench.cc`). `benchmarks/utils_bench` measures the functions that choose the scaling
(nanoseconds per call; results in `benchmarks/utils_results.md`).

## Floating-point compiler options

ecpack_simple must round floating-point values in exactly the same way on every compiler and CPU,
and as legacy ecCodes. It must also detect NaN and infinite values. Some compiler options break
this. ecpack_simple therefore compiles with three options:

| Option | CMake variable | Why |
|---|---|---|
| `-ffp-contract=off` | `ECPACK_SIMPLE_FP_CONTRACT_OFF` | Correct results: no fused multiply-add, which rounds differently |
| `-fno-fast-math` | `ECPACK_SIMPLE_NO_FAST_MATH` | Correct results: keeps the checks for NaN and infinity (icx/icpx use fast math by default) |
| `-fno-trapping-math` | `ECPACK_SIMPLE_NO_TRAPPING_MATH` | Speed: lets GCC vectorise the range checks |

Each variable can be:

- `ON` (default): use the option with every compiler that accepts it. Where the option is not
  needed, it changes nothing and costs nothing.
- `AUTO`: use the option only with the compilers that need it.
- `OFF`: never use it.

Your own code that includes the headers gets `-ffp-contract=off` and `-fno-fast-math` through the
CMake targets, also when you compile with `-ffast-math`. If a test fails because an option is
missing, it says which one.

## Performance

Legacy simple packing in ecCodes against ecpack_simple, through the ecCodes API. The numbers give
an overview; they are not exact.

- Hardware: AMD EPYC 7H12 (Zen 2, AVX2), one thread pinned to one core.
- Compiler: Intel icx 2025.3.2 (module `intel/2025.3.1`). ecCodes is a Release build with
  `-O3 -march=native -fp-model=precise` (`ECPACK_SIMPLE_NATIVE_ARCH=ON`).
- Data: 187 GRIB2 messages without missing values, 194 million values in total: ECMWF open data
  (IFS, 0.25°, forecast of 11 December 2026, 00 UTC, step 24 h), repacked with `grid_simple`. They
  have 7 to 16 bits per value (most have 9 to 12).
- Method: all messages in one file, held in memory. Each call runs over all messages three times;
  the fastest run counts. The best of three program runs.
- Program: `tests/benchmarks/packing_api.cc` of ecCodes. `tests/benchmarks/packing_api.py
  --program <build>/tests/packing_api --ccsds <file> --simple <file>` prints these tables.
- MiB/s counts the array passed to ecCodes: 8 bytes per double, 4 per float.
- Legacy: `ECCODES_USE_ECPACK_SIMPLE=0`. New: `ECCODES_USE_ECPACK_SIMPLE=1`.

| Call | Legacy MiB/s | Legacy Mvalues/s | New MiB/s | New Mvalues/s | Speed-up |
|---|---|---|---|---|---|
| `codes_get_double_array` | 2,683 | 352 | 15,688 | 2,056 | 5.8× |
| `codes_get_float_array` | 1,286 | 337 | 7,288 | 1,910 | 5.7× |
| `codes_set_double_array` | 254 | 33 | 4,867 | 638 | 19.2× |
| `codes_set_float_array` | 126 | 33 | 2,835 | 743 | 22.5× |

Legacy and new write byte-identical messages. Legacy encodes 8, 16 and 24 bits per value byte by
byte, but all other widths bit by bit, which is about ten times slower. Most of these fields have 9
to 12 bits.

## In ecCodes

- `ECCODES_USE_ECPACK_SIMPLE=1` selects ecpack_simple for GRIB simple packing.
- CCSDS packing with `ECCODES_USE_ECPACK_CCSDS=1` uses its methods to choose the scaling.
- `codes_set_float_array` packs floats directly (GRIB2 simple packing), with the same result as
  `codes_set_double_array`.

## References

1. WMO. *Manual on Codes, Volume I.2: International Codes, Part B – Binary Codes* (WMO-No. 306).
   Geneva: World Meteorological Organization. GRIB edition 2: data representation template 5.0
   (simple packing); GRIB edition 1: binary data section.
