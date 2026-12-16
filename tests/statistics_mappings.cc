// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Param statistics mappings (src/eccodes/mappings/statistics), generated from the GRIB2 paramId definitions.
// The spot checks run at compile time; the check of every param runs at run time, through the public API.

#include <cstddef>
#include <iostream>
#include <iterator>
#include <optional>

#include "eccodes/mappings/statistics/StatisticsMappings.h"
#include "eccodes/mappings/statistics/StatisticsMappingsImpl.h"

namespace
{

using namespace eccodes::mappings;
namespace d = eccodes::mappings::detail;

using T = TypeOfStatisticalProcessing;

constexpr T kAllTypes[] = { T::Average, T::Accumulation, T::Maximum, T::Minimum,
                            T::StandardDeviation, T::Severity, T::Mode, T::Instant };

//----------------------------------------------------------------------------------------------------------------------

// 2t and its statistical variants
static_assert(d::isKnownParam(167));
static_assert(d::isKnownParam(237167));
static_assert(d::typeOfStatisticalProcessing(167) == T::Instant);
static_assert(d::isInstant(167));
static_assert(!d::isStatistical(167));
static_assert(d::paramInstant(167) == Param{ 167 });

static_assert(d::paramVariant(167, T::Average) == Param{ 228004 });
static_assert(d::paramVariant(167, T::Maximum) == Param{ 237167 });
static_assert(d::paramVariant(167, T::Minimum) == Param{ 238167 });
static_assert(d::paramVariant(167, T::StandardDeviation) == Param{ 239167 });
static_assert(d::paramVariant(167, T::Accumulation) == std::nullopt);

static_assert(d::typeOfStatisticalProcessing(237167) == T::Maximum);
static_assert(d::isStatistical(237167));
static_assert(!d::isInstant(237167));
static_assert(d::paramInstant(237167) == Param{ 167 });
static_assert(d::paramVariant(237167, T::Average) == Param{ 228004 });

// Total precipitation: ECMWF local, accumulated, no variants
static_assert(d::isKnownParam(228));
static_assert(d::typeOfStatisticalProcessing(228) == T::Accumulation);
static_assert(d::isStatistical(228));
static_assert(!d::isInstant(228));
static_assert(d::paramVariant(228, T::Accumulation) == Param{ 228 });
static_assert(d::paramVariant(228, T::Average) == std::nullopt);
static_assert(d::paramInstant(228) == std::nullopt);

// Precipitation type: Severity and Mode
static_assert(d::paramVariant(260015, T::Severity) == Param{ 260682 });
static_assert(d::paramVariant(260015, T::Mode) == Param{ 260683 });
static_assert(d::typeOfStatisticalProcessing(260683) == T::Mode);
static_assert(d::paramInstant(260682) == Param{ 260015 });

// Index products: statistical, without a TypeOfStatisticalProcessing
static_assert(d::isKnownParam(132044));
static_assert(d::isStatistical(132044));
static_assert(!d::isInstant(132044));
static_assert(d::typeOfStatisticalProcessing(132044) == std::nullopt);
static_assert(d::paramInstant(132044) == std::nullopt);

// Unknown params. 4 and 210001 are only defined with discipline 192 (GRIB1 params in GRIB2), so they are not mapped.
constexpr bool isUnknown(const Param param)
{
    for (const T type : kAllTypes) {
        if (d::paramVariant(param, type).has_value()) {
            return false;
        }
    }
    return !d::isKnownParam(param) && !d::typeOfStatisticalProcessing(param) && !d::paramInstant(param) &&
           !d::isInstant(param) && !d::isStatistical(param);
}
static_assert(isUnknown(-1));
static_assert(isUnknown(0));
static_assert(isUnknown(4));
static_assert(isUnknown(210001));
static_assert(isUnknown(1000000));
static_assert(isUnknown(999999999));
static_assert(d::paramVariant(167, static_cast<T>(4)) == std::nullopt);  // not an enumerator

//----------------------------------------------------------------------------------------------------------------------

// Every param of the table, through the public API.
std::size_t checkEveryParamIsConsistentWithItsVariants()
{
    std::size_t withVariants = 0;
    std::size_t failures = 0;

    for (const auto& entry : d::kParams) {
        const Param param = entry.param;
        const auto type = typeOfStatisticalProcessing(param);

        failures += !isKnownParam(param) ? 1 : 0;
        failures += (isInstant(param) == isStatistical(param)) ? 1 : 0;
        failures += (isInstant(param) != (type == T::Instant)) ? 1 : 0;
        failures += (paramInstant(param) != paramVariant(param, T::Instant)) ? 1 : 0;

        if (!type) {  // statistical, with a type not in the enum: no variants
            for (const T variant : kAllTypes) {
                failures += paramVariant(param, variant).has_value() ? 1 : 0;
            }
            continue;
        }

        // A param is its own variant of its type; every other variant has that type and leads back to param.
        failures += (paramVariant(param, *type) != param) ? 1 : 0;
        std::size_t variants = 0;
        for (const T variant : kAllTypes) {
            if (const auto other = paramVariant(param, variant)) {
                ++variants;
                failures += (typeOfStatisticalProcessing(*other) != variant) ? 1 : 0;
                failures += (paramVariant(*other, *type) != param) ? 1 : 0;
            }
        }
        withVariants += variants > 1 ? 1 : 0;
    }

    std::cout << std::size(d::kParams) << " known params, " << withVariants << " with statistical variants"
              << std::endl;
    if (withVariants == 0) {
        std::cerr << "no params with statistical variants" << std::endl;
        ++failures;
    }
    return failures;
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace

int main()
{
    if (const std::size_t failures = checkEveryParamIsConsistentWithItsVariants(); failures > 0) {
        std::cerr << failures << " check(s) failed" << std::endl;
        return 1;
    }
    return 0;
}
