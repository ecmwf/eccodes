// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user program of the install test: packs and unpacks a spectral field with the installed spectral_complex
#include <cmath>
#include <iostream>
#include <vector>

#include "spectral_complex/spectral_complex.h"

int main()
{
    const sc::Layout layout{ 63, 20 };
    std::vector<double> values(sc::valueCount(layout));
    size_t i = 0;
    for (int m = 0; m <= layout.truncation; ++m) {
        for (int n = m; n <= layout.truncation; ++n) {
            values[i++] = std::cos(0.1 * m + n) / (1.0 + n * n);
            values[i++] = m == 0 ? 0.0 : std::sin(0.3 * m - n) / (1.0 + n * n);
        }
    }
    const double P = sc::laplacianOperator(values, layout);
    const sc::Parameters p = sc::parameters(values, layout, P, sc::Method::bits(16));
    const std::vector<double> back = sc::unpack<double>(sc::pack(values, p), p);
    for (size_t k = 0; k < values.size(); ++k) {
        if (!(std::fabs(back[k] - values[k]) <= 1e-3)) {
            std::cerr << "FAIL: value " << k << '\n';
            return 1;
        }
    }
    std::cout << "OK spectral_complex " << sc::version() << '\n';
    return 0;
}
