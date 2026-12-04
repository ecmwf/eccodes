<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# Changelog

All notable changes to spectral_complex. The version is defined in
`include/spectral_complex/version.h`. Before version 1.0.0 the interface may still change.

## 0.0.1 (unreleased)

First version.

- GRIB spectral complex packing: `sc::laplacianOperator`, `sc::parameters`, `sc::pack`,
  `sc::unpack`, `sc::Layout`, `sc::Parameters`, `sc::Method`.
- Unpacked sub-truncation as IEEE32, IEEE64 or IBM32 floats; packed coefficients with 1 to 63 bits
  per value (simple_packing), IEEE (GRIB2) or IBM (GRIB1) reference values; unpacking to `float`
  and `double`.
- The laplacian operator of legacy ecCodes, including GRIB-172 (one packed row), ECC-2381 (fewer than
  two packed rows above 1e-15, e.g. zero-padded fields) and ECC-2393 (fields with a very steep spectrum).
- Packed data byte-identical to legacy ecCodes, including the GRIBEX sh bug, the underflow of the
  binary scale factor and JS = J; decoded values bit-identical in `double` (floats: the doubles converted, as ecCodes).
- Errors are exceptions where legacy ecCodes failed an assertion or coded garbage (values that cannot
  be coded, NaN).
- Floating-point compiler options `ON` by default (`SPECTRAL_COMPLEX_FP_CONTRACT_OFF`,
  `SPECTRAL_COMPLEX_NO_FAST_MATH`, `SPECTRAL_COMPLEX_NO_TRAPPING_MATH`).
- Benchmark `benchmarks/sc_bench` (`SPECTRAL_COMPLEX_BUILD_BENCHMARKS`), libFuzzer fuzzers
  (`SPECTRAL_COMPLEX_BUILD_FUZZERS`), install test.
- ecCodes: `ECCODES_USE_SC=1` selects the library (`DataComplexPackingNew.cc`).
- From the attack tests: NaN and infinite coefficients are detected from their bit pattern (also with
  `-ffast-math` in consumer code); configure checks the floating-point behaviour (also `-ffp-model=fast`,
  `-fno-honor-nans`, reciprocal and reassociated arithmetic, x87 extended precision) and runs its checks
  also without a build type; the frozen legacy reference is compiled on its own with fixed
  floating-point options, so the tests detect a library that lost its protection, and it has no
  undefined behaviour for NaN or codes out of range.
- `sc::optimalLaplacianOperator` (ECC-2393, header `spectral_complex/optimal_operator.h`, separate from the
  legacy algorithm): the laplacian operator with the smallest expected error of the
  packed coefficients, among the operators that the message can store (`sc::OperatorCoding`) and with which
  the coefficients can be coded. In ecCodes: `ECCODES_SC_OPERATOR=optimal`.
- Tested on Linux (GCC, Clang, Intel icx; x86-64, AArch64, s390x) and on Windows with MinGW-w64.
