// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include "StatisticsMappings.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>

namespace eccodes::mappings
{

namespace
{

struct ParamEntry
{
    std::int32_t param;
    std::uint16_t group;  // index into kGroups, or kNoGroup if the param has no variants
    std::uint8_t slot;    // index into kSlotCodes and into the ParamGroup of the group, or kNoType
};

constexpr std::uint16_t kNoGroup = UINT16_MAX;
// Statistically processed, but with a typeOfStatisticalProcessing that is not in the enum (e.g. index processing).
constexpr std::uint8_t kNoType = UINT8_MAX;

// Defines kSlotCodes, ParamGroup, kGroups and kParams, generated at build time from the ecCodes definitions
// (see generate_statistics_mappings.sh and statistics_mappings.cmake).
#include "StatisticsMappingsTable.inc"

// Whether code is the code of an enumerator of TypeOfStatisticalProcessing. One case per enumerator and no
// default, so that the compiler (-Wswitch) warns when an enumerator is added to the enum but not here.
constexpr bool isEnumerator(long code)
{
    switch (static_cast<TypeOfStatisticalProcessing>(code)) {
        case TypeOfStatisticalProcessing::Average:
        case TypeOfStatisticalProcessing::Accumulation:
        case TypeOfStatisticalProcessing::Maximum:
        case TypeOfStatisticalProcessing::Minimum:
        case TypeOfStatisticalProcessing::StandardDeviation:
        case TypeOfStatisticalProcessing::Severity:
        case TypeOfStatisticalProcessing::Mode:
        case TypeOfStatisticalProcessing::Instant:
            return true;
    }
    return false;
}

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

constexpr std::optional<std::size_t> slotOf(TypeOfStatisticalProcessing tosp)
{
    for (std::size_t slot = 0; slot < std::size(kSlotCodes); ++slot) {
        if (kSlotCodes[slot] == static_cast<long>(tosp)) {
            return slot;
        }
    }
    return std::nullopt;
}

constexpr TypeOfStatisticalProcessing typeOfSlot(std::size_t slot)
{
    return static_cast<TypeOfStatisticalProcessing>(kSlotCodes[slot]);
}

static_assert(slotOf(TypeOfStatisticalProcessing::Instant).has_value(), "no slot for Instant");
constexpr std::size_t kInstantSlot = *slotOf(TypeOfStatisticalProcessing::Instant);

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
// with compilers known to handle it; tests/test_statistics_mappings.cc checks the tables with every compiler.
#if defined(__clang__) || defined(__INTEL_COMPILER) || defined(__INTEL_LLVM_COMPILER) || \
    (defined(__GNUC__) && __GNUC__ >= 14)
static_assert(tablesAreConsistent(), "inconsistent generated param statistics mappings");
#endif

const ParamEntry* find(Param param) noexcept
{
    const auto* const end = std::end(kParams);
    const auto* const it = std::lower_bound(std::begin(kParams), end, param,
                                            [](const ParamEntry& entry, Param p) { return entry.param < p; });
    return it != end && it->param == param ? it : nullptr;
}

}  // namespace


bool isKnownParam(const Param param) noexcept
{
    return find(param) != nullptr;
}

std::optional<TypeOfStatisticalProcessing> typeOfStatisticalProcessing(const Param param) noexcept
{
    if (const auto* const entry = find(param); entry != nullptr && entry->slot != kNoType) {
        return typeOfSlot(entry->slot);
    }
    return std::nullopt;
}

std::optional<Param> paramVariant(const Param param, const TypeOfStatisticalProcessing variant) noexcept
{
    const auto slot = slotOf(variant);
    const auto* const entry = find(param);
    if (!slot || entry == nullptr) {
        return std::nullopt;
    }
    if (entry->group == kNoGroup) {
        // No other variants: only the param itself, if it is of the requested type.
        return entry->slot == *slot ? std::optional<Param>{ param } : std::nullopt;
    }
    if (const Param result = kGroups[entry->group][*slot]; result != 0) {
        return result;
    }
    return std::nullopt;
}

std::optional<Param> paramInstant(const Param param) noexcept
{
    return paramVariant(param, TypeOfStatisticalProcessing::Instant);
}

bool isInstant(const Param param) noexcept
{
    const auto* const entry = find(param);
    return entry != nullptr && entry->slot == kInstantSlot;
}

bool isStatistical(const Param param) noexcept
{
    const auto* const entry = find(param);
    return entry != nullptr && entry->slot != kInstantSlot;
}

}  // namespace eccodes::mappings
