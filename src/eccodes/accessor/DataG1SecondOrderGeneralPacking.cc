/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataG1SecondOrderGeneralPacking.h"

namespace eccodes::accessor
{

void DataG1SecondOrderGeneralPacking::init(const long v, grib_arguments* args)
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
    bitmap_ = args->get_name(carg_++);
    groupWidths_ = args->get_name(carg_++);
    edition_ = 1;
    flags_ |= GRIB_ACCESSOR_FLAG_DATA;
}

int DataG1SecondOrderGeneralPacking::value_count(long* numberOfSecondOrderPackedValues)
{
    *numberOfSecondOrderPackedValues = 0;

    int err = grib_get_long_internal(get_enclosing_handle(), numberOfSecondOrderPackedValues_, numberOfSecondOrderPackedValues);

    return err;
}

template <typename T>
int DataG1SecondOrderGeneralPacking::unpack_real(T* values, size_t* len)
{
    static_assert(std::is_floating_point<T>::value, "Requires floating point numbers");
    int ret = 0;
    long numberOfGroups, numberOfSecondOrderPackedValues;
    long* groupWidths = 0;
    long* firstOrderValues = 0;
    long* X = 0;
    long pos = 0;
    long widthOfFirstOrderValues = 0;
    unsigned char* buf = get_enclosing_handle()->buffer->data;
    long i, n;
    double reference_value;
    long binary_scale_factor;
    long decimal_scale_factor;
    double s, d;
    long* secondaryBitmap = 0;
    long groupLength, j;
    size_t groupWidthsSize;
    // The packed data must lie within this accessor, i.e. before the end of section 4
    const long availableBits = 8 * byte_count();
    const long maxWidth = sizeof(long) * 8;

    buf += byte_offset();
    if ((ret = grib_get_long_internal(get_enclosing_handle(), numberOfGroups_, &numberOfGroups)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), widthOfFirstOrderValues_, &widthOfFirstOrderValues)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_double_internal(get_enclosing_handle(), reference_value_, &reference_value)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(get_enclosing_handle(), numberOfSecondOrderPackedValues_,
                                      &numberOfSecondOrderPackedValues)) != GRIB_SUCCESS)
        return ret;

    if (*len < (size_t)numberOfSecondOrderPackedValues)
        return GRIB_ARRAY_TOO_SMALL;

    groupWidths = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    groupWidthsSize = numberOfGroups;
    if ((ret = grib_get_long_array_internal(get_enclosing_handle(), groupWidths_, groupWidths, &groupWidthsSize)) != GRIB_SUCCESS)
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
        return ret;
    }

    if (numberOfSecondOrderPackedValues > availableBits) {
        ret = GRIB_DECODING_ERROR;
        goto cleanup;
    }
    secondaryBitmap = (long*)grib_context_malloc_clear(context_, sizeof(long) * (numberOfSecondOrderPackedValues + 1));
    secondaryBitmap[numberOfSecondOrderPackedValues] = 1;
    grib_decode_long_array(buf, &pos, 1, numberOfSecondOrderPackedValues, secondaryBitmap);
    pos = 8 * ((pos + 7) / 8);

    if (widthOfFirstOrderValues > 0 && numberOfGroups > (availableBits - pos) / widthOfFirstOrderValues) {
        ret = GRIB_DECODING_ERROR;
        goto cleanup;
    }
    firstOrderValues = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    grib_decode_long_array(buf, &pos, widthOfFirstOrderValues, numberOfGroups, firstOrderValues);
    pos = 8 * ((pos + 7) / 8);

    X = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfSecondOrderPackedValues);

    n = 0;
    i = -1;
    groupLength = 0;
    while (n < numberOfSecondOrderPackedValues) {
        if (secondaryBitmap[n]) {
            long* p = secondaryBitmap + n + 1;
            groupLength = 1;
            while (*p != 1) {
                groupLength++;
                p++;
            }
            i++;
        }
        // The secondary bitmap must start a group before the first value and
        // must not start more groups than there are group widths and first order values
        if (i < 0 || i >= numberOfGroups) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Secondary bitmap is inconsistent with %s=%ld",
                             accessor_type().c_str(), numberOfGroups_, numberOfGroups);
            ret = GRIB_DECODING_ERROR;
            goto cleanup;
        }
        if (groupWidths[i] > 0) {
            if (groupLength * groupWidths[i] > availableBits - pos) {
                ret = GRIB_DECODING_ERROR;
                goto cleanup;
            }
            for (j = 0; j < groupLength; j++) {
                X[n] = grib_decode_unsigned_long(buf, &pos, groupWidths[i]);
                X[n] = firstOrderValues[i] + X[n];
                n++;
            }
        }
        else {
            for (j = 0; j < groupLength; j++) {
                X[n] = firstOrderValues[i];
                n++;
            }
        }
    }

    s = codes_power<T>(binary_scale_factor, 2);
    d = codes_power<T>(-decimal_scale_factor, 10);
    for (i = 0; i < numberOfSecondOrderPackedValues; i++) {
        values[i] = (T)(((X[i] * s) + reference_value) * d);
    }

    *len = numberOfSecondOrderPackedValues;

cleanup:
    if (ret == GRIB_DECODING_ERROR) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Data section size mismatch or invalid secondary bitmap "
                         "(data length=%ld, numberOfGroups=%ld, numberOfSecondOrderPackedValues=%ld)",
                         accessor_type().c_str(), availableBits / 8, numberOfGroups, numberOfSecondOrderPackedValues);
    }
    grib_context_free(context_, secondaryBitmap);
    grib_context_free(context_, firstOrderValues);
    grib_context_free(context_, X);
    grib_context_free(context_, groupWidths);

    return ret;
}

int DataG1SecondOrderGeneralPacking::unpack_float(float* values, size_t* len)
{
    return unpack_real<float>(values, len);
}

int DataG1SecondOrderGeneralPacking::unpack_double(double* values, size_t* len)
{
    return unpack_real<double>(values, len);
}

int DataG1SecondOrderGeneralPacking::pack_double(const double* /*cval*/, size_t* /*len*/)
{
    // The conversion to grid_second_order is done before the values are set (see preprocess_values_change).
    // It cannot be done here: changing the packingType deletes this accessor and the ones calling it
    grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s: Not implemented", accessor_type().c_str(), __func__);
    return GRIB_NOT_IMPLEMENTED;
}

}  // namespace eccodes::accessor
