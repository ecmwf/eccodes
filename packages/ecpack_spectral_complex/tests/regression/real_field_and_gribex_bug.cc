// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Two details of the format, as legacy ecCodes decodes them:
// - the imaginary part of a packed m = 0 coefficient is decoded as 0 (a real field), whatever was packed;
// - with the ECMWF GRIBEX sh bug, the last unpacked coefficient of each m (n = JS) is stored multiplied
//   by (n(n+1))^P and divided again on decoding.

#include <cmath>
#include <cstdio>
#include <vector>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const int32_t J = 42;
    const int32_t JS = 10;
    const ecpack::spectral_complex::Layout layout{ J, JS };
    std::vector<double> v = test::field(J, test::powerLaw(2.0, 1.2), 11);

    // Non-zero imaginary parts for m = 0 (not a real field): decoded as 0 in the packed part only
    for (int32_t n = 0; n <= J; n++)
        v[2 * static_cast<size_t>(n) + 1] = 0.5 / (n + 1);
    const double P = ecpack::spectral_complex::laplacianOperator(v, layout);
    const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(16));
    const std::vector<double> d = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p);
    for (int32_t n = 0; n <= J; n++) {
        const double im = d[2 * static_cast<size_t>(n) + 1];
        if (n > JS)
            ECPACK_CHECK(im == 0, "n=%d: packed imaginary part of m=0 decoded as %g", n, im);
        else
            ECPACK_CHECK(std::fabs(im - v[2 * static_cast<size_t>(n) + 1]) <= 1e-7, "n=%d: unpacked imaginary part of m=0", n);
    }

    // GRIBEX sh bug: the stored row n = JS is scaled; the decoded values are the same as without the bug
    for (ecpack::spectral_complex::UnpackedFormat format : { ecpack::spectral_complex::UnpackedFormat::IEEE32, ecpack::spectral_complex::UnpackedFormat::IEEE64 }) {
        const ecpack::spectral_complex::Parameters plain = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(16), format, false);
        const ecpack::spectral_complex::Parameters bug = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(16), format, true);
        const std::vector<uint8_t> a = ecpack::spectral_complex::pack(v, plain);
        const std::vector<uint8_t> b = ecpack::spectral_complex::pack(v, bug);
        ECPACK_CHECK(a != b, "the GRIBEX bug must change the stored row");
        const std::vector<double> da = ecpack::spectral_complex::unpack<double>(a, plain);
        const std::vector<double> db = ecpack::spectral_complex::unpack<double>(b, bug);
        for (size_t i = 0; i < v.size(); i++)
            ECPACK_CHECK(std::fabs(da[i] - db[i]) <= 1e-6 * (std::fabs(da[i]) + 1e-12), "value %zu: %g with the bug, %g without", i, db[i], da[i]);
    }
    std::printf("real_field_and_gribex_bug: OK\n");
    return 0;
}
