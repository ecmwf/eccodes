// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// check_data_values_range accepts finite values strictly inside +-DBL_MAX. Its check is a lambda
// without captures that read a local constexpr limit, which MSVC rejects (error C3493, "cannot be
// implicitly captured"): the library did not compile with MSVC. This test checks the values at
// both sides of the limit.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "ecpack/simple/detail/Utils.h"

using ecpack::simple::detail::check_data_values_range;

static int32_t failures = 0;

static void expect(bool accepted, double mn, double mx, const std::string& what)
{
    bool ok = true;
    try {
        check_data_values_range(mn, mx);
    }
    catch (const std::runtime_error&) {
        ok = false;
    }
    if (ok != accepted) {
        std::cerr << "FAIL: " << what << (accepted ? " must be accepted\n" : " must be rejected\n");
        ++failures;
    }
}

int main()
{
    const double below = std::nextafter(DBL_MAX, 0.0);  // the largest finite value below DBL_MAX
    const double inf = std::numeric_limits<double>::infinity();
    expect(true, -below, below, "the range -(DBL_MAX - 1 ulp) to DBL_MAX - 1 ulp");
    expect(false, 0, DBL_MAX, "a maximum of DBL_MAX");
    expect(false, -DBL_MAX, 0, "a minimum of -DBL_MAX");
    expect(false, 0, inf, "a maximum of infinity");
    expect(false, std::nan(""), 0, "a minimum of NaN");
    if (failures == 0) {
        std::cout << "OK\n";
    }
    return failures == 0 ? 0 : 1;
}
