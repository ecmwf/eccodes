<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# spectral_complex

spectral_complex is a C++17 library for GRIB spectral complex packing [[1]](#references) of
spherical harmonics coefficients. The coefficients of the sub-truncation JS are stored unpacked.
All others are multiplied by `(n(n+1))^P`, where P is the laplacian operator, and packed with
[simple packing](../simple_packing): `Y * 10^D = R + X * 2^E`.

> [!NOTE]
> Version 0.0.1 (`sc::version()`, [`spectral_complex/version.h`](include/spectral_complex/version.h)).
> The interface may still change before version 1.0.0.

[Features](#features) ·
[Usage](#usage) ·
[Build and test](#build-and-test) ·
[Floating-point options](#floating-point-compiler-options) ·
[Performance](#performance) ·
[In ecCodes](#in-eccodes) ·
[Known limits](#known-limits)

## Features

- Packing and unpacking with the same result as legacy ecCodes: the packed data are byte-identical
  and the decoded values bit-identical, including the GRIBEX sh bug, the underflow of the binary
  scale factor (all codes 0), JS = J (everything unpacked) and the zero imaginary part of m = 0.
- Two laplacian operators ([docs/laplacian_operator.md](docs/laplacian_operator.md) explains both,
  with examples):
  - `sc::laplacianOperator`: the fit of legacy ecCodes.
  - `sc::optimalLaplacianOperator`: the operator with the smallest expected error (ECC-2393). It is
    in its own header; the rest of the library does not depend on it.
- Triangular truncations (J = K = M). Coefficients in ecCodes order: m = 0..J, n = m..J, a real and
  an imaginary part each, `(J + 1) * (J + 2)` values.
- Unpacked coefficients as IEEE32, IEEE64 or IBM32 floats; packed ones with 1 to 63 bits per value
  and an IEEE (GRIB2) or IBM (GRIB1) reference value.
- Two ways to choose the scaling, as in ecCodes: `sc::Method::bits(n, D)` (bits per value and
  decimal scale factor given, `optimizeScaleFactor=0`) and `sc::Method::bestPrecision(n)`
  (`optimizeScaleFactor=1`).
- Coefficients as `double` or `float`, for packing and unpacking. Floats are converted to double
  exactly: the operator, the parameters and the packed data are those of the converted values, and
  unpacked floats are the unpacked doubles converted (as `codes_get_float_array`).
- Errors are exceptions (`std::invalid_argument`, `std::range_error`, `std::length_error`), also
  where legacy ecCodes fails an assertion or codes garbage: NaN, values or operators that cannot be
  coded, a decimal scale factor out of range.

## Usage

The legacy algorithm, [`spectral_complex/spectral_complex.h`](include/spectral_complex/spectral_complex.h):

```cpp
#include "spectral_complex/spectral_complex.h"

const sc::Layout layout{ 1279, 20 };                  // T1279, sub-truncation 20
std::vector<double> values(sc::valueCount(layout));   // the coefficients, in ecCodes order
const sc::Method method = sc::Method::bits(16);

double P = sc::laplacianOperator(values, layout);     // the fit of legacy ecCodes
sc::Parameters p = sc::parameters(values, layout, P, method);
std::vector<uint8_t> packed = sc::pack(values, p);
std::vector<double> back = sc::unpack<double>(packed, p);
```

With the optimal operator, [`spectral_complex/optimal_operator.h`](include/spectral_complex/optimal_operator.h):

```cpp
#include "spectral_complex/optimal_operator.h"

sc::CodedOperator op = sc::optimalLaplacianOperator(values, layout, method, sc::OperatorCoding::GRIB2);
sc::Parameters p = sc::parameters(values, layout, op.value, method);
// Store op.units in the message (GRIB1: thousandths, GRIB2: millionths)
```

- `values` can also be a `std::vector<float>` or a `const float*`, in every function.
- The packed data contain no parameters. To unpack a message, fill in `sc::Parameters` from its
  keys: the layout, the laplacian operator, the scaling (`referenceValue`, `binaryScaleFactor`,
  `decimalScaleFactor`, `bitsPerValue`), the format of the unpacked coefficients and the GRIBEX bug.
- A message stores the operator rounded (GRIB1 in thousandths, GRIB2 in millionths). Pass the stored
  value to `sc::parameters`, so that packing and unpacking use the same one.
- A packed coefficient of degree n is restored to within one step `2^E * 10^-D / (n(n+1))^P`, an
  unpacked one to the precision of its format.
- For GRIB edition 1 use IBM floats: `sc::Method::bits(16).referenceFormat(sc::ReferenceFormat::IBM32)`
  and `sc::UnpackedFormat::IBM32` as the format argument of `sc::parameters`.
- Everything in `spectral_complex/detail` (namespace `sc::detail`) is internal.

## Build and test

```sh
cmake -S projects/spectral_complex -B build -G Ninja
cmake --build build
ctest --test-dir build
```

- **Dependency:** [simple_packing](../simple_packing), either installed
  (`find_package(simple_packing)`) or from `projects/simple_packing` next to this project, which is
  then built with it.
- **CMake targets:** `spectral_complex::spectral_complex` and `spectral_complex::headers`.
- **Options:** `SPECTRAL_COMPLEX_BUILD_TESTS`, `SPECTRAL_COMPLEX_BUILD_BENCHMARKS`,
  `SPECTRAL_COMPLEX_BUILD_FUZZERS` (Clang), `SPECTRAL_COMPLEX_INSTALL`,
  `SPECTRAL_COMPLEX_NATIVE_ARCH` (`-march=native`, default off: the binaries would run only on CPUs
  like the build machine) and the floating-point options below.
- **Tests:**
  - Against a frozen copy of the legacy ecCodes code
    ([`tests/legacy_reference.h`](tests/legacy_reference.h)): the fitted
    operator, the float codes, packing and unpacking over many truncations, bits per value, formats
    and spectra.
  - The optimal operator against brute force: for small fields, no operator that GRIB1 can store
    (all 65533 are tried) has a smaller expected error.
  - Regression tests for the corner cases (ECC-2393, ECC-2381, GRIB-172, JS = J, underflow, GRIBEX
    bug) and for the bugs found by the attack tests.
- **Fuzzers** (`-DSPECTRAL_COMPLEX_BUILD_FUZZERS=ON`, Clang, tests off): `fuzz_spectral_unpack`
  (fuzzed parameters and data must not crash) and `fuzz_spectral_pack` (the result must equal the
  frozen legacy copy).
- **Platforms:** packing and unpacking were tested on Linux (GCC, Clang, Intel icx; x86-64, AArch64
  and big-endian s390x) and on Windows (MinGW-w64 GCC, under wine). The optimal operator has so far
  only been tested on Linux x86-64 with GCC and Clang.

## Floating-point compiler options

The library must round exactly like legacy ecCodes, on every compiler and CPU. It is therefore
compiled with these options (the same as simple_packing):

| Option | CMake variable | Why |
|:---|:---|:---|
| `-ffp-contract=off` | `SPECTRAL_COMPLEX_FP_CONTRACT_OFF` | No fused multiply-add, which rounds differently |
| `-fno-fast-math` | `SPECTRAL_COMPLEX_NO_FAST_MATH` | Keeps the checks for NaN and infinity (icx uses fast math by default) |
| `-fno-trapping-math` | `SPECTRAL_COMPLEX_NO_TRAPPING_MATH` | Speed |

- Each variable is `ON` (default), `AUTO` (only for the compilers that need it) or `OFF`. Code that
  includes the headers gets the first two options through the CMake targets.
- Configure checks the arithmetic of the build flags and warns if it is not exact IEEE arithmetic
  (`-ffast-math`, `-ffp-model=fast`, `-fno-honor-nans`, `-freciprocal-math`, `-fassociative-math`).
- x87 arithmetic (`-mfpmath=387`) is not supported: extended precision can change a packed value by
  one code. Configure warns.
- NaN and infinite coefficients are detected from their bit pattern, so they are rejected even if
  the including code is compiled with `-ffast-math`.
- The rounding mode must be the default (to nearest).

## Performance

The numbers give an overview; they are not exact.

**Through the ecCodes API**, the legacy code against the library. Both write byte-identical
messages.

| Call | Legacy MiB/s | Library MiB/s | Speed-up |
|:---|---:|---:|---:|
| `codes_get_double_array` | 1,743 | 8,553 | 4.9× |
| `codes_get_float_array` | 735 | 2,436 | 3.3× |
| `codes_set_double_array` | 240 | 2,451 | 10.2× |
| `codes_set_float_array` | 117 | 1,312 | 11.2× |

The legacy code packs the coefficients bit by bit; the library uses the loops of simple_packing.
Floats go to the library as they are: ecCodes does not convert them to doubles first.

<details>
<summary>How it was measured</summary>

- AMD Ryzen Threadripper PRO 5995WX, one thread, GCC 16.2.1; ecCodes as a RelWithDebInfo build.
- Legacy code: `ECCODES_USE_SC=0`. Library: `ECCODES_USE_SC=1`.
- 16 synthetic fields T213 to T2047, GRIB1 and GRIB2, 12 and 16 bits per value, sub-truncation 20,
  27 million values in total. Each call runs over all messages three times; the fastest run counts.
- MiB/s counts the array passed to ecCodes: 8 bytes per double, 4 per float.
- Program: [`tests/benchmarks/packing_api.py`](../../tests/benchmarks/packing_api.py) of ecCodes
  (`--program <build>/tests/packing_api --spectral <file>`).

</details>

**The optimal operator** costs more than the fit, about as much as packing the field. One T1279
field with 16 bits per value (1.6 million values):

| Step | Time |
|:---|---:|
| `sc::laplacianOperator` (fit) | 0.2 ms |
| `sc::optimalLaplacianOperator`, GRIB1 / GRIB2 | 2.2 ms / 3.6 ms |
| `sc::parameters` + `sc::pack` | 3.0 ms |
| `codes_set_double_array` with the legacy code | 10.1 ms |
| `codes_set_double_array` with the library (`ECCODES_USE_SC=1`) | 3.7 ms |
| `codes_set_double_array` with the optimal operator (`ECCODES_SC_OPERATOR=optimal`) | 6.4 ms |

(16 bits is the fastest case of the legacy code; bit widths that are not whole bytes are slower.)

The library alone: [`benchmarks/sc_bench`](benchmarks/sc_bench.cc)
(`-DSPECTRAL_COMPLEX_BUILD_BENCHMARKS=ON`), results in
[benchmarks/sc_results.md](benchmarks/sc_results.md).

## In ecCodes

ecCodes contains both the legacy code and this library
([`accessor/DataComplexPackingNew.cc`](../../src/eccodes/accessor/DataComplexPackingNew.cc)). Two
environment variables select what is used; they are read once per process.

| Environment | Packing and unpacking | Laplacian operator | Messages |
|:---|:---|:---|:---|
| none (default) | legacy code | fit | |
| `ECCODES_USE_SC=1` | library | fit | byte-identical to the default |
| `ECCODES_SC_OPERATOR=optimal` | library | optimal | same format, another operator |

- `ECCODES_SC_OPERATOR=legacy`, unset or empty means the fit. Any other value makes encoding fail
  with `GRIB_INVALID_ARGUMENT`; decoding is not affected.
- The optimal operator is only used where ecCodes computes the operator. An operator that the
  message keeps (GRIBEX mode) and the fixed operator of ECC-2366 are not changed.
- Where the legacy code fails an assertion or reads past the message, the library returns an error
  (`GRIB_OUT_OF_RANGE` for values that cannot be coded and for NaN). If the keys describe more data
  than the message contains, the missing bytes are decoded as zeros.
- ctests: [`eccodes_t_grib_spectral_complex_legacy`](../../tests/grib_spectral_complex_legacy.sh)
  (byte-identical messages),
  [`eccodes_t_grib_spectral_complex_optimal`](../../tests/grib_spectral_complex_optimal.sh),
  [`eccodes_t_grib_ecc-2393`](../../tests/grib_ecc-2393.cc).

> [!IMPORTANT]
> When decoded values are packed again unchanged, keep the operator of the message (key
> `computeLaplacianOperator=0`, or GRIBEX mode): with the same bits per value they are then
> reproduced exactly or nearly so. Any recomputed operator, fitted or optimal, adds a new rounding
> error.

## Known limits

- With `sc::Method::bestPrecision` and subnormal coefficients (below 2.2e-308), `sc::parameters` can
  return a scaling with which `sc::pack` throws `std::runtime_error`. Legacy ecCodes has the same
  mismatch and codes garbage.
- A message with an extreme operator (for example -1074) decodes to infinite values, as with legacy
  ecCodes. `sc::parameters` rejects such an operator when packing.
- The limits of the optimal operator are listed in
  [docs/laplacian_operator.md](docs/laplacian_operator.md#limits-of-the-optimal-operator).

## References

1. WMO. *Manual on Codes, Volume I.2: International Codes, Part B – Binary Codes* (WMO-No. 306).
   Geneva: World Meteorological Organization. GRIB edition 2: data representation template 5.51
   (spherical harmonics, complex packing); GRIB edition 1: binary data section, complex packing of
   spherical harmonics.
