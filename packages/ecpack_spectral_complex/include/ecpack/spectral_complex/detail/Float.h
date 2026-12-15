// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The 32-bit IEEE and IBM floats of the unpacked coefficients, coded exactly as legacy ecCodes
// (grib_ieee_to_long, grib_long_to_ieee, grib_ibm_to_long, grib_long_to_ibm). These differ from a
// conversion by the compiler: the mantissa is rounded half up, numbers below the smallest normal
// number are coded as (signed) zero, and an IEEE number with exponent 0 (denormal) decodes as if its
// exponent were 1 with the implicit bit set.

#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace ecpack::spectral_complex::detail
{

// The bits of x, hidden from the optimiser: Clang recognises an exponent test of the bits as a
// floating-point class test and folds it away under -ffast-math / -ffinite-math-only / -fno-honor-nans.
// An empty asm statement (64-bit targets) or a volatile copy keeps the integer test.
inline uint64_t opaqueBits(double x)
{
    uint64_t bits = 0;
    std::memcpy(&bits, &x, sizeof bits);
#if (defined(__GNUC__) || defined(__clang__)) && UINTPTR_MAX == 0xffffffffffffffffULL
    __asm__("" : "+r"(bits));
    return bits;
#else
    volatile uint64_t copy = bits;
    return copy;
#endif
}

// NaN and infinity from the bit pattern: unlike std::isnan / std::isfinite, these cannot be folded away
// by -ffast-math, -ffinite-math-only or -fno-honor-nans in the code that includes this header
inline bool isFiniteBits(double x)
{
    const uint64_t bits = opaqueBits(x);
    return ((bits >> 52) & 0x7ff) != 0x7ff;
}

inline bool isNanBits(double x)
{
    const uint64_t bits = opaqueBits(x);
    return ((bits >> 52) & 0x7ff) == 0x7ff && (bits & 0xfffffffffffffULL) != 0;
}

// IEEE 754 single precision bits of x, as legacy ecCodes codes them. Throws std::range_error if
// |x| is larger than the largest float or x is NaN.
uint32_t ieee32Code(double x);

// The value of the IEEE 754 single precision bits, as legacy ecCodes decodes them
double ieee32Value(uint32_t code);

// IBM single precision bits of x, as legacy ecCodes codes them. Throws std::range_error if |x| is
// larger than the largest IBM float or x is NaN.
uint32_t ibm32Code(double x);

// The value of the IBM single precision bits, as legacy ecCodes decodes them
double ibm32Value(uint32_t code);

// The largest IEEE and IBM single precision numbers
double ieee32Max();
double ibm32Max();

// IEEE 754 double precision bits of x (its memory representation)
inline uint64_t ieee64Code(double x)
{
    uint64_t code = 0;
    std::memcpy(&code, &x, sizeof code);
    return code;
}

inline double ieee64Value(uint64_t code)
{
    double x = 0;
    std::memcpy(&x, &code, sizeof x);
    return x;
}

// Big-endian stores and loads of 4 and 8 bytes (the byte order of GRIB)
inline void storeBigEndian32(uint8_t* p, uint32_t v)
{
    p[0] = static_cast<uint8_t>(v >> 24);
    p[1] = static_cast<uint8_t>(v >> 16);
    p[2] = static_cast<uint8_t>(v >> 8);
    p[3] = static_cast<uint8_t>(v);
}

inline void storeBigEndian64(uint8_t* p, uint64_t v)
{
    storeBigEndian32(p, static_cast<uint32_t>(v >> 32));
    storeBigEndian32(p + 4, static_cast<uint32_t>(v));
}

inline uint32_t loadBigEndian32(const uint8_t* p)
{
    return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) | (static_cast<uint32_t>(p[2]) << 8) |
           static_cast<uint32_t>(p[3]);
}

inline uint64_t loadBigEndian64(const uint8_t* p)
{
    return (static_cast<uint64_t>(loadBigEndian32(p)) << 32) | loadBigEndian32(p + 4);
}

}  // namespace ecpack::spectral_complex::detail
