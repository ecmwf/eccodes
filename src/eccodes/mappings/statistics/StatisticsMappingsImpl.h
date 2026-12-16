// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Internal, not installed: the generated tables and constexpr versions of the functions of StatisticsMappings.h,
// shared by StatisticsMappings.cc and tests/statistics_mappings.cc, which checks them at compile time.
// Everything has internal linkage (static functions, const tables): each including file has its own copy, and
// nothing is exported from the library.

#pragma once

#include "StatisticsMappings.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>

namespace eccodes::mappings::detail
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
static constexpr bool isEnumerator(long code) noexcept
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

static constexpr std::optional<std::size_t> slotOf(TypeOfStatisticalProcessing tosp) noexcept
{
    for (std::size_t slot = 0; slot < std::size(kSlotCodes); ++slot) {
        if (kSlotCodes[slot] == static_cast<long>(tosp)) {
            return slot;
        }
    }
    return std::nullopt;
}

static constexpr TypeOfStatisticalProcessing typeOfSlot(std::size_t slot) noexcept
{
    return static_cast<TypeOfStatisticalProcessing>(kSlotCodes[slot]);
}

static_assert(slotOf(TypeOfStatisticalProcessing::Instant).has_value(), "no slot for Instant");
constexpr std::size_t kInstantSlot = *slotOf(TypeOfStatisticalProcessing::Instant);

// Workaround for C++17: std::lower_bound is constexpr only from C++20, use it then.
static constexpr const ParamEntry* find(Param param) noexcept
{
    std::size_t first = 0;
    std::size_t last = std::size(kParams);
    while (first < last) {
        const std::size_t mid = first + (last - first) / 2;
        if (kParams[mid].param < param) {
            first = mid + 1;
        }
        else {
            last = mid;
        }
    }
    return first < std::size(kParams) && kParams[first].param == param ? &kParams[first] : nullptr;
}

static constexpr bool isKnownParam(Param param) noexcept
{
    return find(param) != nullptr;
}

static constexpr std::optional<TypeOfStatisticalProcessing> typeOfStatisticalProcessing(Param param) noexcept
{
    if (const auto* const entry = find(param); entry != nullptr && entry->slot != kNoType) {
        return typeOfSlot(entry->slot);
    }
    return std::nullopt;
}

static constexpr std::optional<Param> paramVariant(Param param, TypeOfStatisticalProcessing variant) noexcept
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

static constexpr std::optional<Param> paramInstant(Param param) noexcept
{
    return detail::paramVariant(param, TypeOfStatisticalProcessing::Instant);
}

static constexpr bool isInstant(Param param) noexcept
{
    const auto* const entry = find(param);
    return entry != nullptr && entry->slot == kInstantSlot;
}

static constexpr bool isStatistical(Param param) noexcept
{
    const auto* const entry = find(param);
    return entry != nullptr && entry->slot != kInstantSlot;
}

}  // namespace eccodes::mappings::detail
