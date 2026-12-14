<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# Changelog

All notable changes to ecpack_simple. The version is defined in
`include/ecpack/simple/version.h`. Before version 1.0.0 the interface may still change.

## 0.0.1 (unreleased)

First version.

- GRIB simple packing: `ecpack::simple::scaling`, `ecpack::simple::pack`, `ecpack::simple::unpack`, `ecpack::simple::Scaling`.
- Packing with 1 to 63 and unpacking with 1 to 64 bits per value, for `float` and `double`.
- The scaling methods of ecCodes: `bits`, `bestPrecision`, `decimals`, `bitsAndDecimals`; IEEE
  (GRIB2) and IBM (GRIB1) reference values.
- Packed data byte-identical to legacy ecCodes.
- Floating-point compiler options `ON` by default (`ECPACK_SIMPLE_FP_CONTRACT_OFF`,
  `ECPACK_SIMPLE_NO_FAST_MATH`, `ECPACK_SIMPLE_NO_TRAPPING_MATH`).
- Benchmark `benchmarks/ecpack_simple_bench` (`ECPACK_SIMPLE_BUILD_BENCHMARKS`), install test.
- Fixed-width integer types: `int32_t` scale factors and bits per value, `uint8_t` packed data.
- Tested on Linux (GCC, Clang, Intel icx; x86-64, AArch64, s390x) and on Windows with MinGW-w64.
