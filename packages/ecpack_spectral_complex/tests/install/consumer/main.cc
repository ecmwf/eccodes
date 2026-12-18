// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user program of the install test: packs and unpacks a spectral field with the installed ecpack_spectral_complex
#include <cmath>
#include <iostream>
#include <vector>

#include "ecpack/spectral_complex.h"

int main()
{
    const ecpack::spectral_complex::Layout layout{ 63, 20 };
    std::vector<double> values(ecpack::spectral_complex::valueCount(layout));
    size_t i = 0;
    for (int m = 0; m <= layout.truncation; ++m) {
        for (int n = m; n <= layout.truncation; ++n) {
            values[i++] = std::cos(0.1 * m + n) / (1.0 + n * n);
            values[i++] = m == 0 ? 0.0 : std::sin(0.3 * m - n) / (1.0 + n * n);
        }
    }
    const double P = ecpack::spectral_complex::laplacianOperator(values, layout);
    const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(values, layout, P, ecpack::spectral_complex::Method::bits(16));
    const std::vector<double> back = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(values, p), p);
    for (size_t k = 0; k < values.size(); ++k) {
        if (!(std::fabs(back[k] - values[k]) <= 1e-3)) {
            std::cerr << "FAIL: value " << k << '\n';
            return 1;
        }
    }
    std::cout << "OK ecpack_spectral_complex " << ecpack::spectral_complex::version() << '\n';
    return 0;
}
