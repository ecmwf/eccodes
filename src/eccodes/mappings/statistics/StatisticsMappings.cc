// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include "StatisticsMappings.h"
#include "StatisticsMappingsImpl.h"

#include <cstddef>
#include <iterator>

namespace eccodes::mappings
{

namespace
{

using namespace detail;

// Checked at compile time: the generator has exactly one slot per enumerator.
constexpr bool slotCodesMatchEnum()
{
    std::size_t enumerators = 0;
    for (long code = 0; code <= 255; ++code) {  // GRIB2 code table 4.10 is one octet
        enumerators += isEnumerator(code) ? 1 : 0;
    }
    for (std::size_t i = 0; i < std::size(kSlotCodes); ++i) {
        if (!isEnumerator(kSlotCodes[i])) {
            return false;
        }
        for (std::size_t j = 0; j < i; ++j) {
            if (kSlotCodes[j] == kSlotCodes[i]) {
                return false;
            }
        }
    }
    return std::size(kSlotCodes) == enumerators;
}

// Checked at compile time: kParams is sorted by paramId without duplicates, and kParams and kGroups agree
// (every paramId of a group has an entry pointing back to its slot in that group).
constexpr bool tablesAreConsistent()
{
    std::size_t paramsInGroups = 0;
    for (const auto& group : kGroups) {
        std::size_t variants = 0;
        for (const auto param : group) {
            if (param < 0) {
                return false;
            }
            variants += param != 0 ? 1 : 0;
        }
        if (variants < 2) {
            return false;
        }
        paramsInGroups += variants;
    }

    std::size_t entriesInGroups = 0;
    for (std::size_t i = 0; i < std::size(kParams); ++i) {
        const auto& entry = kParams[i];
        if (entry.param <= 0 || (i > 0 && kParams[i - 1].param >= entry.param)) {
            return false;
        }
        if (entry.slot != kNoType && entry.slot >= std::size(kSlotCodes)) {
            return false;
        }
        if (entry.group != kNoGroup) {
            if (entry.group >= std::size(kGroups) || entry.slot == kNoType ||
                kGroups[entry.group][entry.slot] != entry.param) {
                return false;
            }
            ++entriesInGroups;
        }
    }
    return entriesInGroups == paramsInGroups;
}

static_assert(std::size(kGroups) > 0, "no param statistics mappings generated");
static_assert(std::size(kGroups) < kNoGroup, "ParamEntry::group too small for the number of groups");
static_assert(slotCodesMatchEnum(),
              "slot_codes in generate_statistics_mappings.sh does not match the enumerators of TypeOfStatisticalProcessing");
static_assert(std::size(kSlotCodes) < kNoType, "ParamEntry::slot too small for the number of slots");
// Evaluating tablesAreConsistent() at compile time takes several GB of memory with GCC 8 and 9, so it is only done
// with compilers known to handle it; tests/statistics_mappings.cc checks the tables with every compiler.
#if defined(__clang__) || defined(__INTEL_COMPILER) || defined(__INTEL_LLVM_COMPILER) || \
    (defined(__GNUC__) && __GNUC__ >= 14)
static_assert(tablesAreConsistent(), "inconsistent generated param statistics mappings");
#endif

}  // namespace


bool isKnownParam(const Param param) noexcept
{
    return detail::isKnownParam(param);
}

std::optional<TypeOfStatisticalProcessing> typeOfStatisticalProcessing(const Param param) noexcept
{
    return detail::typeOfStatisticalProcessing(param);
}

std::optional<Param> paramVariant(const Param param, const TypeOfStatisticalProcessing variant) noexcept
{
    return detail::paramVariant(param, variant);
}

std::optional<Param> paramInstant(const Param param) noexcept
{
    return detail::paramInstant(param);
}

bool isInstant(const Param param) noexcept
{
    return detail::isInstant(param);
}

bool isStatistical(const Param param) noexcept
{
    return detail::isStatistical(param);
}

}  // namespace eccodes::mappings
