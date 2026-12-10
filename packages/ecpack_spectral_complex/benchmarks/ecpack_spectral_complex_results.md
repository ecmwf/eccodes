<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# ecpack_spectral_complex_bench results

`ecpack_spectral_complex_bench --runs 7` (see [`ecpack_spectral_complex_bench.cc`](ecpack_spectral_complex_bench.cc)): synthetic fields T639, T1279 and T2047 with sub-truncation 20
and a power-law spectrum; the fastest of 7 runs, warm caches, one thread. `optimalLaplacianOperator`
is for GRIB2 (millionths). MiB/s counts the doubles or
floats (8 or 4 bytes per value). "legacy copy" is the frozen copy of the legacy ecCodes code in
[`tests/legacy_reference.h`](../tests/legacy_reference.h) (one run; it codes bit by bit like legacy ecCodes).

- Hardware: AMD Ryzen Threadripper PRO 5995WX (Zen 3, AVX2), pinned to one core.
- Compiler: GCC 16.2.1, Release build with `ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH=ON` (`-O3 -march=native`, `-ffp-contract=off`).

| Operation | Truncation | Bits per value | MiB/s | Mvalues/s |
|:---|:---|---:|---:|---:|
| laplacianOperator | T639 | 0 | 45176 | 5921 |
| optimalLaplacianOperator | T639 | 12 | 2045 | 268 |
| pack (parameters + pack) | T639 | 12 | 3917 | 513 |
| unpack double | T639 | 12 | 7974 | 1045 |
| unpack float | T639 | 12 | 3303 | 866 |
| legacy copy: pack | T639 | 12 | 399 | 52 |
| legacy copy: unpack double | T639 | 12 | 527 | 69 |
| optimalLaplacianOperator | T639 | 16 | 2051 | 269 |
| pack (parameters + pack) | T639 | 16 | 4128 | 541 |
| unpack double | T639 | 16 | 11713 | 1535 |
| unpack float | T639 | 16 | 4494 | 1178 |
| legacy copy: pack | T639 | 16 | 203 | 27 |
| legacy copy: unpack double | T639 | 16 | 387 | 51 |
| optimalLaplacianOperator | T639 | 24 | 1751 | 229 |
| pack (parameters + pack) | T639 | 24 | 3463 | 454 |
| unpack double | T639 | 24 | 9160 | 1201 |
| unpack float | T639 | 24 | 3723 | 976 |
| legacy copy: pack | T639 | 24 | 122 | 16 |
| legacy copy: unpack double | T639 | 24 | 281 | 37 |
| laplacianOperator | T1279 | 0 | 52109 | 6830 |
| optimalLaplacianOperator | T1279 | 12 | 3063 | 402 |
| pack (parameters + pack) | T1279 | 12 | 3935 | 516 |
| unpack double | T1279 | 12 | 7943 | 1041 |
| unpack float | T1279 | 12 | 3289 | 862 |
| legacy copy: pack | T1279 | 12 | 408 | 54 |
| legacy copy: unpack double | T1279 | 12 | 528 | 69 |
| optimalLaplacianOperator | T1279 | 16 | 3064 | 402 |
| pack (parameters + pack) | T1279 | 16 | 4119 | 540 |
| unpack double | T1279 | 16 | 11776 | 1544 |
| unpack float | T1279 | 16 | 4494 | 1178 |
| legacy copy: pack | T1279 | 16 | 212 | 28 |
| legacy copy: unpack double | T1279 | 16 | 389 | 51 |
| optimalLaplacianOperator | T1279 | 24 | 3520 | 461 |
| pack (parameters + pack) | T1279 | 24 | 3467 | 454 |
| unpack double | T1279 | 24 | 9158 | 1200 |
| unpack float | T1279 | 24 | 3702 | 970 |
| legacy copy: pack | T1279 | 24 | 125 | 16 |
| legacy copy: unpack double | T1279 | 24 | 281 | 37 |
| laplacianOperator | T2047 | 0 | 33252 | 4358 |
| optimalLaplacianOperator | T2047 | 12 | 4819 | 632 |
| pack (parameters + pack) | T2047 | 12 | 2989 | 392 |
| unpack double | T2047 | 12 | 7445 | 976 |
| unpack float | T2047 | 12 | 1806 | 473 |
| legacy copy: pack | T2047 | 12 | 406 | 53 |
| legacy copy: unpack double | T2047 | 12 | 528 | 69 |
| optimalLaplacianOperator | T2047 | 16 | 4265 | 559 |
| pack (parameters + pack) | T2047 | 16 | 3112 | 408 |
| unpack double | T2047 | 16 | 10945 | 1435 |
| unpack float | T2047 | 16 | 2174 | 570 |
| legacy copy: pack | T2047 | 16 | 215 | 28 |
| legacy copy: unpack double | T2047 | 16 | 389 | 51 |
| optimalLaplacianOperator | T2047 | 24 | 4814 | 631 |
| pack (parameters + pack) | T2047 | 24 | 2709 | 355 |
| unpack double | T2047 | 24 | 8381 | 1099 |
| unpack float | T2047 | 24 | 1919 | 503 |
| legacy copy: pack | T2047 | 24 | 127 | 17 |
| legacy copy: unpack double | T2047 | 24 | 281 | 37 |
