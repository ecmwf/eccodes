// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The laplacian operator P with the smallest expected packing error (ECC-2393)

#pragma once

#include <cstdint>

namespace ecpack::spectral_complex::detail
{

// How the packed coefficients are coded and how the message stores the operator
struct OptimalOperatorRequest
{
    int32_t bitsPerValue = 16;
    // true: the decimal and the binary scale factor are optimised (ecpack::spectral_complex::Method::bestPrecision)
    bool bestPrecision = false;
    // The decimal scale factor D of ecpack::spectral_complex::Method::bits (unused with bestPrecision)
    int32_t decimalScaleFactor = 0;
    // The reference value is an IBM32 float (GRIB1), else an IEEE32 float (GRIB2)
    bool ibmReference = false;
    // The message stores the operator as an integer number of units: P = units / unitsPerOne,
    // -maxUnits <= units <= maxUnits
    int64_t unitsPerOne = 1000000;
    int64_t maxUnits = 2147483646;
};

// The operator, in units, with the smallest expected squared error of the packed coefficients
//
//     (2^E / 10^D)^2 / 12 * sum over the packed degrees n of (2n + 1) * (n(n + 1))^(-2P)
//
// among the operators that the message can store and with which the field can be coded
// (docs/laplacian_operator.md explains the formula and the search).
// - E and D are the scale factors that ecpack::spectral_complex::parameters chooses for P. Degree n has 2n + 1 packed
//   values with an error: unpacking sets the imaginary part of m = 0 to zero.
// - An operator can be coded if all factors (n(n + 1))^P and their inverses are normal numbers,
//   ecpack::spectral_complex::parameters accepts it without an underflow, and different coefficients keep different
//   scaled values.
// - The minimum is found if the packed coefficients are not all positive or all negative (every real
//   field: its imaginary parts of m = 0 are zero). Otherwise the result can be coded, but may be only
//   a local minimum.
//
// The search visits at most 255 steps of 2^E / 10^D in each direction (the number of binary scale
// factors). That is every step without bestPrecision. With bestPrecision the steps are much finer:
// if the error hardly depends on the operator (e.g. a single packed degree), not all of them are
// visited, and the optimum for the same bits without a decimal scale factor is tried as well.
//
// Special cases:
// - No packed coefficients (JS = J): 0.
// - All packed coefficients equal (for example zero) and P = 0 can be coded: 0 (coded exactly).
// - The coefficients are too small for every operator (an underflow with each): 0. ecpack::spectral_complex::parameters
//   then codes them all as zero, as legacy ecCodes.
//
// Throws std::range_error if a coefficient is NaN or infinite, or if no operator can be coded and
// the coefficients are not too small.
// The caller (ecpack::spectral_complex::optimalLaplacianOperator) checks the arguments: (J + 1) * (J + 2) values in
// ecCodes order, 0 <= JS <= J, 1 <= bitsPerValue <= 63, a valid decimal scale factor,
// unitsPerOne >= 1, 0 <= maxUnits < 2^52.
int64_t optimalOperatorUnits(const double* values, int32_t truncation, int32_t subTruncation, const OptimalOperatorRequest& request);
// The same for float coefficients: the operator of the coefficients converted to double
int64_t optimalOperatorUnits(const float* values, int32_t truncation, int32_t subTruncation, const OptimalOperatorRequest& request);

}  // namespace ecpack::spectral_complex::detail
