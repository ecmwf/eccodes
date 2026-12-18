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

#include "DataG2SimplePacking.h"

namespace eccodes::accessor
{

class DataG2SimplePackingWithPreprocessing : public DataG2SimplePacking
{
public:
    DataG2SimplePackingWithPreprocessing() :
        DataG2SimplePacking() {}
    const AccessorType& accessor_type() const override { return accessor_type_; }
    int pack_double(const double* val, size_t* len) override;
    // As the converted doubles (with the preprocessing of pack_double), not the faster float packing
    // of DataG2SimplePacking
    int pack_float(const float* val, size_t* len) override { return pack_float_as_double(val, len); }
    int unpack_double(double* val, size_t* len) override;
    int unpack_float(float* val, size_t* len) override;
    int value_count(long*) override;
    void init(const long, grib_arguments*) override;

private:
    const char* pre_processing_ = nullptr;
    const char* pre_processing_parameter_ = nullptr;

public:
    static constexpr AccessorType accessor_type_{ "data_g2simple_packing_with_preprocessing" };
};

}  // namespace eccodes::accessor
