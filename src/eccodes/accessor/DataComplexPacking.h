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

#include "DataSimplePacking.h"
#include "grib_scaling.h"
#include "grib_ieeefloat.h"

typedef unsigned long (*encode_float_proc)(double);
typedef double (*decode_float_proc)(unsigned long);

namespace eccodes::accessor
{

class DataComplexPacking : public DataSimplePacking
{
public:
    DataComplexPacking() :
        DataSimplePacking() {}
    const AccessorType& accessor_type() const override { return accessor_type_; }
    int pack_double(const double* val, size_t* len) override;
    int pack_float(const float* val, size_t* len) override;
    int unpack_double(double* val, size_t* len) override;
    int unpack_float(float* val, size_t* len) override;
    // Single values: the whole field is unpacked (the element functions of the base class decode
    // simple packing)
    int unpack_double_element(size_t i, double* val) override;
    int unpack_double_element_set(const size_t* index_array, size_t len, double* val_array) override;
    int unpack_double_subarray(double* val, size_t start, size_t len) override;
    int value_count(long*) override;
    void init(const long, grib_arguments*) override;

protected:
    const char* sub_j_ = nullptr;
    const char* sub_k_ = nullptr;
    const char* sub_m_ = nullptr;

    // true: use the ecpack_spectral_complex library (packages/ecpack_spectral_complex, DataComplexPackingNew.cc),
    // false: the legacy code. The legacy code is the default; ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 selects the library,
    // and so does ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal (the laplacian operator with the smallest error).
    static bool use_new_spectral_complex();

    // For the subclasses: packs with this class (not with the pack_double of the subclass).
    // Floats are packed by the library only: with the legacy code, convert them (pack_float_as_double).
    int pack_values(const double* val, size_t* len) { return DataComplexPacking::pack_double(val, len); }
    int pack_values(const float* val, size_t* len) { return DataComplexPacking::pack_float(val, len); }

private:
    const char* GRIBEX_sh_bug_present_ = nullptr;
    const char* ieee_floats_ = nullptr;
    const char* laplacianOperatorIsSet_ = nullptr;
    const char* laplacianOperator_ = nullptr;
    const char* pen_j_ = nullptr;
    const char* pen_k_ = nullptr;
    const char* pen_m_ = nullptr;

    template <typename T>
    int unpack_real(T* val, size_t* len);

    // The library: doubles or floats (DataComplexPackingNew.cc)
    template <typename T>
    int pack_new(const T* val, size_t* len);
    template <typename T>
    int unpack_new(T* val, size_t* len);
    // Stores the laplacian operator units / unitsPerOne exactly (DataComplexPackingNew.cc)
    int set_coded_operator(long long units, double value, double unitsPerOne);

public:
    static constexpr AccessorType accessor_type_{ "data_complex_packing" };
};

}  // namespace eccodes::accessor
