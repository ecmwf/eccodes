// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The version of spectral_complex (major.minor.patch). Before 1.0.0 the interface may still change.
// CMakeLists.txt reads the version from this file: change it only here.

#pragma once

#define SPECTRAL_COMPLEX_VERSION_MAJOR 0
#define SPECTRAL_COMPLEX_VERSION_MINOR 0
#define SPECTRAL_COMPLEX_VERSION_PATCH 1
#define SPECTRAL_COMPLEX_VERSION       "0.0.1"

namespace sc
{

// The version of the library, e.g. "0.0.1"
constexpr const char* version()
{
    return SPECTRAL_COMPLEX_VERSION;
}

}  // namespace sc
