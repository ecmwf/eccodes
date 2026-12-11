<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# Changelog

All notable changes to ecpack_spectral_complex. The version is defined in
[`include/ecpack/spectral_complex/version.h`](include/ecpack/spectral_complex/version.h). The interface may still change before version 1.0.0.

## 0.0.1 (unreleased)

First version.

### Packing and unpacking

- GRIB spectral complex packing: `ecpack::spectral_complex::parameters`, `ecpack::spectral_complex::pack`, `ecpack::spectral_complex::unpack`, `ecpack::spectral_complex::Layout`,
  `ecpack::spectral_complex::Parameters`, `ecpack::spectral_complex::Method`.
- Unpacked coefficients as IEEE32, IEEE64 or IBM32 floats; packed coefficients with 1 to 63 bits per
  value and an IEEE (GRIB2) or IBM (GRIB1) reference value.
- Values as `double` or `float` in every function (operators, parameters, packing, unpacking): the
  results for floats are those of the floats converted to double.
- Packed data byte-identical to legacy ecCodes, including the GRIBEX sh bug, the underflow of the
  binary scale factor and JS = J. Decoded values bit-identical.
- Errors are exceptions where legacy ecCodes fails an assertion or codes garbage. `ecpack::spectral_complex::parameters`
  rejects:
  - NaN and infinite coefficients (detected from their bit pattern, also with `-ffast-math` in the
    including code);
  - scaled values beyond the range of the reference value or of the binary scale factor (ECC-2393);
  - a decimal scale factor beyond 16 bits, or with a 10^D that is not a normal number;
  - an operator whose factors `(n(n+1))^P` or their inverses are not normal numbers;
  - an operator with which packing or unpacking would overflow or lose precision.

### The laplacian operator

- `ecpack::spectral_complex::laplacianOperator`: the fit of legacy ecCodes, bit-identical, including GRIB-172 (one packed
  row), ECC-2381 (fewer than two rows above 1e-15, e.g. zero-padded fields) and ECC-2393 (very steep
  spectra).
- `ecpack::spectral_complex::optimalLaplacianOperator` (ECC-2393, header
  [`ecpack/spectral_complex/optimal_operator.h`](include/ecpack/spectral_complex/optimal_operator.h)): the
  operator with the smallest expected error of the packed coefficients, among the operators that the
  message can store (`ecpack::spectral_complex::OperatorCoding`) and with which the field can be packed and unpacked. It
  is separate from the rest of the library. Described in
  [docs/laplacian_operator.md](docs/laplacian_operator.md).

### Build and tests

- Floating-point compiler options `ON` by default (`ECPACK_SPECTRAL_COMPLEX_FP_CONTRACT_OFF`,
  `ECPACK_SPECTRAL_COMPLEX_NO_FAST_MATH`, `ECPACK_SPECTRAL_COMPLEX_NO_TRAPPING_MATH`). Configure checks the
  floating-point behaviour of the build flags and warns if it is not exact.
- Tests against a frozen copy of the legacy code, compiled with fixed floating-point options; the
  optimal operator against brute force over all GRIB1 operators; regression tests.
- Benchmark `benchmarks/ecpack_spectral_complex_bench` (`ECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS`), libFuzzer fuzzers
  (`ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS`), install test.
- Packing and unpacking tested on Linux (GCC, Clang, Intel icx; x86-64, AArch64, s390x) and on
  Windows with MinGW-w64; the optimal operator on Linux x86-64 with GCC and Clang.

### ecCodes

- `ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1` selects the library (`DataComplexPackingNew.cc`); the messages are
  byte-identical to the legacy code, which stays the default.
- `ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal` selects the library with the optimal laplacian operator.
