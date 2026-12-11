// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Differential fuzzer for spectral complex packing: fuzzed coefficients (any doubles) of a small
// truncation, a fuzzed sub-truncation, bits per value, decimal scale factor, format and GRIBEX bug.
// The library must not crash; its laplacian operator, scaling and packed data must be identical to the
// frozen copy of legacy ecCodes (tests/legacy_reference.h) wherever legacy succeeds, and its decoded
// values identical to the legacy decoder.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <vector>

#include "legacy_reference.h"
#include "ecpack/spectral_complex.h"

namespace
{

double bitCastDouble(const uint8_t* p)
{
    uint64_t bits = 0;
    for (int i = 0; i < 8; ++i)
        bits |= static_cast<uint64_t>(p[i]) << (8 * i);
    double d;
    std::memcpy(&d, &bits, sizeof d);
    return d;
}

[[noreturn]] void fail(const char* what, int32_t J, int32_t JS, int32_t bpv, int32_t D, long ieeeFloats, bool gribex, double x, double y)
{
    std::fprintf(stderr, "fuzz_spectral_pack: %s (J=%d JS=%d bpv=%d D=%d ieee_floats=%ld gribex=%d): %.17g vs legacy %.17g\n", what, J, JS, bpv, D,
                 ieeeFloats, gribex, x, y);
    std::abort();
}

bool sameBits(double a, double b)
{
    return std::memcmp(&a, &b, sizeof a) == 0 || (std::isnan(a) && std::isnan(b));
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    constexpr size_t header = 4;
    if (size < header + 8)
        return 0;
    const int32_t J = data[0] % 12;  // T0..T11: (J + 1) * (J + 2) <= 156 coefficients
    const int32_t JS = data[1] % (J + 1);
    const int32_t bpv = data[2] % 63 + 1;
    const int32_t D = static_cast<int32_t>(data[3] % 9) - 4;
    const long ieeeFloats = (data[3] >> 4) % 3;
    const bool gribex = (data[3] & 0x80) != 0;
    const ecpack::spectral_complex::UnpackedFormat format = ieeeFloats == 0 ? ecpack::spectral_complex::UnpackedFormat::IBM32 : (ieeeFloats == 1 ? ecpack::spectral_complex::UnpackedFormat::IEEE32 : ecpack::spectral_complex::UnpackedFormat::IEEE64);
    const ecpack::spectral_complex::ReferenceFormat ref = ieeeFloats == 0 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;

    const ecpack::spectral_complex::Layout layout{ J, JS };
    const size_t count = ecpack::spectral_complex::valueCount(layout);
    std::vector<double> values(count, 0.0);
    for (size_t i = 0; i < count && header + 8 * (i + 1) <= size; i++)
        values[i] = bitCastDouble(data + header + 8 * i);

    const double expectedP = legacy::calculate_pfactor(values.data(), J, JS);
    const double P = ecpack::spectral_complex::laplacianOperator(values, layout);
    if (!sameBits(P, expectedP))
        fail("laplacian operator", J, JS, bpv, D, ieeeFloats, gribex, P, expectedP);

    ecpack::spectral_complex::Parameters p;
    std::vector<uint8_t> packed;
    try {
        p = ecpack::spectral_complex::parameters(values, layout, P, ecpack::spectral_complex::Method::bits(bpv, D).referenceFormat(ref), format, gribex);
        packed = ecpack::spectral_complex::pack(values, p);
    }
    catch (const std::exception&) {
        return 0;  // the library refuses (legacy fails, asserts or codes garbage, e.g. for NaN)
    }
    // Legacy ecCodes has undefined behaviour for NaN and infinite coefficients (conversions of NaN to
    // integers in grib_ieee_to_long and grib_ibm_to_long): compare only finite fields
    for (double v : values) {
        if (!std::isfinite(v))
            return 0;
    }
    const legacy::Packed expected = legacy::pack_double(values.data(), J, JS, P, bpv, D, ieeeFloats, gribex);
    if (expected.err != legacy::SUCCESS)
        return 0;  // legacy fails where the library packs: not compared
    if (JS != J && !sameBits(p.scaling.referenceValue, expected.reference_value))
        fail("reference value", J, JS, bpv, D, ieeeFloats, gribex, p.scaling.referenceValue, expected.reference_value);
    if (JS != J && p.scaling.binaryScaleFactor != expected.binary_scale_factor)
        fail("binary scale factor", J, JS, bpv, D, ieeeFloats, gribex, p.scaling.binaryScaleFactor, static_cast<double>(expected.binary_scale_factor));
    if (packed.size() != expected.buf.size())
        fail("size", J, JS, bpv, D, ieeeFloats, gribex, static_cast<double>(packed.size()), static_cast<double>(expected.buf.size()));
    for (size_t i = 0; i < packed.size(); i++) {
        if (packed[i] != expected.buf[i])
            fail("packed byte", J, JS, bpv, D, ieeeFloats, gribex, static_cast<double>(i), static_cast<double>(expected.buf[i]));
    }

    // Decoded values as legacy ecCodes decodes them
    ecpack::spectral_complex::Parameters u = p;
    std::vector<double> got(count), want(count);
    std::vector<uint8_t> padded(packed);
    padded.resize(packed.size() + 16, 0);
    legacy::unpack_real<double>(padded.data(), J, JS, P, bpv, u.scaling.referenceValue, u.scaling.binaryScaleFactor, u.scaling.decimalScaleFactor,
                                ieeeFloats, gribex, want.data());
    ecpack::spectral_complex::unpack(packed.data(), packed.size(), u, got.data(), count);
    for (size_t i = 0; i < count; i++) {
        if (!sameBits(got[i], want[i]))
            fail("decoded value", J, JS, bpv, D, ieeeFloats, gribex, got[i], want[i]);
    }
    return 0;
}
