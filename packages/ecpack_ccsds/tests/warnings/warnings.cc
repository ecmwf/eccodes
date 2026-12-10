// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user program of every header, compiled with the warnings as errors (CMakeLists.txt): compresses
// and decompresses every sample type and floating-point values (one and several threads, both split
// selectors)

#include <cstdint>
#include <vector>

#include "ecpack/ccsds.h"
#include "ecpack/ccsds/version.h"
#include "ecpack/ccsds/detail/BitBuffer.h"
#include "ecpack/ccsds/detail/CodeOption.h"
#include "ecpack/ccsds/detail/Compat.h"
#include "ecpack/ccsds/detail/Isa.h"
#include "ecpack/ccsds/detail/Preprocessor.h"
#include "ecpack/ccsds/detail/Coder.h"
#include "ecpack/ccsds/detail/Span.h"
#include "ecpack/ccsds/detail/ThreadPool.h"
#include "ecpack/ccsds/detail/Utils.h"
#include "ecpack/ccsds/detail/decoder/DecoderPar.h"
#include "ecpack/ccsds/detail/decoder/DecoderSeq.h"
#include "ecpack/ccsds/detail/encoder/BlockSums.h"
#include "ecpack/ccsds/detail/encoder/EncoderBase.h"
#include "ecpack/ccsds/detail/encoder/EncoderPar.h"
#include "ecpack/ccsds/detail/encoder/EncoderSeq.h"

template <typename Sample>
static size_t samples(const ecpack::ccsds::Options& options)
{
    const std::vector<Sample> values(100, 1);
    const std::vector<uint8_t> data = ecpack::ccsds::compress(values, options);
    return ecpack::ccsds::decompress<Sample>(data, values.size(), options).size();
}

template <typename Value>
static size_t values(const ecpack::ccsds::Options& options)
{
    const std::vector<Value> values(100, 1);
    const ecpack::ccsds::Scaling scaling{ 1.0, 0, 0 };
    const std::vector<uint8_t> data = ecpack::ccsds::compress(values, scaling, options);
    return ecpack::ccsds::decompress<Value>(data, values.size(), scaling, options).size();
}

int main(int argc, char**)
{
    ecpack::ccsds::Options options;
    options.bitsPerSample = 8;
    options.threads = static_cast<uint32_t>(argc);
    options.splitSelector = argc > 1 ? ecpack::ccsds::SplitSelector::Estimate : ecpack::ccsds::SplitSelector::Search;
    const size_t n = samples<uint8_t>(options) + samples<uint16_t>(options) + samples<uint32_t>(options) + samples<int8_t>(options) +
                     samples<int16_t>(options) + samples<int32_t>(options) + values<float>(options) + values<double>(options) +
                     ecpack::ccsds::maxCompressedSize(100, options);
    return n > 0 ? 0 : 1;
}
