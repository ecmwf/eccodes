// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user program of every header, compiled with the warnings as errors (CMakeLists.txt): packs and
// unpacks float and double values with every method

#include <cstdint>
#include <vector>

#include "ecpack/simple.h"
#include "ecpack/simple/version.h"
#include "ecpack/simple/detail/BitPacking.h"
#include "ecpack/simple/detail/Compat.h"
#include "ecpack/simple/detail/Optimizer.h"
#include "ecpack/simple/detail/Parameters.h"
#include "ecpack/simple/detail/SimplePacking.h"
#include "ecpack/simple/detail/U128.h"
#include "ecpack/simple/detail/Utils.h"
#include "ecpack/simple/detail/codec/Array.h"
#include "ecpack/simple/detail/codec/Binary.h"
#include "ecpack/simple/detail/optimizer/BPVOptimizer.h"
#include "ecpack/simple/detail/optimizer/BinDecOptimizer.h"
#include "ecpack/simple/detail/optimizer/BinOptimizer.h"
#include "ecpack/simple/detail/optimizer/DecOptimizer.h"
#include "ecpack/simple/detail/simple/Array.h"
#include "ecpack/simple/detail/simple/Binary.h"

template <typename Value>
static size_t packAndUnpack()
{
    const std::vector<Value> values{ 1, 2, 3, 4 };
    const ecpack::simple::Method methods[] = { ecpack::simple::Method::bits(16), ecpack::simple::Method::bestPrecision(16), ecpack::simple::Method::decimals(2), ecpack::simple::Method::bitsAndDecimals(16, 2),
                                               ecpack::simple::Method::bits(16).referenceFormat(ecpack::simple::ReferenceFormat::IBM32).gribex() };
    size_t n = 0;
    for (const ecpack::simple::Method& method : methods) {
        const ecpack::simple::Scaling scaling = ecpack::simple::scaling(values, method);
        const std::vector<uint8_t> packed = ecpack::simple::pack(values, scaling);
        n += ecpack::simple::unpack<Value>(packed, values.size(), scaling).size() + ecpack::simple::packedSize(values.size(), scaling);
    }
    const ecpack::simple::Range<Value> range = ecpack::simple::range(values);
    return n + (range.min < range.max ? 1 : 0);
}

int main()
{
    return packAndUnpack<float>() + packAndUnpack<double>() > 0 ? 0 : 1;
}
