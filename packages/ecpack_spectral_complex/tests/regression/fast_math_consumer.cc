// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A consumer that compiles the header code with -ffast-math after the usage requirements of
// ecpack::spectral_complex_headers (tests/regression/CMakeLists.txt sets it on this file only): NaN and infinite
// coefficients must still be rejected (attack: std::isnan / std::isfinite were folded away and the
// coefficients were coded as garbage). The rounding may differ with -ffast-math: only the checks are tested.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const ecpack::spectral_complex::Layout layout{ 21, 5 };
    const std::vector<double> base = test::field(21, test::powerLaw(10.0, 2.0), 7);
    // NaN and infinity from bit patterns (a constant could be folded with -ffast-math)
    const uint64_t nanBits = 0x7ff8000000000000ULL, infBits = 0x7ff0000000000000ULL, negInfBits = 0xfff0000000000000ULL;
    size_t checks = 0;
    for (uint64_t special : { nanBits, infBits, negInfBits }) {
        double x = 0;
        std::memcpy(&x, &special, sizeof x);
        for (size_t at : { size_t{ 202 }, base.size() - 1 }) {  // packed coefficients (202: m = 5, n = 6)
            std::vector<double> v(base);
            v[at] = x;
            for (ecpack::spectral_complex::ReferenceFormat ref : { ecpack::spectral_complex::ReferenceFormat::IEEE32, ecpack::spectral_complex::ReferenceFormat::IBM32 }) {
                ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, 1.0, ecpack::spectral_complex::Method::bits(16).referenceFormat(ref)); }),
                             "special 0x%016llx at %zu must be rejected", static_cast<unsigned long long>(special), at);
                checks++;
            }
        }
        // An unpacked coefficient: NaN is rejected by the float coding (IEEE32, IBM32)
        if (special == nanBits) {
            std::vector<double> v(base);
            v[3] = x;
            for (ecpack::spectral_complex::UnpackedFormat f : { ecpack::spectral_complex::UnpackedFormat::IEEE32, ecpack::spectral_complex::UnpackedFormat::IBM32 }) {
                const ecpack::spectral_complex::ReferenceFormat ref = f == ecpack::spectral_complex::UnpackedFormat::IBM32 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
                const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, 1.0, ecpack::spectral_complex::Method::bits(16).referenceFormat(ref), f);
                ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::pack(v, p); }), "NaN unpacked coefficient must be rejected");
                checks++;
            }
        }
    }
    // Float coefficients: the same checks (the floats are converted to double)
    const uint32_t nanBits32 = 0x7fc00000U, infBits32 = 0x7f800000U, negInfBits32 = 0xff800000U;
    const std::vector<float> basef(base.begin(), base.end());
    for (uint32_t special : { nanBits32, infBits32, negInfBits32 }) {
        float x = 0;
        std::memcpy(&x, &special, sizeof x);
        for (size_t at : { size_t{ 202 }, basef.size() - 1 }) {
            std::vector<float> v(basef);
            v[at] = x;
            ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::parameters(v, layout, 1.0, ecpack::spectral_complex::Method::bits(16)); }),
                         "float special 0x%08x at %zu must be rejected", static_cast<unsigned>(special), at);
            checks++;
        }
    }
    std::printf("fast_math_consumer: %zu rejections\n", checks);
    return 0;
}
