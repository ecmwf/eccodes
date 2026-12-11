/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataG2ComplexPacking.h"

namespace eccodes::accessor
{

void DataG2ComplexPacking::init(const long v, grib_arguments* args)
{
    DataComplexPacking::init(v, args);
    numberOfValues_ = args->get_name(carg_++);
    edition_ = 2;

    flags_ |= GRIB_ACCESSOR_FLAG_DATA;
}

int DataG2ComplexPacking::value_count(long* numberOfValues)
{
    *numberOfValues = 0;

    return grib_get_long(get_enclosing_handle(), numberOfValues_, numberOfValues);
}

int DataG2ComplexPacking::pack_double(const double* val, size_t* len)
{
    return pack(val, len);
}

int DataG2ComplexPacking::pack_float(const float* val, size_t* len)
{
    // Floats are packed by the ecpack_spectral_complex library only: the legacy code packs doubles
    if (!use_new_spectral_complex())
        return pack_float_as_double(val, len);
    return pack(val, len);
}

template <typename T>
int DataG2ComplexPacking::pack(const T* val, size_t* len)
{
    int ret = GRIB_SUCCESS;

    if (*len == 0)
        return GRIB_NO_VALUES;

    ret = pack_values(val, len);

    if (ret == GRIB_SUCCESS)
        ret = grib_set_long_internal(get_enclosing_handle(), numberOfValues_, *len);

    return ret;
}

}  // namespace eccodes::accessor
