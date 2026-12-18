// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// compress() passes the split-sample selector to the encoders as a template argument. It took it from
// a constexpr variable in a generic lambda, which MSVC passed as int: error C2440, "cannot convert
// from 'int' to 'SplitSelector'", in every program that called compress(). This test calls
// compress() for every sample type with both selectors, with one thread (EncoderSeq) and two
// (EncoderPar), and decompresses the result.

#include <cstdint>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

#include "ecpack/ccsds.h"

static int32_t failures = 0;

template <typename Sample>
static void roundtrip(const char* type, uint32_t bits)
{
    std::vector<Sample> samples(1000);
    for (size_t i = 0; i < samples.size(); ++i) {
        samples[i] = static_cast<Sample>((i * 7) % 100);
    }
    for (auto selector : { ecpack::ccsds::SplitSelector::Search, ecpack::ccsds::SplitSelector::Estimate }) {
        for (uint32_t threads : { 1u, 2u }) {
            ecpack::ccsds::Options options;
            options.bitsPerSample = bits;
            options.signedSamples = std::is_signed<Sample>::value;
            options.splitSelector = selector;
            options.threads = threads;
            const std::vector<uint8_t> data = ecpack::ccsds::compress(samples, options);
            if (ecpack::ccsds::decompress<Sample>(data, samples.size(), options) != samples) {
                std::cerr << "FAIL: " << type << ", " << (selector == ecpack::ccsds::SplitSelector::Search ? "Search" : "Estimate") << ", "
                          << threads << " threads: the decompressed samples differ\n";
                ++failures;
            }
        }
    }
}

int main()
{
    roundtrip<uint8_t>("uint8_t", 8);
    roundtrip<uint16_t>("uint16_t", 16);
    roundtrip<uint32_t>("uint32_t", 32);
    roundtrip<int8_t>("int8_t", 8);
    roundtrip<int16_t>("int16_t", 16);
    roundtrip<int32_t>("int32_t", 32);
    if (failures == 0) {
        std::cout << "OK\n";
    }
    return failures == 0 ? 0 : 1;
}
