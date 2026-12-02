// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The laplacian operator P with the smallest expected packing error (ECC-2393)

#pragma once

#include <cstddef>
#include <cstdint>

namespace sc::detail
{

// How the packed coefficients are coded and how the message stores the operator
struct OptimalOperatorRequest
{
    int32_t bitsPerValue = 16;
    // true: the decimal and the binary scale factor are optimised (sc::Method::bestPrecision)
    bool bestPrecision = false;
    // The decimal scale factor D of sc::Method::bits (unused with bestPrecision)
    int32_t decimalScaleFactor = 0;
    // The reference value is an IBM32 float (GRIB1), else an IEEE32 float (GRIB2)
    bool ibmReference = false;
    // The message stores the operator as an integer number of units: P = units / unitsPerOne,
    // -maxUnits <= units <= maxUnits
    int64_t unitsPerOne = 1000000;
    int64_t maxUnits = 2147483646;
};

// The operator, in units, that minimises the expected squared error of the packed coefficients
//
//     (2^E / 10^D)^2 / 12 * sum over the packed degrees n of w(n) * (n(n + 1))^(-2P)
//
// among the operators that the message can store and with which the coefficients can be coded.
// w(n) = 2n + 1 is the number of packed values of degree n with an error (unpacking sets the imaginary
// part of m = 0 to zero), and E and D are the scale factors that sc::parameters chooses for P: the
// error of a coded value is uniform within the step 2^E / 10^D, and unpacking divides it by (n(n + 1))^P.
//
// The minimum is found if the packed coefficients are not all positive or all negative, which holds
// for every real field (its imaginary parts of m = 0 are zero). For other fields the result can be
// coded and is a local minimum of the error.
//
// An operator can be coded if all factors (n(n + 1))^P and their inverses are normal numbers, the
// reference value fits its 32-bit float and the binary scale factor is within -127..127 (no
// underflow: legacy ecCodes then codes all coefficients as zero).
//
// - If all packed coefficients are equal (for example zero) and P = 0 can be coded: 0 (their range
//   is then zero and they are coded exactly).
// - If the coefficients are too small for every operator (an underflow with each of them): 0.
//   sc::parameters then codes them all as zero, as legacy ecCodes.
// - With bestPrecision, the scale factors use the bits for any P: the minimum of the error with a
//   continuous step is returned (the nearest operator that can be coded).
// - No packed coefficients (JS = J): 0.
//
// Throws std::range_error if a coefficient is NaN or infinite or if the coefficients are too large
// for every operator,
// std::invalid_argument if the decimal scale factor is out of range.
// values: (J + 1) * (J + 2) coefficients in ecCodes order; 0 <= JS <= J, 1 <= bitsPerValue <= 63,
// unitsPerOne >= 1, 0 <= maxUnits < 2^52 (checked by the caller, sc::optimalLaplacianOperator).
int64_t optimalOperatorUnits(const double* values, int32_t truncation, int32_t subTruncation, const OptimalOperatorRequest& request);

}  // namespace sc::detail
