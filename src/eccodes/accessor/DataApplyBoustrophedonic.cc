/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataApplyBoustrophedonic.h"

namespace eccodes::accessor
{

// The rows must hold exactly numberOfPoints values: numberOfRows x numberOfColumns,
// or the sum of the pl array (one entry per row) on a reduced grid
static int check_number_of_points(const grib_context* c, const long* pl,
                                  long numberOfRows, long numberOfColumns, long numberOfPoints)
{
    if (pl) {
        long remaining = numberOfPoints;
        for (long j = 0; j < numberOfRows; j++) {
            if (pl[j] < 0 || pl[j] > remaining) {
                remaining = -1;
                break;
            }
            remaining -= pl[j];
        }
        if (remaining != 0) {
            grib_context_log(c, GRIB_LOG_ERROR, "boustrophedonic ordering error: sum of pl != numberOfPoints (%ld)",
                             numberOfPoints);
            return GRIB_WRONG_GRID;
        }
        return GRIB_SUCCESS;
    }

    bool consistent = false;
    if (numberOfRows >= 0 && numberOfColumns > 0) {
        /* Divide instead of multiplying: the product of two coded values can overflow */
        consistent = (numberOfPoints % numberOfColumns == 0 && numberOfPoints / numberOfColumns == numberOfRows);
    }
    else if (numberOfRows >= 0 && numberOfColumns == 0) {
        consistent = (numberOfPoints == 0);
    }
    if (!consistent) {
        grib_context_log(c, GRIB_LOG_ERROR,
                         "boustrophedonic ordering error: numberOfRows*numberOfColumns != numberOfPoints (%ld*%ld!=%ld)",
                         numberOfRows, numberOfColumns, numberOfPoints);
        return GRIB_WRONG_GRID;
    }
    return GRIB_SUCCESS;
}

void DataApplyBoustrophedonic::init(const long v, grib_arguments* args)
{
    Gen::init(v, args);

    int n = 0;
    values_ = args->get_name(n++);
    numberOfRows_ = args->get_name(n++);
    numberOfColumns_ = args->get_name(n++);
    numberOfPoints_ = args->get_name(n++);
    pl_ = args->get_name(n++);

    length_ = 0;
}
void DataApplyBoustrophedonic::dump(eccodes::Dumper* dumper)
{
    dumper->dump_values(this);
}

int DataApplyBoustrophedonic::value_count(long* numberOfPoints)
{
    *numberOfPoints = 0;
    return grib_get_long_internal(get_enclosing_handle(), numberOfPoints_, numberOfPoints);
}

template <typename T>
int DataApplyBoustrophedonic::unpack(T* val, size_t* len)
{
    size_t plSize = 0;
    long* pl = 0;
    double* values = 0;
    double* pvalues = 0;
    T* pval = 0;
    size_t valuesSize = 0;
    long i, j;
    long numberOfPoints, numberOfRows, numberOfColumns;

    int ret = grib_get_long_internal(get_enclosing_handle(), numberOfPoints_, &numberOfPoints);
    if (ret)
        return ret;

    if (*len < numberOfPoints) {
        *len = numberOfPoints;
        return GRIB_ARRAY_TOO_SMALL;
    }

    ret = grib_get_size(get_enclosing_handle(), values_, &valuesSize);
    if (ret)
        return ret;

    /* No coded values: only valid if no values are expected either.
     * Otherwise fall through to the size mismatch error below */
    if (valuesSize == 0 && numberOfPoints == 0) {
        *len = 0;
        return GRIB_SUCCESS;
    }

    if (valuesSize != numberOfPoints) {
        grib_context_log(context_, GRIB_LOG_ERROR, "boustrophedonic ordering error: ( %s=%ld ) != (sizeOf(%s)=%ld)",
                         numberOfPoints_, numberOfPoints, values_, (long)valuesSize);
        return GRIB_DECODING_ERROR;
    }

    values = (double*)grib_context_malloc_clear(context_, sizeof(double) * numberOfPoints);
    ret = grib_get_double_array_internal(get_enclosing_handle(), values_, values, &valuesSize);
    if (ret)
        return ret;

    pvalues = values;
    pval = val;

    ret = grib_get_long_internal(get_enclosing_handle(), numberOfRows_, &numberOfRows);
    if (ret)
        return ret;

    ret = grib_get_long_internal(get_enclosing_handle(), numberOfColumns_, &numberOfColumns);
    if (ret)
        return ret;

    if (grib_get_size(get_enclosing_handle(), pl_, &plSize) == GRIB_SUCCESS) {
        if (plSize != numberOfRows) {
            grib_context_log(context_, GRIB_LOG_ERROR, "boustrophedonic ordering error: ( %s=%ld ) != (sizeOf(%s)=%ld)",
                             numberOfRows_, numberOfRows, pl_, (long)plSize);
            grib_context_free(context_, values);
            return GRIB_DECODING_ERROR;
        }
        pl = (long*)grib_context_malloc_clear(context_, sizeof(long) * plSize);
        ret = grib_get_long_array_internal(get_enclosing_handle(), pl_, pl, &plSize);
        if (ret)
            return ret;

        ret = check_number_of_points(context_, pl, numberOfRows, numberOfColumns, numberOfPoints);
        if (ret) {
            grib_context_free(context_, pl);
            grib_context_free(context_, values);
            return ret;
        }

        for (j = 0; j < numberOfRows; j++) {
            if (j % 2) {
                pval += pl[j] - 1;
                for (i = 0; i < pl[j]; i++)
                    *(pval--) = *(pvalues++);
                pval += pl[j] + 1;
            }
            else {
                for (i = 0; i < pl[j]; i++)
                    *(pval++) = *(pvalues++);
            }
        }

        grib_context_free(context_, pl);
    }
    else {
        ret = check_number_of_points(context_, NULL, numberOfRows, numberOfColumns, numberOfPoints);
        if (ret) {
            grib_context_free(context_, values);
            return ret;
        }

        for (j = 0; j < numberOfRows; j++) {
            if (j % 2) {
                pval += numberOfColumns - 1;
                for (i = 0; i < numberOfColumns; i++)
                    *(pval--) = *(pvalues++);
                pval += numberOfColumns + 1;
            }
            else {
                for (i = 0; i < numberOfColumns; i++)
                    *(pval++) = *(pvalues++);
            }
        }
    }

    grib_context_free(context_, values);

    *len = numberOfPoints;

    return GRIB_SUCCESS;
}

int DataApplyBoustrophedonic::unpack_double(double* val, size_t* len)
{
    return unpack<double>(val, len);
}

int DataApplyBoustrophedonic::unpack_float(float* val, size_t* len)
{
    return unpack<float>(val, len);
}

int DataApplyBoustrophedonic::unpack_double_element(size_t idx, double* val)
{
    size_t size = 0;
    long numberOfPoints = 0;

    /* The index idx relates to the values of this accessor (one per grid point) and NOT to codedValues: */
    /* with a bitmap there are fewer codedValues, and they are not in the order of the grid points */
    int err = value_count(&numberOfPoints);
    if (err) return err;
    size = numberOfPoints;
    if (idx >= size) return GRIB_INVALID_NEAREST;

    double* values = (double*)grib_context_malloc_clear(parent_->h->context, size * sizeof(double));
    if (!values) return GRIB_OUT_OF_MEMORY;
    err = unpack_double(values, &size);
    if (err) {
        grib_context_free(parent_->h->context, values);
        return err;
    }
    *val = values[idx];
    grib_context_free(parent_->h->context, values);
    return GRIB_SUCCESS;
}

int DataApplyBoustrophedonic::unpack_double_element_set(const size_t* index_array, size_t len, double* val_array)
{
    size_t size = 0, i = 0;
    double* values;
    long numberOfPoints = 0;
    int err = 0;

    /* The indexes in index_array relate to the values of this accessor (one per grid point) and NOT to codedValues: */
    /* with a bitmap there are fewer codedValues, and they are not in the order of the grid points */
    err = value_count(&numberOfPoints);
    if (err)
        return err;
    size = numberOfPoints;

    for (i = 0; i < len; i++) {
        if (index_array[i] >= size) return GRIB_INVALID_ARGUMENT;
    }

    values = (double*)grib_context_malloc_clear(context_, size * sizeof(double));
    if (!values) return GRIB_OUT_OF_MEMORY;
    err = unpack_double(values, &size);
    if (err) {
        grib_context_free(context_, values);
        return err;
    }
    for (i = 0; i < len; i++) {
        val_array[i] = values[index_array[i]];
    }
    grib_context_free(context_, values);
    return GRIB_SUCCESS;
}

int DataApplyBoustrophedonic::pack_double(const double* val, size_t* len)
{
    size_t plSize = 0;
    long* pl = 0;
    double* values = 0;
    double* pvalues = 0;
    double* pval = 0;
    size_t valuesSize = 0;
    long i, j;
    long numberOfPoints, numberOfRows, numberOfColumns;

    int ret = grib_get_long_internal(get_enclosing_handle(), numberOfPoints_, &numberOfPoints);
    if (ret)
        return ret;

    if (*len < numberOfPoints) {
        *len = numberOfPoints;
        return GRIB_ARRAY_TOO_SMALL;
    }

    valuesSize = numberOfPoints;

    values = (double*)grib_context_malloc_clear(context_, sizeof(double) * numberOfPoints);

    pvalues = values;
    pval = (double*)val;

    ret = grib_get_long_internal(get_enclosing_handle(), numberOfRows_, &numberOfRows);
    if (ret)
        return ret;

    ret = grib_get_long_internal(get_enclosing_handle(), numberOfColumns_, &numberOfColumns);
    if (ret)
        return ret;

    if (grib_get_size(get_enclosing_handle(), pl_, &plSize) == GRIB_SUCCESS) {
        if (plSize != numberOfRows) {
            grib_context_log(context_, GRIB_LOG_ERROR, "boustrophedonic ordering error: ( %s=%ld ) != (sizeOf(%s)=%ld)",
                             numberOfRows_, numberOfRows, pl_, (long)plSize);
            grib_context_free(context_, values);
            return GRIB_ENCODING_ERROR;
        }
        pl = (long*)grib_context_malloc_clear(context_, sizeof(long) * plSize);
        ret = grib_get_long_array_internal(get_enclosing_handle(), pl_, pl, &plSize);
        if (ret)
            return ret;

        ret = check_number_of_points(context_, pl, numberOfRows, numberOfColumns, numberOfPoints);
        if (ret) {
            grib_context_free(context_, pl);
            grib_context_free(context_, values);
            return ret;
        }

        for (j = 0; j < numberOfRows; j++) {
            if (j % 2) {
                pvalues += pl[j];
                for (i = 0; i < pl[j]; i++) {
                    *(--pvalues) = *(pval++);
                }
                pvalues += pl[j];
            }
            else {
                for (i = 0; i < pl[j]; i++)
                    *(pvalues++) = *(pval++);
            }
        }

        grib_context_free(context_, pl);
    }
    else {
        ret = check_number_of_points(context_, NULL, numberOfRows, numberOfColumns, numberOfPoints);
        if (ret) {
            grib_context_free(context_, values);
            return ret;
        }

        for (j = 0; j < numberOfRows; j++) {
            if (j % 2) {
                pvalues += numberOfColumns;
                for (i = 0; i < numberOfColumns; i++)
                    *(--pvalues) = *(pval++);
                pvalues += numberOfColumns;
            }
            else {
                for (i = 0; i < numberOfColumns; i++)
                    *(pvalues++) = *(pval++);
            }
        }
    }
    ret = grib_set_double_array_internal(get_enclosing_handle(), values_, values, valuesSize);
    if (ret)
        return ret;

    grib_context_free(context_, values);

    return GRIB_SUCCESS;
}

long DataApplyBoustrophedonic::get_native_type()
{
    return GRIB_TYPE_DOUBLE;
}

}  // namespace eccodes::accessor
