// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack::spectral_complex::laplacianOperator against the frozen copy of legacy calculate_pfactor: bit-identical for
// many spectra (power laws, flat, steep (ECC-2393), zero-padded, all zero, random), truncations
// (including the smallest ones and the GRIB-172 corner case J - JS <= 1) and sub-truncations.

#include <cstdio>
#include <vector>

#include "legacy_reference.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const int32_t truncations[] = { 0, 1, 2, 3, 4, 5, 7, 10, 21, 42, 63, 106, 213, 319, 639, 1279 };
    const int32_t subTruncations[] = { 0, 1, 2, 5, 10, 20, 21, 40 };
    size_t checks = 0;
    uint64_t seed = 1;
    for (int32_t J : truncations) {
        for (int32_t JS : subTruncations) {
            if (JS > J)
                continue;
            std::vector<std::vector<double>> fields;
            fields.push_back(test::field(J, test::powerLaw(1.0, 1.0), seed++));
            fields.push_back(test::field(J, test::powerLaw(300.0, 2.5), seed++));
            fields.push_back(test::field(J, test::powerLaw(1e-20, 4.0), seed++));
            fields.push_back(test::field(J, test::flat(5.0), seed++));
            fields.push_back(test::field(J, test::steepNorm, seed++));
            fields.push_back(test::zeroPadded(J, JS + 1, seed++));
            fields.push_back(test::zeroPadded(J, J / 2, seed++));
            fields.push_back(std::vector<double>(static_cast<size_t>(J + 1) * static_cast<size_t>(J + 2), 0.0));
            // Rising spectrum (negative operator)
            fields.push_back(test::field(J, test::powerLaw(1.0, -2.0), seed++));
            for (const auto& v : fields) {
                const double expected = legacy::calculate_pfactor(v.data(), J, JS);
                const double got = ecpack::spectral_complex::laplacianOperator(v, ecpack::spectral_complex::Layout{ J, JS });
                ECPACK_CHECK(test::sameBits(expected, got), "J=%d JS=%d: operator %.17g, legacy %.17g", J, JS, got, expected);
                checks++;
            }
        }
    }
    std::printf("operator_reference: %zu operators bit-identical to legacy calculate_pfactor\n", checks);
    return 0;
}
