// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// GRIB-172: with one packed row only (J - JS <= 1) a linear fit is impossible; the operator is 1
// and the field still packs and unpacks.

#include <cmath>
#include <cstdio>
#include <vector>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    for (int32_t J : { 1, 2, 21, 64 }) {
        for (int32_t JS : { J - 1, J }) {
            const ecpack::spectral_complex::Layout layout{ J, JS };
            const std::vector<double> v = test::field(J, test::powerLaw(10.0, 2.0), static_cast<uint64_t>(J));
            const double P = ecpack::spectral_complex::laplacianOperator(v, layout);
            ECPACK_CHECK(P == 1.0, "J=%d JS=%d: operator %g, expected 1", J, JS, P);
            const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(16));
            const std::vector<double> d = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p);
            for (size_t i = 0; i < v.size(); i++)
                ECPACK_CHECK(std::fabs(d[i] - v[i]) <= 1e-3 * (std::fabs(v[i]) + 1e-3), "J=%d JS=%d value %zu", J, JS, i);
        }
    }
    std::printf("grib_172_single_row: OK\n");
    return 0;
}
