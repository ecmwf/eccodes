// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The laplacian operator with the smallest expected packing error (ECC-2393).
//
// One pass over the coefficients gives the largest and the smallest packed coefficient of each
// degree n. With them the scaling that sc::parameters chooses for an operator P is computed exactly
// in O(J): the scaled extremes are max(hi(n) * s(n)) and min(lo(n) * s(n)) with the factors
// s(n) = (n(n + 1))^P, since a multiplication by a positive factor keeps the order.
//
// The error to minimise is G(P) = log(step(P)) + log(W(P)) / 2 with step = 2^E / 10^D and
// W(P) = sum w(n) (n(n + 1))^(-2P). W falls with P, and the step is constant on intervals of P
// (it grows with P): only the largest operator of each step can be the minimum. The search starts
// at the minimum of F(P) = log(range(P)) + log(W(P)) / 2, the error with a continuous step. F bounds
// G from below, which ends the search.
//
// This needs a largest scaled coefficient that grows with P and a smallest one that falls: packed
// coefficients that are not all positive or all negative. Then the range and the step grow with P
// and F is convex. A real field always qualifies: its imaginary parts of m = 0 are zero. For other
// fields the range can have a dip (where the scaled coefficients are nearly equal) and the result
// is an operator that can be coded and is a local minimum, but not necessarily the smallest error.

#include "spectral_complex/detail/OptimalOperator.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "simple_packing/simple_packing.h"
#include "spectral_complex/detail/Float.h"
#include "spectral_complex/spectral_complex.h"

namespace sc::detail
{
namespace
{

// The packed degrees n = first..last (JS + 1 .. J), arrays indexed by n - first
struct Rows
{
    int64_t first = 0;
    size_t count = 0;
    std::vector<double> hi, lo;        // the largest and the smallest packed coefficient of the degree
    std::vector<double> logHi, logLo;  // log of their absolute values (unused for a zero)
    std::vector<double> base;          // n(n + 1), as sc::parameters computes it
    std::vector<double> x;             // log(n(n + 1))
    std::vector<double> w;             // the number of packed values with an error: 2n + 1
    double maxAbs = 0;                 // the largest absolute packed coefficient
    bool constant = true;              // all packed coefficients are equal
};

Rows rowsOf(const double* values, int64_t J, int64_t JS)
{
    Rows r;
    r.first = JS + 1;
    r.count = static_cast<size_t>(J - JS);
    r.hi.resize(r.count);
    r.lo.resize(r.count);
    bool special = false;
    size_t i = 0;
    for (int64_t m = 0; m <= J; m++) {
        int64_t n = m;
        if (m <= JS) {
            i += 2 * static_cast<size_t>(JS - m + 1);
            n = JS + 1;
        }
        double* hi = r.hi.data();
        double* lo = r.lo.data();
        const size_t end = static_cast<size_t>(J - r.first);
        if (m == 0) {
            // m = 0 has a coefficient of every packed degree
            for (size_t j = static_cast<size_t>(n - r.first); j <= end; j++, i += 2) {
                const double a = values[i], b = values[i + 1];
                special |= !isFiniteBits(a) || !isFiniteBits(b);
                hi[j] = a > b ? a : b;
                lo[j] = a < b ? a : b;
            }
        }
        else {
            for (size_t j = static_cast<size_t>(n - r.first); j <= end; j++, i += 2) {
                const double a = values[i], b = values[i + 1];
                special |= !isFiniteBits(a) || !isFiniteBits(b);
                const double mx = a > b ? a : b, mn = a < b ? a : b;
                hi[j] = mx > hi[j] ? mx : hi[j];
                lo[j] = mn < lo[j] ? mn : lo[j];
            }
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
        const size_t n = static_cast<size_t>(r.first) + j;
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
    double max = 0, min = 0, shift = 0;
    size_t jmax = 0, jmin = 0;
};

Extremes extremes(const Rows& r, double P)
{
    Extremes e;
    bool any = false;
    for (size_t j = 0; j < r.count; j++) {
        if (r.hi[j] != 0) {
            const double l = r.logHi[j] + P * r.x[j];
            e.shift = (!any || l > e.shift) ? l : e.shift;
            any = true;
        }
        if (r.lo[j] != 0) {
            const double l = r.logLo[j] + P * r.x[j];
            e.shift = (!any || l > e.shift) ? l : e.shift;
            any = true;
        }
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
    if (!(range > 0)) {
        return -HUGE_VAL;
    }
    return std::log(range) + e.shift + 0.5 * logW(r, P);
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

enum class State
{
    Ok,
    TooLarge,  // the scaled coefficients are too large: a smaller operator is needed
    TooSmall   // too small (a factor or the binary scale factor underflows): a larger operator
};

struct Coding
{
    State state = State::TooLarge;
    double logStep = 0;      // log(2^E / 10^D)
    bool underflow = false;  // sc::parameters codes all coefficients as zero (no binary scale factor >= -127)
    // The scaling exists (logStep is set), but packing or unpacking would overflow or lose precision
    // (detail::decodable, detail::codesInRange): the state is TooSmall or TooLarge
    bool undecodable = false;
};

class Search
{
public:
    Search(const Rows& rows, const OptimalOperatorRequest& request) :
        r_(rows), q_(request), unitsPerOne_(static_cast<double>(request.unitsPerOne))
    {
        decimal_ = q_.bestPrecision ? 1.0 : sp::detail::sp_power<double>(q_.decimalScaleFactor, 10);
        if (!(decimal_ >= DBL_MIN && decimal_ <= DBL_MAX)) {
            throw std::invalid_argument("Spectral complex packing: the decimal scale factor " + std::to_string(q_.decimalScaleFactor) +
                                        " is out of range");
        }
        refLimit_ = 0.5 * (q_.ibmReference ? ibm32Max() : ieee32Max());
        rangeLimit_ = std::ldexp(std::ldexp(1.0, q_.bitsPerValue) - 1, 127);
        // 2^E / 10^D * (2^bits - 0.5) > range: the bound of the step from below
        logCodes_ = std::log(std::ldexp(1.0, q_.bitsPerValue) - 0.5);
    }

    // The operator of k units, as ecCodes reads it from the message
    double operatorOf(int64_t k) const { return static_cast<double>(k) / unitsPerOne_; }

    // The scaling that sc::parameters chooses for the operator of k units
    Coding coding(int64_t k) const
    {
        Coding c;
        const double P = operatorOf(k);
        // The factor and its inverse (used by unpack) must be normal numbers
        const double factorMin = DBL_MIN, factorMax = 1.0 / DBL_MIN;
        double max = 0, min = 0, minFactor = 0, maxFactor = 0;
        factors_.resize(r_.count);
        for (size_t j = 0; j < r_.count; j++) {
            const double s = std::pow(r_.base[j], P);
            factors_[j] = s;
            minFactor = (j == 0 || s < minFactor) ? s : minFactor;
            maxFactor = (j == 0 || s > maxFactor) ? s : maxFactor;
            if (!(s >= factorMin)) {
                c.state = State::TooSmall;
                return c;
            }
            if (!(s <= factorMax)) {
                c.state = State::TooLarge;
                return c;
            }
            const double a = r_.hi[j] * s, b = r_.lo[j] * s;
            if (j == 0) {
                max = a;
                min = b;
            }
            max = a > max ? a : max;
            min = b < min ? b : min;
        }
        c.state = State::TooLarge;
        if (!isFiniteBits(min) || !isFiniteBits(max) || std::fabs(decimal_ * min) > refLimit_ || std::fabs(decimal_ * max) > refLimit_ ||
            !(decimal_ * (max - min) <= rangeLimit_)) {
            return c;
        }
        if (!(decimal_ * max > decimal_ * min) && !r_.constant) {
            // Different coefficients have the same scaled value: the products underflow
            c.state = State::TooSmall;
            return c;
        }
        const sp::ReferenceFormat format = q_.ibmReference ? sp::ReferenceFormat::IBM32 : sp::ReferenceFormat::IEEE32;
        if (q_.bestPrecision) {
            try {
                const sp::Scaling s = sp::scaling(min, max, sp::Method::bestPrecision(q_.bitsPerValue).referenceFormat(format));
                c.logStep = static_cast<double>(s.binaryScaleFactor) * std::log(2.0) - static_cast<double>(s.decimalScaleFactor) * std::log(10.0);
                c.state = decodableState(P, min, max, minFactor, maxFactor, s.referenceValue, s.binaryScaleFactor, s.decimalScaleFactor);
                c.undecodable = c.state != State::Ok;
            }
            catch (const std::exception&) {
            }
            return c;
        }
        const std::optional<double> ref =
            sp::detail::nearest_smaller_value(decimal_ * min, q_.ibmReference ? sp::detail::FloatType::IBM32 : sp::detail::FloatType::IEEE32);
        if (!ref) {
            return c;
        }
        std::optional<int64_t> e;
        try {
            e = sp::detail::get_binary_scale_factor(decimal_ * max, *ref, q_.bitsPerValue);
        }
        catch (const std::range_error&) {
            return c;  // a binary scale factor above 127
        }
        if (!e) {
            c.state = State::TooSmall;  // underflow: all codes would be zero
            c.underflow = true;
            return c;
        }
        c.logStep = static_cast<double>(*e) * std::log(2.0) - static_cast<double>(q_.decimalScaleFactor) * std::log(10.0);
        c.state = decodableState(P, min, max, minFactor, maxFactor, *ref, static_cast<int32_t>(*e), q_.decimalScaleFactor);
        c.undecodable = c.state != State::Ok;
        return c;
    }

    // Ok if packing and unpacking stay finite and precise (detail::decodable) and the codes that
    // sc::pack computes, (v * 10^D) * factor, are in range (detail::codesInRange; min and max are the
    // scaled extremes without 10^D, factors_ the factors of the degrees). Else a larger operator is
    // needed if P < 0 (the factor of a degree is too small), a smaller one if P > 0.
    State decodableState(double P, double min, double max, double minFactor, double maxFactor, double referenceValue, int32_t binaryScaleFactor,
                         int32_t decimalScaleFactor) const
    {
        const double d = sp::detail::sp_power<double>(decimalScaleFactor, 10);
        double ymin = min, ymax = max;
        if (decimalScaleFactor != 0) {
            // The extremes of each degree give the extremes of the coded values (the products keep the order)
            for (size_t j = 0; j < r_.count; j++) {
                const double a = (r_.hi[j] * d) * factors_[j], b = (r_.lo[j] * d) * factors_[j];
                ymax = (j == 0 || a > ymax) ? a : ymax;
                ymin = (j == 0 || b < ymin) ? b : ymin;
            }
        }
        const double maxCoded = std::max(std::fabs(min), std::fabs(max)) * d;
        const double codedError = std::min(std::ldexp(0.5, binaryScaleFactor), std::max(0.0, ymax - referenceValue));
        if (decodable(r_.maxAbs, maxCoded, minFactor, maxFactor, binaryScaleFactor, decimalScaleFactor, codedError) &&
            codesInRange(ymin, ymax, referenceValue, binaryScaleFactor, q_.bitsPerValue)) {
            return State::Ok;
        }
        return P < 0 ? State::TooSmall : State::TooLarge;
    }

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
            if (slope(mid) < 0)
                a = mid;
            else
                b = mid;
        }
        return continuousError(r_, operatorOf(a)) <= continuousError(r_, operatorOf(b)) ? a : b;
    }

    int64_t run() const
    {
        // 1. The minimum of the continuous error, or the nearest operator that can be coded
        int64_t k0 = continuousOptimum();
        Coding c0 = coding(k0);
        if (c0.state == State::TooLarge) {
            const auto notTooLarge = [&](int64_t k) { return coding(k).state != State::TooLarge; };
            const std::optional<Found> f = seek(k0, -q_.maxUnits, notTooLarge);
            if (f) {
                k0 = boundary(f->at, f->before, notTooLarge);
                c0 = coding(k0);
            }
        }
        else if (c0.state == State::TooSmall) {
            const auto notTooSmall = [&](int64_t k) { return coding(k).state != State::TooSmall; };
            const std::optional<Found> f = seek(k0, q_.maxUnits, notTooSmall);
            if (f) {
                k0 = boundary(f->at, f->before, notTooSmall);
                c0 = coding(k0);
            }
        }
        if (c0.state != State::Ok) {
            // Near the limits of the doubles and floats the operators that can be packed and unpacked
            // need not be next to the minimum of the continuous error: scan for them
            const std::optional<int64_t> k = scanForCodable(k0);
            if (k) {
                k0 = *k;
                c0 = coding(k0);
            }
        }
        if (c0.state != State::Ok) {
            if (coding(0).underflow) {
                // Too small for every operator: sc::parameters codes them all as zero (as legacy ecCodes)
                return 0;
            }
            throw std::range_error("Spectral complex packing: the coefficients cannot be coded with any laplacian operator");
        }
        if (q_.bestPrecision) {
            return k0;
        }

        // 2. The error falls with P while the step is constant: only the largest operator of each
        //    step can be the minimum. The steps are visited upwards and downwards, until the lower
        //    bound of the error (convex, with its minimum at k0) exceeds the smallest error found.
        //    A step whose largest operator cannot be packed and unpacked (an overflow or a loss of
        //    precision near the limits of the doubles and floats) is skipped, not the end.
        const auto withStep = [&](double logStep, bool undecodable) {
            return [this, logStep, undecodable](int64_t k) {
                const Coding c = coding(k);
                return (c.state == State::Ok || (undecodable && c.undecodable)) && c.logStep <= logStep;
            };
        };
        int64_t best = extend(k0, q_.maxUnits, withStep(c0.logStep, false));
        double bestError = error(best, coding(best));
        for (int64_t last = best; last < q_.maxUnits;) {
            const int64_t start = last + 1;
            const Coding cs = coding(start);
            if ((cs.state != State::Ok && !cs.undecodable) || !(errorBound(start) < bestError)) {
                break;
            }
            last = extend(start, q_.maxUnits, withStep(cs.logStep, cs.undecodable));
            const Coding cl = coding(last);
            if (cl.state != State::Ok) {
                continue;
            }
            const double e = error(last, cl);
            if (e < bestError) {
                bestError = e;
                best = last;
            }
        }
        double logStep = c0.logStep;
        for (int64_t first = k0; first > -q_.maxUnits;) {
            // The largest operator below with a smaller step (or with an underflow: then there is none)
            const auto below = [&](int64_t k) {
                const Coding c = coding(k);
                return (c.state == State::TooSmall && !c.undecodable) || ((c.state == State::Ok || c.undecodable) && c.logStep < logStep);
            };
            const std::optional<Found> f = seek(first, -q_.maxUnits, below);
            if (!f) {
                break;
            }
            const int64_t k = boundary(f->at, f->before, below);
            const Coding c = coding(k);
            if ((c.state != State::Ok && !c.undecodable) || !(errorBound(k) < bestError)) {
                break;
            }
            if (c.state == State::Ok) {
                const double e = error(k, c);
                if (e < bestError) {
                    bestError = e;
                    best = k;
                }
            }
            logStep = c.logStep;
            first = k;
        }
        return best;
    }

private:
    // The operator with the smallest error among about 4200 operators that can be coded: evenly spaced
    // over all operators, and spaced by powers of two from both ends and from k0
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
            if (c.state == State::Ok) {
                const double e = q_.bestPrecision ? continuousError(r_, operatorOf(k)) : error(k, c);
                if (!best || e < bestError) {
                    best = k;
                    bestError = e;
                }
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
        int64_t step = 1;
        while (a != limit) {
            const int64_t b = (direction * (limit - a) <= step) ? limit : a + direction * step;
            if (pred(b)) {
                return Found{ b, a };
            }
            a = b;
            step *= 2;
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
            if (pred(mid))
                a = mid;
            else
                b = mid;
        }
        return a;
    }

    // pred holds at a: the last operator on the way to limit for which it still holds
    template <typename Pred>
    static int64_t extend(int64_t a, int64_t limit, Pred pred)
    {
        const std::optional<Found> f = seek(a, limit, [&](int64_t k) { return !pred(k); });
        return f ? boundary(f->before, f->at, pred) : limit;
    }

    const Rows& r_;
    const OptimalOperatorRequest& q_;
    mutable std::vector<double> factors_;  // the factors of the degrees, of the last coding()
    double unitsPerOne_;
    double decimal_ = 1;
    double refLimit_ = 0;
    double rangeLimit_ = 0;
    double logCodes_ = 0;
};

}  // namespace

int64_t optimalOperatorUnits(const double* values, int32_t truncation, int32_t subTruncation, const OptimalOperatorRequest& request)
{
    if (subTruncation >= truncation) {
        return 0;  // no packed coefficients
    }
    const Rows rows = rowsOf(values, truncation, subTruncation);
    const Search search(rows, request);
    if (rows.constant && search.coding(0).state == State::Ok) {
        return 0;  // a zero range: coded exactly
    }
    return search.run();
}

}  // namespace sc::detail
