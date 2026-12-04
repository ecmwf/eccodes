/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#pragma once

#include "DataComplexPacking.h"

namespace eccodes::accessor
{

class DataG1ComplexPacking : public DataComplexPacking
{
public:
    DataG1ComplexPacking() :
        DataComplexPacking() {}
    const AccessorType& accessor_type() const override { return accessor_type_; }
    int pack_double(const double* val, size_t* len) override;
    int pack_float(const float* val, size_t* len) override;
    void init(const long, grib_arguments*) override;

private:
    // Doubles (legacy code or library) or floats (library)
    template <typename T>
    int pack(const T* val, size_t* len);

    const char* N_ = nullptr;
    const char* half_byte_ = nullptr;
    const char* packingType_ = nullptr;
    const char* ieee_packing_ = nullptr;
    const char* precision_ = nullptr;

public:
    static constexpr AccessorType accessor_type_{ "data_g1complex_packing" };
};

}  // namespace eccodes::accessor
