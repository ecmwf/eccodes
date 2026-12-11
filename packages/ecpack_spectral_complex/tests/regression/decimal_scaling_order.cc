// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Found by the second round of attack tests:
// - ecpack::spectral_complex::parameters computes the range of the scaled coefficients as 10^D * (v * factor), as legacy
//   ecCodes, but ecpack::spectral_complex::pack codes (v * 10^D) * factor. With a decimal scale factor and coefficients
//   near the subnormal range the two differ by more than a step: ecpack::spectral_complex::pack failed, or a coefficient
//   was decoded with an error of many steps.
// - The decoded values must fit a float when the coefficients do: unpack<float> gave infinity.
// ecpack::spectral_complex::parameters must reject such operators (std::range_error) and ecpack::spectral_complex::optimalLaplacianOperator must
// not return them.

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

// Packs with the operator P and checks that every packed coefficient (except the imaginary part of
// m = 0) decodes within one step, also as a float. Returns false if ecpack::spectral_complex::parameters rejects P.
bool packsWithin(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, double P, const ecpack::spectral_complex::Method& method, const char* what)
{
    ecpack::spectral_complex::Parameters p;
    try {
        p = ecpack::spectral_complex::parameters(v, layout, P, method);
    }
    catch (const std::range_error&) {
        return false;
    }
    std::vector<uint8_t> packed;
    try {
        packed = ecpack::spectral_complex::pack(v, p);
    }
    catch (const std::exception& e) {
        ECPACK_CHECK(false, "%s: operator %.17g accepted by ecpack::spectral_complex::parameters, but ecpack::spectral_complex::pack fails: %s", what, P, e.what());
    }
    const std::vector<double> d = ecpack::spectral_complex::unpack<double>(packed, p);
    const std::vector<float> f = ecpack::spectral_complex::unpack<float>(packed, p);
    double maxAbs = 0;
    for (double x : v)
        maxAbs = std::max(maxAbs, std::fabs(x));
    const double step = std::ldexp(1.0, p.scaling.binaryScaleFactor) / std::pow(10.0, p.scaling.decimalScaleFactor);
    size_t i = 0;
    for (int32_t m = 0; m <= layout.truncation; m++) {
        for (int32_t n = m; n <= layout.truncation; n++) {
            for (int k = 0; k < 2; k++, i++) {
                if (n <= layout.subTruncation || (m == 0 && k == 1))
                    continue;
                const double s = std::pow(static_cast<double>(n) * (n + 1), P);
                ECPACK_CHECK(std::fabs(d[i] - v[i]) * s <= 1.001 * step, "%s: operator %.17g, m=%d n=%d k=%d: value %.17g decoded %.17g (%.3g steps)", what, P,
                             m, n, k, v[i], d[i], std::fabs(d[i] - v[i]) * s / step);
                ECPACK_CHECK(maxAbs > FLT_MAX || std::isfinite(f[i]), "%s: operator %.17g, m=%d n=%d k=%d: decoded float is not finite", what, P, m, n, k);
            }
        }
    }
    return true;
}

void checkOptimal(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, const ecpack::spectral_complex::Method& method, ecpack::spectral_complex::OperatorCoding coding, const char* what)
{
    ecpack::spectral_complex::CodedOperator op;
    try {
        op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, coding);
    }
    catch (const std::range_error&) {
        return;
    }
    ECPACK_CHECK(packsWithin(v, layout, op.value, method, what), "%s: the optimal operator %.17g is rejected by ecpack::spectral_complex::parameters", what, op.value);
}

}  // namespace

int main()
{
    // ecpack::spectral_complex::pack failed: v * 10^293 is normal, v * factor is subnormal
    {
        const ecpack::spectral_complex::Layout layout{ 1, 0 };
        const std::vector<double> v = { 0, 0, -0x1.f8466bd6f8e77p-943, 0, 0x1.1c76cc4a6ed7ap-945, 0x1.27c27d91f3d75p-972 };
        const ecpack::spectral_complex::Method method = ecpack::spectral_complex::Method::bits(1, 293);
        packsWithin(v, layout, -111.908368, method, "pack fails");
        checkOptimal(v, layout, method, ecpack::spectral_complex::OperatorCoding::GRIB2, "pack fails");
    }
    // A coefficient decoded with an error of many steps
    {
        const ecpack::spectral_complex::Layout layout{ 3, 1 };
        const std::vector<double> v = { 0,
                                        0,
                                        -0x1.6d0d2e03ab0eep-876,
                                        0,
                                        0x1.4b12401600b84p-877,
                                        0,
                                        0x1.119916e53fcc7p-897,
                                        0,
                                        0x1.16bc0cbb8fa5cp-870,
                                        -0x1.114afdcca77a5p-874,
                                        -0x1.c43d81553fc89p-869,
                                        -0x1.972c346120abap-891,
                                        -0x1.38a121c5425cep-862,
                                        -0x1.f9c50e9b1787ep-904,
                                        0x1.32606d9ce553fp-891,
                                        0x1.ab15a1642e057p-893,
                                        0x1.32ebfc29f932ap-867,
                                        0x1.48aa4d460a89bp-868,
                                        0x1.4bf5c2fa47a12p-894,
                                        0x1.3e8d86923cd6ep-885 };
        checkOptimal(v, layout, ecpack::spectral_complex::Method::bits(4, -79), ecpack::spectral_complex::OperatorCoding::GRIB2, "many steps");
    }
    // GRIB1
    {
        const ecpack::spectral_complex::Layout layout{ 2, 1 };
        const std::vector<double> v = { 0, 0, 0x1.47c62f3718841p-999, 0, -0x1.09084bab18fe1p-1001, 0, -0x1.e1c279dde07c1p-994,
                                        0x1.c4207fb26ac39p-1003, -0x1.458a2878b205p-1011, -0x1.e52120c075ebp-1003, -0x1.45321be09eb47p-997,
                                        0x1.f0ba4c8b983eep-1003 };
        checkOptimal(v, layout, ecpack::spectral_complex::Method::bits(3, 292), ecpack::spectral_complex::OperatorCoding::GRIB1, "GRIB1");
        for (double P = -30; P <= 30; P += 0.25)
            packsWithin(v, layout, P, ecpack::spectral_complex::Method::bits(3, 292), "GRIB1 scan");
    }
    // unpack<float> gave infinity
    {
        const ecpack::spectral_complex::Layout layout{ 2, 0 };
        const double e26 = std::pow(10.0, 26);
        const std::vector<double> v = { 0, 0, 1.0, -1.0 / 3, e26, -e26 / 7, 0.5, 0.2, -e26 / 3, e26 / 11, -e26 / 5, e26 / 13 };
        checkOptimal(v, layout, ecpack::spectral_complex::Method::bits(4, -87), ecpack::spectral_complex::OperatorCoding::GRIB1, "float");
        packsWithin(v, layout, 30.629, ecpack::spectral_complex::Method::bits(4, -87), "float, operator 30.629");
    }
    std::printf("decimal_scaling_order: operators are checked in the order of ecpack::spectral_complex::pack\n");
    return 0;
}
