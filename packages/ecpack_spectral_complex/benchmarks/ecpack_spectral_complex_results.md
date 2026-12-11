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

- Hardware: AMD EPYC 7H12 (Zen 2, AVX2), pinned to one core.
- Compiler: Intel icx 2025.3.2 (module `intel/2025.3.1`), Release build with `-O3 -march=native -fp-model=precise` and
  `ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH=ON` (`-O3 -march=native`, `-fno-fast-math`, `-ffp-contract=off`).

| Operation | Truncation | Bits per value | MiB/s | Mvalues/s |
|:---|:---|---:|---:|---:|
| laplacianOperator | T639 | 0 | 27976 | 3667 |
| optimalLaplacianOperator | T639 | 12 | 1404 | 184 |
| pack (parameters + pack) | T639 | 12 | 2921 | 383 |
| unpack double | T639 | 12 | 7381 | 967 |
| unpack float | T639 | 12 | 3126 | 819 |
| legacy copy: pack | T639 | 12 | 228 | 30 |
| legacy copy: unpack double | T639 | 12 | 418 | 55 |
| optimalLaplacianOperator | T639 | 16 | 1407 | 184 |
| pack (parameters + pack) | T639 | 16 | 3238 | 424 |
| unpack double | T639 | 16 | 8988 | 1178 |
| unpack float | T639 | 16 | 3686 | 966 |
| legacy copy: pack | T639 | 16 | 138 | 18 |
| legacy copy: unpack double | T639 | 16 | 341 | 45 |
| optimalLaplacianOperator | T639 | 24 | 1210 | 159 |
| pack (parameters + pack) | T639 | 24 | 2638 | 346 |
| unpack double | T639 | 24 | 8145 | 1068 |
| unpack float | T639 | 24 | 3380 | 886 |
| legacy copy: pack | T639 | 24 | 81 | 11 |
| legacy copy: unpack double | T639 | 24 | 244 | 32 |
| laplacianOperator | T1279 | 0 | 27744 | 3636 |
| optimalLaplacianOperator | T1279 | 12 | 2137 | 280 |
| pack (parameters + pack) | T1279 | 12 | 2735 | 358 |
| unpack double | T1279 | 12 | 7036 | 922 |
| unpack float | T1279 | 12 | 2438 | 639 |
| legacy copy: pack | T1279 | 12 | 236 | 31 |
| legacy copy: unpack double | T1279 | 12 | 420 | 55 |
| optimalLaplacianOperator | T1279 | 16 | 2133 | 280 |
| pack (parameters + pack) | T1279 | 16 | 2983 | 391 |
| unpack double | T1279 | 16 | 8338 | 1093 |
| unpack float | T1279 | 16 | 2699 | 708 |
| legacy copy: pack | T1279 | 16 | 145 | 19 |
| legacy copy: unpack double | T1279 | 16 | 339 | 44 |
| optimalLaplacianOperator | T1279 | 24 | 2438 | 319 |
| pack (parameters + pack) | T1279 | 24 | 2435 | 319 |
| unpack double | T1279 | 24 | 7243 | 949 |
| unpack float | T1279 | 24 | 2456 | 644 |
| legacy copy: pack | T1279 | 24 | 83 | 11 |
| legacy copy: unpack double | T1279 | 24 | 239 | 31 |
| laplacianOperator | T2047 | 0 | 17949 | 2353 |
| optimalLaplacianOperator | T2047 | 12 | 3364 | 441 |
| pack (parameters + pack) | T2047 | 12 | 1443 | 189 |
| unpack double | T2047 | 12 | 5434 | 712 |
| unpack float | T2047 | 12 | 933 | 245 |
| legacy copy: pack | T2047 | 12 | 249 | 33 |
| legacy copy: unpack double | T2047 | 12 | 416 | 54 |
| optimalLaplacianOperator | T2047 | 16 | 2973 | 390 |
| pack (parameters + pack) | T2047 | 16 | 1471 | 193 |
| unpack double | T2047 | 16 | 5768 | 756 |
| unpack float | T2047 | 16 | 967 | 254 |
| legacy copy: pack | T2047 | 16 | 148 | 19 |
| legacy copy: unpack double | T2047 | 16 | 341 | 45 |
| optimalLaplacianOperator | T2047 | 24 | 3344 | 438 |
| pack (parameters + pack) | T2047 | 24 | 1338 | 175 |
| unpack double | T2047 | 24 | 5472 | 717 |
| unpack float | T2047 | 24 | 935 | 245 |
| legacy copy: pack | T2047 | 24 | 84 | 11 |
| legacy copy: unpack double | T2047 | 24 | 238 | 31 |
