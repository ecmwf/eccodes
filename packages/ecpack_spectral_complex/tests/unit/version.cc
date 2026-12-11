// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The version of the header, of ecpack::spectral_complex::version() and of the CMake project agree

#include <cstdio>
#include <cstring>
#include <string>

#include "ecpack/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const std::string expected = std::to_string(ECPACK_SPECTRAL_COMPLEX_VERSION_MAJOR) + "." + std::to_string(ECPACK_SPECTRAL_COMPLEX_VERSION_MINOR) + "." +
                                 std::to_string(ECPACK_SPECTRAL_COMPLEX_VERSION_PATCH);
    ECPACK_CHECK(expected == ECPACK_SPECTRAL_COMPLEX_VERSION, "version macros %s and %s", expected.c_str(), ECPACK_SPECTRAL_COMPLEX_VERSION);
    ECPACK_CHECK(std::strcmp(ecpack::spectral_complex::version(), ECPACK_SPECTRAL_COMPLEX_VERSION) == 0, "ecpack::spectral_complex::version() %s", ecpack::spectral_complex::version());
    ECPACK_CHECK(std::strcmp(ecpack::spectral_complex::version(), ECPACK_SPECTRAL_COMPLEX_PROJECT_VERSION) == 0, "CMake project version %s", ECPACK_SPECTRAL_COMPLEX_PROJECT_VERSION);
    std::printf("version: %s\n", ecpack::spectral_complex::version());
    return 0;
}
