<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# Changelog

All notable changes to ecpack_ccsds. The version is defined in `include/ecpack/ccsds/version.h`. Before version
1.0.0 the interface may still change.

## 0.0.1 (unreleased)

First version.

- Lossless compression with CCSDS 121.0-B-3: `ecpack::ccsds::compress`, `ecpack::ccsds::decompress`,
  `ecpack::ccsds::Options`.
- Integer samples of 1 to 32 bits, unsigned or signed; floating-point values with a GRIB scaling.
- Block sizes 8, 16, 32, 64; reference sample intervals 1 to 4096; basic and restricted code
  options; unit-delay, bypass or no preprocessor.
- Split-sample selectors `Search` (the data of libaec) and `Estimate` (faster).
- One or more threads, with the same output (work in progress).
- Floating-point compiler options `ON` by default (`ECPACK_CCSDS_FP_CONTRACT_OFF`,
  `ECPACK_CCSDS_NO_FAST_MATH`, `ECPACK_CCSDS_NO_TRAPPING_MATH`).
- Benchmark `benchmarks/ecpack_ccsds_bench` (`ECPACK_CCSDS_BUILD_BENCHMARKS`), install test.
- Fixed-width integer types: `uint32_t` options, `int32_t` scale factors.
- Tested on Linux (GCC, Clang, Intel icx; x86-64, AArch64, s390x) and on Windows with MinGW-w64.
