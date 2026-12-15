/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#pragma once

#include <type_traits>

/* Return n to the power of s.
 * Internal linkage (static): every file gets its own copy, compiled with the floating-point options of
 * that file. As an inline function the linker kept one copy for the whole library, possibly from a file
 * compiled with the fast floating-point model of the compiler (icx 2024.2.1: 10^-10 four ulps off), also
 * for the packing code that is compiled with IEEE options (see src/eccodes/CMakeLists.txt). */
template <typename T>
static constexpr T codes_power(long s, long n)
{
    T divisor = 1.0;
    if (s == 0)
        return 1.0;
    if (s == 1)
        return n;
    while (s < 0) {
        divisor /= n;
        s++;
    }
    while (s > 0) {
        divisor *= n;
        s--;
    }
    return divisor;
}

namespace eccodes
{

/* Round a non-negative x half away from zero, as lround does, into an unsigned
   type that may be wider than long. Unlike (T)(x + 0.5), 0.49999999999999994
   gives 0. The fractional part x - t is exact, and there is no libm call. */
template <typename T>
constexpr T round_to_unsigned(double x)
{
    static_assert(std::is_unsigned_v<T>, "round_to_unsigned needs an unsigned integer type");
    const T t = static_cast<T>(x);
    return static_cast<T>(t + (x - static_cast<double>(t) >= 0.5 ? 1 : 0));
}

}  // namespace eccodes
