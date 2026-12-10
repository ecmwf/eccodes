// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The new laplacian operator (ECC-2393): the operator with the smallest expected error of the
// packed coefficients. It is separate from the legacy algorithm (ecpack_spectral_complex.h: the fit of
// legacy ecCodes, ecpack::spectral_complex::laplacianOperator, and the packing), which does not depend on it.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "ecpack/spectral_complex/detail/OptimalOperator.h"
#include "ecpack/spectral_complex.h"

namespace ecpack::spectral_complex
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
// among the operators that the message can store and with which the field can be packed and
// unpacked. docs/laplacian_operator.md describes the method and its limits.
// - ecpack::spectral_complex::parameters(values, layout, result.value, method, ...) accepts the result, without an
//   underflow (zeroCodes). Exception: if the coefficients are too small for every operator, the
//   result is 0 and ecpack::spectral_complex::parameters codes them all as zero, as legacy ecCodes.
// - The minimum is guaranteed for a real field (zero imaginary parts of m = 0). If the packed
//   coefficients are all positive or all negative, the result may be only a local minimum.
// - To pack decoded values again unchanged, keep the operator of the message instead: any
//   recomputed operator adds a new rounding error.
// - Needs the default rounding mode (to nearest).
// Throws std::range_error if a coefficient is NaN or infinite or if no operator can be coded,
// std::invalid_argument for invalid arguments.
// Value: double or float (the operator of the floats converted to double).
template <typename Value>
CodedOperator optimalLaplacianOperator(const Value* values, size_t count, const Layout& layout, const Method& method,
                                       OperatorCoding coding = OperatorCoding::GRIB2)
{
    detail::checkValueType<Value>();
    detail::checkCount("optimalLaplacianOperator", count, valueCount(layout));
    ecpack::simple::detail::checkRange("bits per value", method.bitsPerValue(), 1, ecpack::simple::detail::maxEncodingBitsPerValue);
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

template <typename Value>
CodedOperator optimalLaplacianOperator(const std::vector<Value>& values, const Layout& layout, const Method& method,
                                       OperatorCoding coding = OperatorCoding::GRIB2)
{
    return optimalLaplacianOperator(values.data(), values.size(), layout, method, coding);
}

}  // namespace ecpack::spectral_complex
