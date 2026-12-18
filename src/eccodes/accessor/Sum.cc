/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "Sum.h"

namespace eccodes::accessor
{

void Sum::init(const long l, grib_arguments* c)
{
    Double::init(l, c);
    int n = 0;
    values_ = c->get_name(n++);
    length_ = 0;
    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
}

int Sum::unpack_long(long* val, size_t* len)
{
    int ret = 0;
    size_t size = 0;
    long* values = 0;
    long i;

    if (*len < 1) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Wrong size for %s, it contains %d values", name_, 1);
        *len = 0;
        return GRIB_ARRAY_TOO_SMALL;
    }
    *len = 1;

    ret = grib_get_size(get_enclosing_handle(), values_, &size);
    if (ret) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s is unable to get size of %s", name_, values_);
        return ret;
    }

    if (size == 0) {
        *val = 0;
        return GRIB_SUCCESS;
    }
    values = (long*)grib_context_malloc_clear(context_, sizeof(long) * size);
    if (!values)
        return GRIB_OUT_OF_MEMORY;

    grib_get_long_array(get_enclosing_handle(), values_, values, &size);

    *val = 0;
    for (i = 0; i < size; i++)
        *val += values[i];

    grib_context_free(context_, values);

    return GRIB_SUCCESS;
}

int Sum::unpack_double(double* val, size_t* len)
{
    int ret = 0;
    size_t size = 0;
    double* values = 0;
    long i;

    if (*len < 1) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Wrong size for %s, it contains %d values", name_, 1);
        *len = 0;
        return GRIB_ARRAY_TOO_SMALL;
    }
    *len = 1;

    ret = grib_get_size(get_enclosing_handle(), values_, &size);
    if (ret) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s is unable to get size of %s", name_, values_);
        return ret;
    }

    if (size == 0) {
        *val = 0;
        return GRIB_SUCCESS;
    }
    values = (double*)grib_context_malloc_clear(context_, sizeof(double) * size);
    if (!values)
        return GRIB_OUT_OF_MEMORY;

    ret = grib_get_double_array(get_enclosing_handle(), values_, values, &size);
    if (ret) {
        grib_context_free(context_, values);
        return ret;
    }
    *val = 0;
    for (i = 0; i < size; i++)
        *val += values[i];

    grib_context_free(context_, values);

    return GRIB_SUCCESS;
}

int Sum::value_count(long* count)
{
    // The sum is a single value, however many elements are summed
    *count = 1;
    return GRIB_SUCCESS;
}

}  // namespace eccodes::accessor
