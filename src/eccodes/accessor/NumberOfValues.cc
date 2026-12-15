/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "NumberOfValues.h"

namespace eccodes::accessor
{

void NumberOfValues::init(const long l, grib_arguments* c)
{
    Long::init(l, c);
    int n = 0;

    values_ = c->get_name(n++);
    bitsPerValue_ = c->get_name(n++);
    numberOfPoints_ = c->get_name(n++);
    bitmapPresent_ = c->get_name(n++);
    bitmap_ = c->get_name(n++);
    numberOfCodedValues_ = c->get_name(n++);
    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;

    length_ = 0;
}

int NumberOfValues::unpack_long(long* val, size_t* /*len*/)
{
    int ret = GRIB_SUCCESS;
    long npoints = 0, bitmap_present = 0;
    size_t size = 0;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), numberOfPoints_, &npoints)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), bitmapPresent_, &bitmap_present)) != GRIB_SUCCESS)
        return ret;

    // The number of points comes from the message (for some grids it is a product of several keys).
    // It is used as an array size here and by the callers of this key, so it must not be negative
    // or large enough to wrap a size computation. No standard grid can have more than 2^32-1 points
    if (npoints < 0 || (uint64_t)npoints > UINT32_MAX) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid %s=%ld",
                         accessor_type().c_str(), numberOfPoints_, npoints);
        return GRIB_DECODING_ERROR;
    }

    if (bitmap_present) {
        double* bitmap;
        size_t bitmap_size = 0;
        if ((ret = grib_get_size(get_enclosing_handle(), bitmap_, &bitmap_size)) != GRIB_SUCCESS)
            return ret;
        // Do not allocate more than the bitmap in the message can provide
        size = npoints;
        if (size > bitmap_size)
            size = bitmap_size;
        bitmap = (double*)grib_context_malloc(context_, sizeof(double) * size);
        if ((ret = grib_get_double_array_internal(get_enclosing_handle(), bitmap_, bitmap, &size)) != GRIB_SUCCESS) {
            grib_context_free(context_, bitmap);
            return ret;
        }
        *val = 0;
        for (size_t i = 0; i < size; i++) {
            if (bitmap[i] != 0) {
                (*val)++;
            }
        }

        grib_context_free(context_, bitmap);
    }
    else {
        *val = npoints;
    }

    return ret;
}

}  // namespace eccodes::accessor
