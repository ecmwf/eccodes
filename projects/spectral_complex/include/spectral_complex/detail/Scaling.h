// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The scaling of the packed coefficients for a laplacian operator: shared by sc::parameters, which
// computes it from the coefficients, and sc::optimalLaplacianOperator, which computes it for many
// operators from the extremes of each degree.

#pragma once

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>

#include "simple_packing/simple_packing.h"
#include "spectral_complex/detail/Float.h"

namespace sc::detail
{

// How the packed coefficients are scaled (sc::Method)
struct ScalingRequest
{
    int32_t bitsPerValue = 16;
    // true: the decimal and the binary scale factor are optimised (sc::Method::bestPrecision)
    bool bestPrecision = false;
    // The decimal scale factor D of sc::Method::bits (unused with bestPrecision)
    int32_t decimalScaleFactor = 0;
    // The reference value is an IBM32 float (GRIB1), else an IEEE32 float (GRIB2)
    bool ibmReference = false;
};

// The packed coefficients v of a field and the factors s = (n(n + 1))^P of their degrees
struct ScaledRange
{
    double min = 0, max = 0;              // the extremes of v * s (without 10^D, as legacy ecCodes)
    double maxAbs = 0;                    // the largest |v|
    double minFactor = 1, maxFactor = 1;  // the smallest and the largest s
};

enum class ScalingResult
{
    Ok,
    TooLarge,     // the reference value or the binary scale factor is out of range
    Underflow,    // no binary scale factor >= -127: legacy ecCodes codes all coefficients as zero
    Undecodable,  // packing or unpacking would overflow or lose precision (see decodable)
};

// Packing multiplies a coefficient by 10^D before the factor (as legacy ecCodes), and unpacking
// divides (code * 2^E + R) / 10^D by the factor of its degree: both must stay finite and precise,
// also for a degree with a small factor. maxCoded: the largest absolute scaled coefficient times 10^D;
// codedError: the largest error of a coded value, min(2^E / 2, ymax - R) (a value closer to R than
// half a step gets the code 0).
inline bool decodable(const ScaledRange& r, double maxCoded, int32_t binaryScaleFactor, int32_t decimalScaleFactor, double codedError)
{
    const double ln2 = 0.69314718055994530942, ln10 = 2.30258509299404568402;
    const double logLimit = std::log(DBL_MAX / 4);
    if (!isFiniteBits(r.maxAbs * sp::detail::sp_power<double>(decimalScaleFactor, 10))) {
        return false;  // packing: the coefficient times 10^D
    }
    // The step 2^E / 10^D in the units of the coefficients
    const double logStep = binaryScaleFactor * ln2 - decimalScaleFactor * ln10;
    // A subnormal intermediate has an absolute error of up to 2^-1075: v * 10^D (packing, then times
    // the factor) and (code * 2^E + R) / 10^D (unpacking, then divided by the factor) must stay
    // precise to an eighth of the step
    const double logTiny = -1075 * ln2, logEighth = 3 * ln2;
    if (decimalScaleFactor != 0 && logTiny + std::log(r.maxFactor) > binaryScaleFactor * ln2 - logEighth) {
        return false;
    }
    if (logTiny > logStep - logEighth) {
        return false;
    }
    // Unpacking: (code * 2^E + R) / 10^D is at most (maxCoded + 2^E) / 10^D
    if (std::max(std::log(maxCoded) - decimalScaleFactor * ln10, logStep) + ln2 > logLimit) {
        return false;
    }
    // Divided by the factor of its degree: the coefficient plus at most the error of the coded value
    // divided by the factor. Within the float range if the coefficients are (unpack<float>), with a
    // margin for the rounding.
    const double limit = r.maxAbs <= FLT_MAX / 2 ? FLT_MAX / 2 : DBL_MAX / 4;
    const double logError = std::log(codedError) - decimalScaleFactor * ln10 - std::log(r.minFactor);
    return logError <= std::log(limit) && r.maxAbs + std::exp(logError) <= limit;
}

// The codes of the smallest and the largest coded value y = (v * 10^D) * factor are within 0 and
// 2^bits - 1, computed as sc::pack (simple_packing) computes them
inline bool codesInRange(double ymin, double ymax, double referenceValue, int32_t binaryScaleFactor, int32_t bitsPerValue)
{
    const double divisor = sp::detail::sp_power<double>(-binaryScaleFactor, 2);
    const double limit = std::ldexp(1.0, bitsPerValue);
    const double lo = (ymin - referenceValue) * divisor + 0.5;
    const double hi = (ymax - referenceValue) * divisor + 0.5;
    return lo >= 0.0 && hi < limit;  // false for NaN
}

// The reference value (half the float range: the nearest smaller float of a negative minimum is
// further from zero) and the range of the scaled coefficients (a binary scale factor <= 127) fit
inline bool scaledRangeFits(const ScaledRange& r, const ScalingRequest& q)
{
    const double dd = q.bestPrecision ? 1.0 : sp::detail::sp_power<double>(q.decimalScaleFactor, 10);
    const double refLimit = 0.5 * (q.ibmReference ? ibm32Max() : ieee32Max());
    const double rangeLimit = std::ldexp(std::ldexp(1.0, q.bitsPerValue) - 1, 127);
    return isFiniteBits(r.min) && isFiniteBits(r.max) && std::fabs(dd * r.min) <= refLimit && std::fabs(dd * r.max) <= refLimit &&
           dd * (r.max - r.min) <= rangeLimit;
}

// The scaling of the packed coefficients, as legacy ecCodes chooses it: the reference value R, the
// binary scale factor E and the decimal scale factor D (s.bitsPerValue is not set). Ok only if the
// coefficients can be packed and unpacked with it. codedExtremes(d) returns the extremes
// (min, max) of the coded values (v * d) * factor, computed as sc::pack computes them (they differ
// from d * min and d * max in the last bits, and when a product is subnormal).
template <typename CodedExtremes>
ScalingResult chooseScaling(const ScaledRange& r, const ScalingRequest& q, CodedExtremes codedExtremes, sp::Scaling& s)
{
    s.referenceValue = 0;
    s.binaryScaleFactor = 0;
    s.decimalScaleFactor = q.bestPrecision ? 0 : q.decimalScaleFactor;

    if (!scaledRangeFits(r, q)) {
        return ScalingResult::TooLarge;
    }
    const double dd = q.bestPrecision ? 1.0 : sp::detail::sp_power<double>(q.decimalScaleFactor, 10);

    if (q.bestPrecision) {
        try {
            const sp::ReferenceFormat format = q.ibmReference ? sp::ReferenceFormat::IBM32 : sp::ReferenceFormat::IEEE32;
            const sp::Scaling b = sp::scaling(r.min, r.max, sp::Method::bestPrecision(q.bitsPerValue).referenceFormat(format));
            s.referenceValue = b.referenceValue;
            s.binaryScaleFactor = b.binaryScaleFactor;
            s.decimalScaleFactor = b.decimalScaleFactor;
        }
        catch (const std::exception&) {
            return ScalingResult::TooLarge;
        }
    }
    else {
        const std::optional<double> ref =
            sp::detail::nearest_smaller_value(dd * r.min, q.ibmReference ? sp::detail::FloatType::IBM32 : sp::detail::FloatType::IEEE32);
        if (!ref) {
            return ScalingResult::TooLarge;
        }
        std::optional<int64_t> e;
        try {
            e = sp::detail::get_binary_scale_factor(dd * r.max, *ref, q.bitsPerValue);
        }
        catch (const std::range_error&) {
            return ScalingResult::TooLarge;  // a binary scale factor above 127
        }
        if (!e) {
            return ScalingResult::Underflow;  // R = 0, E = 0
        }
        s.referenceValue = *ref;
        s.binaryScaleFactor = static_cast<int32_t>(*e);
    }

    // ECC-2393: packing and unpacking must stay finite and precise, and the codes in range
    const double d = sp::detail::sp_power<double>(s.decimalScaleFactor, 10);
    double ymin = r.min, ymax = r.max;
    if (s.decimalScaleFactor != 0) {
        codedExtremes(d, ymin, ymax);
    }
    const double maxCoded = std::max(std::fabs(r.min), std::fabs(r.max)) * d;
    const double codedError = std::min(std::ldexp(0.5, s.binaryScaleFactor), std::max(0.0, ymax - s.referenceValue));
    if (!decodable(r, maxCoded, s.binaryScaleFactor, s.decimalScaleFactor, codedError) ||
        !codesInRange(ymin, ymax, s.referenceValue, s.binaryScaleFactor, q.bitsPerValue)) {
        return ScalingResult::Undecodable;
    }
    return ScalingResult::Ok;
}

}  // namespace sc::detail
