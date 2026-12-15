/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "G1NumberOfCodedValuesShSimple.h"

namespace eccodes::accessor
{

void G1NumberOfCodedValuesShSimple::init(const long l, grib_arguments* c)
{
    Long::init(l, c);
    int n = 0;
    bitsPerValue_ = c->get_name(n++);
    offsetBeforeData_ = c->get_name(n++);
    offsetAfterData_ = c->get_name(n++);
    unusedBits_ = c->get_name(n++);
    numberOfValues_ = c->get_name(n++);
    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
    flags_ |= GRIB_ACCESSOR_FLAG_FUNCTION;
    length_ = 0;
}

int G1NumberOfCodedValuesShSimple::unpack_long(long* val, size_t* /*len*/)
{
    int ret = GRIB_SUCCESS;
    long bpv = 0;
    long offsetBeforeData = 0, offsetAfterData = 0, unusedBits = 0, numberOfValues;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), bitsPerValue_, &bpv)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), offsetBeforeData_, &offsetBeforeData)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), offsetAfterData_, &offsetAfterData)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), unusedBits_, &unusedBits)) != GRIB_SUCCESS)
        return ret;

    if (bpv != 0) {
        /* The data section can be empty (ECC-941) or too short in a corrupt message:
           a negative count is reported as an error by the data accessor */
        *val = ((offsetAfterData - offsetBeforeData) * 8 - unusedBits) / bpv;
    }
    else {
        if ((ret = grib_get_long_internal(get_enclosing_handle(), numberOfValues_, &numberOfValues)) != GRIB_SUCCESS)
            return ret;

        *val = numberOfValues;
    }
    return ret;
}

}  // namespace eccodes::accessor
