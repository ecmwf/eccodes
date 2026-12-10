// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Translation unit of the test isa_odr compiled with -mavx2 (see isa_odr.cc)

#include <cstdint>
#include <vector>

#include "ecpack/ccsds.h"

using Compress = std::vector<uint8_t> (*)(const std::vector<uint16_t>&, const ecpack::ccsds::Options&);

Compress compressAvx2()
{
    return &ecpack::ccsds::compress<uint16_t>;
}
