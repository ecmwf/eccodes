// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Unsupported coding parameters must be rejected with std::invalid_argument
// (an odd block size used to overflow the encoder's buffers).

#include <cstdint>
#include <exception>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "ecpack/ccsds/detail/CodeOption.h"
#include "ecpack/ccsds/detail/decoder/DecoderSeq.h"
#include "ecpack/ccsds/detail/encoder/EncoderSeq.h"
#include "ecpack/ccsds/detail/Coder.h"

#include "../fp_diagnostics.h"

using namespace ecpack::ccsds::detail;

static int32_t failures = 0;

template <typename F>
static void expectInvalid(const std::string& what, F&& f)
{
    try {
        f();
        std::cerr << "FAIL: " << what << " was accepted\n";
        failures++;
    }
    catch (const std::invalid_argument& e) {
        std::cout << "OK: " << what << ": " << e.what() << '\n';
    }
}

template <typename F>
static void expectValid(const std::string& what, F&& f)
{
    try {
        f();
    }
    catch (const std::exception& e) {
        std::cerr << "FAIL: " << what << " was rejected: " << e.what() << '\n';
        failures++;
    }
}

using Coder = encoder::Coder<double>;

int main()
{
    const auto basic = CodeOptionSet::Basic;

    for (int32_t bpv : { 0, 33, 64, 255 }) {
        expectInvalid("bpv " + std::to_string(bpv), [&] { Coder(bpv, 32, 64, basic, 0.0); });
    }
    for (int32_t blockSize : { 0, 1, 2, 7, 9, 12, 63, 65, 128, 255 }) {
        expectInvalid("block size " + std::to_string(blockSize), [&] { Coder(16, blockSize, 64, basic, 0.0); });
    }
    for (int32_t rsi : { 0, 4097, 65535 }) {
        expectInvalid("rsi " + std::to_string(rsi), [&] { Coder(16, 32, rsi, basic, 0.0); });
    }
    expectInvalid("0 threads", [&] { Coder(16, 32, 64, basic, 0.0, 0, 0, 0); });
    expectInvalid("binary scale factor 40000", [&] { Coder(16, 32, 64, basic, 0.0, 40000, 0); });
    expectInvalid("decimal scale factor -40000", [&] { Coder(16, 32, 64, basic, 0.0, 0, -40000); });
    expectInvalid("NaN reference value", [&] { Coder(16, 32, 64, basic, std::nan("")); });
    expectInvalid("infinite reference value", [&] { Coder(16, 32, 64, basic, std::numeric_limits<double>::infinity()); });
    expectInvalid("restricted code options with 6 bits per value", [&] { Coder(6, 32, 64, CodeOptionSet::Restricted, 0.0); });

    // Low-level encoder and decoder
    expectInvalid("encoder with block size 9", [&] { encoder::EncoderSeq<uint8_t, uint8_t>(8, 9, 1, basic); });
    expectInvalid("encoder with 16 bits in a 8-bit type", [&] { encoder::EncoderSeq<uint8_t, uint8_t>(16, 8, 1, basic); });
    expectInvalid("decoder with block size 9", [&] { DecoderSeq<uint8_t, uint8_t>(8, 9, 1, basic); });
    expectInvalid("decoder with 16 bits in a 8-bit type", [&] { DecoderSeq<uint8_t, uint8_t>(16, 8, 1, basic); });
    expectInvalid("decoder with rsi 0", [&] { DecoderSeq<uint16_t, uint16_t>(16, 8, 0, basic); });

    // Supported parameters
    for (int32_t bpv : { 1, 8, 16, 24, 32 }) {
        for (int32_t blockSize : { 8, 16, 32, 64 }) {
            for (int32_t rsi : { 1, 128, 4096 }) {
                expectValid("bpv " + std::to_string(bpv) + " block size " + std::to_string(blockSize) + " rsi " + std::to_string(rsi),
                            [&] { Coder(bpv, blockSize, rsi, basic, 0.0, -32767, 32767, 4); });
            }
        }
    }

    if (failures != 0) {
        fp_diagnostics::explain();
    }

    return failures == 0 ? 0 : 1;
}
