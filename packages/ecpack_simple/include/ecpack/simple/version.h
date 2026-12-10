// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The version of ecpack_simple (major.minor.patch). Before 1.0.0 the interface may still change.
// CMakeLists.txt reads the version from this file: change it only here.
#pragma once

#define ECPACK_SIMPLE_VERSION_MAJOR 0
#define ECPACK_SIMPLE_VERSION_MINOR 0
#define ECPACK_SIMPLE_VERSION_PATCH 1
#define ECPACK_SIMPLE_VERSION       "0.0.1"

namespace ecpack::simple
{

// The version of the library, e.g. "0.0.1"
constexpr const char* version()
{
    return ECPACK_SIMPLE_VERSION;
}

}  // namespace ecpack::simple
