<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# sc_bench results

`sc_bench --runs 7` (see `sc_bench.cc`): synthetic fields T639, T1279 and T2047 with sub-truncation 20
and a power-law spectrum; the fastest of 7 runs, warm caches, one thread. MiB/s counts the doubles or
floats (8 or 4 bytes per value). "legacy copy" is the frozen copy of the legacy ecCodes code in
`tests/legacy_reference.h` (one run; it codes bit by bit like legacy ecCodes).

- Hardware: AMD Ryzen Threadripper PRO 5995WX (Zen 3, AVX2), pinned to one core.
- Compiler: GCC 16.2.1, Release build with the project flags (`-O3 -march=native`, `-ffp-contract=off`).

| Operation | Truncation | Bits per value | MiB/s | Mvalues/s |
|---|---|---|---|---|
| laplacianOperator | T639 | 0 | 45222 | 5927 |
| pack (parameters + pack) | T639 | 12 | 4651 | 610 |
| unpack double | T639 | 12 | 8000 | 1049 |
| unpack float | T639 | 12 | 3294 | 864 |
| legacy copy: pack | T639 | 12 | 409 | 54 |
| legacy copy: unpack double | T639 | 12 | 570 | 75 |
| pack (parameters + pack) | T639 | 16 | 4928 | 646 |
| unpack double | T639 | 16 | 11701 | 1534 |
| unpack float | T639 | 16 | 4482 | 1175 |
| legacy copy: pack | T639 | 16 | 206 | 27 |
| legacy copy: unpack double | T639 | 16 | 433 | 57 |
| pack (parameters + pack) | T639 | 24 | 4012 | 526 |
| unpack double | T639 | 24 | 9190 | 1205 |
| unpack float | T639 | 24 | 3739 | 980 |
| legacy copy: pack | T639 | 24 | 124 | 16 |
| legacy copy: unpack double | T639 | 24 | 296 | 39 |
| laplacianOperator | T1279 | 0 | 51359 | 6732 |
| pack (parameters + pack) | T1279 | 12 | 4654 | 610 |
| unpack double | T1279 | 12 | 7982 | 1046 |
| unpack float | T1279 | 12 | 3316 | 869 |
| legacy copy: pack | T1279 | 12 | 408 | 53 |
| legacy copy: unpack double | T1279 | 12 | 571 | 75 |
| pack (parameters + pack) | T1279 | 16 | 4990 | 654 |
| unpack double | T1279 | 16 | 11781 | 1544 |
| unpack float | T1279 | 16 | 4513 | 1183 |
| legacy copy: pack | T1279 | 16 | 216 | 28 |
| legacy copy: unpack double | T1279 | 16 | 433 | 57 |
| pack (parameters + pack) | T1279 | 24 | 4033 | 529 |
| unpack double | T1279 | 24 | 9191 | 1205 |
| unpack float | T1279 | 24 | 3737 | 980 |
| legacy copy: pack | T1279 | 24 | 127 | 17 |
| legacy copy: unpack double | T1279 | 24 | 297 | 39 |
| laplacianOperator | T2047 | 0 | 35750 | 4686 |
| pack (parameters + pack) | T2047 | 12 | 3355 | 440 |
| unpack double | T2047 | 12 | 7567 | 992 |
| unpack float | T2047 | 12 | 1833 | 481 |
| legacy copy: pack | T2047 | 12 | 410 | 54 |
| legacy copy: unpack double | T2047 | 12 | 571 | 75 |
| pack (parameters + pack) | T2047 | 16 | 3531 | 463 |
| unpack double | T2047 | 16 | 11095 | 1454 |
| unpack float | T2047 | 16 | 2210 | 579 |
| legacy copy: pack | T2047 | 16 | 220 | 29 |
| legacy copy: unpack double | T2047 | 16 | 434 | 57 |
| pack (parameters + pack) | T2047 | 24 | 3035 | 398 |
| unpack double | T2047 | 24 | 8364 | 1096 |
| unpack float | T2047 | 24 | 1934 | 507 |
| legacy copy: pack | T2047 | 24 | 130 | 17 |
| legacy copy: unpack double | T2047 | 24 | 297 | 39 |
