/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "SecondOrderBitsPerValue.h"
#include "grib_scaling.h"

namespace eccodes::accessor
{

static const size_t nbits[64] = {
    0x1, 0x2, 0x4, 0x8,
    0x10, 0x20, 0x40, 0x80,
    0x100, 0x200, 0x400, 0x800,
    0x1000, 0x2000, 0x4000, 0x8000,
    0x10000, 0x20000, 0x40000, 0x80000,
    0x100000, 0x200000, 0x400000, 0x800000,
    0x1000000, 0x2000000, 0x4000000, 0x8000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000,
    0x100000000, 0x200000000, 0x400000000, 0x800000000,
    0x1000000000, 0x2000000000, 0x4000000000, 0x8000000000,
    0x10000000000, 0x20000000000, 0x40000000000, 0x80000000000,
    0x100000000000, 0x200000000000, 0x400000000000, 0x800000000000,
    0x1000000000000, 0x2000000000000, 0x4000000000000, 0x8000000000000,
    0x10000000000000, 0x20000000000000, 0x40000000000000, 0x80000000000000,
    0x100000000000000, 0x200000000000000, 0x400000000000000, 0x800000000000000,
    0x1000000000000000, 0x2000000000000000, 0x4000000000000000, 0x8000000000000000
};

static int number_of_bits(size_t x, long* result)
{
    const size_t* n = nbits;
    const int count = sizeof(nbits) / sizeof(nbits[0]);
    *result = 0;
    while (x >= *n) {
        n++;
        (*result)++;
        if (*result >= count) {
            return GRIB_ENCODING_ERROR;
        }
    }
    return GRIB_SUCCESS;
}

void SecondOrderBitsPerValue::init(const long l, grib_arguments* c)
{
    Long::init(l, c);
    int n = 0;
    values_ = c->get_name(n++);
    binaryScaleFactor_ = c->get_name(n++);
    decimalScaleFactor_ = c->get_name(n++);
    bitsPerValue_ = 0;

    length_ = 0;
}

int SecondOrderBitsPerValue::pack_long(const long* val, size_t* len)
{
    bitsPerValue_ = (long)*val;
    *len = 1;

    return GRIB_SUCCESS;
}

int SecondOrderBitsPerValue::unpack_long(long* val, size_t* /*len*/)
{
    int ret = GRIB_SUCCESS;
    size_t size = 0;
    size_t i;
    double max, min, d, b;
    double* values = 0;
    long binaryScaleFactor, decimalScaleFactor;

    if (bitsPerValue_) {
        *val = bitsPerValue_;
        return GRIB_SUCCESS;
    }

    if ((ret = grib_get_size(get_enclosing_handle(), values_, &size)) != GRIB_SUCCESS) {
        *val = bitsPerValue_;
        return GRIB_SUCCESS;
    }

    if ((ret = grib_get_long(get_enclosing_handle(), binaryScaleFactor_, &binaryScaleFactor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), decimalScaleFactor_, &decimalScaleFactor)) != GRIB_SUCCESS)
        return ret;

    values = (double*)grib_context_malloc_clear(context_, sizeof(double) * size);
    if (!values) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Memory allocation error: %zu bytes", name_, size);
        return GRIB_OUT_OF_MEMORY;
    }
    if ((ret = grib_get_double_array_internal(get_enclosing_handle(), values_, values, &size)) != GRIB_SUCCESS)
        return ret;

    max = values[0];
    min = max;
    for (i = 1; i < size; i++) {
        if (max < values[i])
            max = values[i];
        else if (min > values[i])
            min = values[i];
    }

    d = codes_power<double>(decimalScaleFactor, 10);
    b = codes_power<double>(-binaryScaleFactor, 2);

    /* bitsPerValue_ =(long)ceil(log((double)((max-min)*d+1))/log(2.0))-binaryScaleFactor; */
    /* See GRIB-540 for why we use ceil */
    const double range = ceil(fabs(max - min) * b * d);
    grib_context_free(context_, values);

    /* The range must be representable in 63 bits (this also rejects NaN and infinity) */
    if (!(range < (double)nbits[63]))
        return GRIB_ENCODING_ERROR;

    /* Do not compute directly into bitsPerValue_: it is our cache (see above) and must only */
    /* be set on success, otherwise this key fails the first time and then returns a bogus value */
    long bitsPerValue = 0;
    if ((ret = number_of_bits((size_t)range, &bitsPerValue)) != GRIB_SUCCESS)
        return ret;

    bitsPerValue_ = bitsPerValue;
    *val = bitsPerValue_;

    return ret;
}

}  // namespace eccodes::accessor
