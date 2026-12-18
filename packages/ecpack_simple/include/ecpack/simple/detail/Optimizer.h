/*
 * SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "ecpack/simple/detail/Parameters.h"
#include "ecpack/simple/detail/Utils.h"

namespace ecpack::simple::detail
{

class Optimizer
{
public:
    virtual ~Optimizer() = default;
    virtual Parameters getParams(double min, double max) = 0;

    // Format in which the reference value is stored (it is rounded down to a value of this format)
    void referenceFloatType(FloatType type) { referenceFloatType_ = type; }
    FloatType referenceFloatType() const { return referenceFloatType_; }

protected:
    FloatType referenceFloatType_ = FloatType::IEEE32;
};

}  // namespace ecpack::simple::detail
