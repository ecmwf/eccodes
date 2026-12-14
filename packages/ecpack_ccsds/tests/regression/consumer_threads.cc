// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user's program with several threads, linked only with ecpack::ccsds: the target brings the thread
// library (with glibc before 2.34 std::thread needs -pthread, otherwise the link fails)

#include <cstdint>
#include <iostream>
#include <vector>

#include "ecpack/ccsds.h"

int main()
{
    ecpack::ccsds::Options options;
    options.bitsPerSample = 12;
    options.threads = 4;
    std::vector<uint16_t> samples(100000);
    for (size_t i = 0; i < samples.size(); ++i) {
        samples[i] = static_cast<uint16_t>((i * 37) % 4096);
    }
    const std::vector<uint8_t> data = ecpack::ccsds::compress(samples, options);
    if (ecpack::ccsds::decompress<uint16_t>(data, samples.size(), options) != samples) {
        std::cerr << "FAIL: round trip with " << options.threads << " threads\n";
        return 1;
    }
    std::cout << "OK\n";
    return 0;
}
