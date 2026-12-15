// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Synthetic spectral fields for the tests: coefficients in ecCodes order (m = 0..J, n = m..J, real
// and imaginary part), with row norms that follow a given spectrum, deterministic pseudo-random
// signs and amplitudes, and zero imaginary parts for m = 0 (a real field).

#pragma once

#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace test
{

// A small deterministic generator (the same values on every platform)
class Random
{
public:
    explicit Random(uint64_t seed) : state_(seed * 6364136223846793005ULL + 1442695040888963407ULL) {}
    uint64_t next()
    {
        state_ = state_ * 6364136223846793005ULL + 1442695040888963407ULL;
        return state_ >> 11;
    }
    // Uniform in [0, 1)
    double uniform() { return static_cast<double>(next() >> 11) / 4503599627370496.0; }

private:
    uint64_t state_;
};

// A field whose coefficients of row n have absolute values in [0.5, 1] * norm(n)
inline std::vector<double> field(int32_t J, const std::function<double(int32_t)>& norm, uint64_t seed)
{
    Random r(seed);
    std::vector<double> v;
    v.reserve(static_cast<size_t>(J + 1) * static_cast<size_t>(J + 2));
    for (int32_t m = 0; m <= J; m++) {
        for (int32_t n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++) {
                const double a = (0.5 + 0.5 * r.uniform()) * norm(n);
                const double sign = (r.next() & 1) ? 1.0 : -1.0;
                v.push_back((m == 0 && k == 1) ? 0.0 : sign * a);
            }
        }
    }
    return v;
}

// Typical spectra
inline std::function<double(int32_t)> powerLaw(double scale, double exponent)
{
    return [=](int32_t n) { return scale * std::pow(n + 1.0, -exponent); };
}

inline std::function<double(int32_t)> flat(double scale)
{
    return [=](int32_t) { return scale; };
}

// ECC-2393: the SPP random patterns 213131-213160 (very steep: below 1e-15 from n = 30)
inline double steepNorm(int32_t n)
{
    static const double ns[] = { 1, 10, 21, 30, 100, 500, 1279 };
    static const double amps[] = { 5.8e-2, 4.3e-5, 1e-8, 1e-15, 9.1e-31, 1.4e-44, 1.2e-52 };
    if (n < 1)
        return amps[0];
    for (int i = 0; i < 6; i++) {
        if (n <= ns[i + 1]) {
            const double t = (std::log(static_cast<double>(n)) - std::log(ns[i])) / (std::log(ns[i + 1]) - std::log(ns[i]));
            return std::exp(std::log(amps[i]) + t * (std::log(amps[i + 1]) - std::log(amps[i])));
        }
    }
    return amps[6];
}

// A field that is zero beyond the truncation zeroFrom (zero-padded to a higher truncation)
inline std::vector<double> zeroPadded(int32_t J, int32_t zeroFrom, uint64_t seed)
{
    std::vector<double> v = field(J, powerLaw(1.0, 1.5), seed);
    size_t i = 0;
    for (int32_t m = 0; m <= J; m++) {
        for (int32_t n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++, i++) {
                if (n > zeroFrom)
                    v[i] = 0;
            }
        }
    }
    return v;
}

// Bitwise equality of floating-point values (NaN equals NaN with the same bits; -0 differs from 0)
template <typename T>
bool sameBits(T a, T b)
{
    return std::memcmp(&a, &b, sizeof(T)) == 0;
}

// Reports a failed check and exits (the tests are programs: a non-zero exit fails the test)
#define ECPACK_CHECK(cond, ...)                                                           \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: check failed: %s: ", __FILE__, __LINE__, #cond); \
            std::fprintf(stderr, __VA_ARGS__);                                            \
            std::fprintf(stderr, "\n");                                                   \
            std::exit(1);                                                                 \
        }                                                                                 \
    } while (0)

// Expects f() to throw an exception of type E
template <typename E, typename F>
bool throws(F&& f)
{
    try {
        f();
    }
    catch (const E&) {
        return true;
    }
    catch (...) {
        return false;
    }
    return false;
}

}  // namespace test
