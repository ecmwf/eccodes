// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack::spectral_complex::parameters accepted arguments with which the coefficients cannot be packed or unpacked (found
// by the attack tests):
// - a decimal scale factor of 2000000000: 10^D was computed with |D| multiplications (16 seconds);
//   10^-400 = 0 was accepted and coded everything as zero;
// - an operator whose factor (n(n + 1))^P overflows for the high degrees: for zero coefficients
//   0 * infinity = NaN was ignored, and ecpack::spectral_complex::pack failed later;
// - an operator whose factor is subnormal: unpacking divides by it and returned infinity and NaN.
// Now they are errors of ecpack::spectral_complex::parameters.

#include <chrono>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    // --- The decimal scale factor ---
    {
        const ecpack::spectral_complex::Layout layout{ 3, 1 };
        const std::vector<double> v(ecpack::spectral_complex::valueCount(layout), 1.5);
        const auto start = std::chrono::steady_clock::now();
        for (int32_t D : { 2000000000, -2000000000, 32768, -32768 }) {
            ECPACK_CHECK(test::throws<std::invalid_argument>([&] { ecpack::spectral_complex::parameters(v, layout, 1.0, ecpack::spectral_complex::Method::bits(16, D)); }), "decimal scale factor %d", D);
        }
        // Within the 16 bits of GRIB, but 10^D is infinite, zero or subnormal
        for (int32_t D : { 400, -400, 309, -308, -320 }) {
            ECPACK_CHECK(test::throws<std::invalid_argument>([&] { ecpack::spectral_complex::parameters(v, layout, 1.0, ecpack::spectral_complex::Method::bits(16, D)); }), "decimal scale factor %d", D);
        }
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        ECPACK_CHECK(seconds < 1.0, "the checks of the decimal scale factor took %.1f s", seconds);
        // Valid ones still work
        for (int32_t D : { -30, -5, 0, 5, 30 }) {
            const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, 1.0, ecpack::spectral_complex::Method::bits(16, D));
            ECPACK_CHECK(p.scaling.decimalScaleFactor == D, "decimal scale factor %d", D);
        }
    }

    // --- A factor that overflows where the coefficients are zero ---
    {
        const int32_t J = 1279;
        const ecpack::spectral_complex::Layout layout{ J, 20 };
        std::vector<double> v(ecpack::spectral_complex::valueCount(layout), 0.0);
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
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, 60.0, ecpack::spectral_complex::Method::bits(16)); }), "the operator 60 must be out of range for T1279");
        // An operator with finite factors is fine
        const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, 40.0, ecpack::spectral_complex::Method::bits(16));
        for (double x : ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p))
            ECPACK_CHECK(std::isfinite(x), "operator 40: a decoded value is not finite");
    }

    // --- A subnormal factor ---
    {
        const ecpack::spectral_complex::Layout layout{ 2, 0 };
        const std::vector<double> v(ecpack::spectral_complex::valueCount(layout), 1.0);
        // (1 * 2)^-1074 is subnormal: its inverse is infinite
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, -1074.0, ecpack::spectral_complex::Method::bits(16)); }), "the operator -1074 must be out of range");
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, -2000.0, ecpack::spectral_complex::Method::bits(16)); }), "the operator -2000 must be out of range");
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, 2000.0, ecpack::spectral_complex::Method::bits(16)); }), "the operator 2000 must be out of range");
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, std::nan(""), ecpack::spectral_complex::Method::bits(16)); }), "the operator NaN must be an error");
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, HUGE_VAL, ecpack::spectral_complex::Method::bits(16)); }), "an infinite operator must be an error");
    }

    // --- bestPrecision: the decimal scale factor of the optimiser scales the minimum beyond the float range ---
    // (found by the unit test optimal_operator_random with nvc++: ecpack::simple::scaling threw
    // std::runtime_error "unable to find nearest_smaller_value", not the documented std::range_error)
    {
        const ecpack::spectral_complex::Layout layout{ 1, 0 };
        std::vector<double> v(ecpack::spectral_complex::valueCount(layout), 0.0);
        // m = 0: n = 0 (unpacked), n = 1 (packed); m = 1: n = 1 (packed). The operator 0: factor 1.
        v[2] = -1.0304065510551076e+36;
        v[4] = 1.2570347013522788e+25;
        const auto ieee = ecpack::spectral_complex::Method::bestPrecision(4).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IEEE32);
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, 0.0, ieee); }),
                     "bestPrecision with a minimum of -1.03e36 and 4 bits must be out of range");
        // IBM floats have a larger range: it can be coded
        const auto ibm = ecpack::spectral_complex::Method::bestPrecision(4).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IBM32);
        const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, 0.0, ibm);
        for (double x : ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p))
            ECPACK_CHECK(std::isfinite(x), "IBM reference: a decoded value is not finite");
    }

    std::printf("parameters_out_of_range: decimal scale factors and operators that cannot be coded are errors\n");
    return 0;
}
