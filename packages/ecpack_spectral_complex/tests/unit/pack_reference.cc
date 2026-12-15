// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack::spectral_complex::parameters, ecpack::spectral_complex::pack and ecpack::spectral_complex::unpack against the frozen copy of legacy pack_double and
// unpack_real: byte-identical packed data, identical scaling (R, E, D) and bit-identical decoded
// values (doubles, and floats as ecCodes unpack_float: the doubles converted), over a matrix of truncations, sub-truncations, bits per
// value (1 to 32, odd ones included), unpacked formats (IEEE32, IEEE64, IBM32 with an IBM reference
// value), decimal scale factors, the GRIBEX sh bug, the laplacian operator of the field, a rounded
// one as messages store it and given ones, and several spectra.
// The best-precision scaling (optimizeScaleFactor=1) uses the ecpack_simple optimiser, which the
// ecpack_simple tests compare with legacy ecCodes; here the packing with its result is compared.

#include <cmath>
#include <cstdio>
#include <vector>

#include "legacy_reference.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

size_t checks = 0;

long ieeeFloatsOf(ecpack::spectral_complex::UnpackedFormat f)
{
    return f == ecpack::spectral_complex::UnpackedFormat::IBM32 ? 0 : (f == ecpack::spectral_complex::UnpackedFormat::IEEE32 ? 1 : 2);
}

template <typename T>
void compareUnpack(const std::vector<uint8_t>& data, const ecpack::spectral_complex::Parameters& p, long ieeeFloats, const char* what)
{
    // ecCodes unpacks floats as doubles converted to float (DataComplexPacking::unpack_float)
    const size_t n = ecpack::spectral_complex::valueCount(p.layout);
    std::vector<double> expectedDouble(n);
    std::vector<T> expected(n), got(n);
    std::vector<uint8_t> padded(data);
    padded.resize(data.size() + 16, 0);  // the legacy decoder may read the partial last byte
    legacy::unpack_real<double>(padded.data(), p.layout.truncation, p.layout.subTruncation, p.laplacianOperator, p.scaling.bitsPerValue,
                                p.scaling.referenceValue, p.scaling.binaryScaleFactor, p.scaling.decimalScaleFactor, ieeeFloats, p.gribexShBug,
                                expectedDouble.data());
    for (size_t i = 0; i < n; i++)
        expected[i] = static_cast<T>(expectedDouble[i]);
    ecpack::spectral_complex::unpack(data.data(), data.size(), p, got.data(), n);
    for (size_t i = 0; i < n; i++) {
        ECPACK_CHECK(test::sameBits(got[i], expected[i]) || (std::isnan(static_cast<double>(got[i])) && std::isnan(static_cast<double>(expected[i]))),
                     "%s: %s value %zu: %.17g, legacy %.17g", what, sizeof(T) == 4 ? "float" : "double", i, static_cast<double>(got[i]),
                     static_cast<double>(expected[i]));
    }
    checks++;
}

void comparePack(const std::vector<double>& v, int32_t J, int32_t JS, double P, int32_t bpv, int32_t D, ecpack::spectral_complex::UnpackedFormat format, bool gribex)
{
    char what[256];
    std::snprintf(what, sizeof what, "J=%d JS=%d P=%.6g bpv=%d D=%d format=%d gribex=%d", J, JS, P, bpv, D, static_cast<int>(format), gribex);
    const long ieeeFloats = ieeeFloatsOf(format);
    const ecpack::spectral_complex::ReferenceFormat ref = format == ecpack::spectral_complex::UnpackedFormat::IBM32 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
    const legacy::Packed expected = legacy::pack_double(v.data(), J, JS, P, bpv, D, ieeeFloats, gribex);

    ecpack::spectral_complex::Parameters p;
    try {
        p = ecpack::spectral_complex::parameters(v, ecpack::spectral_complex::Layout{ J, JS }, P, ecpack::spectral_complex::Method::bits(bpv, D).referenceFormat(ref), format, gribex);
    }
    catch (const std::range_error&) {
        ECPACK_CHECK(expected.err == legacy::OUT_OF_RANGE || expected.err == legacy::INTERNAL_ERROR, "%s: range error, legacy error %d", what,
                     expected.err);
        checks++;
        return;
    }
    std::vector<uint8_t> got;
    try {
        got = ecpack::spectral_complex::pack(v, p);
    }
    catch (const std::range_error&) {
        ECPACK_CHECK(expected.err == legacy::FLOAT_OVERFLOW, "%s: range error in pack, legacy error %d", what, expected.err);
        checks++;
        return;
    }
    ECPACK_CHECK(expected.err == legacy::SUCCESS, "%s: packed, but legacy fails with %d", what, expected.err);
    if (JS != J) {
        ECPACK_CHECK(test::sameBits(p.scaling.referenceValue, expected.reference_value), "%s: reference value %.17g, legacy %.17g", what,
                     p.scaling.referenceValue, expected.reference_value);
        ECPACK_CHECK(p.scaling.binaryScaleFactor == expected.binary_scale_factor, "%s: E %d, legacy %ld", what, p.scaling.binaryScaleFactor,
                     expected.binary_scale_factor);
        if (p.zeroCodes)
            ECPACK_CHECK(expected.reference_value == 0 && expected.binary_scale_factor == 0, "%s: underflow", what);
    }
    ECPACK_CHECK(got.size() == expected.buf.size(), "%s: %zu bytes, legacy %zu", what, got.size(), expected.buf.size());
    for (size_t i = 0; i < got.size(); i++)
        ECPACK_CHECK(got[i] == expected.buf[i], "%s: byte %zu: 0x%02x, legacy 0x%02x", what, i, got[i], expected.buf[i]);
    checks++;

    // Unpack the packed data as a message stores them (JS = J: legacy resets D to 0 in the message;
    // here the parameters of the packing are used, both decoders get the same)
    ecpack::spectral_complex::Parameters u = p;
    if (p.zeroCodes) {
        u.scaling.referenceValue = 0;
        u.scaling.binaryScaleFactor = 0;
    }
    compareUnpack<double>(got, u, ieeeFloats, what);
    compareUnpack<float>(got, u, ieeeFloats, what);
}

}  // namespace

int main()
{
    const int32_t truncations[] = { 0, 1, 2, 3, 5, 10, 21, 63, 106, 213 };
    const int32_t subTruncations[] = { 0, 1, 2, 10, 20 };
    const ecpack::spectral_complex::UnpackedFormat formats[] = { ecpack::spectral_complex::UnpackedFormat::IEEE32, ecpack::spectral_complex::UnpackedFormat::IEEE64, ecpack::spectral_complex::UnpackedFormat::IBM32 };
    uint64_t seed = 7;
    for (int32_t J : truncations) {
        for (int32_t JS : subTruncations) {
            if (JS > J)
                continue;
            std::vector<std::vector<double>> fields;
            fields.push_back(test::field(J, test::powerLaw(1.0, 1.5), seed++));
            fields.push_back(test::field(J, test::powerLaw(5000.0, 3.0), seed++));
            fields.push_back(test::field(J, test::flat(1e-3), seed++));
            fields.push_back(test::field(J, test::steepNorm, seed++));
            fields.push_back(test::zeroPadded(J, JS, seed++));
            for (const auto& v : fields) {
                const double fitted = legacy::calculate_pfactor(v.data(), J, JS);
                const double operators[] = { fitted, std::trunc(fitted * 1000.0) / 1000.0, 0.5, 0.0, -1.0 };
                for (double P : operators) {
                    for (ecpack::spectral_complex::UnpackedFormat format : formats) {
                        for (int32_t bpv : { 1, 2, 7, 8, 12, 13, 16, 24, 31, 32 }) {
                            for (int32_t D : { 0, 2, -3 }) {
                                if (D != 0 && bpv != 16)
                                    continue;  // the decimal scale factor with one bits per value is enough
                                comparePack(v, J, JS, P, bpv, D, format, false);
                                if (bpv == 16 && D == 0)
                                    comparePack(v, J, JS, P, bpv, D, format, true);
                            }
                        }
                    }
                }
            }
        }
    }

    // Best precision (optimizeScaleFactor=1): the packing of the optimised scaling is byte-identical
    // to legacy packing with the same R, E and D (legacy_reference.h has no optimiser)
    for (int32_t J : { 21, 63, 213 }) {
        const std::vector<double> v = test::field(J, test::powerLaw(10.0, 2.0), seed++);
        const ecpack::spectral_complex::Layout layout{ J, 20 };
        const double P = ecpack::spectral_complex::laplacianOperator(v, layout);
        for (int32_t bpv : { 8, 12, 16, 24 }) {
            const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bestPrecision(bpv));
            const legacy::Packed expected = legacy::pack_double(v.data(), J, 20, P, bpv, p.scaling.decimalScaleFactor, 1, false);
            const std::vector<uint8_t> got = ecpack::spectral_complex::pack(v, p);
            // Legacy chooses R and E for D itself (plain path); the optimiser may choose others: compare
            // only when they agree, and always check the round trip
            if (test::sameBits(expected.reference_value, p.scaling.referenceValue) && expected.binary_scale_factor == p.scaling.binaryScaleFactor) {
                ECPACK_CHECK(got == expected.buf, "best precision J=%d bpv=%d: data differ from legacy", J, bpv);
            }
            compareUnpack<double>(got, p, 1, "best precision");
            checks++;
        }
    }
    std::printf("pack_reference: %zu packings and unpackings identical to legacy ecCodes\n", checks);
    return 0;
}
