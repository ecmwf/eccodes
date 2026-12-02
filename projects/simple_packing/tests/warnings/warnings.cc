// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A user program of every header, compiled with the warnings as errors (CMakeLists.txt): packs and
// unpacks float and double values with every method

#include <cstdint>
#include <vector>

#include "simple_packing/simple_packing.h"
#include "simple_packing/version.h"
#include "simple_packing/detail/BitPacking.h"
#include "simple_packing/detail/Compat.h"
#include "simple_packing/detail/Optimizer.h"
#include "simple_packing/detail/Parameters.h"
#include "simple_packing/detail/SimplePacking.h"
#include "simple_packing/detail/U128.h"
#include "simple_packing/detail/Utils.h"
#include "simple_packing/detail/codec/Array.h"
#include "simple_packing/detail/codec/Binary.h"
#include "simple_packing/detail/optimizer/BPVOptimizer.h"
#include "simple_packing/detail/optimizer/BinDecOptimizer.h"
#include "simple_packing/detail/optimizer/BinOptimizer.h"
#include "simple_packing/detail/optimizer/DecOptimizer.h"
#include "simple_packing/detail/simple/Array.h"
#include "simple_packing/detail/simple/Binary.h"

template <typename Value>
static size_t packAndUnpack()
{
    const std::vector<Value> values{ 1, 2, 3, 4 };
    const sp::Method methods[] = { sp::Method::bits(16), sp::Method::bestPrecision(16), sp::Method::decimals(2), sp::Method::bitsAndDecimals(16, 2),
                                   sp::Method::bits(16).referenceFormat(sp::ReferenceFormat::IBM32).gribex() };
    size_t n = 0;
    for (const sp::Method& method : methods) {
        const sp::Scaling scaling = sp::scaling(values, method);
        const std::vector<uint8_t> packed = sp::pack(values, scaling);
        n += sp::unpack<Value>(packed, values.size(), scaling).size() + sp::packedSize(values.size(), scaling);
    }
    const sp::Range<Value> range = sp::range(values);
    return n + (range.min < range.max ? 1 : 0);
}

int main()
{
    return packAndUnpack<float>() + packAndUnpack<double>() > 0 ? 0 : 1;
}
