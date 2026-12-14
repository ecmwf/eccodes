// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ECC-2393: spectral complex packing aborted for fields with a very steep spectrum (SPP random
// patterns 213131-213160, T1279, sub-truncation 20, 16 bits). The fitted operator made the scaled
// coefficients overflow the reference value. Now the operator is refitted on the real norms (or
// limited), the field packs and every packed coefficient is within one step; an operator that cannot
// be coded is a std::range_error.

#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include "legacy_reference.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const int32_t J = 1279;
    const ecpack::spectral_complex::Layout layout{ J, 20 };
    const std::vector<double> v = test::field(J, test::steepNorm, 2393);

    const double P = ecpack::spectral_complex::laplacianOperator(v, layout);
    ECPACK_CHECK(test::sameBits(P, legacy::calculate_pfactor(v.data(), J, 20)), "operator %.17g differs from legacy", P);
    ECPACK_CHECK(P > 0 && P < 9999, "operator %g", P);

    for (ecpack::spectral_complex::UnpackedFormat format : { ecpack::spectral_complex::UnpackedFormat::IEEE32, ecpack::spectral_complex::UnpackedFormat::IBM32 }) {
        const ecpack::spectral_complex::ReferenceFormat ref = format == ecpack::spectral_complex::UnpackedFormat::IBM32 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
        const double stored = std::trunc(P * 1000.0) / 1000.0;  // GRIB1 stores the operator in thousandths
        const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, stored, ecpack::spectral_complex::Method::bits(16).referenceFormat(ref), format);
        const std::vector<double> d = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p);
        const double step = ecpack::simple::detail::sp_power<double>(p.scaling.binaryScaleFactor, 2);  // 2^E, as the library scales
        size_t i = 0;
        for (int32_t m = 0; m <= J; m++) {
            for (int32_t n = m; n <= J; n++) {
                for (int k = 0; k < 2; k++, i++) {
                    if (n > 20) {
                        const double err = std::fabs(d[i] - v[i]) * std::pow(static_cast<double>(n) * (n + 1), stored);
                        ECPACK_CHECK(std::isfinite(d[i]) && err <= step, "coefficient m=%d n=%d: scaled error %g, step %g (P=%.17g R=%.17g E=%d)", m, n,
                                     err, step, stored, p.scaling.referenceValue, p.scaling.binaryScaleFactor);
                    }
                }
            }
        }
        // An operator that cannot be coded: an error (legacy: an assertion failed)
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, 30.0, ecpack::spectral_complex::Method::bits(16).referenceFormat(ref), format); }),
                     "operator 30 must be out of range");
    }
    std::printf("ecc_2393_steep_spectrum: operator %g, packed\n", P);
    return 0;
}
