// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The laplacian operator with the smallest expected packing error (ECC-2393).
//
// One pass over the coefficients gives the largest and the smallest packed coefficient of each
// degree n. With them the scaling that ecpack::spectral_complex::parameters chooses for an operator P is computed exactly
// in O(J) (chooseScaling below): the scaled extremes are max(hi(n) s(n)) and min(lo(n) s(n)) with
// the factors s(n) = (n(n + 1))^P, since a multiplication by a positive factor keeps the order.
// docs/laplacian_operator.md describes the method.
//
// The error to minimise is G(P) = log(step(P)) + log(W(P)) / 2 with step = 2^E / 10^D and
// W(P) = sum w(n) (n(n + 1))^(-2P). W falls with P, and the step is constant on intervals of P
// (it grows with P): only the largest operator of each step can be the minimum. The search starts
// at the minimum of F(P) = log(range(P)) + log(W(P)) / 2, the error with a continuous step, and
// visits the steps upwards and downwards. F bounds G from below, which ends the search.
//
// This needs a largest scaled coefficient that grows with P and a smallest one that falls: packed
// coefficients that are not all positive or all negative. Then the range and the step grow with P
// and F is convex. A real field always qualifies: its imaginary parts of m = 0 are zero. For other
// fields the range can have a dip (where the scaled coefficients are nearly equal) and the result
// is an operator that can be coded and is a local minimum, but not necessarily the smallest error.

#include "ecpack/spectral_complex/detail/OptimalOperator.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex/detail/Float.h"
#include "ecpack/simple.h"

namespace ecpack::spectral_complex::detail
{
namespace
{

// --- What ecpack::spectral_complex::parameters does with an operator (the scaling of legacy ecCodes and the checks of the
// library), computed from the extremes of each degree. The new algorithm keeps its own copy: the
// legacy algorithm (ecpack_spectral_complex.h) does not depend on it. The tests compare it with
// ecpack::spectral_complex::parameters (brute force over all GRIB1 operators). ---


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
bool decodable(const ScaledRange& r, double maxCoded, int32_t binaryScaleFactor, int32_t decimalScaleFactor, double codedError)
{
    const double ln2 = 0.69314718055994530942, ln10 = 2.30258509299404568402;
    const double logLimit = std::log(DBL_MAX / 4);
    if (!isFiniteBits(r.maxAbs * ecpack::simple::detail::sp_power<double>(decimalScaleFactor, 10))) {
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
// 2^bits - 1, computed as ecpack::spectral_complex::pack (ecpack_simple) computes them
bool codesInRange(double ymin, double ymax, double referenceValue, int32_t binaryScaleFactor, int32_t bitsPerValue)
{
    const double divisor = ecpack::simple::detail::sp_power<double>(-binaryScaleFactor, 2);
    const double limit = std::ldexp(1.0, bitsPerValue);
    const double lo = (ymin - referenceValue) * divisor + 0.5;
    const double hi = (ymax - referenceValue) * divisor + 0.5;
    return lo >= 0.0 && hi < limit;  // false for NaN
}

// The reference value (half the float range: the nearest smaller float of a negative minimum is
// further from zero) and the range of the scaled coefficients (a binary scale factor <= 127) fit
bool scaledRangeFits(const ScaledRange& r, const OptimalOperatorRequest& q)
{
    const double dd = q.bestPrecision ? 1.0 : ecpack::simple::detail::sp_power<double>(q.decimalScaleFactor, 10);
    const double refLimit = 0.5 * (q.ibmReference ? ibm32Max() : ieee32Max());
    const double rangeLimit = std::ldexp(std::ldexp(1.0, q.bitsPerValue) - 1, 127);
    return isFiniteBits(r.min) && isFiniteBits(r.max) && std::fabs(dd * r.min) <= refLimit && std::fabs(dd * r.max) <= refLimit &&
           dd * (r.max - r.min) <= rangeLimit;
}

// The scaling of the packed coefficients, as legacy ecCodes chooses it: the reference value R, the
// binary scale factor E and the decimal scale factor D (s.bitsPerValue is not set). Ok only if the
// coefficients can be packed and unpacked with it. codedExtremes(d) returns the extremes
// (min, max) of the coded values (v * d) * factor, computed as ecpack::spectral_complex::pack computes them (they differ
// from d * min and d * max in the last bits, and when a product is subnormal).
template <typename CodedExtremes>
ScalingResult chooseScaling(const ScaledRange& r, const OptimalOperatorRequest& q, CodedExtremes codedExtremes, ecpack::simple::Scaling& s)
{
    s.referenceValue = 0;
    s.binaryScaleFactor = 0;
    s.decimalScaleFactor = q.bestPrecision ? 0 : q.decimalScaleFactor;

    if (!scaledRangeFits(r, q)) {
        return ScalingResult::TooLarge;
    }
    const double dd = q.bestPrecision ? 1.0 : ecpack::simple::detail::sp_power<double>(q.decimalScaleFactor, 10);

    if (q.bestPrecision) {
        try {
            const ecpack::simple::ReferenceFormat format = q.ibmReference ? ecpack::simple::ReferenceFormat::IBM32 : ecpack::simple::ReferenceFormat::IEEE32;
            const ecpack::simple::Scaling b = ecpack::simple::scaling(r.min, r.max, ecpack::simple::Method::bestPrecision(q.bitsPerValue).referenceFormat(format));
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
            ecpack::simple::detail::nearest_smaller_value(dd * r.min, q.ibmReference ? ecpack::simple::detail::FloatType::IBM32 : ecpack::simple::detail::FloatType::IEEE32);
        if (!ref) {
            return ScalingResult::TooLarge;
        }
        std::optional<int64_t> e;
        try {
            e = ecpack::simple::detail::get_binary_scale_factor(dd * r.max, *ref, q.bitsPerValue);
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
    const double d = ecpack::simple::detail::sp_power<double>(s.decimalScaleFactor, 10);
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

// --- The search ---


// The packed degrees n = JS + 1 .. J, arrays indexed by n - JS - 1
struct Rows
{
    size_t count = 0;
    std::vector<double> hi, lo;        // the largest and the smallest packed coefficient of the degree
    std::vector<double> logHi, logLo;  // log of their absolute values (unused for a zero)
    std::vector<double> base;          // n(n + 1), as ecpack::spectral_complex::parameters computes it
    std::vector<double> x;             // log(n(n + 1))
    std::vector<double> w;             // the number of packed values with an error: 2n + 1
    double maxAbs = 0;                 // the largest absolute packed coefficient
    bool constant = true;              // all packed coefficients are equal
};

// For double or float coefficients (floats are converted to double)
template <typename Value>
Rows rowsOf(const Value* values, int64_t J, int64_t JS)
{
    Rows r;
    r.count = static_cast<size_t>(J - JS);
    r.hi.assign(r.count, -HUGE_VAL);
    r.lo.assign(r.count, HUGE_VAL);
    bool special = false;
    size_t i = 0;
    for (int64_t m = 0; m <= J; m++) {
        int64_t n = m;
        if (m <= JS) {
            i += 2 * static_cast<size_t>(JS - m + 1);
            n = JS + 1;
        }
        for (size_t j = static_cast<size_t>(n - JS - 1); j < r.count; j++, i += 2) {
            const double a = static_cast<double>(values[i]), b = static_cast<double>(values[i + 1]);
            special |= !isFiniteBits(a) || !isFiniteBits(b);
            r.hi[j] = std::max({ r.hi[j], a, b });
            r.lo[j] = std::min({ r.lo[j], a, b });
        }
    }
    if (special) {
        throw std::range_error("Spectral complex packing: a coefficient is NaN or infinite");
    }

    r.logHi.resize(r.count);
    r.logLo.resize(r.count);
    r.base.resize(r.count);
    r.x.resize(r.count);
    r.w.resize(r.count);
    for (size_t j = 0; j < r.count; j++) {
        const size_t n = static_cast<size_t>(JS) + 1 + j;
        r.base[j] = static_cast<double>(n * (n + 1));
        r.x[j] = std::log(r.base[j]);
        // n + 1 complex coefficients (m = 0..n); unpack sets the imaginary part of m = 0 to zero (a real field)
        r.w[j] = static_cast<double>(2 * n + 1);
        r.logHi[j] = r.hi[j] != 0 ? std::log(std::fabs(r.hi[j])) : 0.0;
        r.logLo[j] = r.lo[j] != 0 ? std::log(std::fabs(r.lo[j])) : 0.0;
        r.constant = r.constant && r.hi[j] == r.lo[j] && r.hi[j] == r.hi[0];
        r.maxAbs = std::max({ r.maxAbs, std::fabs(r.hi[j]), std::fabs(r.lo[j]) });
    }
    return r;
}

// log(W(P)) = log(sum w(n) (n(n + 1))^(-2P)), and the mean of x = log(n(n + 1)) with these weights
double logW(const Rows& r, double P, double* meanX = nullptr)
{
    // The largest term has the exponent 0 (x grows with n)
    const double top = -2 * P * (P >= 0 ? r.x.front() : r.x.back());
    double sum = 0, sumX = 0;
    for (size_t j = 0; j < r.count; j++) {
        const double e = r.w[j] * std::exp(-2 * P * r.x[j] - top);
        sum += e;
        sumX += e * r.x[j];
    }
    if (meanX) {
        *meanX = sumX / sum;
    }
    return top + std::log(sum);
}

// The scaled extremes max(hi(n) s(n)) and min(lo(n) s(n)) divided by exp(shift), the largest scaled
// absolute coefficient: no overflow for any P
struct Extremes
{
    double max = 0, min = 0, shift = -HUGE_VAL;
    size_t jmax = 0, jmin = 0;
};

Extremes extremes(const Rows& r, double P)
{
    Extremes e;
    for (size_t j = 0; j < r.count; j++) {
        if (r.hi[j] != 0)
            e.shift = std::max(e.shift, r.logHi[j] + P * r.x[j]);
        if (r.lo[j] != 0)
            e.shift = std::max(e.shift, r.logLo[j] + P * r.x[j]);
    }
    for (size_t j = 0; j < r.count; j++) {
        const double a = r.hi[j] != 0 ? std::copysign(std::exp(r.logHi[j] + P * r.x[j] - e.shift), r.hi[j]) : 0.0;
        const double b = r.lo[j] != 0 ? std::copysign(std::exp(r.logLo[j] + P * r.x[j] - e.shift), r.lo[j]) : 0.0;
        if (j == 0 || a > e.max) {
            e.max = a;
            e.jmax = j;
        }
        if (j == 0 || b < e.min) {
            e.min = b;
            e.jmin = j;
        }
    }
    return e;
}

// F(P) = log(range(P)) + log(W(P)) / 2: the log of the expected error if the step were continuous,
// up to a constant (-HUGE_VAL for a zero range)
double continuousError(const Rows& r, double P)
{
    const Extremes e = extremes(r, P);
    const double range = e.max - e.min;
    return range > 0 ? std::log(range) + e.shift + 0.5 * logW(r, P) : -HUGE_VAL;
}

// The derivative of F: the degree where the range grows minus the weighted mean degree of the error
double continuousSlope(const Rows& r, double P)
{
    const Extremes e = extremes(r, P);
    const double range = e.max - e.min;
    if (!(range > 0)) {
        return 0;
    }
    double meanX = 0;
    logW(r, P, &meanX);
    return (e.max * r.x[e.jmax] - e.min * r.x[e.jmin]) / range - meanX;
}

// What ecpack::spectral_complex::parameters does with an operator
struct Coding
{
    enum class State
    {
        Ok,
        TooLarge,  // a smaller operator is needed
        TooSmall   // a larger operator is needed
    };
    State state = State::TooLarge;
    // A scaling exists (Ok, or packing and unpacking would overflow or lose precision): logStep is
    // log(2^E / 10^D), and the step grows with P
    bool hasStep = false;
    double logStep = 0;
    bool underflow = false;  // ecpack::spectral_complex::parameters codes all coefficients as zero

    bool ok() const { return state == State::Ok; }
};
using State = Coding::State;

class Search
{
public:
    Search(const Rows& rows, const OptimalOperatorRequest& request) :
        r_(rows), q_(request), unitsPerOne_(static_cast<double>(request.unitsPerOne)),
        // 2^E / 10^D * (2^bits - 0.5) > range: the bound of the step from below
        logCodes_(std::log(std::ldexp(1.0, request.bitsPerValue) - 0.5)),
        factors_(rows.count)
    {
    }

    // The operator of k units, as ecCodes reads it from the message
    double operatorOf(int64_t k) const { return static_cast<double>(k) / unitsPerOne_; }

    // What ecpack::spectral_complex::parameters does with the operator of k units
    Coding coding(int64_t k) const
    {
        Coding c;
        const double P = operatorOf(k);
        ScaledRange range;
        for (size_t j = 0; j < r_.count; j++) {
            // The factor and its inverse (used by unpack) must be normal numbers
            const double s = std::pow(r_.base[j], P);
            if (!(s >= DBL_MIN)) {
                c.state = State::TooSmall;
                return c;
            }
            if (!(s <= 1.0 / DBL_MIN)) {
                return c;
            }
            factors_[j] = s;
            const double a = r_.hi[j] * s, b = r_.lo[j] * s;
            range.max = j == 0 ? a : std::max(range.max, a);
            range.min = j == 0 ? b : std::min(range.min, b);
        }
        range.maxAbs = r_.maxAbs;
        range.minFactor = std::min(factors_.front(), factors_.back());  // the factors grow or fall with n
        range.maxFactor = std::max(factors_.front(), factors_.back());

        if (!scaledRangeFits(range, q_)) {
            return c;
        }
        // Different coefficients with the same scaled value (the products underflow): not coded
        const double dd = q_.bestPrecision ? 1.0 : ecpack::simple::detail::sp_power<double>(q_.decimalScaleFactor, 10);
        if (!r_.constant && !(dd * range.max > dd * range.min)) {
            c.state = State::TooSmall;
            return c;
        }

        // The extremes of each degree give the extremes of the coded values (the products keep the order)
        const auto codedExtremes = [&](double d, double& ymin, double& ymax) {
            for (size_t j = 0; j < r_.count; j++) {
                const double a = (r_.hi[j] * d) * factors_[j], b = (r_.lo[j] * d) * factors_[j];
                ymax = j == 0 ? a : std::max(ymax, a);
                ymin = j == 0 ? b : std::min(ymin, b);
            }
        };
        ecpack::simple::Scaling s;
        const ScalingResult result = chooseScaling(range, q_, codedExtremes, s);
        if (result == ScalingResult::TooLarge) {
            return c;
        }
        if (result == ScalingResult::Underflow) {
            c.state = State::TooSmall;
            c.underflow = true;
            return c;
        }
        c.hasStep = true;
        c.logStep = s.binaryScaleFactor * std::log(2.0) - s.decimalScaleFactor * std::log(10.0);
        if (result == ScalingResult::Ok) {
            c.state = State::Ok;
        }
        else {
            // Undecodable: the factor of a degree is too small compared with the step
            c.state = P < 0 ? State::TooSmall : State::TooLarge;
        }
        return c;
    }

    int64_t run() const
    {
        const int64_t k0 = start();
        int64_t best = k0;
        double bestError = error(k0, coding(k0));
        walkUp(k0, best, bestError);
        walkDown(k0, best, bestError);
        return best;
    }

    // run() did not visit every step that could have a smaller error (see maxSteps)
    bool limited() const { return limited_; }

    // The better of the operators a and b (b only if it can be coded)
    int64_t better(int64_t a, int64_t b) const
    {
        const Coding ca = coding(a), cb = coding(b);
        return cb.ok() && (!ca.ok() || error(b, cb) < error(a, ca)) ? b : a;
    }

private:
    // G: the log of the expected error (up to a constant) with the step of the coding c
    double error(int64_t k, const Coding& c) const { return c.logStep + 0.5 * logW(r_, operatorOf(k)); }

    // A lower bound of G for the operator of k units
    double errorBound(int64_t k) const { return continuousError(r_, operatorOf(k)) - logCodes_; }

    // The operator, in units, where the convex function F has its minimum
    int64_t continuousOptimum() const
    {
        if (r_.count == 1) {
            return 0;  // F is constant
        }
        const auto slope = [&](int64_t k) { return continuousSlope(r_, operatorOf(k)); };
        int64_t a = -q_.maxUnits, b = q_.maxUnits;
        if (a == b || !(slope(a) < 0)) {
            return a;
        }
        if (slope(b) < 0) {
            return b;
        }
        while (b - a > 1) {
            const int64_t mid = a + (b - a) / 2;
            (slope(mid) < 0 ? a : b) = mid;
        }
        return continuousError(r_, operatorOf(a)) <= continuousError(r_, operatorOf(b)) ? a : b;
    }

    // An operator that can be coded, near the minimum of the continuous error. Throws if there is
    // none; 0 if the coefficients are too small for every operator.
    int64_t start() const
    {
        int64_t k = continuousOptimum();
        Coding c = coding(k);
        if (!c.ok()) {
            // The nearest operator that is not too large (or not too small)
            const bool tooLarge = c.state == State::TooLarge;
            const auto pred = [&](int64_t kk) { return coding(kk).state != c.state; };
            const std::optional<Found> f = seek(k, tooLarge ? -q_.maxUnits : q_.maxUnits, pred);
            if (f) {
                k = boundary(f->at, f->before, pred);
                c = coding(k);
            }
        }
        if (!c.ok()) {
            // Near the limits of the doubles and floats the operators that can be coded need not be
            // next to the minimum of the continuous error
            const std::optional<int64_t> scanned = scanForCodable(k);
            if (scanned) {
                return *scanned;
            }
            if (coding(0).underflow) {
                return 0;  // too small for every operator: ecpack::spectral_complex::parameters codes them all as zero
            }
            throw std::range_error("Spectral complex packing: the coefficients cannot be coded with any laplacian operator");
        }
        return k;
    }

    // The operators of a step: Ok (or, with undecodable, any with a scaling) and the step at most logStep
    auto withStep(double logStep, bool undecodable) const
    {
        return [this, logStep, undecodable](int64_t k) {
            const Coding c = coding(k);
            return (c.ok() || (undecodable && c.hasStep)) && c.logStep <= logStep;
        };
    }

    // Keeps k if its error is smaller than the best one
    void consider(int64_t k, const Coding& c, int64_t& best, double& bestError) const
    {
        if (c.ok()) {
            const double e = error(k, c);
            if (e < bestError) {
                bestError = e;
                best = k;
            }
        }
    }

    // The steps visited in each direction are limited to the number of binary scale factors
    // (-127..127). Without a decimal scale factor a field has no more steps than that. With
    // bestPrecision the steps 2^E / 10^D are much finer: for a field whose continuous error hardly
    // depends on the operator (a single packed degree) the search would visit thousands of them.
    static constexpr int maxSteps = 255;

    // The steps above k0: the largest operator of each, until the lower bound of the error exceeds
    // the best one. A step whose largest operator cannot be packed and unpacked (an overflow or a
    // loss of precision near the limits of the doubles and floats) is skipped, not the end.
    void walkUp(int64_t k0, int64_t& best, double& bestError) const
    {
        int64_t last = extend(k0, withStep(coding(k0).logStep, false));
        consider(last, coding(last), best, bestError);
        for (int steps = 0; last < q_.maxUnits; steps++) {
            if (steps == maxSteps) {
                limited_ = true;
                break;
            }
            const int64_t first = last + 1;
            const Coding c = coding(first);
            if (!c.hasStep || !(errorBound(first) < bestError)) {
                break;
            }
            last = extend(first, withStep(c.logStep, !c.ok()));
            consider(last, coding(last), best, bestError);
        }
    }

    // The steps below k0: the largest operator of each smaller step, until the lower bound of the
    // error exceeds the best one or no smaller step can be coded
    void walkDown(int64_t k0, int64_t& best, double& bestError) const
    {
        double logStep = coding(k0).logStep;
        int steps = 0;
        for (int64_t first = k0; first > -q_.maxUnits; steps++) {
            if (steps == maxSteps) {
                limited_ = true;
                break;
            }
            const auto below = [&](int64_t k) {
                const Coding c = coding(k);
                return (c.state == State::TooSmall && !c.hasStep) || (c.hasStep && c.logStep < logStep);
            };
            const std::optional<Found> f = seek(first, -q_.maxUnits, below);
            if (!f) {
                break;
            }
            const int64_t k = boundary(f->at, f->before, below);
            const Coding c = coding(k);
            if (!c.hasStep || !(errorBound(k) < bestError)) {
                break;
            }
            consider(k, c, best, bestError);
            logStep = c.logStep;
            first = k;
        }
    }

    // The operator with the smallest error among about 4200 operators that can be coded: evenly
    // spaced over all operators, and spaced by powers of two from both ends and from k0
    std::optional<int64_t> scanForCodable(int64_t k0) const
    {
        std::vector<int64_t> candidates;
        const int64_t n = 4096;
        for (int64_t i = 0; i <= n; i++) {
            candidates.push_back(-q_.maxUnits + static_cast<int64_t>(static_cast<double>(2 * q_.maxUnits) * static_cast<double>(i) / static_cast<double>(n)));
        }
        for (int64_t d = 1; d <= q_.maxUnits; d *= 2) {
            candidates.push_back(q_.maxUnits - d);
            candidates.push_back(-q_.maxUnits + d);
            if (k0 + d <= q_.maxUnits)
                candidates.push_back(k0 + d);
            if (k0 - d >= -q_.maxUnits)
                candidates.push_back(k0 - d);
        }
        std::optional<int64_t> best;
        double bestError = HUGE_VAL;
        for (int64_t k : candidates) {
            const Coding c = coding(k);
            if (c.ok() && (!best || error(k, c) < bestError)) {
                best = k;
                bestError = error(k, c);
            }
        }
        return best;
    }

    struct Found
    {
        int64_t at = 0;      // pred holds here
        int64_t before = 0;  // the last operator tried before, where it does not hold
    };

    // The first operator on the way from a (where pred does not hold) to limit, in growing steps,
    // for which pred holds
    template <typename Pred>
    static std::optional<Found> seek(int64_t a, int64_t limit, Pred pred)
    {
        const int64_t direction = limit >= a ? 1 : -1;
        for (int64_t step = 1; a != limit; step *= 2) {
            const int64_t b = (direction * (limit - a) <= step) ? limit : a + direction * step;
            if (pred(b)) {
                return Found{ b, a };
            }
            a = b;
        }
        return std::nullopt;
    }

    // pred holds at a and not at b: the last operator on the way from a to b for which it holds
    // (pred is expected to change once)
    template <typename Pred>
    static int64_t boundary(int64_t a, int64_t b, Pred pred)
    {
        while (b - a > 1 || a - b > 1) {
            const int64_t mid = a + (b - a) / 2;
            (pred(mid) ? a : b) = mid;
        }
        return a;
    }

    // pred holds at a: the last operator above a for which it still holds
    template <typename Pred>
    int64_t extend(int64_t a, Pred pred) const
    {
        const std::optional<Found> f = seek(a, q_.maxUnits, [&](int64_t k) { return !pred(k); });
        return f ? boundary(f->before, f->at, pred) : q_.maxUnits;
    }

    const Rows& r_;
    const OptimalOperatorRequest& q_;
    double unitsPerOne_;
    double logCodes_;
    mutable std::vector<double> factors_;  // the factors of the degrees, of the last coding()
    mutable bool limited_ = false;
};

template <typename Value>
int64_t optimalUnitsOf(const Value* values, int32_t truncation, int32_t subTruncation, const OptimalOperatorRequest& request)
{
    if (subTruncation >= truncation) {
        return 0;  // no packed coefficients
    }
    const Rows rows = rowsOf(values, truncation, subTruncation);
    const Search search(rows, request);
    if (rows.constant && search.coding(0).ok()) {
        return 0;  // a zero range: coded exactly
    }
    const int64_t best = search.run();
    if (!request.bestPrecision || !search.limited()) {
        return best;
    }
    // Not every step was visited: also the optimum for the same bits without a decimal scale factor,
    // whose steps are all visited
    OptimalOperatorRequest plain = request;
    plain.bestPrecision = false;
    plain.decimalScaleFactor = 0;
    try {
        return search.better(best, Search(rows, plain).run());
    }
    catch (const std::range_error&) {
        return best;
    }
}

}  // namespace

int64_t optimalOperatorUnits(const double* values, int32_t truncation, int32_t subTruncation, const OptimalOperatorRequest& request)
{
    return optimalUnitsOf(values, truncation, subTruncation, request);
}

int64_t optimalOperatorUnits(const float* values, int32_t truncation, int32_t subTruncation, const OptimalOperatorRequest& request)
{
    return optimalUnitsOf(values, truncation, subTruncation, request);
}

}  // namespace ecpack::spectral_complex::detail
