// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Unit test of the interface of ecpack_ccsds (ecpack/ccsds.h):
// - compress and decompress of integer samples of every type, signed samples as signed types, all
//   preprocessors, both code option sets, with vectors and with buffers; threads give the same data
// - output buffers: any buffer that holds the compressed data is accepted, a smaller one is a
//   std::length_error and is not written beyond its end
// - floating-point values with a scaling
// - errors: invalid options (std::invalid_argument, naming the option), corrupt and truncated
//   data (ecpack::ccsds::DataError)

#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "ecpack/ccsds.h"

#include "../fp_diagnostics.h"

static int32_t failures = 0;

static void check(bool ok, const std::string& what)
{
    if (!ok) {
        std::cerr << "FAIL: " << what << '\n';
        ++failures;
    }
}

template <typename E, typename F>
static void expect(const std::string& what, const std::string& message, F&& f)
{
    try {
        f();
        check(false, what + ": no exception");
    }
    catch (const E& e) {
        check(std::string(e.what()).find(message) != std::string::npos, what + ": message '" + e.what() + "' does not contain '" + message + "'");
    }
    catch (const std::exception& e) {
        check(false, what + ": other exception: " + e.what());
    }
}

// A smooth field with noise in the range of the samples
template <typename Sample>
static std::vector<Sample> field(size_t count, uint32_t bits, bool isSigned, uint32_t seed)
{
    std::mt19937 rng(seed);
    const int64_t lo = isSigned ? -(int64_t{ 1 } << (bits - 1)) : 0;
    const int64_t hi = isSigned ? (int64_t{ 1 } << (bits - 1)) - 1 : (int64_t{ 1 } << bits) - 1;
    std::vector<Sample> samples(count);
    int64_t v = (lo + hi) / 2;
    for (auto& s : samples) {
        v += static_cast<int64_t>(rng() % 9) - 4;
        if (rng() % 500 == 0) v = lo + static_cast<int64_t>(rng() % static_cast<uint64_t>(hi - lo + 1));
        v = std::min(hi, std::max(lo, v));
        s = static_cast<Sample>(v);
    }
    return samples;
}

template <typename Sample>
static void roundTrip(uint32_t bits, const ecpack::ccsds::Options& base, const std::string& what)
{
    ecpack::ccsds::Options options = base;
    options.bitsPerSample = bits;
    for (size_t count : { size_t{ 0 }, size_t{ 1 }, size_t{ 100 }, size_t{ 5000 } }) {
        const auto samples = field<Sample>(count, bits, options.signedSamples, bits + static_cast<uint32_t>(count));
        const std::vector<uint8_t> data = ecpack::ccsds::compress(samples, options);
        check(data.size() <= ecpack::ccsds::maxCompressedSize(count, options), what + ": larger than maxCompressedSize");
        check(ecpack::ccsds::decompress<Sample>(data, count, options) == samples, what + " count=" + std::to_string(count));

        // The same data with 4 threads and with buffers
        ecpack::ccsds::Options threaded = options;
        threaded.threads = 4;
        check(ecpack::ccsds::compress(samples, threaded) == data, what + ": 4 threads give other data");
        check(ecpack::ccsds::decompress<Sample>(data, count, threaded) == samples, what + ": decompress with 4 threads");
        std::vector<uint8_t> exact(data.size() + 1, 0xAB);  // a buffer of exactly the compressed size
        check(ecpack::ccsds::compress(samples.data(), count, options, exact.data(), data.size()) == data.size() &&
                  std::equal(data.begin(), data.end(), exact.begin()) && exact[data.size()] == 0xAB,
              what + ": buffer of the compressed size");
        std::vector<Sample> back(count);
        ecpack::ccsds::decompress(data.data(), data.size(), options, back.data(), count);
        check(back == samples, what + ": decompress into a buffer");
    }
}

int main()
{
    // Defaults: 16 bits per sample, blocks of 32, reference interval 128, basic options, unit delay
    {
        const ecpack::ccsds::Options options{};
        check(options.bitsPerSample == 16 && options.blockSize == 32 && options.referenceInterval == 128 && options.threads == 1, "defaults");
        roundTrip<uint16_t>(16, options, "defaults");
    }

    for (ecpack::ccsds::Preprocessor preprocessor : { ecpack::ccsds::Preprocessor::UnitDelay, ecpack::ccsds::Preprocessor::Bypass, ecpack::ccsds::Preprocessor::None }) {
        ecpack::ccsds::Options options;
        options.preprocessor = preprocessor;
        options.blockSize = 16;
        options.referenceInterval = 4;
        const std::string name = preprocessor == ecpack::ccsds::Preprocessor::UnitDelay ? "unit delay" : preprocessor == ecpack::ccsds::Preprocessor::Bypass ? "bypass"
                                                                                                                                                             : "none";
        roundTrip<uint8_t>(7, options, name + " uint8_t 7 bits");
        roundTrip<uint16_t>(12, options, name + " uint16_t 12 bits");
        roundTrip<uint32_t>(12, options, name + " uint32_t 12 bits");
        roundTrip<uint32_t>(32, options, name + " uint32_t 32 bits");
        if (preprocessor != ecpack::ccsds::Preprocessor::None) {
            options.signedSamples = true;
            roundTrip<int8_t>(8, options, name + " int8_t 8 bits");
            roundTrip<int16_t>(11, options, name + " int16_t 11 bits");
            roundTrip<int32_t>(24, options, name + " int32_t 24 bits");
        }
    }
    {
        ecpack::ccsds::Options options;
        options.codeOptions = ecpack::ccsds::CodeOptions::Restricted;
        roundTrip<uint8_t>(3, options, "restricted 3 bits");
        roundTrip<uint16_t>(12, options, "restricted 12 bits (the basic set)");
    }

    // Output buffers that are too small: an error, and nothing is written beyond their end
    {
        ecpack::ccsds::Options options;
        const auto samples = field<uint16_t>(3000, 16, false, 7);
        const std::vector<uint8_t> data = ecpack::ccsds::compress(samples, options);
        std::vector<uint8_t> small(data.size(), 0xCD);
        expect<std::length_error>("buffer one byte too small", "too small",
                                  [&] { ecpack::ccsds::compress(samples.data(), samples.size(), options, small.data(), data.size() - 1); });
        check(small[data.size() - 1] == 0xCD, "the byte after a too small buffer was written");
    }

    // Floating-point values with a scaling: value = (reference + sample * 2^E) * 10^-D
    {
        ecpack::ccsds::Options options;
        options.bitsPerSample = 12;
        const ecpack::ccsds::Scaling scaling{ 250.0, -4, 0 };
        const auto samples = field<uint16_t>(4000, 12, false, 3);
        std::vector<double> values(samples.size());
        std::vector<float> floats(samples.size());
        for (size_t i = 0; i < samples.size(); ++i) {
            values[i] = 250.0 + samples[i] / 16.0;
            floats[i] = static_cast<float>(values[i]);
        }
        const std::vector<uint8_t> data = ecpack::ccsds::compress(values, scaling, options);
        check(data == ecpack::ccsds::compress(samples, options), "scaled values give the data of their samples");
        check(ecpack::ccsds::decompress<double>(data, values.size(), scaling, options) == values, "double values");
        check(ecpack::ccsds::compress(floats, scaling, options) == data, "float values give the same data");
        check(ecpack::ccsds::decompress<float>(data, floats.size(), scaling, options) == floats, "float values");
        std::vector<double> outOfRange = values;
        outOfRange[17] = 1e6;
        expect<std::invalid_argument>("value out of range", "cannot be packed", [&] { ecpack::ccsds::compress(outOfRange, scaling, options); });
        options.signedSamples = true;
        expect<std::invalid_argument>("scaling with signed samples", "signedSamples", [&] { ecpack::ccsds::compress(values, scaling, options); });
    }

    // Invalid options
    {
        const std::vector<uint16_t> samples(64, 1);
        auto with = [](auto set) {
            ecpack::ccsds::Options o;
            set(o);
            return o;
        };
        using IA = std::invalid_argument;
        expect<IA>("0 bits", "bits per value", [&] { ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.bitsPerSample = 0; })); });
        expect<IA>("33 bits", "bits per value", [&] { ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.bitsPerSample = 33; })); });
        expect<IA>("block size 12", "block size", [&] { ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.blockSize = 12; })); });
        expect<IA>("reference interval 0", "reference sample interval", [&] { ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.referenceInterval = 0; })); });
        expect<IA>("reference interval 4097", "reference sample interval", [&] { ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.referenceInterval = 4097; })); });
        expect<IA>("0 threads", "threads", [&] { ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.threads = 0; })); });
        expect<IA>("restricted with 6 bits", "restricted", [&] {
            ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.bitsPerSample = 6; o.codeOptions = ecpack::ccsds::CodeOptions::Restricted; }));
        });
        expect<IA>("signed samples without preprocessor", "need a preprocessor", [&] {
            ecpack::ccsds::validate(with([](ecpack::ccsds::Options& o) { o.signedSamples = true; o.preprocessor = ecpack::ccsds::Preprocessor::None; }));
        });
        expect<IA>("20 bits in uint16_t", "bits per value", [&] { ecpack::ccsds::compress(samples, with([](ecpack::ccsds::Options& o) { o.bitsPerSample = 20; })); });
        ecpack::ccsds::validate(ecpack::ccsds::Options{});  // valid: no exception
    }

    // Corrupt and truncated data
    {
        const ecpack::ccsds::Options options{};
        const auto samples = field<uint16_t>(2000, 16, false, 11);
        std::vector<uint8_t> data = ecpack::ccsds::compress(samples, options);
        data.resize(data.size() / 2);
        expect<ecpack::ccsds::DataError>("truncated data", "truncated or corrupt", [&] { ecpack::ccsds::decompress<uint16_t>(data, samples.size(), options); });
        expect<ecpack::ccsds::DataError>("no data", "truncated or corrupt", [&] { ecpack::ccsds::decompress<uint16_t>(std::vector<uint8_t>{}, 100, options); });
        try {
            ecpack::ccsds::decompress<uint16_t>(data, samples.size(), options);
        }
        catch (const std::runtime_error&) {  // DataError is a std::runtime_error
        }
    }

    // Samples that do not fit bitsPerSample are an error (not a stream that cannot be decoded)
    {
        using IA = std::invalid_argument;
        ecpack::ccsds::Options options;
        options.bitsPerSample = 8;
        for (auto pre : { ecpack::ccsds::Preprocessor::UnitDelay, ecpack::ccsds::Preprocessor::None }) {
            options.preprocessor = pre;
            expect<IA>("uint16_t sample 256 with 8 bits", "does not fit", [&] { ecpack::ccsds::compress(std::vector<uint16_t>{ 0, 256 }, options); });
            expect<IA>("uint32_t sample 2^31 with 8 bits", "does not fit", [&] { ecpack::ccsds::compress(std::vector<uint32_t>{ 1, 2, 0x80000000u }, options); });
        }
        options.preprocessor = ecpack::ccsds::Preprocessor::UnitDelay;
        options.signedSamples = true;
        expect<IA>("int16_t sample 128 with 8 signed bits", "does not fit", [&] { ecpack::ccsds::compress(std::vector<int16_t>{ 0, 128 }, options); });
        expect<IA>("int16_t sample -129 with 8 signed bits", "does not fit", [&] { ecpack::ccsds::compress(std::vector<int16_t>{ -129, 0 }, options); });
        expect<IA>("int32_t sample -2^31 with 31 signed bits", "does not fit", [&] {
            ecpack::ccsds::Options o = options;
            o.bitsPerSample = 31;
            ecpack::ccsds::compress(std::vector<int32_t>{ 5, INT32_MIN }, o);
        });
        // The limits themselves fit
        const std::vector<int16_t> limits{ -128, 127, 0, -1, 1 };
        check(ecpack::ccsds::decompress<int16_t>(ecpack::ccsds::compress(limits, options), limits.size(), options) == limits, "signed 8-bit limits in int16_t");
        options.signedSamples = false;
        const std::vector<uint16_t> ulimits{ 0, 255, 1, 254 };
        check(ecpack::ccsds::decompress<uint16_t>(ecpack::ccsds::compress(ulimits, options), ulimits.size(), options) == ulimits, "unsigned 8-bit limits in uint16_t");
    }

    // A scaling whose codes do not decode to finite values is an error
    {
        ecpack::ccsds::Options options;
        options.bitsPerSample = 27;
        const std::vector<double> zeros(8, 0.0);
        expect<std::invalid_argument>("reference value decodes to inf", "cannot be decoded",
                                      [&] { ecpack::ccsds::compress(zeros, ecpack::ccsds::Scaling{ 1.9156194260825784e+53, 268, -256 }, options); });
        options.bitsPerSample = 16;
        const std::vector<float> fzeros(8, 0.0f);
        expect<std::invalid_argument>("largest code beyond FLT_MAX", "cannot be decoded",
                                      [&] { ecpack::ccsds::compress(fzeros, ecpack::ccsds::Scaling{ 0.0, 120, 0 }, options); });
        const std::vector<float> ok{ 0.0f, 1.0f, 2.0f };
        check(ecpack::ccsds::decompress<float>(ecpack::ccsds::compress(ok, ecpack::ccsds::Scaling{ 0.0, 0, 0 }, options), ok.size(), ecpack::ccsds::Scaling{ 0.0, 0, 0 }, options) == ok,
              "an ordinary float scaling");
    }

    if (failures) {
        fp_diagnostics::explain();
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "interface ok\n";
    return 0;
}
