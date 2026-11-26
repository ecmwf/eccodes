// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The version of the header, of sc::version() and of the CMake project agree

#include <cstdio>
#include <cstring>
#include <string>

#include "spectral_complex/spectral_complex.h"
#include "test_fields.h"

int main()
{
    const std::string expected = std::to_string(SPECTRAL_COMPLEX_VERSION_MAJOR) + "." + std::to_string(SPECTRAL_COMPLEX_VERSION_MINOR) + "." +
                                 std::to_string(SPECTRAL_COMPLEX_VERSION_PATCH);
    SC_CHECK(expected == SPECTRAL_COMPLEX_VERSION, "version macros %s and %s", expected.c_str(), SPECTRAL_COMPLEX_VERSION);
    SC_CHECK(std::strcmp(sc::version(), SPECTRAL_COMPLEX_VERSION) == 0, "sc::version() %s", sc::version());
    SC_CHECK(std::strcmp(sc::version(), SPECTRAL_COMPLEX_PROJECT_VERSION) == 0, "CMake project version %s", SPECTRAL_COMPLEX_PROJECT_VERSION);
    std::printf("version: %s\n", sc::version());
    return 0;
}
