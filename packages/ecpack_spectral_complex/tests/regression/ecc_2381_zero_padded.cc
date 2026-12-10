// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ECC-2381: a field zero-padded to a higher truncation (e.g. by a spectral interpolation) whose
// coefficients end just above the sub-truncation has fewer than two packed rows above 1e-15. A fit
// would be driven by the artificial norms of the zero rows; the operator is 1, as for GRIB-172, the
// field packs and every coefficient is decoded within the precision of the packing.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "legacy_reference.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    struct Case
    {
        int32_t J, JS, zeroFrom;
    };
    // The cases of tests/grib_sh_zero_padded.sh of ecCodes (T21 in T63 and in T42, JS = 20), the
    // smallest truncation with three packed rows, a large one, and rows below 1e-15 instead of zero
    const Case cases[] = { { 63, 20, 21 }, { 42, 20, 21 }, { 3, 0, 1 }, { 1279, 20, 21 }, { 213, 40, 41 } };
    for (const Case& c : cases) {
        for (double tiny : { 0.0, 1e-16 }) {
            const ecpack::spectral_complex::Layout layout{ c.J, c.JS };
            std::vector<double> v = test::zeroPadded(c.J, c.zeroFrom, static_cast<uint64_t>(c.J));
            double maxPacked = 0;
            size_t i = 0;
            for (int32_t m = 0; m <= c.J; m++) {
                for (int32_t n = m; n <= c.J; n++) {
                    for (int k = 0; k < 2; k++, i++) {
                        if (n > c.zeroFrom && !(m == 0 && k == 1))
                            v[i] = tiny;
                        if (n > c.JS)
                            maxPacked = std::max(maxPacked, std::fabs(v[i]));
                    }
                }
            }
            const double P = ecpack::spectral_complex::laplacianOperator(v, layout);
            ECPACK_CHECK(P == 1.0, "J=%d JS=%d tiny=%g: operator %g, expected 1", c.J, c.JS, tiny, P);
            ECPACK_CHECK(test::sameBits(P, legacy::calculate_pfactor(v.data(), c.J, c.JS)), "J=%d JS=%d tiny=%g: operator differs from legacy",
                         c.J, c.JS, tiny);

            const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(16));
            const std::vector<double> d = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p);
            i = 0;
            for (int32_t m = 0; m <= c.J; m++) {
                for (int32_t n = m; n <= c.J; n++) {
                    for (int k = 0; k < 2; k++, i++) {
                        const double tolerance = n > c.JS ? 1e-4 * maxPacked : 1e-6 * std::fabs(v[i]);
                        ECPACK_CHECK(std::fabs(d[i] - v[i]) <= tolerance, "J=%d JS=%d tiny=%g m=%d n=%d: %g, expected %g", c.J, c.JS, tiny, m,
                                     n, d[i], v[i]);
                    }
                }
            }
        }
    }
    std::printf("ecc_2381_zero_padded: OK\n");
    return 0;
}
