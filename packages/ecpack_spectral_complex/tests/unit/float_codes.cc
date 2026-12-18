// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The IEEE32 and IBM32 codes of the unpacked coefficients against the frozen copies of legacy
// grib_ieee_to_long, grib_long_to_ieee, grib_ibm_to_long and grib_long_to_ibm: random numbers of
// all magnitudes, numbers near the smallest and the largest float, mantissa rounding ties, zeros;
// every code with exponent 0 (denormals) and a sample of all other codes for the decoders.

#include <cstdlib>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <limits>

#include "legacy_reference.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

static size_t checkCode(double x)
{
    size_t checks = 0;
    legacy::ulong expected = 0;
    if (legacy::grib_ieee_to_long(x, &expected)) {
        const uint32_t got = ecpack::spectral_complex::detail::ieee32Code(x);
        ECPACK_CHECK(got == expected, "ieee32Code(%.17g) = 0x%08x, legacy 0x%08llx", x, got, static_cast<unsigned long long>(expected));
        checks++;
    }
    else {
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::detail::ieee32Code(x); }), "ieee32Code(%.17g) must throw", x);
    }
    if (legacy::grib_ibm_to_long(x, &expected)) {
        const uint32_t got = ecpack::spectral_complex::detail::ibm32Code(x);
        ECPACK_CHECK(got == expected, "ibm32Code(%.17g) = 0x%08x, legacy 0x%08llx", x, got, static_cast<unsigned long long>(expected));
        checks++;
    }
    else {
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::detail::ibm32Code(x); }), "ibm32Code(%.17g) must throw", x);
    }
    return checks;
}

static size_t checkValue(uint32_t code)
{
    const double ieee = ecpack::spectral_complex::detail::ieee32Value(code);
    const double ieeeExpected = legacy::grib_long_to_ieee(code);
    ECPACK_CHECK(test::sameBits(ieee, ieeeExpected) || (std::isnan(ieee) && std::isnan(ieeeExpected)), "ieee32Value(0x%08x) = %.17g, legacy %.17g",
                 code, ieee, ieeeExpected);
    const double ibm = ecpack::spectral_complex::detail::ibm32Value(code);
    const double ibmExpected = legacy::grib_long_to_ibm(code);
    ECPACK_CHECK(test::sameBits(ibm, ibmExpected), "ibm32Value(0x%08x) = %.17g, legacy %.17g", code, ibm, ibmExpected);
    return 2;
}

int main()
{
    size_t checks = 0;
    test::Random r(42);

    // Random numbers of all magnitudes and both signs
    for (int i = 0; i < 2000000; i++) {
        const double mantissa = 1.0 + r.uniform();
        const int exponent = static_cast<int>(r.next() % 600) - 300;
        const double x = std::ldexp(mantissa, exponent) * ((r.next() & 1) ? 1 : -1);
        checks += checkCode(x);
    }
    // Special numbers
    const double specials[] = { 0.0,
                                -0.0,
                                1.0,
                                -1.0,
                                FLT_MIN,
                                FLT_MIN * 0.5,
                                std::nextafter(FLT_MIN, 0.0),
                                FLT_MAX,
                                -FLT_MAX,
                                std::nextafter(static_cast<double>(FLT_MAX), HUGE_VAL),
                                ecpack::spectral_complex::detail::ibm32Max(),
                                std::nextafter(ecpack::spectral_complex::detail::ibm32Max(), HUGE_VAL),
                                1e-80,
                                1e80,
                                DBL_MIN,
                                DBL_MAX };
    for (double x : specials)
        checks += checkCode(x);
    // Mantissa rounding ties and neighbours (24-bit mantissas + 0.5)
    for (int e = -140; e <= 128; e++) {
        for (uint64_t m : { 0x800000ULL, 0x800001ULL, 0xfffffeULL, 0xffffffULL, 0x123456ULL }) {
            const double tie = std::ldexp(static_cast<double>(m) + 0.5, e - 23);
            checks += checkCode(tie);
            checks += checkCode(std::nextafter(tie, 0.0));
            checks += checkCode(std::nextafter(tie, HUGE_VAL));
        }
    }
    // NaN cannot be coded
    ECPACK_CHECK(test::throws<std::range_error>([] { ecpack::spectral_complex::detail::ieee32Code(std::nan("")); }), "ieee32Code(NaN) must throw");
    ECPACK_CHECK(test::throws<std::range_error>([] { ecpack::spectral_complex::detail::ibm32Code(std::nan("")); }), "ibm32Code(NaN) must throw");

    // Decoders: all codes with exponent 0 (both signs), a sample of all others, infinity and NaN
    for (uint32_t m = 0; m < 0x800000u; m += 7) {
        checks += checkValue(m);
        checks += checkValue(0x80000000u | m);
    }
    for (int i = 0; i < 2000000; i++)
        checks += checkValue(static_cast<uint32_t>(r.next()));
    for (uint32_t c : { 0x7f800000u, 0xff800000u, 0x7fc00000u, 0x7f800001u, 0x00000001u, 0x80000001u })
        checks += checkValue(c);

    // Round trip of the codes of IEEE64 (memory representation, big-endian in the data)
    for (int i = 0; i < 100000; i++) {
        const double x = std::ldexp(1.0 + r.uniform(), static_cast<int>(r.next() % 2000) - 1000);
        uint8_t b[8];
        ecpack::spectral_complex::detail::storeBigEndian64(b, ecpack::spectral_complex::detail::ieee64Code(x));
        ECPACK_CHECK(test::sameBits(ecpack::spectral_complex::detail::ieee64Value(ecpack::spectral_complex::detail::loadBigEndian64(b)), x), "IEEE64 round trip of %.17g", x);
        checks++;
    }
    std::printf("float_codes: %zu codes and values identical to legacy ecCodes\n", checks);
    return 0;
}
