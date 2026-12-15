// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The public interface: counts and sizes, the vector and pointer overloads, the accuracy of the
// round trip, and the errors (invalid layouts, wrong counts, small buffers, invalid bits per value).

#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    // Counts and sizes
    const ecpack::spectral_complex::Layout l{ 63, 20 };
    ECPACK_CHECK(ecpack::spectral_complex::valueCount(l) == 64 * 65, "valueCount");
    ECPACK_CHECK(ecpack::spectral_complex::unpackedCount(l) == 21 * 22, "unpackedCount");
    ECPACK_CHECK(ecpack::spectral_complex::packedCount(l) == 64 * 65 - 21 * 22, "packedCount");
    ECPACK_CHECK(ecpack::spectral_complex::unpackedCount(ecpack::spectral_complex::Layout{ 5, 5 }) == 42 && ecpack::spectral_complex::packedCount(ecpack::spectral_complex::Layout{ 5, 5 }) == 0, "JS = J: everything unpacked");
    ECPACK_CHECK(ecpack::spectral_complex::valueCount(ecpack::spectral_complex::Layout{ 0, 0 }) == 2, "J = 0");

    const std::vector<double> v = test::field(63, test::powerLaw(100.0, 2.0), 1);
    const double P = ecpack::spectral_complex::laplacianOperator(v, l);
    ECPACK_CHECK(std::isfinite(P) && P > 0, "operator of a falling spectrum: %g", P);

    for (ecpack::spectral_complex::UnpackedFormat format : { ecpack::spectral_complex::UnpackedFormat::IEEE32, ecpack::spectral_complex::UnpackedFormat::IEEE64, ecpack::spectral_complex::UnpackedFormat::IBM32 }) {
        const ecpack::spectral_complex::ReferenceFormat ref = format == ecpack::spectral_complex::UnpackedFormat::IBM32 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
        for (int32_t bpv : { 8, 16, 24 }) {
            const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, l, P, ecpack::spectral_complex::Method::bits(bpv).referenceFormat(ref), format);
            const size_t bytes = format == ecpack::spectral_complex::UnpackedFormat::IEEE64 ? 8 : 4;
            ECPACK_CHECK(ecpack::spectral_complex::packedSize(p) == 21 * 22 * bytes + (ecpack::spectral_complex::packedCount(l) * static_cast<size_t>(bpv) + 7) / 8, "packedSize");

            // Vector and pointer overloads give the same data and values
            const std::vector<uint8_t> a = ecpack::spectral_complex::pack(v, p);
            std::vector<uint8_t> b(ecpack::spectral_complex::packedSize(p) + 3, 0xAA);
            ecpack::spectral_complex::pack(v.data(), v.size(), p, b.data(), b.size());
            ECPACK_CHECK(std::memcmp(a.data(), b.data(), a.size()) == 0 && b[a.size()] == 0xAA, "pointer overload");
            const std::vector<double> d = ecpack::spectral_complex::unpack<double>(a, p);
            std::vector<double> d2(v.size());
            ecpack::spectral_complex::unpack(a.data(), a.size(), p, d2.data(), d2.size());
            ECPACK_CHECK(d == d2, "unpack overloads");
            const std::vector<float> f = ecpack::spectral_complex::unpack<float>(a, p);

            // Accuracy: a packed coefficient is within one step 2^E * 10^-D / (n(n+1))^P; the
            // unpacked ones are exact to the precision of their format
            const double step = std::ldexp(1.0, p.scaling.binaryScaleFactor) * std::pow(10.0, -p.scaling.decimalScaleFactor);
            size_t i = 0;
            for (int32_t m = 0; m <= 63; m++) {
                for (int32_t n = m; n <= 63; n++) {
                    for (int k = 0; k < 2; k++, i++) {
                        const double err = std::fabs(d[i] - v[i]);
                        if (n <= 20) {
                            const double rel = format == ecpack::spectral_complex::UnpackedFormat::IEEE64 ? 0.0 : (format == ecpack::spectral_complex::UnpackedFormat::IBM32 ? 1e-6 : 1e-7);
                            ECPACK_CHECK(err <= rel * std::fabs(v[i]), "unpacked coefficient %zu: error %g", i, err);
                        }
                        else {
                            ECPACK_CHECK(err * std::pow(static_cast<double>(n) * (n + 1), P) <= step * (1 + 1e-12), "packed coefficient %zu: error %g", i,
                                         err);
                        }
                        ECPACK_CHECK(std::fabs(static_cast<double>(f[i]) - d[i]) <= 1e-5 * (std::fabs(d[i]) + 1e-30), "float value %zu", i);
                    }
                }
            }
        }
    }

    // Errors
    using test::throws;
    ECPACK_CHECK(throws<std::invalid_argument>([] { ecpack::spectral_complex::valueCount(ecpack::spectral_complex::Layout{ -1, 0 }); }), "negative truncation");
    ECPACK_CHECK(throws<std::invalid_argument>([] { ecpack::spectral_complex::valueCount(ecpack::spectral_complex::Layout{ 10, 11 }); }), "JS > J");
    ECPACK_CHECK(throws<std::invalid_argument>([] { ecpack::spectral_complex::valueCount(ecpack::spectral_complex::Layout{ 10, -1 }); }), "negative JS");
    ECPACK_CHECK(throws<std::invalid_argument>([&] { ecpack::spectral_complex::laplacianOperator(v.data(), v.size() - 1, l); }), "wrong count");
    ECPACK_CHECK(throws<std::invalid_argument>([&] { ecpack::spectral_complex::parameters(v, l, P, ecpack::spectral_complex::Method::bits(0)); }), "0 bits per value");
    ECPACK_CHECK(throws<std::invalid_argument>([&] { ecpack::spectral_complex::parameters(v, l, P, ecpack::spectral_complex::Method::bits(64)); }), "64 bits per value");
    const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, l, P, ecpack::spectral_complex::Method::bits(16));
    std::vector<uint8_t> small(ecpack::spectral_complex::packedSize(p) - 1);
    ECPACK_CHECK(throws<std::length_error>([&] { ecpack::spectral_complex::pack(v.data(), v.size(), p, small.data(), small.size()); }), "output too small");
    const std::vector<uint8_t> data = ecpack::spectral_complex::pack(v, p);
    std::vector<double> out(v.size());
    ECPACK_CHECK(throws<std::length_error>([&] { ecpack::spectral_complex::unpack(data.data(), data.size() - 1, p, out.data(), out.size()); }), "input too small");
    ECPACK_CHECK(throws<std::invalid_argument>([&] { ecpack::spectral_complex::unpack(data.data(), data.size(), p, out.data(), out.size() + 2); }), "unpack count");
    std::vector<double> bad(v);
    bad[1000] = std::nan("");
    ECPACK_CHECK(throws<std::range_error>([&] { ecpack::spectral_complex::parameters(bad, l, P, ecpack::spectral_complex::Method::bits(16)); }), "NaN");
    bad[1000] = HUGE_VAL;
    ECPACK_CHECK(throws<std::range_error>([&] { ecpack::spectral_complex::parameters(bad, l, P, ecpack::spectral_complex::Method::bits(16)); }), "infinity");

    std::printf("api: OK\n");
    return 0;
}
