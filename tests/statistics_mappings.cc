// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Param statistics mappings (src/eccodes/mappings/statistics), generated from the GRIB2 paramId definitions.

#include <cstddef>
#include <iostream>
#include <optional>

#include "eccodes/mappings/statistics/StatisticsMappings.h"

namespace
{

using namespace eccodes::mappings;

using T = TypeOfStatisticalProcessing;

constexpr T kAllTypes[] = { T::Average, T::Accumulation, T::Maximum, T::Minimum,
                            T::StandardDeviation, T::Severity, T::Mode, T::Instant };

// Larger than every paramId in the GRIB2 definitions used (currently at most 482005).
constexpr Param kMaxParam = 1000000;

std::size_t failed = 0;

#define CHECK(expr)                                                                            \
    do {                                                                                       \
        if (!(expr)) {                                                                         \
            ++failed;                                                                          \
            std::cerr << __FILE__ << ":" << __LINE__ << ": check failed: " #expr << std::endl; \
        }                                                                                      \
    } while (false)

//----------------------------------------------------------------------------------------------------------------------

void test_2t_and_its_statistical_variants()
{
    CHECK(isKnownParam(167));
    CHECK(isKnownParam(237167));
    CHECK(typeOfStatisticalProcessing(167) == T::Instant);
    CHECK(isInstant(167));
    CHECK(!isStatistical(167));
    CHECK(paramInstant(167) == Param{ 167 });

    CHECK(paramVariant(167, T::Average) == Param{ 228004 });
    CHECK(paramVariant(167, T::Maximum) == Param{ 237167 });
    CHECK(paramVariant(167, T::Minimum) == Param{ 238167 });
    CHECK(paramVariant(167, T::StandardDeviation) == Param{ 239167 });
    CHECK(paramVariant(167, T::Accumulation) == std::nullopt);

    CHECK(typeOfStatisticalProcessing(237167) == T::Maximum);
    CHECK(isStatistical(237167));
    CHECK(!isInstant(237167));
    CHECK(paramInstant(237167) == Param{ 167 });
    CHECK(paramVariant(237167, T::Average) == Param{ 228004 });
}

// ECMWF local, accumulated, no variants
void test_total_precipitation()
{
    CHECK(isKnownParam(228));
    CHECK(typeOfStatisticalProcessing(228) == T::Accumulation);
    CHECK(isStatistical(228));
    CHECK(!isInstant(228));
    CHECK(paramVariant(228, T::Accumulation) == Param{ 228 });
    CHECK(paramVariant(228, T::Average) == std::nullopt);
    CHECK(paramInstant(228) == std::nullopt);
}

// Severity and Mode
void test_precipitation_type()
{
    CHECK(paramVariant(260015, T::Severity) == Param{ 260682 });
    CHECK(paramVariant(260015, T::Mode) == Param{ 260683 });
    CHECK(typeOfStatisticalProcessing(260683) == T::Mode);
    CHECK(paramInstant(260682) == Param{ 260015 });
}

// Statistical, without a TypeOfStatisticalProcessing
void test_index_products()
{
    CHECK(isKnownParam(132044));
    CHECK(isStatistical(132044));
    CHECK(!isInstant(132044));
    CHECK(typeOfStatisticalProcessing(132044) == std::nullopt);
    CHECK(paramInstant(132044) == std::nullopt);
}

void test_unknown_params()
{
    // 4 and 210001 are only defined with discipline 192 (GRIB1 params in GRIB2), so they are not mapped.
    for (const Param param : { Param{ -1 }, Param{ 0 }, Param{ 4 }, Param{ 210001 }, kMaxParam, Param{ 999999999 } }) {
        CHECK(!isKnownParam(param));
        CHECK(typeOfStatisticalProcessing(param) == std::nullopt);
        CHECK(paramInstant(param) == std::nullopt);
        CHECK(!isInstant(param));
        CHECK(!isStatistical(param));
        for (const T type : kAllTypes) {
            CHECK(paramVariant(param, type) == std::nullopt);
        }
    }
    CHECK(paramVariant(167, static_cast<T>(4)) == std::nullopt);  // not an enumerator
}

void test_every_param_is_consistent_with_its_variants()
{
    std::size_t known = 0;
    std::size_t withVariants = 0;
    std::size_t failures = 0;

    for (Param param = 1; param < kMaxParam; ++param) {
        const auto type = typeOfStatisticalProcessing(param);

        failures += (isKnownParam(param) != (isInstant(param) || isStatistical(param))) ? 1 : 0;
        if (!isKnownParam(param)) {
            failures += type.has_value() ? 1 : 0;
            continue;
        }
        ++known;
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

    std::cout << known << " known params, " << withVariants << " with statistical variants" << std::endl;
    CHECK(known > 0);
    CHECK(withVariants > 0);
    CHECK(failures == 0);
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace

int main()
{
    test_2t_and_its_statistical_variants();
    test_total_precipitation();
    test_precipitation_type();
    test_index_products();
    test_unknown_params();
    test_every_param_is_consistent_with_its_variants();

    if (failed > 0) {
        std::cerr << failed << " check(s) failed" << std::endl;
        return 1;
    }
    return 0;
}
