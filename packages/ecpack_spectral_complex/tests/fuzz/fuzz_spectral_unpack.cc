// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Fuzzer for spectral complex unpacking: fuzzed parameters (truncation, sub-truncation, laplacian
// operator, bits per value, scale factors, reference value, formats, GRIBEX bug) and fuzzed data must
// not crash or read out of bounds (errors are exceptions), for doubles and floats.

#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex.h"

namespace
{

uint16_t le16(const uint8_t* p)
{
    return static_cast<uint16_t>(p[0] | (p[1] << 8));
}

double bitCastDouble(const uint8_t* p)
{
    uint64_t bits = 0;
    for (int i = 0; i < 8; ++i)
        bits |= static_cast<uint64_t>(p[i]) << (8 * i);
    double d;
    std::memcpy(&d, &bits, sizeof d);
    return d;
}

int32_t signedFactor(const uint8_t* p)
{
    const uint16_t v = le16(p);
    const int32_t magnitude = v % 32768;
    return (v / 32768) ? -magnitude : magnitude;
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    constexpr size_t header = 26;
    if (size < header)
        return 0;

    ecpack::spectral_complex::Parameters p;
    p.layout.truncation = le16(data) % 301;  // up to T300
    p.layout.subTruncation = p.layout.truncation > 0 ? le16(data + 2) % (p.layout.truncation + 1) : 0;
    p.laplacianOperator = bitCastDouble(data + 4);
    p.scaling.bitsPerValue = data[12] % 66 - 1;  // -1..64
    p.scaling.binaryScaleFactor = signedFactor(data + 13);
    p.scaling.decimalScaleFactor = signedFactor(data + 15);
    p.scaling.referenceValue = bitCastDouble(data + 17);
    p.unpackedFormat = static_cast<ecpack::spectral_complex::UnpackedFormat>(data[25] % 3);
    p.gribexShBug = (data[25] & 4) != 0;

    const uint8_t* buffer = data + header;
    const size_t available = size - header;
    try {
        const size_t count = ecpack::spectral_complex::valueCount(p.layout);
        std::vector<double> d(count);
        ecpack::spectral_complex::unpack(buffer, available, p, d.data(), count);
        std::vector<float> f(count);
        ecpack::spectral_complex::unpack(buffer, available, p, f.data(), count);
    }
    catch (const std::exception&) {
        // invalid parameters or too few data
    }
    return 0;
}
