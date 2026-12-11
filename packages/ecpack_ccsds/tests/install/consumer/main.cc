// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user program of the install test: compresses and decompresses samples with the installed ecpack_ccsds
#include <cstdint>
#include <iostream>
#include <vector>

#include "ecpack/ccsds.h"

int main()
{
    ecpack::ccsds::Options options;
    options.bitsPerSample = 12;
    options.threads = 2;  // the installed package brings the thread library
    std::vector<uint16_t> samples(1000);
    for (size_t i = 0; i < samples.size(); ++i) {
        samples[i] = static_cast<uint16_t>((i * 37) % 4096);
    }
    const std::vector<uint8_t> data = ecpack::ccsds::compress(samples, options);
    if (ecpack::ccsds::decompress<uint16_t>(data, samples.size(), options) != samples) {
        std::cerr << "FAIL: round trip\n";
        return 1;
    }
    std::cout << "OK ecpack_ccsds " << ecpack::ccsds::version() << '\n';
    return 0;
}
