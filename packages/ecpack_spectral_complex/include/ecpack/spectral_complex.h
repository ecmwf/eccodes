// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack_spectral_complex: GRIB spectral complex packing of spherical harmonics coefficients.
//
// The coefficients of a triangular truncation J are ordered as in ecCodes: m = 0..J, then
// n = m..J, a real and an imaginary part each: (J + 1) * (J + 2) values. The coefficients of the
// sub-truncation JS (n <= JS) are stored unpacked, as 32-bit IEEE or IBM floats or 64-bit IEEE
// floats. All other coefficients are multiplied by (n(n + 1))^P, P being the laplacian operator,
// and packed with simple packing (packages/ecpack_simple): Y * 10^D = R + X * 2^E.
// The packed data are byte-identical to legacy ecCodes.
//
// The coefficients can be doubles or floats. Floats are converted to double exactly: the operator,
// the parameters and the packed data are those of the converted values. Unpacked floats are the
// unpacked doubles converted to float.
//
// Everything in ecpack/spectral_complex/detail (namespace ecpack::spectral_complex::detail) is internal.

#pragma once

#include <limits>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "ecpack/simple.h"
// ecpack::spectral_complex::version() for the users of this header
#include "ecpack/spectral_complex/version.h"  // IWYU pragma: export
#include "ecpack/spectral_complex/detail/Float.h"
#include "ecpack/spectral_complex/detail/Operator.h"

namespace ecpack::spectral_complex
{

// The format of the reference value of the packed coefficients: IEEE32 (GRIB2) or IBM32 (GRIB1)
using ReferenceFormat = ecpack::simple::ReferenceFormat;

// The truncation J and the sub-truncation JS (0 <= JS <= J) of a field. Only triangular
// truncations (J = K = M) are supported, as in ecCodes.
struct Layout
{
    int32_t truncation = 0;
    int32_t subTruncation = 0;
};

// The format of the unpacked coefficients (ecCodes key ieee_floats: 0 = IBM32, 1 = IEEE32, 2 = IEEE64)
enum class UnpackedFormat
{
    IEEE32,
    IEEE64,
    IBM32
};

// How the scaling of the packed coefficients is chosen
class Method
{
public:
    // The bits per value and the decimal scale factor are given; the reference value and the binary
    // scale factor follow (ecCodes: optimizeScaleFactor=0)
    static Method bits(int32_t bitsPerValue, int32_t decimalScaleFactor = 0) { return Method(false, bitsPerValue, decimalScaleFactor); }
    // The best use of the given bits per value: decimal and binary scale factor (optimizeScaleFactor=1)
    static Method bestPrecision(int32_t bitsPerValue) { return Method(true, bitsPerValue, 0); }

    // Returns a copy with the given format of the reference value (default IEEE32)
    Method referenceFormat(ReferenceFormat format) const
    {
        Method m = *this;
        m.referenceFormat_ = format;
        return m;
    }

    int32_t bitsPerValue() const { return bitsPerValue_; }
    bool isBestPrecision() const { return bestPrecision_; }
    // The decimal scale factor of Method::bits (0 for bestPrecision)
    int32_t decimalScaleFactor() const { return decimalScaleFactor_; }
    ReferenceFormat referenceFormat() const { return referenceFormat_; }

private:
    Method(bool bestPrecision, int32_t bitsPerValue, int32_t decimalScaleFactor) :
        bestPrecision_(bestPrecision), bitsPerValue_(bitsPerValue), decimalScaleFactor_(decimalScaleFactor)
    {
    }

    bool bestPrecision_;
    int32_t bitsPerValue_;
    int32_t decimalScaleFactor_;
    ReferenceFormat referenceFormat_ = ReferenceFormat::IEEE32;
};

// Everything needed to pack and unpack a field. ecpack::spectral_complex::parameters fills it in for packing; to unpack
// a message, fill it in from the keys of the message.
struct Parameters
{
    Layout layout;
    // The laplacian operator P as the message stores it (GRIB1 and GRIB2 round it)
    double laplacianOperator = 0;
    // The simple packing of the scaled coefficients (reference value, binary and decimal scale
    // factor, bits per value)
    ecpack::simple::Scaling scaling;
    // The format of the unpacked coefficients (value-initialised: IEEE32)
    UnpackedFormat unpackedFormat{};
    // ECMWF GRIBEX bug: the last unpacked coefficient of each m is stored scaled (ecCodes key
    // GRIBEXShBugPresent)
    bool gribexShBug = false;
    // The scaled coefficients are too close to each other for any binary scale factor >= -127 (an
    // underflow): legacy ecCodes then codes them all as 0 with R = 0 and E = 0 (only for packing)
    bool zeroCodes = false;
};

namespace detail
{

[[noreturn]] inline void invalid(const std::string& what)
{
    throw std::invalid_argument("Spectral complex packing: " + what);
}

inline void checkLayout(const Layout& layout)
{
    if (layout.truncation < 0 || layout.truncation > 65535 * 64) {
        invalid("the truncation " + std::to_string(layout.truncation) + " is out of range");
    }
    if (layout.subTruncation < 0 || layout.subTruncation > layout.truncation) {
        invalid("the sub-truncation " + std::to_string(layout.subTruncation) + " must be between 0 and the truncation " +
                std::to_string(layout.truncation));
    }
}

inline size_t bytesOf(UnpackedFormat format)
{
    return format == UnpackedFormat::IEEE64 ? 8 : 4;
}

// The coefficients are doubles or floats
template <typename Value>
constexpr void checkValueType()
{
    static_assert(std::is_same<Value, double>::value || std::is_same<Value, float>::value, "spectral complex packing: the values are double or float");
}

inline void checkCount(const char* what, size_t count, size_t expected)
{
    if (count != expected) {
        invalid(std::string(what) + ": " + std::to_string(count) + " values, the truncation needs " + std::to_string(expected));
    }
}

// The decimal scale factor D must fit the 16 bits of GRIB and 10^D must be a normal number (not
// zero, subnormal or infinite): throws std::invalid_argument otherwise. Checked before 10^D is
// computed, which takes |D| multiplications.
inline void checkDecimalScaleFactor(int32_t decimalScaleFactor)
{
    ecpack::simple::detail::checkRange("decimal scale factor", decimalScaleFactor, -ecpack::simple::detail::maxScaleFactor, ecpack::simple::detail::maxScaleFactor);
    if (decimalScaleFactor < DBL_MIN_10_EXP || decimalScaleFactor > DBL_MAX_10_EXP) {
        invalid("the decimal scale factor " + std::to_string(decimalScaleFactor) + " is out of range (10^D must be between 1e" +
                std::to_string(DBL_MIN_10_EXP) + " and 1e" + std::to_string(DBL_MAX_10_EXP) + ")");
    }
}

// The factors (n(n + 1))^P of the packed degrees n > JS and their inverses (unpacking multiplies by
// them) must be normal numbers: throws std::range_error otherwise. An infinite factor times a zero
// coefficient is NaN, and the inverse of a subnormal factor is infinite.
inline void checkFactors(const std::vector<double>& scals, int32_t subTruncation, double laplacianOperator)
{
    for (size_t n = static_cast<size_t>(subTruncation) + 1; n < scals.size(); n++) {
        // NaN (an operator that is NaN) from the bits: not folded away by -ffast-math in consumer code
        if (!isFiniteBits(scals[n]) || !(scals[n] >= DBL_MIN && scals[n] <= 1.0 / DBL_MIN)) {
            throw std::range_error("Spectral complex packing: the laplacian operator " + std::to_string(laplacianOperator) +
                                   " is out of range (the factor of the degree " + std::to_string(n) + " or its inverse is not a normal number)");
        }
    }
}

// Packing multiplies a coefficient by 10^D before the factor (as legacy ecCodes), and unpacking
// divides (code * 2^E + R) / 10^D by the factor of its degree: both must stay finite and precise,
// also for a degree with a small factor. maxAbs: the largest absolute packed coefficient; maxCoded:
// the largest absolute scaled coefficient times 10^D; minFactor, maxFactor: the smallest and the
// largest factor of the packed degrees; codedError: the largest error of a coded value,
// min(2^E / 2, ymax - R) (a value closer to R than half a step gets the code 0).
inline bool decodable(double maxAbs, double maxCoded, double minFactor, double maxFactor, int32_t binaryScaleFactor, int32_t decimalScaleFactor,
                      double codedError)
{
    const double ln2 = 0.69314718055994530942, ln10 = 2.30258509299404568402;
    const double logLimit = std::log(DBL_MAX / 4);
    if (!isFiniteBits(maxAbs * ecpack::simple::detail::sp_power<double>(decimalScaleFactor, 10))) {
        return false;  // packing: the coefficient times 10^D
    }
    // The step 2^E / 10^D in the units of the coefficients
    const double logStep = binaryScaleFactor * ln2 - decimalScaleFactor * ln10;
    // A subnormal intermediate has an absolute error of up to 2^-1075: v * 10^D (packing, then times
    // the factor) and (code * 2^E + R) / 10^D (unpacking, then divided by the factor) must stay
    // precise to an eighth of the step
    const double logTiny = -1075 * ln2, logEighth = 3 * ln2;
    if (decimalScaleFactor != 0 && logTiny + std::log(maxFactor) > binaryScaleFactor * ln2 - logEighth) {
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
    const double limit = maxAbs <= FLT_MAX / 2 ? FLT_MAX / 2 : DBL_MAX / 4;
    const double logError = std::log(codedError) - decimalScaleFactor * ln10 - std::log(minFactor);
    return logError <= std::log(limit) && maxAbs + std::exp(logError) <= limit;
}

// The codes of the smallest and the largest coded value y = (v * 10^D) * factor are within 0 and
// 2^bits - 1, computed as ecpack::spectral_complex::pack (ecpack_simple) computes them
inline bool codesInRange(double ymin, double ymax, double referenceValue, int32_t binaryScaleFactor, int32_t bitsPerValue)
{
    const double divisor = ecpack::simple::detail::sp_power<double>(-binaryScaleFactor, 2);
    const double limit = std::ldexp(1.0, bitsPerValue);
    const double lo = (ymin - referenceValue) * divisor + 0.5;
    const double hi = (ymax - referenceValue) * divisor + 0.5;
    return lo >= 0.0 && hi < limit;  // false for NaN
}

// ECC-2393: throws std::range_error unless the coefficients can be packed and unpacked with the
// scaling: packing and unpacking must stay finite and precise (decodable), and the codes that
// ecpack::spectral_complex::pack computes, (v * 10^D) * factor, must be in range. min and max are the extremes of
// v * factor, from which the scaling was chosen as legacy ecCodes does: 10^D * (v * factor) differs
// from the coded values in the last bits, and when a product is subnormal.
template <typename Value>
void checkPackable(const Value* values, int32_t J, int32_t JS, const std::vector<double>& scals, double min, double max,
                   const ecpack::simple::Scaling& scaling, double laplacianOperator)
{
    // Calls f(v, factor) for every packed coefficient
    const auto forEachPacked = [&](auto f) {
        size_t i = 0;
        for (int32_t m = 0; m <= J; m++) {
            int32_t n = m;
            if (m <= JS) {
                i += 2 * static_cast<size_t>(JS - m + 1);
                n = JS + 1;
            }
            for (; n <= J; n++, i += 2) {
                f(static_cast<double>(values[i]), scals[n]);
                f(static_cast<double>(values[i + 1]), scals[n]);
            }
        }
    };

    // The factors grow or fall with n
    const double factor1 = scals[static_cast<size_t>(JS) + 1], factor2 = scals[static_cast<size_t>(J)];
    const double minFactor = std::min(factor1, factor2), maxFactor = std::max(factor1, factor2);

    // The extremes of the coded values, as ecpack::spectral_complex::pack computes them
    const double d = ecpack::simple::detail::sp_power<double>(scaling.decimalScaleFactor, 10);
    double ymin = min, ymax = max;
    if (scaling.decimalScaleFactor != 0) {
        bool first = true;
        forEachPacked([&](double v, double factor) {
            const double y = (v * d) * factor;
            ymin = (first || y < ymin) ? y : ymin;
            ymax = (first || y > ymax) ? y : ymax;
            first = false;
        });
    }
    const double maxCoded = std::max(std::fabs(min), std::fabs(max)) * d;
    const double codedError = std::min(std::ldexp(0.5, scaling.binaryScaleFactor), std::max(0.0, ymax - scaling.referenceValue));

    // The largest absolute packed coefficient: an upper bound, |v| <= |v * factor| / minFactor, is
    // enough if the check passes with it (the check gets stricter with a larger value). Only
    // otherwise the coefficients are scanned.
    double maxAbs = std::max(std::fabs(min), std::fabs(max)) / minFactor * (1 + 4 * DBL_EPSILON);
    const auto passes = [&] {
        return decodable(maxAbs, maxCoded, minFactor, maxFactor, scaling.binaryScaleFactor, scaling.decimalScaleFactor, codedError);
    };
    if (!(maxAbs <= FLT_MAX / 2 && passes())) {
        maxAbs = 0;
        forEachPacked([&](double v, double) { maxAbs = std::max(maxAbs, std::fabs(v)); });
    }
    if (!passes() || !codesInRange(ymin, ymax, scaling.referenceValue, scaling.binaryScaleFactor, scaling.bitsPerValue)) {
        throw std::range_error("Spectral complex packing: the coefficients cannot be packed and unpacked with the laplacian operator " +
                               std::to_string(laplacianOperator) + " (an intermediate value or a decoded value overflows or is not precise)");
    }
}

// (n(n + 1))^P for n = 0..J (0 for n = 0), as legacy ecCodes packs
inline std::vector<double> packingFactors(int32_t truncation, double laplacianOperator)
{
    std::vector<double> scals(static_cast<size_t>(truncation) + 1);
    scals[0] = 0;
    for (size_t n = 1; n < scals.size(); n++) {
        scals[n] = std::pow(static_cast<double>(n * (n + 1)), laplacianOperator);
    }
    return scals;
}

// 1 / (n(n + 1))^P in the precision T, as legacy ecCodes unpacks
template <typename T>
std::vector<T> unpackingFactors(int32_t truncation, T laplacianOperator)
{
    std::vector<T> scals(static_cast<size_t>(truncation) + 1);
    scals[0] = 0;
    for (size_t n = 1; n < scals.size(); n++) {
        const T operat = static_cast<T>(std::pow(static_cast<double>(n * (n + 1)), static_cast<double>(laplacianOperator)));
        scals[n] = operat != 0 ? static_cast<T>(1.0 / operat) : T(0);
    }
    return scals;
}

inline ecpack::simple::Scaling codeScaling(int32_t bitsPerValue)
{
    ecpack::simple::Scaling s;
    s.referenceValue = 0;
    s.binaryScaleFactor = 0;
    s.decimalScaleFactor = 0;
    s.bitsPerValue = bitsPerValue;
    return s;
}

}  // namespace detail

// The number of coefficients of a layout: (J + 1) * (J + 2)
inline size_t valueCount(const Layout& layout)
{
    detail::checkLayout(layout);
    const size_t j = static_cast<size_t>(layout.truncation);
    return (j + 1) * (j + 2);
}

// The number of unpacked coefficients: (JS + 1) * (JS + 2), or all if JS = J
inline size_t unpackedCount(const Layout& layout)
{
    detail::checkLayout(layout);
    if (layout.subTruncation == layout.truncation) {
        return valueCount(layout);
    }
    const size_t js = static_cast<size_t>(layout.subTruncation);
    return (js + 1) * (js + 2);
}

// The number of packed coefficients
inline size_t packedCount(const Layout& layout)
{
    return valueCount(layout) - unpackedCount(layout);
}

// The size in bytes of the packed data: the unpacked coefficients, then the packed ones
inline size_t packedSize(const Parameters& p)
{
    const size_t unpacked = unpackedCount(p.layout) * detail::bytesOf(p.unpackedFormat);
    if (p.layout.subTruncation == p.layout.truncation) {
        return unpacked;
    }
    return unpacked + ecpack::simple::packedSize(packedCount(p.layout), detail::codeScaling(p.scaling.bitsPerValue));
}

// The laplacian operator that legacy ecCodes computes for a field (see detail/Operator.h).
// Value: double or float.
template <typename Value>
double laplacianOperator(const Value* values, size_t count, const Layout& layout)
{
    detail::checkValueType<Value>();
    detail::checkCount("laplacianOperator", count, valueCount(layout));
    return detail::laplacianOperator(values, layout.truncation, layout.subTruncation);
}

template <typename Value>
double laplacianOperator(const std::vector<Value>& values, const Layout& layout)
{
    return laplacianOperator(values.data(), values.size(), layout);
}

// The parameters to pack a field with the given laplacian operator (as the message will store it).
// Throws std::range_error if the scaled coefficients cannot be coded (their reference value or
// their range is too large, a factor (n(n + 1))^P or its inverse is not a normal number, or packing
// or unpacking would overflow, see detail::decodable),
// std::invalid_argument for invalid arguments (also a decimal scale factor D beyond 16 bits or
// with a 10^D that is not a normal number).
// Value: double or float.
template <typename Value>
Parameters parameters(const Value* values, size_t count, const Layout& layout, double laplacianOperator, const Method& method,
                      UnpackedFormat unpackedFormat = UnpackedFormat::IEEE32, bool gribexShBug = false)
{
    detail::checkValueType<Value>();
    detail::checkCount("parameters", count, valueCount(layout));
    ecpack::simple::detail::checkRange("bits per value", method.bitsPerValue(), 1, ecpack::simple::detail::maxEncodingBitsPerValue);
    detail::checkDecimalScaleFactor(method.isBestPrecision() ? 0 : method.decimalScaleFactor());

    Parameters p;
    p.layout = layout;
    p.laplacianOperator = laplacianOperator;
    p.unpackedFormat = unpackedFormat;
    p.gribexShBug = gribexShBug;
    p.scaling.bitsPerValue = method.bitsPerValue();
    p.scaling.decimalScaleFactor = method.isBestPrecision() ? 0 : method.decimalScaleFactor();
    p.scaling.binaryScaleFactor = 0;
    p.scaling.referenceValue = 0;

    const int32_t J = layout.truncation;
    const int32_t JS = layout.subTruncation;
    if (JS == J) {
        return p;  // no packed coefficients
    }

    // The range of the scaled packed coefficients (without the decimal scaling, as legacy ecCodes)
    const std::vector<double> scals = detail::packingFactors(J, laplacianOperator);
    detail::checkFactors(scals, JS, laplacianOperator);
    double min = 0;
    double max = 0;
    bool first = true;
    bool special = false;  // NaN or infinity: legacy ecCodes ignores NaN in the range and codes garbage; an error here
    size_t i = 0;
    for (int32_t m = 0; m <= J; m++) {
        int32_t n = m;
        if (m <= JS) {
            i += 2 * static_cast<size_t>(JS - m + 1);
            n = JS + 1;
        }
        for (; n <= J; n++) {
            for (int k = 0; k < 2; k++) {
                // NaN or infinity in the input, from the bits of the value loaded from memory: not folded
                // away by -ffast-math (a test of the product could be: the compiler may assume that a
                // fast-math multiplication gives no NaN)
                const double x = static_cast<double>(values[i++]);
                special |= !detail::isFiniteBits(x);
                const double v = x * scals[n];
                if (first) {
                    min = max = v;
                    first = false;
                }
                if (v > max)
                    max = v;
                if (v < min)
                    min = v;
            }
        }
    }

    // ECC-2393: the scaled coefficients must be codable (reference value and binary scale factor)
    const bool ibm = method.referenceFormat() == ReferenceFormat::IBM32;
    const int32_t bpv = method.bitsPerValue();
    {
        const double dd = method.isBestPrecision() ? 1.0 : ecpack::simple::detail::sp_power<double>(method.decimalScaleFactor(), 10);
        const double refLimit = 0.5 * (ibm ? detail::ibm32Max() : detail::ieee32Max());
        const double rangeLimit = std::ldexp(ecpack::simple::detail::sp_power<double>(bpv, 2) - 1, 127);
        if (special || !detail::isFiniteBits(min) || !detail::isFiniteBits(max) || std::fabs(dd * min) > refLimit || std::fabs(dd * max) > refLimit ||
            dd * (max - min) > rangeLimit) {
            throw std::range_error("Spectral complex packing: the scaled values are out of range (min " + std::to_string(dd * min) + ", max " +
                                   std::to_string(dd * max) + ", laplacian operator " + std::to_string(laplacianOperator) + ")");
        }
    }

    if (method.isBestPrecision()) {
        // The optimiser may choose a decimal scale factor with which the reference value is beyond the
        // float range (legacy ecCodes: "unable to find nearest_smaller_value"): the coefficients cannot be coded
        ecpack::simple::Scaling s;
        try {
            s = ecpack::simple::scaling(min, max, ecpack::simple::Method::bestPrecision(bpv).referenceFormat(method.referenceFormat()));
        }
        catch (const std::runtime_error& e) {
            throw std::range_error("Spectral complex packing: the scaled values cannot be coded with the best precision (min " + std::to_string(min) +
                                   ", max " + std::to_string(max) + ", laplacian operator " + std::to_string(laplacianOperator) + "): " + e.what());
        }
        p.scaling.referenceValue = s.referenceValue;
        p.scaling.binaryScaleFactor = s.binaryScaleFactor;
        p.scaling.decimalScaleFactor = s.decimalScaleFactor;
        detail::checkPackable(values, J, JS, scals, min, max, p.scaling, laplacianOperator);
        return p;
    }

    const double d = ecpack::simple::detail::sp_power<double>(method.decimalScaleFactor(), 10);
    const std::optional<double> ref = ecpack::simple::detail::nearest_smaller_value(d * min, ibm ? ecpack::simple::detail::FloatType::IBM32 : ecpack::simple::detail::FloatType::IEEE32);
    if (!ref) {
        throw std::range_error("Spectral complex packing: no reference value for " + std::to_string(d * min));
    }
    const std::optional<int64_t> e = ecpack::simple::detail::get_binary_scale_factor(d * max, *ref, bpv);
    if (!e) {
        p.zeroCodes = true;  // underflow: R = 0, E = 0, all codes 0
        return p;
    }
    p.scaling.referenceValue = *ref;
    p.scaling.binaryScaleFactor = static_cast<int32_t>(*e);
    detail::checkPackable(values, J, JS, scals, min, max, p.scaling, laplacianOperator);
    return p;
}

template <typename Value>
Parameters parameters(const std::vector<Value>& values, const Layout& layout, double laplacianOperator, const Method& method,
                      UnpackedFormat unpackedFormat = UnpackedFormat::IEEE32, bool gribexShBug = false)
{
    return parameters(values.data(), values.size(), layout, laplacianOperator, method, unpackedFormat, gribexShBug);
}

// Packs the count = valueCount(layout) coefficients into packedSize(p) bytes of output.
// Value: double or float.
template <typename Value>
void pack(const Value* values, size_t count, const Parameters& p, uint8_t* output, size_t capacity)
{
    detail::checkValueType<Value>();
    detail::checkCount("pack", count, valueCount(p.layout));
    const size_t size = packedSize(p);
    if (capacity < size) {
        throw std::length_error("Spectral complex packing: the output buffer is too small (" + std::to_string(capacity) + " bytes, " +
                                std::to_string(size) + " bytes are needed)");
    }
    const int32_t J = p.layout.truncation;
    const int32_t JS = p.layout.subTruncation;
    const size_t bytes = detail::bytesOf(p.unpackedFormat);
    const double d = ecpack::simple::detail::sp_power<double>(p.scaling.decimalScaleFactor, 10);

    if (JS == J) {
        // Everything unpacked: IEEE floats converted by the compiler (as legacy ecCodes, also for GRIB1)
        for (size_t i = 0; i < count; i++) {
            const double v = static_cast<double>(values[i]) * d;
            if (bytes == 4) {
                if (std::fabs(v) > static_cast<double>(std::numeric_limits<float>::max())) {
                    throw std::range_error("Spectral complex packing: the number " + std::to_string(v) + " cannot be coded as an IEEE float");
                }
                const float f = static_cast<float>(v);
                uint32_t bits = 0;
                std::memcpy(&bits, &f, sizeof bits);
                detail::storeBigEndian32(output + 4 * i, bits);
            }
            else {
                detail::storeBigEndian64(output + 8 * i, detail::ieee64Code(v));
            }
        }
        return;
    }

    const std::vector<double> scals = detail::packingFactors(J, p.laplacianOperator);
    // After an underflow legacy ecCodes scales with d = 0: also the coefficients of the GRIBEX bug
    const double dScaled = p.zeroCodes ? 0.0 : d;
    auto storeUnpacked = [&](uint8_t* out, double v) {
        if (p.unpackedFormat == UnpackedFormat::IEEE32)
            detail::storeBigEndian32(out, detail::ieee32Code(v));
        else if (p.unpackedFormat == UnpackedFormat::IBM32)
            detail::storeBigEndian32(out, detail::ibm32Code(v));
        else
            detail::storeBigEndian64(out, detail::ieee64Code(v));
    };

    std::vector<double> scaled;
    scaled.reserve(packedCount(p.layout));
    uint8_t* h = output;
    size_t i = 0;
    for (int32_t m = 0; m <= J; m++) {
        int32_t n = m;
        if (m <= JS) {
            for (; n <= JS; n++) {
                for (int k = 0; k < 2; k++) {
                    double v = static_cast<double>(values[i++]);
                    if (p.gribexShBug && n == JS)
                        v = (v * dScaled) * scals[n];
                    storeUnpacked(h, v);
                    h += bytes;
                }
            }
        }
        for (; n <= J; n++) {
            scaled.push_back((static_cast<double>(values[i++]) * d) * scals[n]);
            scaled.push_back((static_cast<double>(values[i++]) * d) * scals[n]);
        }
    }

    const size_t unpacked = static_cast<size_t>(h - output);
    if (p.zeroCodes) {
        std::memset(output + unpacked, 0, size - unpacked);
        return;
    }
    ecpack::simple::Scaling s = p.scaling;
    s.decimalScaleFactor = 0;  // the decimal scaling is in the scaled values (as legacy ecCodes scales them)
    ecpack::simple::pack(scaled.data(), scaled.size(), s, output + unpacked, capacity - unpacked);
}

template <typename Value>
std::vector<uint8_t> pack(const std::vector<Value>& values, const Parameters& p)
{
    std::vector<uint8_t> output(packedSize(p));
    pack(values.data(), values.size(), p, output.data(), output.size());
    return output;
}

// Unpacks the count = valueCount(layout) coefficients from data (at least packedSize(p) bytes).
// Floats are the unpacked doubles converted to float, as ecCodes returns them (codes_get_float_array).
template <typename Value>
void unpack(const uint8_t* data, size_t size, const Parameters& p, Value* values, size_t count)
{
    static_assert(std::is_floating_point<Value>::value, "spectral complex packing unpacks floating-point values");
    detail::checkCount("unpack", count, valueCount(p.layout));
    if constexpr (!std::is_same<Value, double>::value) {
        const std::unique_ptr<double[]> d(new double[count]);  // not zeroed: every value is written
        unpack(data, size, p, d.get(), count);
        for (size_t i = 0; i < count; i++)
            values[i] = static_cast<Value>(d[i]);
        return;
    }
    const size_t needed = packedSize(p);
    if (size < needed) {
        throw std::length_error("Spectral complex packing: the packed data are too small (" + std::to_string(size) + " bytes, " +
                                std::to_string(needed) + " bytes are needed)");
    }
    const int32_t J = p.layout.truncation;
    const int32_t JS = p.layout.subTruncation;
    const size_t bytes = detail::bytesOf(p.unpackedFormat);

    if (JS == J) {
        const Value d = ecpack::simple::detail::sp_power<Value>(-p.scaling.decimalScaleFactor, 10);
        for (size_t i = 0; i < count; i++) {
            if (bytes == 4) {
                const uint32_t bits = detail::loadBigEndian32(data + 4 * i);
                float f = 0;
                std::memcpy(&f, &bits, sizeof f);
                values[i] = static_cast<Value>(f);
            }
            else {
                values[i] = static_cast<Value>(detail::ieee64Value(detail::loadBigEndian64(data + 8 * i)));
            }
            if (d != 0)
                values[i] *= d;
        }
        return;
    }

    auto loadUnpacked = [&](const uint8_t* in) -> double {
        if (p.unpackedFormat == UnpackedFormat::IEEE32)
            return detail::ieee32Value(detail::loadBigEndian32(in));
        if (p.unpackedFormat == UnpackedFormat::IBM32)
            return detail::ibm32Value(detail::loadBigEndian32(in));
        return detail::ieee64Value(detail::loadBigEndian64(in));
    };

    const std::vector<Value> scals = detail::unpackingFactors<Value>(J, static_cast<Value>(p.laplacianOperator));
    const Value d = ecpack::simple::detail::sp_power<Value>(-p.scaling.decimalScaleFactor, 10);
    const Value s = ecpack::simple::detail::sp_power<Value>(p.scaling.binaryScaleFactor, 2);
    const Value ref = static_cast<Value>(p.scaling.referenceValue);

    // The codes of the packed coefficients go to the end of the output; the coefficients are then
    // written from the front. A coefficient is never written after the code it overwrites is read:
    // the k-th packed coefficient is written at most at unpacked + k, where its code is.
    const size_t unpacked = unpackedCount(p.layout);
    ecpack::simple::unpack(data + unpacked * bytes, size - unpacked * bytes, detail::codeScaling(p.scaling.bitsPerValue), values + unpacked,
                           count - unpacked);

    const uint8_t* h = data;
    size_t i = 0;
    size_t j = unpacked;
    for (int32_t m = 0; m <= J; m++) {
        int32_t n = m;
        if (m <= JS) {
            for (; n <= JS; n++) {
                for (int k = 0; k < 2; k++) {
                    Value v = static_cast<Value>(loadUnpacked(h));
                    h += bytes;
                    if (p.gribexShBug && n == JS)
                        v *= scals[n];  // stored scaled (GRIBEX bug)
                    values[i++] = v;
                }
            }
        }
        for (; n <= J; n++) {
            const Value c1 = values[j++];
            values[i++] = d * static_cast<Value>((c1 * s) + ref) * scals[n];
            const Value c2 = values[j++];
            values[i++] = d * static_cast<Value>((c2 * s) + ref) * scals[n];
            if (m == 0)
                values[i - 1] = 0;  // the imaginary part of m = 0 is 0 (a real field)
        }
    }
}

template <typename Value>
std::vector<Value> unpack(const std::vector<uint8_t>& data, const Parameters& p)
{
    std::vector<Value> values(valueCount(p.layout));
    unpack(data.data(), data.size(), p, values.data(), values.size());
    return values;
}

}  // namespace ecpack::spectral_complex
