/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataRunLengthPacking.h"
#include "grib_scaling.h"
#include <algorithm>

namespace eccodes::accessor
{

// bitsPerValue is a full octet in the message. The base of the run length digits is
// computed as (1 << bitsPerValue) in an int and the decoded codes are used as indexes
// into the table of levels, so wider codes are not supported
static const long MAX_BITS_PER_VALUE = 30;

void DataRunLengthPacking::init(const long v, grib_arguments* args)
{
    Values::init(v, args);
    number_of_values_ = args->get_name(carg_++);
    bits_per_value_ = args->get_name(carg_++);
    max_level_value_ = args->get_name(carg_++);
    number_of_level_values_ = args->get_name(carg_++);
    decimal_scale_factor_ = args->get_name(carg_++);
    level_values_ = args->get_name(carg_++);
    flags_ |= GRIB_ACCESSOR_FLAG_DATA;
}

int DataRunLengthPacking::value_count(long* number_of_values)
{
    *number_of_values = 0;
    return grib_get_long_internal(get_enclosing_handle(), number_of_values_, number_of_values);
}

int DataRunLengthPacking::unpack_double(double* val, size_t* len)
{
    grib_handle* gh = get_enclosing_handle();
    int err = GRIB_SUCCESS;
    long seclen, number_of_values, bits_per_value, max_level_value, number_of_level_values, decimal_scale_factor;
    long* level_values = NULL;
    size_t level_values_size = 0;
    long i = 0, number_of_compressed_values = 0, range = 0, offsetBeforeData = 0, pos = 0;
    long v, n, factor, k, j;
    long* compressed_values = NULL;
    double level_scale_factor = 0;
    double* levels = NULL;
    unsigned char* buf = NULL;
    double missingValue = 9999.0;

    if ((err = grib_get_long_internal(gh, seclen_, &seclen)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, number_of_values_, &number_of_values)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, max_level_value_, &max_level_value)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, number_of_level_values_, &number_of_level_values)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_double(gh, "missingValue", &missingValue)) != GRIB_SUCCESS)
        return err;

    if (bits_per_value < 1 || bits_per_value > MAX_BITS_PER_VALUE) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid bits_per_value=%ld (should be between 1 and %ld)",
                         accessor_type().c_str(), bits_per_value, MAX_BITS_PER_VALUE);
        return GRIB_INVALID_BPV;
    }

    if (*len < static_cast<size_t>(number_of_values)) {
        *len = number_of_values;
        return GRIB_ARRAY_TOO_SMALL;
    }

    // The section length comes from the message: it cannot be less than the section header (5 octets)
    if (seclen < 5) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid section length %ld (should be at least 5)",
                         accessor_type().c_str(), seclen);
        return GRIB_DECODING_ERROR;
    }

    level_values = (long*)grib_context_malloc_clear(context_, sizeof(long) * number_of_level_values);
    level_values_size = number_of_level_values;
    if ((err = grib_get_long_array_internal(gh, level_values_, level_values, &level_values_size)) != GRIB_SUCCESS)
        return err;
    *len = number_of_values;
    i = 0;
    number_of_compressed_values = ((seclen - 5) * 8) / bits_per_value;
    if (number_of_compressed_values == 0 || max_level_value == 0) {
        for (i = 0; i < number_of_values; i++) {
            val[i] = missingValue;
        }
        return GRIB_SUCCESS;
    }
    range = (1 << bits_per_value) - 1 - max_level_value;
    if ((max_level_value <= 0) || (number_of_level_values <= 0) || (max_level_value > number_of_level_values) || (range <= 0)) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: parameters are invalid: max_level_value=%ld(>0, <=number_of_level_values), "
                         "number_of_level_values=%ld(>0, >=max_level_value), range=%ld(>0)",
                         accessor_type().c_str(), max_level_value, number_of_level_values, range);
        return GRIB_DECODING_ERROR;
    }
    if (decimal_scale_factor > 127) {
        decimal_scale_factor = -(decimal_scale_factor - 128);
    }
    level_scale_factor = codes_power<double>(-decimal_scale_factor, 10.0);
    levels = (double*)grib_context_malloc_clear(context_, sizeof(double) * (number_of_level_values + 1));
    levels[0] = missingValue;
    for (i = 0; i < number_of_level_values; i++) {
        levels[i + 1] = level_values[i] * level_scale_factor;
    }
    compressed_values = (long*)grib_context_malloc_clear(context_, sizeof(long) * number_of_compressed_values);
    buf = get_enclosing_handle()->buffer->data;
    offsetBeforeData = byte_offset();
    buf += offsetBeforeData;
    pos = 0;
    grib_decode_long_array(buf, &pos, bits_per_value, number_of_compressed_values, compressed_values);
    j = 0;
    i = 0;
    while (i < number_of_compressed_values) {
        if (compressed_values[i] > max_level_value) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: numberOfValues mismatch: i=%ld, "
                             "compressed_values[i]=%ld, max_level_value=%ld",
                             accessor_type().c_str(), i, compressed_values[i], max_level_value);
            err = GRIB_DECODING_ERROR;
            break;
        }
        v = compressed_values[i++];
        n = 1;
        factor = 1;
        // A run cannot be longer than what is left of the output array: stop once it is.
        // For the same reason factor need not grow beyond number_of_values, so n and factor cannot overflow
        while (i < number_of_compressed_values && compressed_values[i] > max_level_value && n <= number_of_values - j) {
            n += factor * (compressed_values[i] - max_level_value - 1);
            factor = std::min(factor * range, number_of_values + 1);
            i++;
        }
        if (n > number_of_values - j) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s: numberOfValues mismatch: j=%ld, n=%ld, number_of_values=%ld",
                             accessor_type().c_str(), j, n, number_of_values);
            err = GRIB_DECODING_ERROR;
            break;
        }
        for (k = 0; k < n; k++) {
            val[j++] = levels[v];
        }
    }
    grib_context_free(context_, level_values);
    grib_context_free(context_, levels);
    grib_context_free(context_, compressed_values);
    if (j != number_of_values) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: numberOfValues mismatch: j=%ld, number_of_values=%ld",
                         accessor_type().c_str(), j, number_of_values);
        return GRIB_DECODING_ERROR;
    }
    return err;
}

int DataRunLengthPacking::pack_double(const double* val, size_t* len)
{
    grib_handle* gh = get_enclosing_handle();
    int err = GRIB_SUCCESS;
    long number_of_values, bits_per_value, max_level_value, number_of_level_values, decimal_scale_factor;
    long* level_values = NULL;
    size_t level_values_size = 0;
    long i = 0, range = 0, pos = 0, n = 0, j = 0, k = 0, l = 0, missingValueLong = 0;
    double level_scale_factor = 0;
    unsigned char* buf = NULL;
    double missingValue = 9999.0;
    size_t n_vals = *len;

    if ((err = grib_get_long_internal(gh, number_of_values_, &number_of_values)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, max_level_value_, &max_level_value)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, number_of_level_values_, &number_of_level_values)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_double(gh, "missingValue", &missingValue)) != GRIB_SUCCESS)
        return err;

    if (n_vals != number_of_values) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Parameters are invalid: n_vals=%ld(==number_of_values), number_of_values=%ld(==n_vals)",
                         accessor_type().c_str(), n_vals, number_of_values);
        return GRIB_ENCODING_ERROR;
    }

    if (bits_per_value == 0) {
        // TODO(maee): What are we meant to do with constant fields?
        return GRIB_SUCCESS;
    }
    if (bits_per_value < 1 || bits_per_value > MAX_BITS_PER_VALUE) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid bits_per_value=%ld (should be between 1 and %ld)",
                         accessor_type().c_str(), bits_per_value, MAX_BITS_PER_VALUE);
        return GRIB_INVALID_BPV;
    }

    level_values = (long*)grib_context_malloc_clear(context_, sizeof(long) * number_of_level_values);
    level_values_size = number_of_level_values;
    if ((err = grib_get_long_array_internal(gh, level_values_, level_values, &level_values_size)) != GRIB_SUCCESS)
        return err;
    if (decimal_scale_factor > 127) {
        decimal_scale_factor = -(decimal_scale_factor - 128);
    }
    level_scale_factor = grib_power(-decimal_scale_factor, 10.0);
    missingValueLong = (long)(round(missingValue / level_scale_factor));
    for (i = 0; i < number_of_level_values; i++) {
        if (missingValueLong == level_values[i]) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s: Parameters are invalid: level_values[%ld]=%ld, missingValueLong=%ld",
                             accessor_type().c_str(), i, level_values[i], missingValueLong);
            return GRIB_ENCODING_ERROR;
        }
    }
    range = (1 << bits_per_value) - 1 - max_level_value;
    // A run length is written as digits in base 'range', so the base must be at least 2
    if ((max_level_value <= 0) || (number_of_level_values <= 0) || (max_level_value > number_of_level_values) || (range <= 1)) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Parameters are invalid: max_level_value=%ld(>0, <=number_of_level_values), "
                         "number_of_level_values=%ld(>0, >=max_level_value), range=%ld(>1)",
                         accessor_type().c_str(), max_level_value, number_of_level_values, range);
        return GRIB_ENCODING_ERROR;
    }
    // At most one code of bits_per_value bits is written per value
    buf = (unsigned char*)grib_context_malloc(context_, number_of_values * ((bits_per_value + 7) / 8));
    for (i = 0; i < number_of_values; i++) {
        k = (long)(round(val[i] / level_scale_factor));
        err = GRIB_ENCODING_ERROR;
        if (missingValueLong == k) {
            k = 0;
            err = GRIB_SUCCESS;
        }
        else {
            for (j = 0; j < max_level_value; j++) {
                if (level_values[j] == k) {
                    k = j + 1;
                    err = GRIB_SUCCESS;
                    break;
                }
            }
        }
        if (err != GRIB_SUCCESS) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Values and/or parameters are invalid: val[%ld]=%lf, level_value=%ld, max_level_value=%ld",
                             accessor_type().c_str(), i, val[i], k, max_level_value);
            return GRIB_ENCODING_ERROR;
        }
        if (i == 0) {
            grib_encode_unsigned_longb(buf, k, &pos, bits_per_value);
        }
        else if (i == number_of_values - 1) {
            if (k != l) {
                if (n == 0) {
                    grib_encode_unsigned_longb(buf, k, &pos, bits_per_value);
                }
                else {
                    while (n >= range) {
                        grib_encode_unsigned_longb(buf, (n % range) + max_level_value + 1, &pos, bits_per_value);
                        n = n / range;
                    }
                    grib_encode_unsigned_longb(buf, n + max_level_value + 1, &pos, bits_per_value);
                    grib_encode_unsigned_longb(buf, k, &pos, bits_per_value);
                }
            }
            else {
                n = n + 1;
                while (n >= range) {
                    grib_encode_unsigned_longb(buf, (n % range) + max_level_value + 1, &pos, bits_per_value);
                    n = n / range;
                }
                grib_encode_unsigned_longb(buf, n + max_level_value + 1, &pos, bits_per_value);
            }
        }
        else {
            if (k != l) {
                if (n == 0) {
                    grib_encode_unsigned_longb(buf, k, &pos, bits_per_value);
                }
                else {
                    while (n >= range) {
                        grib_encode_unsigned_longb(buf, (n % range) + max_level_value + 1, &pos, bits_per_value);
                        n = n / range;
                    }
                    grib_encode_unsigned_longb(buf, n + max_level_value + 1, &pos, bits_per_value);
                    grib_encode_unsigned_longb(buf, k, &pos, bits_per_value);
                    n = 0;
                }
            }
            else {
                n = n + 1;
            }
        }
        l = k;
    }
    grib_context_free(context_, level_values);
    grib_buffer_replace(this, buf, pos / 8, 1, 1);
    grib_context_buffer_free(context_, buf);
    return err;
}

}  // namespace eccodes::accessor
