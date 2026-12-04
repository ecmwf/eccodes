// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// sc::parameters accepted arguments with which the coefficients cannot be packed or unpacked (found
// by the attack tests):
// - a decimal scale factor of 2000000000: 10^D was computed with |D| multiplications (16 seconds);
//   10^-400 = 0 was accepted and coded everything as zero;
// - an operator whose factor (n(n + 1))^P overflows for the high degrees: for zero coefficients
//   0 * infinity = NaN was ignored, and sc::pack failed later;
// - an operator whose factor is subnormal: unpacking divides by it and returned infinity and NaN.
// Now they are errors of sc::parameters.

#include <chrono>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include "spectral_complex/spectral_complex.h"
#include "test_fields.h"

int main()
{
    // --- The decimal scale factor ---
    {
        const sc::Layout layout{ 3, 1 };
        const std::vector<double> v(sc::valueCount(layout), 1.5);
        const auto start = std::chrono::steady_clock::now();
        for (int32_t D : { 2000000000, -2000000000, 32768, -32768 }) {
            SC_CHECK(test::throws<std::invalid_argument>([&] { sc::parameters(v, layout, 1.0, sc::Method::bits(16, D)); }), "decimal scale factor %d", D);
        }
        // Within the 16 bits of GRIB, but 10^D is infinite, zero or subnormal
        for (int32_t D : { 400, -400, 309, -308, -320 }) {
            SC_CHECK(test::throws<std::invalid_argument>([&] { sc::parameters(v, layout, 1.0, sc::Method::bits(16, D)); }), "decimal scale factor %d", D);
        }
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        SC_CHECK(seconds < 1.0, "the checks of the decimal scale factor took %.1f s", seconds);
        // Valid ones still work
        for (int32_t D : { -30, -5, 0, 5, 30 }) {
            const sc::Parameters p = sc::parameters(v, layout, 1.0, sc::Method::bits(16, D));
            SC_CHECK(p.scaling.decimalScaleFactor == D, "decimal scale factor %d", D);
        }
    }

    // --- A factor that overflows where the coefficients are zero ---
    {
        const int32_t J = 1279;
        const sc::Layout layout{ J, 20 };
        std::vector<double> v(sc::valueCount(layout), 0.0);
        size_t i = 0;
        for (int32_t m = 0; m <= J; m++) {
            for (int32_t n = m; n <= J; n++) {
                for (int k = 0; k < 2; k++, i++) {
                    if (n > 20 && n <= 30 && !(m == 0 && k == 1))
                        v[i] = (static_cast<double>(i % 7) - 3.0) * 1e-200;
                }
            }
        }
        // (21 * 22)^60 = 1e160, (1279 * 1280)^60 = infinity
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, 60.0, sc::Method::bits(16)); }), "the operator 60 must be out of range for T1279");
        // An operator with finite factors is fine
        const sc::Parameters p = sc::parameters(v, layout, 40.0, sc::Method::bits(16));
        for (double x : sc::unpack<double>(sc::pack(v, p), p))
            SC_CHECK(std::isfinite(x), "operator 40: a decoded value is not finite");
    }

    // --- A subnormal factor ---
    {
        const sc::Layout layout{ 2, 0 };
        const std::vector<double> v(sc::valueCount(layout), 1.0);
        // (1 * 2)^-1074 is subnormal: its inverse is infinite
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, -1074.0, sc::Method::bits(16)); }), "the operator -1074 must be out of range");
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, -2000.0, sc::Method::bits(16)); }), "the operator -2000 must be out of range");
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, 2000.0, sc::Method::bits(16)); }), "the operator 2000 must be out of range");
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, std::nan(""), sc::Method::bits(16)); }), "the operator NaN must be an error");
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, HUGE_VAL, sc::Method::bits(16)); }), "an infinite operator must be an error");
    }

    std::printf("parameters_out_of_range: decimal scale factors and operators that cannot be coded are errors\n");
    return 0;
}
