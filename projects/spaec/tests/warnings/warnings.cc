// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user program of every header, compiled with the warnings as errors (CMakeLists.txt): compresses
// and decompresses every sample type and floating-point values (one and several threads, both split
// selectors)

#include <cstdint>
#include <vector>

#include "spaec/spaec.h"
#include "spaec/version.h"
#include "spaec/detail/BitBuffer.h"
#include "spaec/detail/CodeOption.h"
#include "spaec/detail/Compat.h"
#include "spaec/detail/Isa.h"
#include "spaec/detail/Preprocessor.h"
#include "spaec/detail/SpAec.h"
#include "spaec/detail/Span.h"
#include "spaec/detail/ThreadPool.h"
#include "spaec/detail/Utils.h"
#include "spaec/detail/decoder/DecoderPar.h"
#include "spaec/detail/decoder/DecoderSeq.h"
#include "spaec/detail/encoder/BlockSums.h"
#include "spaec/detail/encoder/EncoderBase.h"
#include "spaec/detail/encoder/EncoderPar.h"
#include "spaec/detail/encoder/EncoderSeq.h"

template <typename Sample>
static size_t samples(const spaec::Options& options)
{
    const std::vector<Sample> values(100, 1);
    const std::vector<uint8_t> data = spaec::compress(values, options);
    return spaec::decompress<Sample>(data, values.size(), options).size();
}

template <typename Value>
static size_t values(const spaec::Options& options)
{
    const std::vector<Value> values(100, 1);
    const spaec::Scaling scaling{ 1.0, 0, 0 };
    const std::vector<uint8_t> data = spaec::compress(values, scaling, options);
    return spaec::decompress<Value>(data, values.size(), scaling, options).size();
}

int main(int argc, char**)
{
    spaec::Options options;
    options.bitsPerSample = 8;
    options.threads = static_cast<uint32_t>(argc);
    options.splitSelector = argc > 1 ? spaec::SplitSelector::Estimate : spaec::SplitSelector::Search;
    const size_t n = samples<uint8_t>(options) + samples<uint16_t>(options) + samples<uint32_t>(options) + samples<int8_t>(options) +
                     samples<int16_t>(options) + samples<int32_t>(options) + values<float>(options) + values<double>(options) +
                     spaec::maxCompressedSize(100, options);
    return n > 0 ? 0 : 1;
}
