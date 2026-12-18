/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataSecondaryBitmap.h"

namespace eccodes::accessor
{

void DataSecondaryBitmap::init(const long v, grib_arguments* args)
{
    Gen::init(v, args);
    primary_bitmap_ = args->get_name(0);
    secondary_bitmap_ = args->get_name(1);
    missing_value_ = args->get_name(2);
    expand_by_ = args->get_name(3);

    length_ = 0;
}

void DataSecondaryBitmap::dump(eccodes::Dumper* dumper)
{
    dumper->dump_values(this);
}

int DataSecondaryBitmap::unpack_double(double* val, size_t* len)
{
    size_t i = 0;
    size_t j = 0;
    size_t k = 0;
    size_t m = 0;
    size_t n_vals = 0;
    long nn = 0;
    long expand_by = 0;
    int err = 0;
    size_t primary_len;
    size_t secondary_len;
    double* primary_vals;
    double* secondary_vals;
    err = value_count(&nn);
    n_vals = nn;
    if (err)
        return err;

    if (*len < n_vals) {
        *len = n_vals;
        return GRIB_ARRAY_TOO_SMALL;
    }

    if ((err = grib_get_long(get_enclosing_handle(), expand_by_, &expand_by)) != GRIB_SUCCESS)
        return err;

    if ((err = grib_get_size(get_enclosing_handle(), primary_bitmap_, &primary_len)) != GRIB_SUCCESS)
        return err;

    if ((err = grib_get_size(get_enclosing_handle(), secondary_bitmap_, &secondary_len)) != GRIB_SUCCESS)
        return err;

    // Each entry of the primary bitmap expands to expand_by values. Together they must be
    // exactly n_vals: fewer would leave the rest of val unset, more would write beyond its end
    if (expand_by < 0 ||
        (expand_by == 0 && n_vals != 0) ||
        (expand_by > 0 && (n_vals % expand_by != 0 || n_vals / expand_by != primary_len))) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: %zu entries of %s expanded by %s=%ld do not give %zu values",
                         name_, primary_len, primary_bitmap_, expand_by_, expand_by, n_vals);
        return GRIB_DECODING_ERROR;
    }

    primary_vals = (double*)grib_context_malloc(context_, primary_len * sizeof(double));
    if (!primary_vals)
        return GRIB_OUT_OF_MEMORY;

    secondary_vals = (double*)grib_context_malloc(context_, secondary_len * sizeof(double));
    if (!secondary_vals) {
        grib_context_free(context_, primary_vals);
        return GRIB_OUT_OF_MEMORY;
    }

    if ((err = grib_get_double_array_internal(get_enclosing_handle(), primary_bitmap_, primary_vals, &primary_len)) != GRIB_SUCCESS) {
        grib_context_free(context_, secondary_vals);
        grib_context_free(context_, primary_vals);
        return err;
    }

    if ((err = grib_get_double_array_internal(get_enclosing_handle(), secondary_bitmap_, secondary_vals, &secondary_len)) != GRIB_SUCCESS) {
        grib_context_free(context_, secondary_vals);
        grib_context_free(context_, primary_vals);
        return err;
    }

    k = 0;
    m = 0;
    for (i = 0; i < primary_len; i++) {
        /* if(primary_vals[i]) f++; */
        if (primary_vals[i]) {
            if (secondary_len - m < (size_t)expand_by) {
                grib_context_log(context_, GRIB_LOG_ERROR,
                                 "%s: %s has only %zu entries, not enough for the entries set in %s",
                                 name_, secondary_bitmap_, secondary_len, primary_bitmap_);
                grib_context_free(context_, secondary_vals);
                grib_context_free(context_, primary_vals);
                return GRIB_DECODING_ERROR;
            }
            for (j = 0; j < expand_by; j++)
                val[k++] = secondary_vals[m++];
        }
        else {
            for (j = 0; j < expand_by; j++)
                val[k++] = 0;
        }
    }

    ECCODES_ASSERT(k <= *len);
    ECCODES_ASSERT(m <= secondary_len);

    /*printf("FOOBAR %d %d %ld %d\n",f,primary_len,expand_by,n_vals);*/

    *len = n_vals;

    grib_context_free(context_, primary_vals);
    grib_context_free(context_, secondary_vals);
    return err;
}

long DataSecondaryBitmap::get_native_type()
{
    // grib_accessor_data_secondary_bitmap_t* self =  (DataSecondaryBitmap*)a;
    // return GetNativeype(grib_find_accessor(get_enclosing_handle(),coded_values_ ));
    return GRIB_TYPE_DOUBLE;
}

}  // namespace eccodes::accessor
