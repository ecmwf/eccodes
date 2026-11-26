// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Two details of the format, as legacy ecCodes decodes them:
// - the imaginary part of a packed m = 0 coefficient is decoded as 0 (a real field), whatever was packed;
// - with the ECMWF GRIBEX sh bug, the last unpacked coefficient of each m (n = JS) is stored multiplied
//   by (n(n+1))^P and divided again on decoding.

#include <cmath>
#include <cstdio>
#include <vector>

#include "spectral_complex/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const int32_t J = 42;
    const int32_t JS = 10;
    const sc::Layout layout{ J, JS };
    std::vector<double> v = test::field(J, test::powerLaw(2.0, 1.2), 11);

    // Non-zero imaginary parts for m = 0 (not a real field): decoded as 0 in the packed part only
    for (int32_t n = 0; n <= J; n++)
        v[2 * static_cast<size_t>(n) + 1] = 0.5 / (n + 1);
    const double P = sc::laplacianOperator(v, layout);
    const sc::Parameters p = sc::parameters(v, layout, P, sc::Method::bits(16));
    const std::vector<double> d = sc::unpack<double>(sc::pack(v, p), p);
    for (int32_t n = 0; n <= J; n++) {
        const double im = d[2 * static_cast<size_t>(n) + 1];
        if (n > JS)
            SC_CHECK(im == 0, "n=%d: packed imaginary part of m=0 decoded as %g", n, im);
        else
            SC_CHECK(std::fabs(im - v[2 * static_cast<size_t>(n) + 1]) <= 1e-7, "n=%d: unpacked imaginary part of m=0", n);
    }

    // GRIBEX sh bug: the stored row n = JS is scaled; the decoded values are the same as without the bug
    for (sc::UnpackedFormat format : { sc::UnpackedFormat::IEEE32, sc::UnpackedFormat::IEEE64 }) {
        const sc::Parameters plain = sc::parameters(v, layout, P, sc::Method::bits(16), format, false);
        const sc::Parameters bug = sc::parameters(v, layout, P, sc::Method::bits(16), format, true);
        const std::vector<uint8_t> a = sc::pack(v, plain);
        const std::vector<uint8_t> b = sc::pack(v, bug);
        SC_CHECK(a != b, "the GRIBEX bug must change the stored row");
        const std::vector<double> da = sc::unpack<double>(a, plain);
        const std::vector<double> db = sc::unpack<double>(b, bug);
        for (size_t i = 0; i < v.size(); i++)
            SC_CHECK(std::fabs(da[i] - db[i]) <= 1e-6 * (std::fabs(da[i]) + 1e-12), "value %zu: %g with the bug, %g without", i, db[i], da[i]);
    }
    std::printf("real_field_and_gribex_bug: OK\n");
    return 0;
}
