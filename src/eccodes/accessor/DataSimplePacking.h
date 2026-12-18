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

#include "Values.h"
#include "grib_scaling.h"

namespace eccodes::accessor
{

class DataSimplePacking : public Values
{
public:
    DataSimplePacking() :
        Values() {}
    const AccessorType& accessor_type() const override { return accessor_type_; }
    int pack_double(const double* val, size_t* len) override;
    int unpack_double(double* val, size_t* len) override;
    int unpack_float(float* val, size_t* len) override;
    int value_count(long*) override;
    void init(const long, grib_arguments*) override;
    int unpack_double_element(size_t i, double* val) override;
    int unpack_double_element_set(const size_t* index_array, size_t len, double* val_array) override;
    int unpack_double_subarray(double* val, size_t start, size_t len) override;

protected:
    // true: use the ecpack_simple library (packages/ecpack_simple), false: the legacy code.
    // The legacy code is the default; ECCODES_USE_ECPACK_SIMPLE=1 selects the library.
    static bool use_new_simple_packing();

    int check_data_bits(size_t first_bit, size_t nbits);
    bool data_section_is_empty();
    int unpack_float_from_double(float* val, size_t* len);
    int unpack_double_element_set_from_array(const size_t* index_array, size_t len, double* val_array);

    int edition_ = 0;
    const char* units_factor_ = nullptr;
    const char* units_bias_ = nullptr;
    const char* changing_precision_ = nullptr;
    const char* number_of_values_ = nullptr;
    const char* bits_per_value_ = nullptr;
    const char* reference_value_ = nullptr;
    const char* binary_scale_factor_ = nullptr;
    const char* decimal_scale_factor_ = nullptr;
    const char* optimize_scaling_factor_ = nullptr;

private:
    template <typename T>
    int unpack(T* val, size_t* len);
    int _unpack_double(double* val, size_t* len, unsigned char* buf, long pos, size_t n_vals);

public:
    static constexpr AccessorType accessor_type_{ "data_simple_packing" };
};

}  // namespace eccodes::accessor
