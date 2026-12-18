/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "ReferenceValueError.h"

namespace eccodes::accessor
{

void ReferenceValueError::init(const long l, grib_arguments* c)
{
    Double::init(l, c);
    int n = 0;

    referenceValue_ = c->get_name(n++);
    floatType_ = c->get_name(n++);

    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
    length_ = 0;
}

int ReferenceValueError::unpack_double(double* val, size_t* len)
{
    int ret = GRIB_SUCCESS;
    double referenceValue = 0;

    if ((ret = grib_get_double_internal(get_enclosing_handle(),
                                        referenceValue_, &referenceValue)) != GRIB_SUCCESS)
        return ret;

    if (!strcmp(floatType_, "ibm"))
        ret = grib_ibmfloat_error(referenceValue, val);
    else if (!strcmp(floatType_, "ieee"))
        ret = grib_ieeefloat_error(referenceValue, val);
    else
        ECCODES_ASSERT(1 == 0);

    if (ret != GRIB_SUCCESS) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s=%g is out of range (%s float)",
                         name_, referenceValue_, referenceValue, floatType_);
        return ret;
    }

    if (ret == GRIB_SUCCESS)
        *len = 1;

    return ret;
}

}  // namespace eccodes::accessor
