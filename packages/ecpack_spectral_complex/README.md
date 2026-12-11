<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# ecpack_spectral_complex

ecpack_spectral_complex is a C++17 library for GRIB spectral complex packing [[1]](#references) of
spherical harmonics coefficients. The coefficients of the sub-truncation JS are stored unpacked.
All others are multiplied by `(n(n+1))^P`, where P is the laplacian operator, and packed with
[simple packing](../ecpack_simple): `Y * 10^D = R + X * 2^E`.

> [!NOTE]
> Version 0.0.1 (`ecpack::spectral_complex::version()`, [`ecpack/spectral_complex/version.h`](include/ecpack/spectral_complex/version.h)).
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
  - `ecpack::spectral_complex::laplacianOperator`: the fit of legacy ecCodes.
  - `ecpack::spectral_complex::optimalLaplacianOperator`: the operator with the smallest expected error (ECC-2393). It is
    in its own header; the rest of the library does not depend on it.
- Triangular truncations (J = K = M). Coefficients in ecCodes order: m = 0..J, n = m..J, a real and
  an imaginary part each, `(J + 1) * (J + 2)` values.
- Unpacked coefficients as IEEE32, IEEE64 or IBM32 floats; packed ones with 1 to 63 bits per value
  and an IEEE (GRIB2) or IBM (GRIB1) reference value.
- Two ways to choose the scaling, as in ecCodes: `ecpack::spectral_complex::Method::bits(n, D)` (bits per value and
  decimal scale factor given, `optimizeScaleFactor=0`) and `ecpack::spectral_complex::Method::bestPrecision(n)`
  (`optimizeScaleFactor=1`).
- Coefficients as `double` or `float`, for packing and unpacking. Floats are converted to double
  exactly: the operator, the parameters and the packed data are those of the converted values, and
  unpacked floats are the unpacked doubles converted (as `codes_get_float_array`).
- Errors are exceptions (`std::invalid_argument`, `std::range_error`, `std::length_error`), also
  where legacy ecCodes fails an assertion or codes garbage: NaN, values or operators that cannot be
  coded, a decimal scale factor out of range.

## Usage

The legacy algorithm, [`ecpack/spectral_complex.h`](include/ecpack/spectral_complex.h):

```cpp
#include "ecpack/spectral_complex.h"

const ecpack::spectral_complex::Layout layout{ 1279, 20 };                  // T1279, sub-truncation 20
std::vector<double> values(ecpack::spectral_complex::valueCount(layout));   // the coefficients, in ecCodes order
const ecpack::spectral_complex::Method method = ecpack::spectral_complex::Method::bits(16);

double P = ecpack::spectral_complex::laplacianOperator(values, layout);     // the fit of legacy ecCodes
ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(values, layout, P, method);
std::vector<uint8_t> packed = ecpack::spectral_complex::pack(values, p);
std::vector<double> back = ecpack::spectral_complex::unpack<double>(packed, p);
```

With the optimal operator, [`ecpack/spectral_complex/optimal_operator.h`](include/ecpack/spectral_complex/optimal_operator.h):

```cpp
#include "ecpack/spectral_complex/optimal_operator.h"

ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(values, layout, method, ecpack::spectral_complex::OperatorCoding::GRIB2);
ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(values, layout, op.value, method);
// Store op.units in the message (GRIB1: thousandths, GRIB2: millionths)
```

- `values` can also be a `std::vector<float>` or a `const float*`, in every function.
- The packed data contain no parameters. To unpack a message, fill in `ecpack::spectral_complex::Parameters` from its
  keys: the layout, the laplacian operator, the scaling (`referenceValue`, `binaryScaleFactor`,
  `decimalScaleFactor`, `bitsPerValue`), the format of the unpacked coefficients and the GRIBEX bug.
- A message stores the operator rounded (GRIB1 in thousandths, GRIB2 in millionths). Pass the stored
  value to `ecpack::spectral_complex::parameters`, so that packing and unpacking use the same one.
- A packed coefficient of degree n is restored to within one step `2^E * 10^-D / (n(n+1))^P`, an
  unpacked one to the precision of its format.
- For GRIB edition 1 use IBM floats: `ecpack::spectral_complex::Method::bits(16).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IBM32)`
  and `ecpack::spectral_complex::UnpackedFormat::IBM32` as the format argument of `ecpack::spectral_complex::parameters`.
- Everything in `ecpack/spectral_complex/detail` (namespace `ecpack::spectral_complex::detail`) is internal.

## Build and test

```sh
cmake -S packages/ecpack_spectral_complex -B build -G Ninja
cmake --build build
cd build && ctest
```

- **Dependency:** [ecpack_simple](../ecpack_simple), either installed
  (`find_package(ecpack_simple)`) or from `packages/ecpack_simple` next to this project, which is
  then built with it.
- **CMake targets:** `ecpack::spectral_complex` and `ecpack::spectral_complex_headers`.
- **Options:** `ECPACK_SPECTRAL_COMPLEX_BUILD_TESTS`, `ECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS`,
  `ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS` (Clang), `ECPACK_SPECTRAL_COMPLEX_INSTALL`,
  `ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH` (`-march=native`, default off: the binaries would run only on CPUs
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
- **Fuzzers** (`-DECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS=ON`, Clang, tests off): `fuzz_spectral_unpack`
  (fuzzed parameters and data must not crash) and `fuzz_spectral_pack` (the result must equal the
  frozen legacy copy).
- **Platforms:** packing and unpacking were tested on Linux (GCC, Clang, Intel icx; x86-64, AArch64
  and big-endian s390x) and on Windows (MinGW-w64 GCC, under wine). The optimal operator has so far
  only been tested on Linux x86-64 with GCC and Clang.

## Floating-point compiler options

The library must round exactly like legacy ecCodes, on every compiler and CPU. It is therefore
compiled with these options (the same as ecpack_simple):

| Option | CMake variable | Why |
|:---|:---|:---|
| `-ffp-contract=off` | `ECPACK_SPECTRAL_COMPLEX_FP_CONTRACT_OFF` | No fused multiply-add, which rounds differently |
| `-fno-fast-math` | `ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH` | Keeps the checks for NaN and infinity (icx uses fast math by default) |
| `-fno-trapping-math` | `ECPACK_SPECTRAL_COMPLEX_NO_TRAPPING_MATH` | Speed |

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
| `codes_get_double_array` | 972 | 5,959 | 6.1× |
| `codes_get_float_array` | 375 | 1,130 | 3.0× |
| `codes_set_double_array` | 293 | 1,451 | 5.0× |
| `codes_set_float_array` | 135 | 754 | 5.6× |

The legacy code packs the coefficients bit by bit; the library uses the loops of ecpack_simple.
Floats go to the library as they are: ecCodes does not convert them to doubles first.

<details>
<summary>How it was measured</summary>

- AMD EPYC 7H12 (Zen 2, AVX2), one thread pinned to one core, Intel icx 2025.3.2 (module
  `intel/2025.3.1`); ecCodes as a Release build with `-O3 -march=native -fp-model=precise`
  (`ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH=ON`).
- Legacy code: `ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=0`. Library: `ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1`.
- 16 synthetic fields T213, T639, T1279 and T2047, GRIB1 and GRIB2, 12 and 16 bits per value,
  sub-truncation 20, 25 million values in total. Each call runs over all messages three times; the
  fastest run counts. The best of three program runs.
- MiB/s counts the array passed to ecCodes: 8 bytes per double, 4 per float.
- Program: [`tests/benchmarks/packing_api.py`](../../tests/benchmarks/packing_api.py) of ecCodes
  (`--program <build>/tests/packing_api --spectral <file>`).

</details>

**The optimal operator** costs more than the fit, more than packing the field. One T1279 field with
16 bits per value (1.6 million values): the library calls with the field of
`ecpack_spectral_complex_bench`, `codes_set_double_array` with the T1279 GRIB2 message of the 16 fields
above:

| Step | Time |
|:---|---:|
| `ecpack::spectral_complex::laplacianOperator` (fit) | 0.5 ms |
| `ecpack::spectral_complex::optimalLaplacianOperator`, GRIB1 / GRIB2 | 3.2 ms / 5.8 ms |
| `ecpack::spectral_complex::parameters` + `ecpack::spectral_complex::pack` | 4.3 ms |
| `codes_set_double_array` with the legacy code | 18.7 ms |
| `codes_set_double_array` with the library (`ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1`) | 9.8 ms |
| `codes_set_double_array` with the optimal operator (`ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal`) | 13.2 ms |

(16 bits is the fastest case of the legacy code; bit widths that are not whole bytes are slower.)

The library alone: [`benchmarks/ecpack_spectral_complex_bench`](benchmarks/ecpack_spectral_complex_bench.cc)
(`-DECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS=ON`), results in
[benchmarks/ecpack_spectral_complex_results.md](benchmarks/ecpack_spectral_complex_results.md).

## In ecCodes

ecCodes contains both the legacy code and this library
([`accessor/DataComplexPackingNew.cc`](../../src/eccodes/accessor/DataComplexPackingNew.cc)). Two
environment variables select what is used; they are read once per process.

| Environment | Packing and unpacking | Laplacian operator | Messages |
|:---|:---|:---|:---|
| none (default) | legacy code | fit | |
| `ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1` | library | fit | byte-identical to the default |
| `ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal` | library | optimal | same format, another operator |

- `ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy`, unset or empty means the fit. Any other value makes encoding fail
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

- With `ecpack::spectral_complex::Method::bestPrecision` and subnormal coefficients (below 2.2e-308), `ecpack::spectral_complex::parameters` can
  return a scaling with which `ecpack::spectral_complex::pack` throws `std::runtime_error`. Legacy ecCodes has the same
  mismatch and codes garbage.
- A message with an extreme operator (for example -1074) decodes to infinite values, as with legacy
  ecCodes. `ecpack::spectral_complex::parameters` rejects such an operator when packing.
- The limits of the optimal operator are listed in
  [docs/laplacian_operator.md](docs/laplacian_operator.md#limits-of-the-optimal-operator).

## References

1. WMO. *Manual on Codes, Volume I.2: International Codes, Part B – Binary Codes* (WMO-No. 306).
   Geneva: World Meteorological Organization. GRIB edition 2: data representation template 5.51
   (spherical harmonics, complex packing); GRIB edition 1: binary data section, complex packing of
   spherical harmonics.
