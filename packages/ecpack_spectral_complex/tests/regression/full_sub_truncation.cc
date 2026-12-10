// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// JS = J: there are no packed coefficients. As legacy ecCodes, the coefficients times 10^D are
// stored as IEEE floats converted by the compiler (also when the unpacked format is IBM32, i.e. in
// GRIB1), 4 or 8 bytes each, and decoded times 10^-D.

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const ecpack::spectral_complex::Layout layout{ 10, 10 };
    const std::vector<double> v = test::field(10, test::powerLaw(3.0, 1.0), 5);
    for (ecpack::spectral_complex::UnpackedFormat format : { ecpack::spectral_complex::UnpackedFormat::IEEE32, ecpack::spectral_complex::UnpackedFormat::IBM32, ecpack::spectral_complex::UnpackedFormat::IEEE64 }) {
        for (int32_t D : { 0, 2 }) {
            const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, 0.0, ecpack::spectral_complex::Method::bits(16, D), format);
            const std::vector<uint8_t> data = ecpack::spectral_complex::pack(v, p);
            const size_t bytes = format == ecpack::spectral_complex::UnpackedFormat::IEEE64 ? 8 : 4;
            ECPACK_CHECK(data.size() == v.size() * bytes, "size %zu", data.size());
            const double scale = std::pow(10.0, D);
            for (size_t i = 0; i < v.size(); i++) {
                if (bytes == 4) {
                    const float f = static_cast<float>(v[i] * scale);
                    uint32_t bits = 0;
                    std::memcpy(&bits, &f, 4);
                    ECPACK_CHECK(ecpack::spectral_complex::detail::loadBigEndian32(data.data() + 4 * i) == bits, "value %zu: not the IEEE float", i);
                }
                else {
                    ECPACK_CHECK(ecpack::spectral_complex::detail::loadBigEndian64(data.data() + 8 * i) == ecpack::spectral_complex::detail::ieee64Code(v[i] * scale), "value %zu", i);
                }
            }
            const std::vector<double> d = ecpack::spectral_complex::unpack<double>(data, p);
            const std::vector<float> f = ecpack::spectral_complex::unpack<float>(data, p);
            for (size_t i = 0; i < v.size(); i++) {
                ECPACK_CHECK(std::fabs(d[i] - v[i]) <= 1e-6 * std::fabs(v[i]) + 1e-300, "value %zu: %g, expected %g", i, d[i], v[i]);
                ECPACK_CHECK(std::fabs(f[i] - v[i]) <= 1e-6 * std::fabs(v[i]) + 1e-30, "float value %zu", i);
            }
        }
    }
    // A coefficient larger than the largest float cannot be stored in 4 bytes
    std::vector<double> big(v);
    big[3] = 1e39;
    const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(big, layout, 0.0, ecpack::spectral_complex::Method::bits(16));
    ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::pack(big, p); }), "1e39 as IEEE32 must be out of range");
    std::printf("full_sub_truncation: OK\n");
    return 0;
}
