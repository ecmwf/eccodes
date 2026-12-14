<!--
SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
SPDX-License-Identifier: Apache-2.0
-->

# The laplacian operator

[Summary](#summary) ·
[Background](#background) ·
[The default](#the-default-the-fit-of-legacy-eccodes) ·
[The optimal operator](#the-optimal-operator) ·
[The difference](#the-difference-with-numbers) ·
[Cost](#cost) ·
[Limits](#limits-of-the-optimal-operator)

## Summary

When ecCodes compresses spectral fields (spherical harmonics, e.g. IFS model fields), a setting
called the laplacian operator decides how the precision is shared between the large and the small
scales. Today it is estimated from the shape of the data, without regard to the resulting accuracy.
The new method chooses it so that the error of the compressed field is as small as possible.

- **More accurate data in the same space:** about 10 % smaller errors for ordinary fields, with the
  same file size and the same format. Existing software reads the files unchanged.
- **Much better for unusual fields:** for very steep spectra, such as the stochastic perturbation
  patterns of the ensemble (ECC-2393), the errors are 13 times smaller. For these fields today's
  estimate even made the encoding fail before it was corrected.
- **Easy to introduce and to undo:** today's method stays the default. One environment variable,
  `ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal`, switches the new one on. It has passed all ecCodes tests and
  extensive automated stress tests.
- **The price:** computing the setting takes about as long as compressing the field (2 to 4 ms for
  a T1279 field; see [Cost](#cost)).

## Background

The coefficients $c$ of the degrees $n \le J_S$ (the sub-truncation) are stored as floats. Every
other coefficient is multiplied by the factor $(n(n+1))^P$ and coded with $b$ bits:

```math
c \cdot (n(n+1))^P \cdot 10^D = R + X \cdot 2^E, \qquad X \in \{0, \dots, 2^b - 1\}
```

| Symbol | Meaning |
|---|---|
| $P$ | The laplacian operator. The message stores it as an integer: thousandths in GRIB1, millionths in GRIB2 |
| $R$ | The reference value: the smallest scaled coefficient, rounded down to a 32-bit float |
| $E$ | The binary scale factor: the smallest one with which the range of the scaled coefficients fits $b$ bits |
| $D$ | The decimal scale factor |
| $\Delta = 2^E / 10^D$ | The quantisation step |

A decoded coefficient of degree $n$ is wrong by at most

```math
|\delta c| \le \frac{\Delta}{2} \, (n(n+1))^{-P}
```

A larger $P$ shrinks the error of the high degrees. But it also makes the scaled coefficients
larger and their range wider, so the step $\Delta$ gets coarser. The two operators settle this
trade-off differently.

## The default: the fit of legacy ecCodes

[`ecpack::spectral_complex::laplacianOperator`](../include/ecpack/spectral_complex.h), in ecCodes with
`ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR` unset or `legacy`.

The operator is the slope of the spectrum: a straight line fitted through the logarithms of the
row norms.

**Step 1: the row norms.** The row norm of degree $n$ is its largest absolute packed coefficient:

```math
N_n = \max_m |c_{mn}|
```

**Step 2: one point per degree.** For each packed degree $n = J_S+1, \dots, J$:

```math
x_n = \ln\bigl(n(n+1)\bigr), \qquad y_n = \ln N_n, \qquad w_n = \frac{J - J_S + 1}{n - J_S}
```

The weights $w_n$ favour the low degrees. A norm of at most $10^{-15}$ gets a negligible weight
($10^{-13}$), which removes it from the fit.

**Step 3: the slope.** $P$ is minus the slope of the weighted least squares line. With the weighted
means $\bar x = \sum w_n x_n / \sum w_n$ and $\bar y = \sum w_n y_n / \sum w_n$:

```math
P = -\frac{\sum_n w_n (x_n - \bar x)(y_n - \bar y)}{\sum_n w_n (x_n - \bar x)^2}
```

For a spectrum $N_n \propto (n(n+1))^{-a}$ this gives $P = a$: all scaled norms are then equal.

**Special cases.**

- $P = 1$ if fewer than two degrees can be fitted (GRIB-172: $J - J_S \le 1$; ECC-2381: fewer than
  two norms above $10^{-15}$).
- ECC-2393: if $P \gt 0$ and the largest scaled norm $\max_n N_n (n(n+1))^P$ would exceed half the
  largest 32-bit float, the fit is repeated with all non-zero norms. If that is still too large,
  $P$ is the largest operator that keeps it below $10^{30}$ (at least 0).
- $P$ is limited to $\pm 9999.9$.

The fit looks only at the shape of the spectrum. It does not know the number of bits or the step
$\Delta$ that its operator leads to.

## The optimal operator

[`ecpack::spectral_complex::optimalLaplacianOperator`](../include/ecpack/spectral_complex/optimal_operator.h), in ecCodes with
`ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal`.

The operator is the one with the smallest expected error of the decoded coefficients.

**Step 1: the error.** A coded value is rounded to the nearest code, so its error is spread evenly
over $\pm\Delta/2$ (variance $\Delta^2/12$). Decoding divides it by $(n(n+1))^P$. Degree $n$ has
$2n+1$ packed values with an error (the imaginary part of $m = 0$ is always zero). The expected
squared error of the field is

```math
G(P) = \frac{\Delta(P)^2}{12} \sum_{n=J_S+1}^{J} (2n+1)\,(n(n+1))^{-2P}
```

$\Delta(P)$ is the step that the packing really chooses for $P$, for this field, this number of
bits and this reference format.

**Step 2: the choice.** $P$ is the operator with the smallest $G(P)$ among those that the message
can store and with which the field can be packed and unpacked:

| Edition | Operators that can be stored |
|---|---|
| GRIB1 | $k/1000$ with $\lvert k \rvert \le 32766$ |
| GRIB2 | $k/10^6$ with $\lvert k \rvert \le 2147483646$ |

**Step 3: the search.** $\Delta(P)$ is a staircase: it grows with $P$ and is constant between two
jumps of $E$. On one stair the sum falls with $P$, so only the last operator of each stair can be
the minimum. The search starts at the minimum of a smooth version of $G$ (the step replaced by the
range of the scaled coefficients) and visits the stairs on both sides. The smooth version is never
larger than $G$: when it exceeds the best $G$ found, the search stops.

**Special cases.**

- $P = 0$ if all packed coefficients are equal (they are then coded exactly), and if the
  coefficients are too small for every operator (all codes are zero, as in legacy ecCodes).
- With the best-precision scaling (`optimizeScaleFactor=1`) the decimal scale factor $D$ varies too
  and the stairs are much finer. The search visits at most 255 stairs in each direction (the number
  of binary scale factors). Only a field whose error hardly depends on $P$, such as one with a
  single packed degree, has more; for it the optimum for the same bits with $D = 0$ is tried as well.

## The difference, with numbers

The fit chooses $P$ from the shape of the spectrum. The optimal operator chooses it from the error
of the coded field. The fitted $P$ can lie anywhere on a stair of $\Delta(P)$, also just after a
jump, where the step has just doubled. The optimal operator takes the end of the best stair.

### A small example

$J = 6$, $J_S = 1$, every coefficient $c_{mn} = \pm (n+1)^{-2}$, 8 bits per value, GRIB1.

The fit:

| $n$ | $n(n+1)$ | $x_n$ | $N_n$ | $y_n$ | $w_n$ |
|---:|---:|---:|---:|---:|---:|
| 2 | 6 | 1.7918 | 0.111111 | -2.1972 | 6.0 |
| 3 | 12 | 2.4849 | 0.062500 | -2.7726 | 3.0 |
| 4 | 20 | 2.9957 | 0.040000 | -3.2189 | 2.0 |
| 5 | 30 | 3.4012 | 0.027778 | -3.5835 | 1.5 |
| 6 | 42 | 3.7377 | 0.020408 | -3.8918 | 1.2 |

$\sum w_n = 13.7$, $\bar x = 2.4660$, $\bar y = -2.7726$,
$\sum w_n (x_n - \bar x)(y_n - \bar y) = -5.6459$, $\sum w_n (x_n - \bar x)^2 = 6.5424$, so
$P = 5.6459 / 6.5424 = 0.863$.

The error for some operators. $S$ is the sum $\sum (2n+1)(n(n+1))^{-2P}$; the expected RMS error is
$\Delta \sqrt{S / (12 \cdot 45)}$ for the 45 packed values; the measured one is from packing and
unpacking.

| $P$ | $E$ | Step $\Delta$ | $S$ | Expected RMS | Measured RMS |
|:---|---:|---:|---:|---:|---:|
| 0 | -10 | 0.000977 | 45 | 0.000282 | 0.000258 |
| 0.5 | -8 | 0.00391 | 2.543 | 0.000268 | 0.000274 |
| **0.836** (optimal) | -8 | 0.00391 | 0.4823 | **0.000117** | **0.000123** |
| 0.837 | -7 | 0.00781 | 0.4801 | 0.000233 | 0.000188 |
| **0.863** (fit) | -7 | 0.00781 | 0.4256 | **0.000219** | **0.000220** |
| 1.0 | -7 | 0.00781 | 0.2296 | 0.000161 | 0.000142 |
| 1.5 | -4 | 0.0625 | 0.0289 | 0.000457 | 0.000327 |

At $P = 0.837$ the range no longer fits 8 bits with $E = -8$, and the step doubles. The fitted
$P = 0.863$ lies on this coarser stair. The optimal $P = 0.836$ is the last operator of the finer
one, and its error is about half as large.

### Realistic fields

Sub-truncation 20. RMS is the error of the packed coefficients after packing and unpacking, with the
operators as the message stores them.

| Field | Coding | Fit $P$ | $E$ | RMS | Optimal $P$ | $E$ | RMS | Fit / optimal |
|:---|:---|---:|---:|---:|---:|---:|---:|---:|
| Power law, T639 | GRIB1, 12 bits | 1.236 | -11 | 2.07e-09 | 1.149 | -12 | 1.86e-09 | 1.11 |
| Power law, T639 | GRIB2, 16 bits | 1.235832 | -15 | 1.29e-10 | 1.149131 | -16 | 1.17e-10 | 1.10 |
| Steep spectrum, T1279 | GRIB1, 16 bits | 12.635 | 74 | 5.97e-15 | 11.936 | 64 | 4.40e-16 | **13.6** |
| Steep spectrum, T1279 | GRIB2, 16 bits | 12.635315 | 74 | 5.65e-15 | 12.274924 | 67 | 4.34e-16 | **13.0** |
| Temperature, T1279 | GRIB1, 12 bits | 0.740 | -2 | 1.86e-05 | 0.751 | -2 | 1.72e-05 | 1.08 |
| Temperature, T1279 | GRIB2, 8 bits | 0.739606 | 2 | 2.98e-04 | 0.751565 | 2 | 2.71e-04 | 1.10 |

- **Power law:** random coefficients with $|c| \le (n+1)^{-2.5}$.
- **Steep spectrum:** the synthetic field of
  [`tests/grib_ecc-2393.cc`](../../../tests/grib_ecc-2393.cc), built from the row norms of the SPP
  random patterns in ECC-2393.
- **Temperature:** a real field, decoded from 16 bits and packed again with fewer bits.

For the ordinary fields the error of the fit is 8 to 15 % larger. For the steep spectrum the fit is
dominated by a few steep rows just above the sub-truncation: its operator is too large, the scaled
coefficients of the high degrees grow too much ($E = 74$ instead of 64 or 67), and its error is 13
times larger.

## Cost

One T1279 field with 16 bits per value (1.6 million values), one thread:

| Step | Time |
|:---|---:|
| The fit | 0.2 ms |
| The optimal operator, GRIB1 / GRIB2 | 2.2 ms / 3.6 ms |
| Packing with the library | 3.0 ms |
| ecCodes today (legacy code, fit) | 10.1 ms |
| ecCodes with the library and the fit (`ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1`) | 3.7 ms |
| ecCodes with the library and the optimal operator (`ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal`) | 6.4 ms |

The optimal operator costs about as much as packing the field. It comes with the library, whose
packing is faster than the legacy code: in this case encoding with the optimal operator is still
faster than today's default.

## Limits of the optimal operator

> [!IMPORTANT]
> **Re-packing decoded values.** Decoded values lie on the grid of their operator. Packed again
> with that operator and the same bits per value, they are reproduced exactly or nearly so. With
> any recomputed operator, fitted or optimal, they get a new rounding error. Keep the operator of
> the message when the values are unchanged (in ecCodes: `computeLaplacianOperator=0` or GRIBEX
> mode).

- **Expected, not measured.** The operator minimises the expected error. For a field with only a
  few packed values the measured error can differ much from it, and a neighbouring operator can be
  better.
- **Fields that are not real.** The minimum is guaranteed if the packed coefficients are not all
  positive or all negative. Every real field qualifies, because its imaginary parts of $m = 0$ are
  zero. Otherwise the result can be coded, but may be only a local minimum.
- **Rounding mode.** The default (to nearest) is required; in another mode the result can differ
  by a unit.
