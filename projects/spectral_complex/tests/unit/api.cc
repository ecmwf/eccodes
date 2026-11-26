// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The public interface: counts and sizes, the vector and pointer overloads, the accuracy of the
// round trip, and the errors (invalid layouts, wrong counts, small buffers, invalid bits per value).

#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "spectral_complex/spectral_complex.h"
#include "test_fields.h"

int main()
{
    // Counts and sizes
    const sc::Layout l{ 63, 20 };
    SC_CHECK(sc::valueCount(l) == 64 * 65, "valueCount");
    SC_CHECK(sc::unpackedCount(l) == 21 * 22, "unpackedCount");
    SC_CHECK(sc::packedCount(l) == 64 * 65 - 21 * 22, "packedCount");
    SC_CHECK(sc::unpackedCount(sc::Layout{ 5, 5 }) == 42 && sc::packedCount(sc::Layout{ 5, 5 }) == 0, "JS = J: everything unpacked");
    SC_CHECK(sc::valueCount(sc::Layout{ 0, 0 }) == 2, "J = 0");

    const std::vector<double> v = test::field(63, test::powerLaw(100.0, 2.0), 1);
    const double P = sc::laplacianOperator(v, l);
    SC_CHECK(std::isfinite(P) && P > 0, "operator of a falling spectrum: %g", P);

    for (sc::UnpackedFormat format : { sc::UnpackedFormat::IEEE32, sc::UnpackedFormat::IEEE64, sc::UnpackedFormat::IBM32 }) {
        const sc::ReferenceFormat ref = format == sc::UnpackedFormat::IBM32 ? sc::ReferenceFormat::IBM32 : sc::ReferenceFormat::IEEE32;
        for (int32_t bpv : { 8, 16, 24 }) {
            const sc::Parameters p = sc::parameters(v, l, P, sc::Method::bits(bpv).referenceFormat(ref), format);
            const size_t bytes = format == sc::UnpackedFormat::IEEE64 ? 8 : 4;
            SC_CHECK(sc::packedSize(p) == 21 * 22 * bytes + (sc::packedCount(l) * static_cast<size_t>(bpv) + 7) / 8, "packedSize");

            // Vector and pointer overloads give the same data and values
            const std::vector<uint8_t> a = sc::pack(v, p);
            std::vector<uint8_t> b(sc::packedSize(p) + 3, 0xAA);
            sc::pack(v.data(), v.size(), p, b.data(), b.size());
            SC_CHECK(std::memcmp(a.data(), b.data(), a.size()) == 0 && b[a.size()] == 0xAA, "pointer overload");
            const std::vector<double> d = sc::unpack<double>(a, p);
            std::vector<double> d2(v.size());
            sc::unpack(a.data(), a.size(), p, d2.data(), d2.size());
            SC_CHECK(d == d2, "unpack overloads");
            const std::vector<float> f = sc::unpack<float>(a, p);

            // Accuracy: a packed coefficient is within one step 2^E * 10^-D / (n(n+1))^P; the
            // unpacked ones are exact to the precision of their format
            const double step = std::ldexp(1.0, p.scaling.binaryScaleFactor) * std::pow(10.0, -p.scaling.decimalScaleFactor);
            size_t i = 0;
            for (int32_t m = 0; m <= 63; m++) {
                for (int32_t n = m; n <= 63; n++) {
                    for (int k = 0; k < 2; k++, i++) {
                        const double err = std::fabs(d[i] - v[i]);
                        if (n <= 20) {
                            const double rel = format == sc::UnpackedFormat::IEEE64 ? 0.0 : (format == sc::UnpackedFormat::IBM32 ? 1e-6 : 1e-7);
                            SC_CHECK(err <= rel * std::fabs(v[i]), "unpacked coefficient %zu: error %g", i, err);
                        }
                        else {
                            SC_CHECK(err * std::pow(static_cast<double>(n) * (n + 1), P) <= step * (1 + 1e-12), "packed coefficient %zu: error %g", i,
                                     err);
                        }
                        SC_CHECK(std::fabs(static_cast<double>(f[i]) - d[i]) <= 1e-5 * (std::fabs(d[i]) + 1e-30), "float value %zu", i);
                    }
                }
            }
        }
    }

    // Errors
    using test::throws;
    SC_CHECK(throws<std::invalid_argument>([] { sc::valueCount(sc::Layout{ -1, 0 }); }), "negative truncation");
    SC_CHECK(throws<std::invalid_argument>([] { sc::valueCount(sc::Layout{ 10, 11 }); }), "JS > J");
    SC_CHECK(throws<std::invalid_argument>([] { sc::valueCount(sc::Layout{ 10, -1 }); }), "negative JS");
    SC_CHECK(throws<std::invalid_argument>([&] { sc::laplacianOperator(v.data(), v.size() - 1, l); }), "wrong count");
    SC_CHECK(throws<std::invalid_argument>([&] { sc::parameters(v, l, P, sc::Method::bits(0)); }), "0 bits per value");
    SC_CHECK(throws<std::invalid_argument>([&] { sc::parameters(v, l, P, sc::Method::bits(64)); }), "64 bits per value");
    const sc::Parameters p = sc::parameters(v, l, P, sc::Method::bits(16));
    std::vector<uint8_t> small(sc::packedSize(p) - 1);
    SC_CHECK(throws<std::length_error>([&] { sc::pack(v.data(), v.size(), p, small.data(), small.size()); }), "output too small");
    const std::vector<uint8_t> data = sc::pack(v, p);
    std::vector<double> out(v.size());
    SC_CHECK(throws<std::length_error>([&] { sc::unpack(data.data(), data.size() - 1, p, out.data(), out.size()); }), "input too small");
    SC_CHECK(throws<std::invalid_argument>([&] { sc::unpack(data.data(), data.size(), p, out.data(), out.size() + 2); }), "unpack count");
    std::vector<double> bad(v);
    bad[1000] = std::nan("");
    SC_CHECK(throws<std::range_error>([&] { sc::parameters(bad, l, P, sc::Method::bits(16)); }), "NaN");
    bad[1000] = HUGE_VAL;
    SC_CHECK(throws<std::range_error>([&] { sc::parameters(bad, l, P, sc::Method::bits(16)); }), "infinity");

    std::printf("api: OK\n");
    return 0;
}
