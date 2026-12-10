// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The scaled coefficients are so close to each other that no binary scale factor >= -127 fills the
// bits (an underflow). Legacy ecCodes then codes all packed coefficients as 0 with R = 0 and E = 0;
// with the GRIBEX sh bug also the scaled unpacked row is coded as 0 (its decimal scaling is 0).

#include <cstdio>
#include <vector>

#include "legacy_reference.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const int32_t J = 21;
    const int32_t JS = 5;
    const ecpack::spectral_complex::Layout layout{ J, JS };
    // Packed coefficients of about 1e-36 (range below 2^-103 = 2^-127 * 2^24): an underflow with 24 bits
    std::vector<double> v = test::field(J, test::flat(1e-36), 3);
    for (bool gribex : { false, true }) {
        const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, 0.0, ecpack::spectral_complex::Method::bits(24), ecpack::spectral_complex::UnpackedFormat::IEEE32, gribex);
        ECPACK_CHECK(p.zeroCodes, "an underflow is expected (E would be %d)", p.scaling.binaryScaleFactor);
        const std::vector<uint8_t> data = ecpack::spectral_complex::pack(v, p);
        const legacy::Packed expected = legacy::pack_double(v.data(), J, JS, 0.0, 24, 0, 1, gribex);
        ECPACK_CHECK(expected.err == legacy::SUCCESS && data == expected.buf, "gribex=%d: data differ from legacy", gribex);
        const size_t unpacked = ecpack::spectral_complex::unpackedCount(layout) * 4;
        for (size_t i = unpacked; i < data.size(); i++)
            ECPACK_CHECK(data[i] == 0, "byte %zu of the packed part is not 0", i);
        ecpack::spectral_complex::Parameters u = p;  // as the message stores it: R = 0, E = 0
        const std::vector<double> d = ecpack::spectral_complex::unpack<double>(data, u);
        size_t i = 0;
        for (int32_t m = 0; m <= J; m++)
            for (int32_t n = m; n <= J; n++)
                for (int k = 0; k < 2; k++, i++)
                    if (n > JS)
                        ECPACK_CHECK(d[i] == 0, "m=%d n=%d: %g", m, n, d[i]);
    }
    std::printf("underflow_zero_codes: OK\n");
    return 0;
}
