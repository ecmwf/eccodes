<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# spectral_complex

spectral_complex is a C++17 library for GRIB spectral complex packing [1] of spherical harmonics
coefficients. The coefficients of the sub-truncation JS are stored unpacked; all other coefficients
are multiplied by `(n(n+1))^P`, P being the laplacian operator, and packed with simple packing
(`projects/simple_packing`): `Y * 10^D = R + X * 2^E`.

Version 0.0.1 (`sc::version()`, `SPECTRAL_COMPLEX_VERSION` in `spectral_complex/version.h`). Before
version 1.0.0 the interface may still change.

## Features

- The legacy algorithm, `spectral_complex/spectral_complex.h`: `sc::laplacianOperator`,
  `sc::parameters`, `sc::pack`, `sc::unpack`, `sc::Layout` (truncation J and sub-truncation JS),
  `sc::Parameters` and `sc::Method`.
- The new laplacian operator, separate from the legacy algorithm, `spectral_complex/optimal_operator.h`:
  `sc::optimalLaplacianOperator` (ECC-2393), the operator with the smallest expected error of the
  packed coefficients. The legacy algorithm does not depend on it.
- Triangular truncations (J = K = M), coefficients in ecCodes order: m = 0..J, n = m..J, a real and
  an imaginary part each, `(J + 1) * (J + 2)` values.
- The laplacian operator of legacy ecCodes: a weighted least squares fit of the row norms, with
  GRIB-172 (one packed row: P = 1), ECC-2381 (fewer than two packed rows above 1e-15, e.g. a
  zero-padded field: P = 1) and ECC-2393 (a very steep spectrum: refit on the real norms, else the
  largest operator that keeps the scaled coefficients codable).
- Unpacked coefficients as IEEE32 or IEEE64 (GRIB2) or IBM32 (GRIB1) floats; packed coefficients
  with 1 to 63 bits per value, IEEE (GRIB2) or IBM (GRIB1) reference values.
- Two ways to choose the scaling, as in ecCodes:
  - `sc::Method::bits(n, D)`: the bits per value and the decimal scale factor are given
    (`optimizeScaleFactor=0`).
  - `sc::Method::bestPrecision(n)`: the best use of n bits (`optimizeScaleFactor=1`).
- Unpacking to `double` and `float` (floats: the doubles converted, as `codes_get_float_array`).
- The packed data are byte-identical to legacy ecCodes and the decoded values bit-identical, with
  all its details: the ECMWF GRIBEX sh bug, the underflow of the binary scale factor (all codes 0),
  JS = J (all coefficients unpacked), the zero imaginary part of m = 0.
- Errors are exceptions: `std::invalid_argument`, `std::range_error`, `std::length_error`. Where
  legacy ecCodes failed an assertion (a value that cannot be coded) or coded garbage (NaN), the
  library throws.

## Usage

```cpp
#include "spectral_complex/spectral_complex.h"

const sc::Layout layout{ 1279, 20 };                  // T1279, sub-truncation 20
std::vector<double> values(sc::valueCount(layout));   // the coefficients, in ecCodes order
double P = sc::laplacianOperator(values, layout);
sc::Parameters p = sc::parameters(values, layout, P, sc::Method::bits(16));
std::vector<uint8_t> packed = sc::pack(values, p);
std::vector<double> back = sc::unpack<double>(packed, p);
```

The packed data contain no parameters. To unpack a message, fill in `sc::Parameters` from its keys:
the layout, the laplacian operator as the message stores it, the scaling (`referenceValue`,
`binaryScaleFactor`, `decimalScaleFactor`, `bitsPerValue`), the format of the unpacked coefficients
and the GRIBEX bug.

- Messages store the operator rounded (GRIB1 in thousandths, GRIB2 in millionths): pass the stored
  value to `sc::parameters`, so that packing and unpacking use the same.
- A packed coefficient of row n is restored to within one step `2^E * 10^-D / (n(n+1))^P`; the
  unpacked ones to the precision of their format.

For GRIB edition 1, use IBM floats:
`sc::parameters(values, layout, P, sc::Method::bits(16).referenceFormat(sc::ReferenceFormat::IBM32), sc::UnpackedFormat::IBM32)`.

Everything in `spectral_complex/detail` (namespace `sc::detail`) is internal.

## Build and test

```sh
cmake -S projects/spectral_complex -B build -G Ninja
cmake --build build
ctest --test-dir build
```

spectral_complex needs simple_packing: an installed one (`find_package(simple_packing)`), else
`projects/simple_packing` next to it, which is then built (and installed) with it.

Tested on Linux (GCC, Clang and Intel icx; x86-64, AArch64 and s390x, big-endian) and on Windows
with MinGW-w64 GCC (tests run under wine). All integers have fixed widths
(`int32_t`, `uint32_t`, `uint64_t`, ...), so they are the same on every platform.

CMake targets: `spectral_complex::spectral_complex` and `spectral_complex::headers`. Options:
`SPECTRAL_COMPLEX_BUILD_TESTS`, `SPECTRAL_COMPLEX_BUILD_FUZZERS` (Clang),
`SPECTRAL_COMPLEX_INSTALL`, `SPECTRAL_COMPLEX_NATIVE_ARCH` (`-march=native`, default on), and the
floating-point options below.

The tests compare the library with a frozen copy of the legacy ecCodes code
(`tests/legacy_reference.h`): the laplacian operator, the float codes, and packing and unpacking
over a matrix of truncations, sub-truncations, bits per value, formats, decimal scale factors and
spectra. The regression tests cover ECC-2393, GRIB-172, zero-padded fields (ECC-2381), JS = J, the underflow
and the GRIBEX bug.

`-DSPECTRAL_COMPLEX_BUILD_FUZZERS=ON` (Clang, tests off) builds two libFuzzer fuzzers:
`fuzz_spectral_unpack` (fuzzed parameters and data must not crash) and `fuzz_spectral_pack` (fuzzed
coefficients: packed data and decoded values must be identical to the frozen legacy copy).

`-DSPECTRAL_COMPLEX_BUILD_BENCHMARKS=ON` builds `benchmarks/sc_bench`, an overview of the speed of
the laplacian operator, packing and unpacking (results in `benchmarks/sc_results.md`).

## Floating-point compiler options

spectral_complex must round floating-point values in exactly the same way on every compiler and CPU,
and as legacy ecCodes. It compiles with the options of simple_packing, with the same meaning:

| Option | CMake variable | Why |
|---|---|---|
| `-ffp-contract=off` | `SPECTRAL_COMPLEX_FP_CONTRACT_OFF` | Correct results: no fused multiply-add, which rounds differently |
| `-fno-fast-math` | `SPECTRAL_COMPLEX_NO_FAST_MATH` | Correct results: keeps the checks for NaN and infinity (icx/icpx use fast math by default) |
| `-fno-trapping-math` | `SPECTRAL_COMPLEX_NO_TRAPPING_MATH` | Speed |

Each variable can be `ON` (default), `AUTO` (only with the compilers that need it) or `OFF`. Your own
code that includes the headers gets `-ffp-contract=off` and `-fno-fast-math` through the CMake
targets.

Configure checks the floating-point behaviour with the flags of the build and warns if it is not exact
IEEE arithmetic: `-ffast-math`, and, where the check can run, also flags that define no macro, such as
`-ffp-model=fast`, `-fno-honor-nans`, `-freciprocal-math` or `-fassociative-math`. x87 arithmetic
(`-mfpmath=387`, `FLT_EVAL_METHOD > 0`) is not supported: intermediate results in extended precision
can change a packed value by one code, and no option prevents that; configure warns. NaN and infinite
coefficients are detected from their bit pattern, so they are rejected even if your code adds
`-ffast-math` after the usage requirements. The tests compare with a frozen copy of the legacy code that
is compiled with fixed floating-point options, so they fail if the library loses this protection.

## Performance

Legacy spectral complex packing in ecCodes against spectral_complex, through the ecCodes API. The
numbers give an overview; they are not exact.

- Hardware: AMD Ryzen Threadripper PRO 5995WX (Zen 3, AVX2), one thread.
- Compiler: GCC 16.2.1; ecCodes is a RelWithDebInfo build, the library code is compiled with the
  project flags (`-O3 -march=native`).
- Data: 16 synthetic fields T213, T639, T1279 and T2047, GRIB1 and GRIB2, 12 and 16 bits per value,
  sub-truncation 20, power-law spectra; 27 million values in total.
- Method: all messages in one file, held in memory. Each call runs over all messages three times;
  the fastest run counts. Program: `tests/benchmarks/packing_api.cc` of ecCodes;
  `tests/benchmarks/packing_api.py --program <build>/tests/packing_api --spectral <file>` prints this
  table and checks that legacy and new write byte-identical messages.
- MiB/s counts the array passed to ecCodes: 8 bytes per double, 4 per float.
- Legacy: `ECCODES_USE_SC=0`. New: `ECCODES_USE_SC=1`.

| Call | Compiler | Legacy MiB/s | Legacy Mvalues/s | New MiB/s | New Mvalues/s | Speed-up |
|---|---|---|---|---|---|---|
| `codes_get_double_array` | GCC | 1,705 | 223 | 8,768 | 1,149 | 5.1× |
| `codes_get_float_array` | GCC | 743 | 195 | 2,511 | 658 | 3.4× |
| `codes_set_double_array` | GCC | 242 | 32 | 2,799 | 367 | 11.6× |
| `codes_set_float_array` | GCC | 119 | 31 | 1,147 | 301 | 9.6× |

Legacy codes the packed coefficients bit by bit; the library uses the packing loops of
simple_packing. The library alone (`sc_bench`, `benchmarks/sc_results.md`): for T1279 with 16 bits,
packing (scaling and pack) runs at about 5,000 MiB/s of doubles and unpacking at about 11,800 MiB/s.

## In ecCodes

- `ECCODES_USE_SC=1` selects spectral_complex for GRIB spectral complex packing
  (`data_g1complex_packing`, `data_g2complex_packing`); the legacy code is the default. The keys are
  handled as before (`accessor/DataComplexPackingNew.cc`); the messages are byte-identical
  (ctest `eccodes_t_grib_spectral_complex_legacy`).
- `ECCODES_SC_OPERATOR` selects the laplacian operator when packing: `legacy` (default, also unset or
  empty: the fit of legacy ecCodes, byte-identical messages) or `optimal` (`sc::optimalLaplacianOperator`:
  the smallest expected error of the packed coefficients, ECC-2393; it selects the library, `ECCODES_USE_SC`
  is not needed). Another value: encoding fails with `GRIB_INVALID_ARGUMENT`. An operator kept by the
  message (GRIBEX mode) and the fixed operator of ECC-2366 are not changed; decoding is not affected.
  ctest `eccodes_t_grib_spectral_complex_optimal`.
- Where the legacy code fails an assertion or reads past the message, the library path behaves
  better: values that cannot be coded and NaN are errors (`GRIB_OUT_OF_RANGE`, ...); if the keys
  describe more data than the message contains (e.g. after the truncation of a sample was changed
  and before the values are set), the missing bytes are decoded as zeros instead of reading past
  the message.

## References

1. WMO. *Manual on Codes, Volume I.2: International Codes, Part B – Binary Codes* (WMO-No. 306).
   Geneva: World Meteorological Organization. GRIB edition 2: data representation template 5.51
   (spherical harmonics, complex packing); GRIB edition 1: binary data section, complex packing of
   spherical harmonics.
