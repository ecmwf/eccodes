// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The laplacian operator P of a spectral field, as legacy ecCodes computes it (calculate_pfactor
// in src/eccodes/accessor/DataComplexPacking.cc)

#pragma once

#include <cstddef>
#include <cstdint>

namespace ecpack::spectral_complex::detail
{

// The laplacian operator for the coefficients of truncation J with the unpacked sub-truncation JS
// (values in ecCodes order, (J + 1) * (J + 2) of them):
// - a weighted least squares fit of log(norm(n)) over log(n(n + 1)) for the rows n = JS + 1 .. J + 1,
//   where norm(n) is the largest absolute coefficient of row n; rows below 1e-15 get a negligible weight
// - GRIB-172: 1 if fewer than two rows can be fitted (J - JS <= 1)
// - ECC-2381: 1 if fewer than two rows are above 1e-15 (e.g. a field zero-padded to a higher truncation)
// - ECC-2393: if the fitted operator would make the scaled coefficients overflow, a fit on the real
//   norms (only zero rows ignored), and if that is still too large the largest operator that keeps
//   the scaled coefficients below 1e30
// - limited to [-9999.9, 9999.9]
double laplacianOperator(const double* values, int32_t truncation, int32_t subTruncation);
// The same for float coefficients: the operator of the coefficients converted to double
double laplacianOperator(const float* values, int32_t truncation, int32_t subTruncation);

}  // namespace ecpack::spectral_complex::detail
