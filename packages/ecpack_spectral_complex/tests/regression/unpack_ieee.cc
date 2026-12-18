// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Unpacking must round every operation as IEEE arithmetic, like legacy ecCodes: the factors
// 1 / (n(n+1))^P with std::pow and a correctly rounded division, and every packed coefficient as
// d * ((code * 2^E) + R) * factor with each operation rounded separately. Compilers whose default
// floating-point model is not IEEE (nvc++ without -Kieee: vectorised pow and division with a few ulps
// of error; contraction into fused multiply-adds) decoded values that differed from legacy ecCodes in
// the last bits (ecCodes test grib_spectral_complex_legacy with nvc++ 26.1: "Different decoding").

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

// Called through a volatile pointer: one scalar call per value, never vectorised or inlined
static double scalarPow(double x, double y)
{
    return std::pow(x, y);
}
static double (*volatile powFunction)(double, double) = scalarPow;

static uint64_t bitsOf(double x)
{
    uint64_t b = 0;
    std::memcpy(&b, &x, sizeof b);
    return b;
}

// The decoded coefficients with every operation rounded separately (volatile prevents contraction)
static std::vector<double> reference(const std::vector<double>& codes, const ecpack::spectral_complex::Parameters& p,
                                     const std::vector<double>& unpacked)
{
    const int32_t J = p.layout.truncation;
    const int32_t JS = p.layout.subTruncation;
    std::vector<double> factors(static_cast<size_t>(J) + 1, 0.0);
    for (int32_t n = 1; n <= J; n++) {
        volatile double operat = powFunction(static_cast<double>(n) * (n + 1), p.laplacianOperator);
        volatile double inverse = 1.0 / operat;
        factors[static_cast<size_t>(n)] = inverse;
    }
    const double d = ecpack::simple::detail::sp_power<double>(-p.scaling.decimalScaleFactor, 10);
    const double s = ecpack::simple::detail::sp_power<double>(p.scaling.binaryScaleFactor, 2);
    std::vector<double> v;
    size_t i = 0, j = 0;
    for (int32_t m = 0; m <= J; m++) {
        for (int32_t n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++) {
                if (n <= JS) {
                    v.push_back(unpacked[i++]);
                    continue;
                }
                volatile double scaled = codes[j++] * s;
                volatile double shifted = scaled + p.scaling.referenceValue;
                volatile double decimal = d * shifted;
                volatile double value = decimal * factors[static_cast<size_t>(n)];
                v.push_back(m == 0 && k == 1 ? 0.0 : value);
            }
        }
    }
    return v;
}

int main()
{
    int32_t failures = 0;
    int32_t fields = 0;
    const double operators[] = { 0.5, 1.0, -0.25, 0.83, 1.7 };
    for (int32_t J : { 21, 106, 255, 639 }) {
        for (double P : operators) {
            for (int32_t D : { 0, 2, -3 }) {
                const int32_t JS = 20;
                const ecpack::spectral_complex::Layout layout{ J, JS };
                const std::vector<double> v = test::field(J, test::powerLaw(5.0, 1.0 + P), static_cast<uint64_t>(J) * 7 + static_cast<uint64_t>(D + 5));
                ecpack::spectral_complex::Parameters p;
                try {
                    p = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(24, D));
                }
                catch (const std::exception& e) {
                    std::fprintf(stderr, "J=%d P=%g D=%d: %s\n", J, P, D, e.what());
                    continue;  // not codable with this scaling
                }
                ++fields;
                const std::vector<uint8_t> packed = ecpack::spectral_complex::pack(v, p);
                const std::vector<double> got = ecpack::spectral_complex::unpack<double>(packed, p);

                // The codes and the unpacked coefficients, decoded without the arithmetic under test
                const size_t unpacked = ecpack::spectral_complex::unpackedCount(layout);
                const size_t bytes = 4;  // IEEE32 (the default unpacked format)
                std::vector<double> codes(got.size() - unpacked);
                ecpack::simple::unpack(packed.data() + unpacked * bytes, packed.size() - unpacked * bytes,
                                       ecpack::spectral_complex::detail::codeScaling(p.scaling.bitsPerValue), codes.data(), codes.size());
                std::vector<double> first(unpacked);
                for (size_t i = 0; i < unpacked; i++) {
                    uint32_t b = 0;
                    for (size_t k = 0; k < 4; k++)
                        b = (b << 8) | packed[4 * i + k];
                    float f = 0;
                    std::memcpy(&f, &b, sizeof f);
                    first[i] = f;
                }
                const std::vector<double> expected = reference(codes, p, first);
                for (size_t i = 0; i < got.size(); i++) {
                    if (bitsOf(got[i]) != bitsOf(expected[i])) {
                        if (failures < 10)
                            std::fprintf(stderr, "J=%d P=%g D=%d value %zu: decoded %.17g, expected %.17g\n", J, P, D, i, got[i], expected[i]);
                        ++failures;
                    }
                }
            }
        }
    }
    if (fields < 40) {
        std::fprintf(stderr, "unpack_ieee: only %d fields could be packed\n", fields);
        return 1;
    }
    if (failures != 0) {
        std::fprintf(stderr, "unpack_ieee: %d values decoded with a different rounding (is the floating-point model IEEE?)\n", failures);
        return 1;
    }
    std::printf("unpack_ieee: OK\n");
    return 0;
}
