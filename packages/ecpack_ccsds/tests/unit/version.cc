// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Unit test: the version of the header (ECPACK_CCSDS_VERSION_*, ecpack::ccsds::version()) is the version of the
// CMake project (PROJECT_VERSION), and the main header provides it.
#include <cstring>
#include <cstdint>
#include <iostream>
#include <string>

#include "ecpack/ccsds.h"

static_assert(ECPACK_CCSDS_VERSION_MAJOR >= 0 && ECPACK_CCSDS_VERSION_MINOR >= 0 && ECPACK_CCSDS_VERSION_PATCH >= 0, "version numbers");
static_assert(ecpack::ccsds::version()[0] != '\0', "version() is a constant expression");

int main()
{
    int32_t failures = 0;
    const std::string fromNumbers = std::to_string(ECPACK_CCSDS_VERSION_MAJOR) + "." + std::to_string(ECPACK_CCSDS_VERSION_MINOR) + "." +
                                    std::to_string(ECPACK_CCSDS_VERSION_PATCH);
    if (fromNumbers != ECPACK_CCSDS_VERSION) {
        std::cerr << "FAIL: ECPACK_CCSDS_VERSION " << ECPACK_CCSDS_VERSION << " differs from the numbers " << fromNumbers << "\n";
        ++failures;
    }
    if (std::strcmp(ecpack::ccsds::version(), ECPACK_CCSDS_VERSION) != 0) {
        std::cerr << "FAIL: ecpack::ccsds::version() " << ecpack::ccsds::version() << " differs from ECPACK_CCSDS_VERSION " << ECPACK_CCSDS_VERSION << "\n";
        ++failures;
    }
    if (std::string(ECPACK_CCSDS_VERSION) != ECPACK_CCSDS_PROJECT_VERSION) {
        std::cerr << "FAIL: ECPACK_CCSDS_VERSION " << ECPACK_CCSDS_VERSION << " differs from the CMake project version " << ECPACK_CCSDS_PROJECT_VERSION << "\n";
        ++failures;
    }
    if (failures != 0) {
        return 1;
    }
    std::cout << "OK ecpack_ccsds " << ecpack::ccsds::version() << "\n";
    return 0;
}
