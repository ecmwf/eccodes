/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataG1SecondOrderRowByRowPacking.h"

namespace eccodes::accessor
{

void DataG1SecondOrderRowByRowPacking::init(const long v, grib_arguments* args)
{
    DataSimplePacking::init(v, args);

    half_byte_ = args->get_name(carg_++);
    packingType_ = args->get_name(carg_++);
    ieee_packing_ = args->get_name(carg_++);
    precision_ = args->get_name(carg_++);
    widthOfFirstOrderValues_ = args->get_name(carg_++);
    N1_ = args->get_name(carg_++);
    N2_ = args->get_name(carg_++);
    numberOfGroups_ = args->get_name(carg_++);
    numberOfSecondOrderPackedValues_ = args->get_name(carg_++);
    extraValues_ = args->get_name(carg_++);
    Ni_ = args->get_name(carg_++);
    Nj_ = args->get_name(carg_++);
    pl_ = args->get_name(carg_++);
    jPointsAreConsecutive_ = args->get_name(carg_++);
    groupWidths_ = args->get_name(carg_++);
    bitmap_ = args->get_name(carg_++);
    edition_ = 1;
    flags_ |= GRIB_ACCESSOR_FLAG_DATA;
}

int DataG1SecondOrderRowByRowPacking::value_count(long* count)
{
    grib_handle* gh = get_enclosing_handle();
    long n = 0, i = 0;
    long numberOfRows = 0;
    long jPointsAreConsecutive = 0;
    long Ni = 0, Nj = 0;
    int bitmapPresent = 0;
    size_t plSize = 0;
    long* pl = 0;
    int ret = 0;
    grib_context* c = context_;

    if (bitmap_)
        bitmapPresent = 1;
    if ((ret = grib_get_long_internal(gh, jPointsAreConsecutive_, &jPointsAreConsecutive)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, Ni_, &Ni)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, Nj_, &Nj)) != GRIB_SUCCESS)
        return ret;
    if (jPointsAreConsecutive) {
        numberOfRows = Ni;
    }
    else {
        numberOfRows = Nj;
    }
    // Ni and Nj are used as counts and allocation sizes, but they can be negative (signed in some grids) or missing
    if (Ni < 0 || Nj < 0 || numberOfRows == GRIB_MISSING_LONG) {
        grib_context_log(c, GRIB_LOG_ERROR, "%s: Invalid %s=%ld, %s=%ld", accessor_type().c_str(), Ni_, Ni, Nj_, Nj);
        return GRIB_DECODING_ERROR;
    }

    plSize = 0;
    ret = grib_get_size(gh, pl_, &plSize);
    if (ret == GRIB_SUCCESS) {
        pl = (long*)grib_context_malloc_clear(context_, sizeof(long) * plSize);
        if ((ret = grib_get_long_array(gh, pl_, pl, &plSize)) != GRIB_SUCCESS)
            return ret;
    }
    ret = 0;

    if (plSize && pl && (size_t)numberOfRows > plSize) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Number of rows (%ld) is greater than the size of pl (%zu)",
                         accessor_type().c_str(), numberOfRows, plSize);
        grib_context_free(c, pl);
        return GRIB_DECODING_ERROR;
    }
    // Ni is missing in reduced grids, but without pl the number of points is Ni*Nj
    if (!plSize && (Ni == GRIB_MISSING_LONG || Nj == GRIB_MISSING_LONG)) {
        grib_context_log(c, GRIB_LOG_ERROR, "%s: %s and %s cannot be missing without %s",
                         accessor_type().c_str(), Ni_, Nj_, pl_);
        grib_context_free(c, pl);
        return GRIB_DECODING_ERROR;
    }

    n = 0;
    if (bitmapPresent) {
        size_t numberOfPoints = 0;

        if (plSize && pl) {
            for (i = 0; i < numberOfRows; i++)
                numberOfPoints += pl[i];
            grib_context_free(c, pl);
        }
        else {
            numberOfPoints = Ni * Nj;
        }
        long* bitmap = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfPoints);
        long* pbitmap = bitmap;
        // Fails if the bitmap has more entries than the grid has points (numberOfPoints is then its size)
        if ((ret = grib_get_long_array(gh, bitmap_, bitmap, &numberOfPoints)) != GRIB_SUCCESS) {
            grib_context_free(context_, pbitmap);
            return ret;
        }
        for (size_t ii = 0; ii < numberOfPoints; ii++)
            n += *(bitmap++);

        grib_context_free(context_, pbitmap);
    }
    else {
        if (plSize) {
            if (numberOfRows && !pl) return GRIB_INTERNAL_ERROR;
            for (i = 0; i < numberOfRows; i++)
                n += pl[i];
            grib_context_free(c, pl);
        }
        else {
            n = Ni * Nj;
        }
    }

    *count = n;
    return ret;
}

template <typename T>
int DataG1SecondOrderRowByRowPacking::unpack_real(T* values, size_t* len)
{
    grib_handle* gh = get_enclosing_handle();
    int ret = GRIB_SUCCESS;
    long numberOfGroups, numberOfSecondOrderPackedValues;
    long* groupWidths = 0;
    long* firstOrderValues = 0;
    long* X = 0;
    long numberOfRows, numberOfColumns;
    long* numbersPerRow;
    long pos = 0;
    long widthOfFirstOrderValues = 0;
    long jPointsAreConsecutive;
    unsigned char* buf = gh->buffer->data;
    long k, i, j, n, Ni, Nj;
    double reference_value;
    long binary_scale_factor;
    long decimal_scale_factor;
    double s, d;
    size_t groupWidthsSize = 0;
    int bitmapPresent = 0;
    size_t plSize = 0;
    long* pl = 0;
    const long maxWidth = sizeof(long) * 8;

    buf += byte_offset();
    if ((ret = grib_get_long_internal(gh, numberOfGroups_, &numberOfGroups)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, jPointsAreConsecutive_, &jPointsAreConsecutive)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, Ni_, &Ni)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, Nj_, &Nj)) != GRIB_SUCCESS)
        return ret;
    if (jPointsAreConsecutive) {
        numberOfRows = Ni;
        numberOfColumns = Nj;
    }
    else {
        numberOfRows = Nj;
        numberOfColumns = Ni;
    }
    // Ni and Nj are used as counts and allocation sizes, but they can be negative (signed in some grids) or missing
    if (Ni < 0 || Nj < 0 || numberOfRows == GRIB_MISSING_LONG) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid %s=%ld, %s=%ld", accessor_type().c_str(), Ni_, Ni, Nj_, Nj);
        return GRIB_DECODING_ERROR;
    }

    if (bitmap_)
        bitmapPresent = 1;
    ret = grib_get_size(gh, pl_, &plSize);
    if (ret == GRIB_SUCCESS) {
        pl = (long*)grib_context_malloc_clear(context_, sizeof(long) * plSize);
        if ((ret = grib_get_long_array(gh, pl_, pl, &plSize)) != GRIB_SUCCESS)
            return ret;
    }

    // Ni is missing in reduced grids, but without pl the number of points is Ni*Nj
    if (!plSize && (Ni == GRIB_MISSING_LONG || Nj == GRIB_MISSING_LONG)) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s and %s cannot be missing without %s",
                         accessor_type().c_str(), Ni_, Nj_, pl_);
        grib_context_free(context_, pl);
        return GRIB_DECODING_ERROR;
    }

    // Row by row packing has exactly one group per row: numbersPerRow is indexed by group below
    if (numberOfGroups != numberOfRows) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: numberOfGroups (%ld) is not equal to the number of rows (%ld)",
                         accessor_type().c_str(), numberOfGroups, numberOfRows);
        grib_context_free(context_, pl);
        return GRIB_DECODING_ERROR;
    }
    if (plSize && pl && (size_t)numberOfRows > plSize) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Number of rows (%ld) is greater than the size of pl (%zu)",
                         accessor_type().c_str(), numberOfRows, plSize);
        grib_context_free(context_, pl);
        return GRIB_DECODING_ERROR;
    }

    numbersPerRow = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfRows);
    if (!numbersPerRow)
        return GRIB_OUT_OF_MEMORY;
    if (bitmapPresent) {
        size_t numberOfPoints = Ni * Nj;

        if (plSize && pl) {
            numberOfPoints = 0;
            for (i = 0; i < numberOfRows; i++)
                numberOfPoints += pl[i];
        }
        long* bitmap = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfPoints);
        long* pbitmap = bitmap;
        if ((ret = grib_get_long_array(gh, bitmap_, bitmap, &numberOfPoints)) != GRIB_SUCCESS) {
            grib_context_free(context_, pbitmap);
            grib_context_free(context_, pl);
            grib_context_free(context_, numbersPerRow);
            return ret;
        }
        if (plSize && pl) {
            for (i = 0; i < numberOfRows; i++) {
                for (j = 0; j < pl[i]; j++) {
                    numbersPerRow[i] += *(bitmap++);
                }
            }
        }
        else {
            for (i = 0; i < numberOfRows; i++) {
                numbersPerRow[i] = 0;
                for (j = 0; j < numberOfColumns; j++) {
                    numbersPerRow[i] += *(bitmap++);
                }
            }
        }

        grib_context_free(context_, pbitmap);
    }
    else {
        if (plSize && pl) {
            for (i = 0; i < numberOfRows; i++)
                numbersPerRow[i] = pl[i];
        }
        else {
            for (i = 0; i < numberOfRows; i++)
                numbersPerRow[i] = numberOfColumns;
        }
    }

    if ((ret = grib_get_long_internal(gh, widthOfFirstOrderValues_, &widthOfFirstOrderValues)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_double_internal(gh, reference_value_, &reference_value)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, numberOfSecondOrderPackedValues_,
                                      &numberOfSecondOrderPackedValues)) != GRIB_SUCCESS)
        return ret;

    groupWidths = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    groupWidthsSize = numberOfGroups;
    if ((ret = grib_get_long_array_internal(gh, groupWidths_, groupWidths, &groupWidthsSize)) != GRIB_SUCCESS)
        return ret;

    // The widths come from the message: check we don't decode more bits than
    // fit in a long as it is not supported by the algorithm
    ret = widthOfFirstOrderValues > maxWidth ? GRIB_INVALID_BPV : GRIB_SUCCESS;
    for (i = 0; i < numberOfGroups && ret == GRIB_SUCCESS; i++) {
        if (groupWidths[i] > maxWidth)
            ret = GRIB_INVALID_BPV;
    }
    if (ret != GRIB_SUCCESS) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid width of first order values or group width (max=%ld)",
                         accessor_type().c_str(), maxWidth);
        grib_context_free(context_, groupWidths);
        if (plSize)
            grib_context_free(context_, pl);
        grib_context_free(context_, numbersPerRow);
        return ret;
    }
    // Each group is a row. The first-order values and the second-order values of
    // all the rows must fit in the data section, otherwise we read beyond the message
    if (numberOfGroups > numberOfRows) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: numberOfGroups=%ld is greater than the number of rows=%ld",
                         accessor_type().c_str(), numberOfGroups, numberOfRows);
        ret = GRIB_DECODING_ERROR;
    }
    else {
        const long availableBits = 8 * byte_count();
        long neededBits = 8 * ((numberOfGroups * widthOfFirstOrderValues + 7) / 8);
        for (i = 0; i < numberOfGroups && neededBits <= availableBits; i++)
            neededBits += numbersPerRow[i] * groupWidths[i];
        if (neededBits > availableBits) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Data section size mismatch: "
                             "%ld bits available but more are needed (num groups=%ld, width of first order values=%ld)",
                             accessor_type().c_str(), availableBits, numberOfGroups, widthOfFirstOrderValues);
            ret = GRIB_DECODING_ERROR;
        }
    }
    if (ret != GRIB_SUCCESS) {
        grib_context_free(context_, groupWidths);
        grib_context_free(context_, numbersPerRow);
        grib_context_free(context_, pl);
        return ret;
    }

    firstOrderValues = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    grib_decode_long_array(buf, &pos, widthOfFirstOrderValues, numberOfGroups, firstOrderValues);
    pos = 8 * ((pos + 7) / 8);

    n = 0;
    for (i = 0; i < numberOfGroups; i++)
        n += numbersPerRow[i];

    if (*len < (size_t)n)
        return GRIB_ARRAY_TOO_SMALL;

    X = (long*)grib_context_malloc_clear(context_, sizeof(long) * n);
    n = 0;
    k = 0;
    for (i = 0; i < numberOfGroups; i++) {
        if (groupWidths[i] > 0) {
            for (j = 0; j < numbersPerRow[k]; j++) {
                X[n] = grib_decode_unsigned_long(buf, &pos, groupWidths[i]);
                X[n] += firstOrderValues[i];
                n++;
            }
        }
        else {
            for (j = 0; j < numbersPerRow[k]; j++) {
                X[n] = firstOrderValues[i];
                n++;
            }
        }
        k++;
    }

    s = codes_power<T>(binary_scale_factor, 2);
    d = codes_power<T>(-decimal_scale_factor, 10);
    for (i = 0; i < n; i++) {
        values[i] = (T)(((X[i] * s) + reference_value) * d);
    }
    grib_context_free(context_, firstOrderValues);
    grib_context_free(context_, X);
    grib_context_free(context_, groupWidths);
    if (plSize)
        grib_context_free(context_, pl);
    if (numbersPerRow)
        grib_context_free(context_, numbersPerRow);

    return ret;
}

int DataG1SecondOrderRowByRowPacking::unpack_float(float* values, size_t* len)
{
    return unpack_real<float>(values, len);
}

int DataG1SecondOrderRowByRowPacking::unpack_double(double* values, size_t* len)
{
    return unpack_real<double>(values, len);
}

int DataG1SecondOrderRowByRowPacking::pack_double(const double* /*cval*/, size_t* /*len*/)
{
    // The conversion to grid_second_order is done before the values are set (see preprocess_values_change).
    // It cannot be done here: changing the packingType deletes this accessor and the ones calling it
    grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s: Not implemented", accessor_type().c_str(), __func__);
    return GRIB_NOT_IMPLEMENTED;
}

}  // namespace eccodes::accessor
