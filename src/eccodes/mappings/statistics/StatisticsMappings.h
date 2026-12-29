// SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <optional>

namespace eccodes::mappings
{


using Param = long;

enum class TypeOfStatisticalProcessing : std::uint8_t
{
    Average = 0,
    Accumulation = 1,
    Maximum = 2,
    Minimum = 3,
    StandardDeviation = 6,
    Severity = 100,
    Mode = 101,
    Instant = 255,
};
// When adding an enumerator, add its code to slot_codes in generate_statistics_mappings.sh and a case to
// isEnumerator() in StatisticsMappings.cc; the build checks that the three agree.

// Statistical processing of params, and their statistical variants: params that describe the same field and
// differ only in their typeOfStatisticalProcessing (e.g. 2t: instant 167, average 228004, maximum 237167, ...).
//
// The mappings are constant tables generated at build time from the ecCodes GRIB2 paramId definitions, WMO
// and ECMWF local (see generate_statistics_mappings.sh): no initialisation, no allocation, safe to call
// from any thread. A param is known if it is in those definitions (see isKnownParam), except the ECMWF
// local encoding of GRIB1 params in GRIB2 (discipline 192, e.g. 4): only params that exist in GRIB2 are
// mapped. For an unknown param,
// typeOfStatisticalProcessing, paramVariant and paramInstant return nullopt, and isInstant and isStatistical
// both return false.

// Whether param is in the ecCodes GRIB2 paramId definitions used, other than with discipline 192. A known param is
// either instantaneous or statistical: isKnownParam(param) == isInstant(param) || isStatistical(param).
bool isKnownParam(Param param) noexcept;

// The typeOfStatisticalProcessing of param, or nullopt if param is unknown or its typeOfStatisticalProcessing
// is not in TypeOfStatisticalProcessing (e.g. index processing).
std::optional<TypeOfStatisticalProcessing> typeOfStatisticalProcessing(Param param) noexcept;

// The param of the same field as param with the given typeOfStatisticalProcessing (param itself if it has that
// typeOfStatisticalProcessing), or nullopt if param is unknown or the field has no such variant.
std::optional<Param> paramVariant(Param param, TypeOfStatisticalProcessing variant) noexcept;

// The instantaneous param of the same field as param, i.e. paramVariant(param, Instant).
std::optional<Param> paramInstant(Param param) noexcept;

// Whether param is known and instantaneous (no statistical processing).
bool isInstant(Param param) noexcept;

// Whether param is known and statistically processed, including with a typeOfStatisticalProcessing that is
// not in TypeOfStatisticalProcessing (e.g. index processing).
bool isStatistical(Param param) noexcept;


}  // namespace eccodes::mappings
