// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// IEEE and IBM single precision floats as legacy ecCodes codes them (src/eccodes/grib_ieeefloat.cc,
// src/eccodes/grib_ibmfloat.cc). The arithmetic is the same, step by step, so that the coded bits
// are identical.

#include "ecpack/spectral_complex/detail/Float.h"

#include <array>
#include <cmath>
#include <stdexcept>
#include <string>

namespace ecpack::spectral_complex::detail
{
namespace
{

// n to the power of s, by repeated multiplication or division (like codes_power of ecCodes)
constexpr double power(int64_t s, int64_t n)
{
    double divisor = 1.0;
    if (s == 0)
        return 1.0;
    if (s == 1)
        return static_cast<double>(n);
    while (s < 0) {
        divisor /= static_cast<double>(n);
        s++;
    }
    while (s > 0) {
        divisor *= static_cast<double>(n);
        s--;
    }
    return divisor;
}

// IEEE table: e[i] = 2^(i - 150) for i = 1..254 (e[0] = 0), v[i] = e[i] * 0x800000
struct IeeeTable
{
    static constexpr int size = 255;
    static constexpr uint32_t mantissaMin = 0x800000;
    static constexpr uint32_t mantissaMax = 0xffffff;
    std::array<double, size> e{};
    std::array<double, size> v{};
    double vmin = 0;
    double vmax = 0;
};

constexpr IeeeTable makeIeeeTable()
{
    IeeeTable t{};
    for (int i = 1; i < IeeeTable::size; ++i) {
        t.e[i] = power(i - 150, 2);
        t.v[i] = t.e[i] * IeeeTable::mantissaMin;
    }
    t.vmin = t.e[1] * IeeeTable::mantissaMin;
    t.vmax = t.e[254] * IeeeTable::mantissaMax;
    return t;
}

constexpr IeeeTable ieeeTable = makeIeeeTable();

// IBM table: e[i] = 16^(i - 70) for i = 0..127, v[i] = e[i] * 0x100000
struct IbmTable
{
    static constexpr int size = 128;
    static constexpr uint32_t mantissaMin = 0x100000;
    static constexpr uint32_t mantissaMax = 0xffffff;
    std::array<double, size> e{};
    std::array<double, size> v{};
    double vmin = 0;
    double vmax = 0;
};

constexpr IbmTable makeIbmTable()
{
    IbmTable t{};
    for (int i = 0; i < IbmTable::size; ++i) {
        t.e[i] = power(i - 70, 16);
        t.v[i] = t.e[i] * IbmTable::mantissaMin;
    }
    t.vmin = t.e[0] * IbmTable::mantissaMin;
    t.vmax = t.e[127] * IbmTable::mantissaMax;
    return t;
}

constexpr IbmTable ibmTable = makeIbmTable();

// The index jl with xx[jl] <= x < xx[jl + 1] of an ascending array of n + 1 values (legacy binary_search)
uint64_t binarySearch(const double* xx, uint64_t n, double x)
{
    uint64_t jl = 0;
    uint64_t ju = n;
    while (ju - jl > 1) {
        const uint64_t jm = (ju + jl) >> 1;
        if (x >= xx[jm])
            jl = jm;
        else
            ju = jm;
    }
    return jl;
}

[[noreturn]] void tooLarge(const char* format, double x, double xmax)
{
    throw std::range_error(std::string("Spectral complex packing: the number ") + std::to_string(x) + " cannot be coded as an " + format +
                           " float (largest " + std::to_string(xmax) + ")");
}

}  // namespace

uint32_t ieee32Code(double x)
{
    uint64_t s = 0;
    const uint64_t mmax = 0xffffff;
    const uint64_t mmin = 0x800000;
    const double rmmax = static_cast<double>(mmax) + 0.5;

    if (isNanBits(x))
        tooLarge("IEEE", x, ieeeTable.vmax);
    if (x < 0) {
        s = 1;
        x = -x;
    }
    // Underflow: a signed zero
    if (x < ieeeTable.vmin)
        return static_cast<uint32_t>(s << 31);
    // Overflow
    if (x > ieeeTable.vmax)
        tooLarge("IEEE", s ? -x : x, ieeeTable.vmax);

    uint64_t e = binarySearch(ieeeTable.v.data(), 254, x);
    x /= ieeeTable.e[e];
    while (x < static_cast<double>(mmin)) {
        x *= 2;
        e--;
    }
    while (x > rmmax) {
        x /= 2;
        e++;
    }
    uint64_t m = static_cast<uint64_t>(x + 0.5);
    if (m > mmax) {
        e++;
        m = 0x800000;
    }
    return static_cast<uint32_t>((s << 31) | (e << 23) | (m & 0x7fffff));
}

double ieee32Value(uint32_t code)
{
    const uint32_t s = code & 0x80000000u;
    uint32_t c = (code & 0x7f800000u) >> 23;
    uint32_t m = code & 0x007fffffu;

    if (c == 0 && m == 0)
        return 0;
    // Exponent 255: infinity or NaN
    if (c == 255) {
        if (m != 0)
            return std::nan("");
        return s ? -HUGE_VAL : HUGE_VAL;
    }
    if (c == 0) {
        m |= 0x800000;
        c = 1;
    }
    else {
        m |= 0x800000;
    }
    double val = m * ieeeTable.e[c];
    if (s)
        val = -val;
    return val;
}

uint32_t ibm32Code(double x)
{
    uint64_t s = 0;
    const uint64_t mmax = 0xffffff;
    const uint64_t mmin = 0x800000;  // as legacy ecCodes (not the IBM normalisation 0x100000)
    const double rmmax = static_cast<double>(mmax) + 0.5;

    if (isNanBits(x))
        tooLarge("IBM", x, ibmTable.vmax);
    if (x < 0) {
        s = 1;
        x = -x;
    }
    // Underflow: a signed zero
    if (x < ibmTable.vmin)
        return static_cast<uint32_t>(s << 31);
    // Overflow
    if (x > ibmTable.vmax)
        tooLarge("IBM", s ? -x : x, ibmTable.vmax);

    uint64_t e = binarySearch(ibmTable.v.data(), 127, x);
    x /= ibmTable.e[e];
    while (x < static_cast<double>(mmin)) {
        x *= 16;
        e--;
    }
    while (x > rmmax) {
        x /= 16;
        e++;
    }
    uint64_t m = static_cast<uint64_t>(x + 0.5);
    if (m > mmax) {
        e++;
        m = 0x800000;
    }
    return static_cast<uint32_t>((s << 31) | (e << 24) | m);
}

double ibm32Value(uint32_t code)
{
    const uint32_t s = code & 0x80000000u;
    const uint32_t c = (code & 0x7f000000u) >> 24;
    const uint32_t m = code & 0x00ffffffu;

    double val = m;
    if (c == 0 && m <= 1)
        return 0;
    val *= ibmTable.e[c];
    if (s)
        val = -val;
    return val;
}

double ieee32Max()
{
    return ieeeTable.vmax;
}

double ibm32Max()
{
    return ibmTable.vmax;
}

}  // namespace ecpack::spectral_complex::detail
