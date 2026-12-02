// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The new laplacian operator (ECC-2393): the operator with the smallest expected error of the
// packed coefficients. Separate from the legacy algorithm (spectral_complex.h: sc::laplacianOperator,
// the fit of legacy ecCodes, and the packing, byte-identical to legacy ecCodes), which does not
// depend on it.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "spectral_complex/detail/OptimalOperator.h"
#include "spectral_complex/spectral_complex.h"

namespace sc
{

// How a message stores the laplacian operator: as an integer number of units
enum class OperatorCoding
{
    GRIB1,  // thousandths in 16 bits: -32.766 .. 32.766
    GRIB2   // millionths in 32 bits: -2147.483646 .. 2147.483646
};

// A laplacian operator that a message can store
struct CodedOperator
{
    // The integer the message stores (GRIB1: key P, GRIB2: key laplacianScalingFactor)
    int64_t units = 0;
    // The operator: units / 1000 (GRIB1) or units / 1000000 (GRIB2), as ecCodes reads the key laplacianOperator.
    // To store the operator, set the integer key to units: converting value back by truncation,
    // (long)(value * 1000), gives units - 1 for about 1% of the operators (rounding is exact).
    double value = 0;
};

// The laplacian operator with the smallest expected error of the packed coefficients (ECC-2393),
// among the operators that the message can store and with which the coefficients can be coded:
// sc::parameters(values, layout, result.value, method, ...) does not throw and has no underflow
// (zeroCodes). Only if the coefficients are too small for every operator, the result is 0 and
// sc::parameters has an underflow (all coefficients are coded as zero, as legacy ecCodes).
// The expected squared error is (2^E / 10^D)^2 / 12 * sum w(n) (n(n + 1))^(-2P) over the packed
// degrees n, with w(n) = 2n + 1 packed values of degree n (without the imaginary part of m = 0, which
// is unpacked as zero) and the scale factors E and D that sc::parameters chooses for P (see
// detail/OptimalOperator.h).
// The minimum is guaranteed for packed coefficients that are not all positive or all negative (every
// real field: its imaginary parts of m = 0 are zero); else the result is a local minimum.
// The error is the expected one (a uniform rounding error): for fields with few packed values the
// measured error of an operator can differ from it, and a neighbouring operator can be better.
// Needs the default rounding mode (to nearest), as packing: other modes can change the result.
// Re-packing decoded values: keep the operator of the message. The decoded values lie on its lattice
// and are coded exactly with it; a recomputed operator re-quantizes them, and computing it again
// after each pack and unpack can move it by one unit (GRIB2) each time.
// Throws std::range_error if a coefficient is NaN or infinite or if the coefficients are too large
// for every operator, std::invalid_argument for invalid arguments.
inline CodedOperator optimalLaplacianOperator(const double* values, size_t count, const Layout& layout, const Method& method,
                                              OperatorCoding coding = OperatorCoding::GRIB2)
{
    detail::checkCount("optimalLaplacianOperator", count, valueCount(layout));
    sp::detail::checkRange("bits per value", method.bitsPerValue(), 1, sp::detail::maxEncodingBitsPerValue);
    detail::checkDecimalScaleFactor(method.decimalScaleFactor());
    if (coding != OperatorCoding::GRIB1 && coding != OperatorCoding::GRIB2) {
        detail::invalid("unknown coding of the laplacian operator");
    }
    detail::OptimalOperatorRequest request;
    request.bitsPerValue = method.bitsPerValue();
    request.bestPrecision = method.isBestPrecision();
    request.decimalScaleFactor = method.decimalScaleFactor();
    request.ibmReference = method.referenceFormat() == ReferenceFormat::IBM32;
    request.unitsPerOne = coding == OperatorCoding::GRIB1 ? 1000 : 1000000;
    request.maxUnits = coding == OperatorCoding::GRIB1 ? 32766 : 2147483646;
    CodedOperator result;
    result.units = detail::optimalOperatorUnits(values, layout.truncation, layout.subTruncation, request);
    result.value = static_cast<double>(result.units) / static_cast<double>(request.unitsPerOne);
    return result;
}

inline CodedOperator optimalLaplacianOperator(const std::vector<double>& values, const Layout& layout, const Method& method,
                                              OperatorCoding coding = OperatorCoding::GRIB2)
{
    return optimalLaplacianOperator(values.data(), values.size(), layout, method, coding);
}

}  // namespace sc
