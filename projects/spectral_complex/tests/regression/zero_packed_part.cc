// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Fields whose packed part is zero (zero-padded to a higher truncation, ECC-2381) or constant: the
// operator is 1 (no row to fit), the scaling is a constant field (E = 0, R = the constant), packing works and the
// packed coefficients decode exactly; the unpacked part is unchanged.

#include <cmath>
#include <cstdio>
#include <vector>

#include "legacy_reference.h"
#include "spectral_complex/spectral_complex.h"
#include "test_fields.h"

int main()
{
    for (int32_t J : { 2, 21, 213 }) {
        const int32_t JS = J >= 20 ? 20 : 1;
        const sc::Layout layout{ J, JS };
        const std::vector<double> v = test::zeroPadded(J, JS, 99);
        const double P = sc::laplacianOperator(v, layout);
        SC_CHECK(P == 1.0, "J=%d: operator %g, expected 1", J, P);
        SC_CHECK(test::sameBits(P, legacy::calculate_pfactor(v.data(), J, JS)), "J=%d: operator differs from legacy", J);
        for (sc::UnpackedFormat format : { sc::UnpackedFormat::IEEE32, sc::UnpackedFormat::IBM32 }) {
            const sc::ReferenceFormat ref = format == sc::UnpackedFormat::IBM32 ? sc::ReferenceFormat::IBM32 : sc::ReferenceFormat::IEEE32;
            const sc::Parameters p = sc::parameters(v, layout, P, sc::Method::bits(16).referenceFormat(ref), format);
            SC_CHECK(p.scaling.referenceValue == 0 && p.scaling.binaryScaleFactor == 0, "J=%d: R %g E %d", J, p.scaling.referenceValue,
                     p.scaling.binaryScaleFactor);
            const std::vector<double> d = sc::unpack<double>(sc::pack(v, p), p);
            size_t i = 0;
            for (int32_t m = 0; m <= J; m++) {
                for (int32_t n = m; n <= J; n++) {
                    for (int k = 0; k < 2; k++, i++) {
                        if (n > JS)
                            SC_CHECK(d[i] == 0, "J=%d m=%d n=%d: %g", J, m, n, d[i]);
                        else
                            SC_CHECK(std::fabs(d[i] - v[i]) <= 1e-6 * std::fabs(v[i]), "J=%d m=%d n=%d unpacked", J, m, n);
                    }
                }
            }
        }
    }
    std::printf("zero_packed_part: OK\n");
    return 0;
}
