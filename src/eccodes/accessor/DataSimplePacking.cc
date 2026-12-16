/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataSimplePacking.h"

#include <cmath>
#include "grib_optimize_decimal_factor.h"
#include "grib_bits_any_endian_simple.h"
#include <float.h>
#include <cstring>
#include <numeric>
#include <limits>
#include <type_traits>

#include "ecpack/simple.h"

namespace eccodes::accessor
{

bool DataSimplePacking::use_new_simple_packing()
{
    static const bool useNew = [] {
        const char* env = getenv("ECCODES_USE_ECPACK_SIMPLE");
        return env != nullptr && env[0] != '\0' && strcmp(env, "0") != 0;
    }();
    return useNew;
}

void DataSimplePacking::init(const long v, grib_arguments* args)
{
    Values::init(v, args);
    units_factor_ = args->get_name(carg_++);
    units_bias_ = args->get_name(carg_++);
    changing_precision_ = args->get_name(carg_++);
    number_of_values_ = args->get_name(carg_++);
    bits_per_value_ = args->get_name(carg_++);
    reference_value_ = args->get_name(carg_++);
    binary_scale_factor_ = args->get_name(carg_++);
    decimal_scale_factor_ = args->get_name(carg_++);
    optimize_scaling_factor_ = args->get_name(carg_++);
    flags_ |= GRIB_ACCESSOR_FLAG_DATA;
    dirty_ = 1;
}

static const unsigned long nbits[32] = {
    0x1, 0x2, 0x4, 0x8, 0x10, 0x20,
    0x40, 0x80, 0x100, 0x200, 0x400, 0x800,
    0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000,
    0x40000, 0x80000, 0x100000, 0x200000, 0x400000, 0x800000,
    0x1000000, 0x2000000, 0x4000000, 0x8000000, 0x10000000, 0x20000000,
    0x40000000, 0x80000000
};

static int number_of_bits(unsigned long x, long* result)
{
    const int count = sizeof(nbits) / sizeof(nbits[0]);
    const unsigned long* n = nbits;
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

int DataSimplePacking::value_count(long* number_of_values)
{
    *number_of_values = 0;

    grib_handle* gh = get_enclosing_handle();
    int err = grib_get_long_internal(gh, number_of_values_, number_of_values);
    if (err == GRIB_SUCCESS && *number_of_values < 0) {
        /* The count can be derived from the size of the data section: tell the user about it */
        long offsetBeforeData = 0, offsetAfterData = 0;
        if (grib_get_long(gh, "offsetBeforeData", &offsetBeforeData) == GRIB_SUCCESS &&
            grib_get_long(gh, "offsetAfterData", &offsetAfterData) == GRIB_SUCCESS) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Invalid number of values: %s=%ld. The data section is %ld bytes long "
                             "(offsetBeforeData=%ld, offsetAfterData=%ld), which is too short for this packing. "
                             "The message may be corrupt or truncated",
                             accessor_type().c_str(), number_of_values_, *number_of_values,
                             offsetAfterData - offsetBeforeData, offsetBeforeData, offsetAfterData);
        }
        else {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid number of values: %s=%ld",
                             accessor_type().c_str(), number_of_values_, *number_of_values);
        }
        *number_of_values = 0;
        err = GRIB_DECODING_ERROR;
    }
    return err;
}

// Check that 'nbits' bits starting at bit 'first_bit' of the message are inside the data of this accessor:
// before offsetAfterData if it is known (ECC-941) and in any case before the end of the message.
// The values are not read from the message otherwise
int DataSimplePacking::check_data_bits(size_t first_bit, size_t nbits)
{
    grib_handle* gh = get_enclosing_handle();
    const long offsetBeforeData = byte_offset();
    const size_t end = (first_bit + nbits + 7) / 8; /* in bytes, rounded up */
    size_t limit = gh->buffer->ulength;
    long offsetAfterData = 0;

    /* Must turn off the section check when the environment variable ECCODES_GRIB_IEEE_PACKING is on */
    if (!context_->ieee_packing && grib_get_long(gh, "offsetAfterData", &offsetAfterData) == GRIB_SUCCESS &&
        offsetAfterData > offsetBeforeData && (size_t)offsetAfterData < limit) {
        limit = offsetAfterData;
    }
    if (offsetBeforeData < 0 || end > limit) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Data section size mismatch: offset before data=%ld, data end=%zu, "
                         "%zu bits needed from bit %zu",
                         accessor_type().c_str(), offsetBeforeData, limit, nbits, first_bit);
        return GRIB_DECODING_ERROR;
    }
    return GRIB_SUCCESS;
}

// A data section without any data although bitsPerValue > 0 (e.g., the GRIB2 sample).
// Such a field is decoded as a constant field
bool DataSimplePacking::data_section_is_empty()
{
    long offsetAfterData = 0;
    return !context_->ieee_packing &&
           grib_get_long(get_enclosing_handle(), "offsetAfterData", &offsetAfterData) == GRIB_SUCCESS &&
           offsetAfterData == byte_offset();
}

int DataSimplePacking::unpack_double_element(size_t idx, double* val)
{
    long n_vals = 0;
    int err = 0;
    grib_handle* gh = get_enclosing_handle();

    double reference_value;
    long binary_scale_factor;
    long bits_per_value;
    long decimal_scale_factor;
    unsigned char* buf = gh->buffer->data;
    double s = 0;
    double d = 0;
    long pos = 0;

    err = value_count(&n_vals);
    if (err)
        return err;

    if (n_vals < 0 || idx >= static_cast<size_t>(n_vals)) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s: Invalid index %zu (should be between 0 and %ld)",
                         accessor_type().c_str(), __func__, idx, n_vals - 1);
        return GRIB_INVALID_ARGUMENT;
    }

    if ((err = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return err;

    /*
     * check we don't decode bpv > max(ulong) as it is
     * not currently supported by the algorithm
     */
    if (bits_per_value > (sizeof(long) * 8)) {
        return GRIB_INVALID_BPV;
    }

    dirty_ = 0;

    if ((err = grib_get_double_internal(gh, reference_value_, &reference_value)) != GRIB_SUCCESS)
        return err;
    if (!std::isfinite(reference_value)) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: referenceValue=%g is not finite (corrupt message)",
                         accessor_type().c_str(), __func__, reference_value);
        return GRIB_DECODING_ERROR;
    }

    if ((err = grib_get_long_internal(gh, binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return err;

    if ((err = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return err;

    /* Special case */
    if (bits_per_value == 0) {
        *val = reference_value;
        return GRIB_SUCCESS;
    }

    s = codes_power<double>(binary_scale_factor, 2);
    d = codes_power<double>(-decimal_scale_factor, 10);

    grib_context_log(context_, GRIB_LOG_DEBUG,
                     "%s: %s: creating %s, %ld values (idx=%zu)",
                     accessor_type().c_str(), __func__, name_, n_vals, idx);

    const long offsetBeforeData = byte_offset();
    buf += offsetBeforeData;
    /*ECCODES_ASSERT(((bits_per_value*n_vals)/8) < (1<<29));*/ /* See GRIB-787 */

    /* ECC-941, as in unpack(): an empty data section is a constant field, and the coded values
       must fit in the data section (the coded value was read beyond the message) */
    if (!context_->ieee_packing) {
        long offsetAfterData = 0;
        err = grib_get_long(gh, "offsetAfterData", &offsetAfterData);
        if (!err && offsetAfterData == offsetBeforeData) {
            *val = reference_value;
            return GRIB_SUCCESS;
        }
        if (!err && offsetAfterData > offsetBeforeData) {
            const long valuesSize = (bits_per_value * n_vals + 7) / 8; /* in bytes */
            if (offsetBeforeData + valuesSize > offsetAfterData) {
                grib_context_log(context_, GRIB_LOG_ERROR,
                                 "%s: Data section size mismatch: "
                                 "offset before data=%ld, offset after data=%ld (num values=%ld, bits per value=%ld)",
                                 accessor_type().c_str(), offsetBeforeData, offsetAfterData, n_vals, bits_per_value);
                return GRIB_DECODING_ERROR;
            }
        }
        err = 0;
    }
    /* The coded value must be inside the data section and the message */
    if ((err = check_data_bits((size_t)offsetBeforeData * 8 + idx * bits_per_value, bits_per_value)) != GRIB_SUCCESS)
        return err;

    if (use_new_simple_packing() && bits_per_value >= 1 && bits_per_value <= 64) {
        /* Like unpack(): decode with the new simple packing, from the last value before idx whose
           bits start at a byte boundary (every 8 / gcd(bits_per_value, 8) values) up to idx */
        const size_t period = 8 / std::gcd(static_cast<size_t>(bits_per_value), size_t{ 8 });
        const size_t first = idx - idx % period;
        const size_t count = idx - first + 1;
        const unsigned char* start = buf + first * bits_per_value / 8;
        try {
            ecpack::simple::Scaling scaling;
            scaling.bitsPerValue = static_cast<int>(bits_per_value);
            scaling.binaryScaleFactor = static_cast<int>(binary_scale_factor);
            scaling.decimalScaleFactor = static_cast<int>(decimal_scale_factor);
            scaling.referenceValue = reference_value;
            double decoded[8];
            const size_t available = (gh->buffer->data + gh->buffer->ulength) - start;
            ecpack::simple::unpack(start, available, scaling, decoded, count);
            *val = decoded[count - 1];
        }
        catch (const std::exception& e) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: SP decode error: %s",
                             accessor_type().c_str(), __func__, e.what());
            return GRIB_DECODING_ERROR;
        }
        return GRIB_SUCCESS;
    }

    if (bits_per_value % 8) {
        grib_context_log(context_, GRIB_LOG_DEBUG,
                         "%s: calling outline function : bpv %ld, rv: %g, bsf: %ld, dsf: %ld ",
                         accessor_type().c_str(), bits_per_value, reference_value, binary_scale_factor, decimal_scale_factor);
        pos = idx * bits_per_value;
        *val = (double)(((grib_decode_unsigned_long(buf, &pos, bits_per_value) * s) + reference_value) * d);
        /* val[i] = grib_decode_unsigned_long(buf, &pos, bits_per_value); */
        /* fprintf(stdout,"unpck uuu-o: %d vals %d bitspv buf %d by long \n", n_vals, bits_per_value, pos/8);*/
    }
    else {
        int bc = 0;
        size_t octet = 0;
        long lvalue = 0;
        int l = bits_per_value / 8;

        pos = idx * l;
        buf += pos;
        lvalue |= buf[octet++];

        for (bc = 1; bc < l; bc++) {
            lvalue <<= 8;
            lvalue |= buf[octet++];
        }
        *val = (double)(((lvalue * s) + reference_value) * d);
    }

    return err;
}

int DataSimplePacking::unpack_double_element_set(const size_t* index_array, size_t len, double* val_array)
{
    int err = 0;
    size_t i = 0;
    for (i = 0; i < len; ++i) {
        if ((err = unpack_double_element(index_array[i], val_array + i)) != GRIB_SUCCESS)
            return err;
    }
    return GRIB_SUCCESS;
}

// The function below is for the derived classes whose values are not a plain array of
// bits_per_value wide integers starting at the offset of the accessor (e.g. data_sh_packed).
// Such classes cannot inherit unpack_float and unpack_double_element(_set) from this class:
// they have to decode all their values with their own unpack_double
int DataSimplePacking::unpack_double_element_set_from_array(const size_t* index_array, size_t len, double* val_array)
{
    long count = 0;
    size_t size = 0, i = 0;
    double* values = NULL;

    int err = value_count(&count);
    if (err)
        return err;
    if (count < 0)
        return GRIB_DECODING_ERROR;
    size = count;

    for (i = 0; i < len; i++) {
        if (index_array[i] >= size) return GRIB_INVALID_ARGUMENT;
    }
    if (len == 0)
        return GRIB_SUCCESS;
    if (size > std::numeric_limits<size_t>::max() / sizeof(double))
        return GRIB_OUT_OF_MEMORY;

    values = (double*)grib_context_malloc(context_, size * sizeof(double));
    if (!values)
        return GRIB_OUT_OF_MEMORY;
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

template <typename T>
int DataSimplePacking::unpack(T* val, size_t* len)
{
    static_assert(std::is_floating_point<T>::value, "Requires floating point numbers");

    grib_handle* gh = get_enclosing_handle();
    unsigned char* buf = gh->buffer->data;

    size_t i = 0;
    int err = 0;
    size_t n_vals = 0;
    long pos = 0;
    long count = 0;

    double reference_value;
    long binary_scale_factor;
    long bits_per_value;
    long decimal_scale_factor;
    long offsetBeforeData;
    double s = 0;
    double d = 0;
    double units_factor = 1.0;
    double units_bias = 0.0;

    err = value_count(&count);
    if (err)
        return err;
    n_vals = count;

    if (*len < n_vals) {
        *len = (long)n_vals;
        return GRIB_ARRAY_TOO_SMALL;
    }

    if ((err = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return err;

    /*
     * check we don't decode bpv > max(ulong) as it is
     * not currently supported by the algorithm
     */
    if (bits_per_value > (sizeof(long) * 8)) {
        return GRIB_INVALID_BPV;
    }

    if (units_factor_ &&
        (grib_get_double_internal(gh, units_factor_, &units_factor) == GRIB_SUCCESS)) {
        grib_set_double_internal(gh, units_factor_, 1.0);
    }

    if (units_bias_ &&
        (grib_get_double_internal(gh, units_bias_, &units_bias) == GRIB_SUCCESS)) {
        grib_set_double_internal(gh, units_bias_, 0.0);
    }

    if (n_vals == 0) {
        *len = 0;
        return GRIB_SUCCESS;
    }

    dirty_ = 0;

    if ((err = grib_get_double_internal(gh, reference_value_, &reference_value)) != GRIB_SUCCESS)
        return err;
    if (!std::isfinite(reference_value)) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: referenceValue=%g is not finite (corrupt message)",
                         accessor_type().c_str(), __func__, reference_value);
        return GRIB_DECODING_ERROR;
    }

    if ((err = grib_get_long_internal(gh, binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return err;

    if ((err = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return err;

    /* Special case */

    if (bits_per_value == 0) {
        for (i = 0; i < n_vals; i++)
            val[i] = reference_value;
        *len = n_vals;
        return GRIB_SUCCESS;
    }

    s = codes_power<T>(binary_scale_factor, 2);
    d = codes_power<T>(-decimal_scale_factor, 10);

    grib_context_log(context_, GRIB_LOG_DEBUG,
                     "%s %s: Creating %s, %zu values", accessor_type().c_str(), __func__, name_, n_vals);

    offsetBeforeData = byte_offset();
    buf += offsetBeforeData;

    /*ECCODES_ASSERT(((bits_per_value*n_vals)/8) < (1<<29));*/ /* See GRIB-787 */

    if (data_section_is_empty()) {
        for (size_t j = 0; j < n_vals; j++)
            val[j] = reference_value;
        *len = n_vals;
        return GRIB_SUCCESS;
    }
    /* ECC-941 */
    if ((err = check_data_bits((size_t)offsetBeforeData * 8, n_vals * bits_per_value)) != GRIB_SUCCESS)
        return err;

    grib_context_log(context_, GRIB_LOG_DEBUG,
                     "%s %s: calling outline function: bpv: %ld, rv: %g, bsf: %ld, dsf: %ld",
                     accessor_type().c_str(), __func__, bits_per_value, reference_value, binary_scale_factor, decimal_scale_factor);

    if (use_new_simple_packing() && bits_per_value >= 1 && bits_per_value <= 64) {
        grib_context_log(context_, GRIB_LOG_DEBUG,
                         "%s %s: using new Simple Packing (SP) for decode, %zu values", accessor_type().c_str(), __func__, n_vals);
        try {
            ecpack::simple::Scaling scaling;
            scaling.bitsPerValue = static_cast<int>(bits_per_value);
            scaling.binaryScaleFactor = static_cast<int>(binary_scale_factor);
            scaling.decimalScaleFactor = static_cast<int>(decimal_scale_factor);
            scaling.referenceValue = reference_value;  // in double, like the legacy code

            // Decode straight into the caller's array: no intermediate copy
            // of either the coded bytes or the decoded field.
            const size_t available = (gh->buffer->data + gh->buffer->ulength) - buf;  // bytes from buf to the end of the message
            ecpack::simple::unpack(buf, available, scaling, val, n_vals);
        }
        catch (const std::exception& e) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: SP decode error: %s",
                             accessor_type().c_str(), __func__, e.what());
            return GRIB_DECODING_ERROR;
        }
    }
    else {
        grib_decode_array<T>(buf, &pos, bits_per_value, reference_value, s, d, n_vals, val);
    }

    *len = (long)n_vals;

    if (units_factor != 1.0) {
        if (units_bias != 0.0) {
            for (i = 0; i < n_vals; i++) {
                val[i] = val[i] * units_factor + units_bias;
            }
        }
        else {
            for (i = 0; i < n_vals; i++) {
                val[i] *= units_factor;
            }
        }
    }
    else if (units_bias != 0.0) {
        for (i = 0; i < n_vals; i++) {
            val[i] += units_bias;
        }
    }
    return err;
}

int DataSimplePacking::unpack_double(double* val, size_t* len)
{
    return unpack<double>(val, len);
}

int DataSimplePacking::unpack_float(float* val, size_t* len)
{
    return unpack<float>(val, len);
}

// For the derived classes whose data is not a plain array of bits_per_value wide integers
// at the offset of the accessor: they cannot use the unpack_float above and have to
// decode with their own unpack_double and convert the result
int DataSimplePacking::unpack_float_from_double(float* val, size_t* len)
{
    long count = 0;
    int err = value_count(&count);
    if (err)
        return err;
    size_t size = count;

    if (*len < size) {
        *len = size;
        return GRIB_ARRAY_TOO_SMALL;
    }
    if (size == 0) {
        *len = 0;
        return GRIB_SUCCESS;
    }

    double* val8 = (double*)grib_context_malloc_clear(context_, size * sizeof(double));
    if (!val8) return GRIB_OUT_OF_MEMORY;

    err = unpack_double(val8, &size);
    if (err) {
        grib_context_free(context_, val8);
        return err;
    }

    for (size_t i = 0; i < size; i++)
        val[i] = val8[i];
    *len = size;
    grib_context_free(context_, val8);

    return GRIB_SUCCESS;
}

int DataSimplePacking::_unpack_double(double* val, size_t* len, unsigned char* buf, long pos, size_t n_vals)
{
    accessor::DataSimplePacking* self = (accessor::DataSimplePacking*)this;
    grib_handle* gh = get_enclosing_handle();

    size_t i = 0;
    int err = 0;

    double reference_value;
    long binary_scale_factor;
    long bits_per_value;
    long decimal_scale_factor;
    long offsetBeforeData;
    double s = 0;
    double d = 0;
    double units_factor = 1.0;
    double units_bias = 0.0;

    if (*len < n_vals) {
        *len = (long)n_vals;
        return GRIB_ARRAY_TOO_SMALL;
    }

    if ((err = grib_get_long_internal(gh, self->bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return err;

    /*
     * check we don't decode bpv > max(ulong) as it is
     * not currently supported by the algorithm
     */
    if (bits_per_value > (sizeof(long) * 8)) {
        return GRIB_INVALID_BPV;
    }

    if (self->units_factor_ &&
        (grib_get_double_internal(gh, self->units_factor_, &units_factor) == GRIB_SUCCESS)) {
        grib_set_double_internal(gh, self->units_factor_, 1.0);
    }

    if (self->units_bias_ &&
        (grib_get_double_internal(gh, self->units_bias_, &units_bias) == GRIB_SUCCESS)) {
        grib_set_double_internal(gh, self->units_bias_, 0.0);
    }

    if (n_vals == 0) {
        *len = 0;
        return GRIB_SUCCESS;
    }

    dirty_ = 0;

    if ((err = grib_get_double_internal(gh, self->reference_value_, &reference_value)) != GRIB_SUCCESS)
        return err;
    if (!std::isfinite(reference_value)) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: referenceValue=%g is not finite (corrupt message)",
                         accessor_type().c_str(), __func__, reference_value);
        return GRIB_DECODING_ERROR;
    }

    if ((err = grib_get_long_internal(gh, self->binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return err;

    if ((err = grib_get_long_internal(gh, self->decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return err;

    /* Special case */

    if (bits_per_value == 0) {
        for (i = 0; i < n_vals; i++)
            val[i] = reference_value;
        *len = n_vals;
        return GRIB_SUCCESS;
    }

    s = codes_power<double>(binary_scale_factor, 2);
    d = codes_power<double>(-decimal_scale_factor, 10);

    grib_context_log(context_, GRIB_LOG_DEBUG,
                     "%s %s: Creating %s, %zu values", accessor_type().c_str(), __func__, name_, n_vals);

    offsetBeforeData = byte_offset();
    buf += offsetBeforeData;

    /*ECCODES_ASSERT(((bits_per_value*n_vals)/8) < (1<<29));*/ /* See GRIB-787 */

    if (data_section_is_empty()) {
        for (i = 0; i < n_vals; i++)
            val[i] = reference_value;
        *len = n_vals;
        return GRIB_SUCCESS;
    }
    /* ECC-941 */
    if ((err = check_data_bits((size_t)(buf - gh->buffer->data) * 8 + pos, n_vals * bits_per_value)) != GRIB_SUCCESS)
        return err;

    grib_context_log(context_, GRIB_LOG_DEBUG,
                     "unpack_double: calling outline function : bpv %d, rv : %g, sf : %d, dsf : %d ",
                     bits_per_value, reference_value, binary_scale_factor, decimal_scale_factor);

    if (use_new_simple_packing() && bits_per_value >= 1 && bits_per_value <= 64) {
        try {
            ecpack::simple::Scaling scaling;
            scaling.bitsPerValue = static_cast<int>(bits_per_value);
            scaling.binaryScaleFactor = static_cast<int>(binary_scale_factor);
            scaling.decimalScaleFactor = static_cast<int>(decimal_scale_factor);
            scaling.referenceValue = reference_value;

            // Decode straight into the caller's array: no intermediate copy
            // of either the coded bytes or the decoded field.
            const size_t available = (gh->buffer->data + gh->buffer->ulength) - buf;  // bytes from buf to the end of the message
            ecpack::simple::unpack(buf, available, scaling, val, n_vals);
        }
        catch (const std::exception& e) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: SP decode error: %s",
                             accessor_type().c_str(), __func__, e.what());
            return GRIB_DECODING_ERROR;
        }
    }
    else {
        grib_decode_array<double>(buf, &pos, bits_per_value, reference_value, s, d, n_vals, val);
    }

    *len = (long)n_vals;

    if (units_factor != 1.0) {
        if (units_bias != 0.0)
            for (i = 0; i < n_vals; i++)
                val[i] = val[i] * units_factor + units_bias;
        else
            for (i = 0; i < n_vals; i++)
                val[i] *= units_factor;
    }
    else if (units_bias != 0.0)
        for (i = 0; i < n_vals; i++)
            val[i] += units_bias;

    return err;
}

int DataSimplePacking::unpack_double_subarray(double* val, size_t start, size_t len)
{
    unsigned char* buf = get_enclosing_handle()->buffer->data;
    size_t nvals = len;
    size_t* plen = &len;
    long bits_per_value = 0;
    long pos = 0;
    int err = GRIB_SUCCESS;

    if ((err = grib_get_long_internal(get_enclosing_handle(), bits_per_value_, &bits_per_value)) !=
        GRIB_SUCCESS)
        return err;

    buf += (start * bits_per_value) / 8;
    pos = start * bits_per_value % 8;
    return _unpack_double(val, plen, buf, pos, nvals);
}

int DataSimplePacking::pack_double(const double* val, size_t* len)
{
    grib_handle* gh = get_enclosing_handle();

    size_t i = 0;
    size_t n_vals = *len;
    int err = 0;
    double reference_value = 0;
    long binary_scale_factor = 0;
    long bits_per_value = 0;
    long decimal_scale_factor = 0;
    long decimal_scale_factor_get = 0;
    long optimize_scaling_factor = 0;
    double decimal = 1;
    double max = 0;
    double min = 0;
    double unscaled_max = 0;
    double unscaled_min = 0;
    double f = 0;
    double range = 0;
    double minrange = 0, maxrange = 0;
    long changing_precision = 0;
    const grib_context* c = context_;

    decimal_scale_factor = 0;

    if (*len == 0) {
        return GRIB_NO_VALUES;
    }

    if ((err = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return err;

    if (*len == 0)
        return GRIB_SUCCESS;

    if ((err = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor_get)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_get_long_internal(gh, optimize_scaling_factor_, &optimize_scaling_factor)) != GRIB_SUCCESS)
        return err;

    /* check we don't encode bpv > max(ulong)-1 as it is not currently supported by the algorithm */
    if (bits_per_value > (sizeof(long) * 8 - 1)) {
        return GRIB_INVALID_BPV;
    }

    dirty_ = 1;

    max = val[0];
    min = max;
    for (i = 1; i < n_vals; i++) {
        if (val[i] > max)
            max = val[i];
        else if (val[i] < min)
            min = val[i];
    }

    if ((err = grib_check_data_values_minmax(gh, min, max)) != GRIB_SUCCESS) {
        return err;
    }

    /* constant field only reference_value is set and bits_per_value=0 */
    if (max == min) {
        int large_constant_fields = 0;
        if (grib_get_nearest_smaller_value(gh, reference_value_, val[0], &reference_value) != GRIB_SUCCESS) {
            grib_context_log(context_, GRIB_LOG_ERROR, "Unable to find nearest_smaller_value of %g for %s", min, reference_value_);
            return GRIB_INTERNAL_ERROR;
        }
        if ((err = grib_set_double_internal(gh, reference_value_, reference_value)) != GRIB_SUCCESS)
            return err;

        {
            /* Make sure we can decode it again */
            double ref = 1e-100;
            grib_get_double_internal(gh, reference_value_, &ref);
            if (ref != reference_value) {
                grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: %s (ref=%.10e != reference_value=%.10e)",
                                 accessor_type().c_str(), __func__, reference_value_, ref, reference_value);
                return GRIB_INTERNAL_ERROR;
            }
        }

        large_constant_fields = grib_producing_large_constant_fields(gh, edition_);
        if (large_constant_fields) {
            if ((err = grib_set_long_internal(gh, binary_scale_factor_, 0)) != GRIB_SUCCESS)
                return err;

            if ((err = grib_set_long_internal(gh, decimal_scale_factor_, 0)) != GRIB_SUCCESS)
                return err;

            if (bits_per_value == 0) {
                if ((err = grib_set_long_internal(gh, bits_per_value_, 16)) != GRIB_SUCCESS)
                    return err;
            }

            return GRIB_SUCCESS;
        }
        else {
            // ECC-2012
            if ((err = grib_set_long_internal(gh, binary_scale_factor_, 0)) != GRIB_SUCCESS)
                return err;

            bits_per_value = 0;
            if ((err = grib_set_long_internal(gh, bits_per_value_, bits_per_value)) != GRIB_SUCCESS)
                return err;

            return GRIB_CONSTANT_FIELD;
        }
    }

    if ((err = grib_get_long_internal(gh, binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return err;

    if ((err = grib_get_long_internal(gh, changing_precision_, &changing_precision)) != GRIB_SUCCESS)
        return err;

    /* the packing parameters are not properly defined, this is a safe way of fixing the problem */
    if (changing_precision == 0 && bits_per_value == 0 && decimal_scale_factor_get == 0) {
        grib_context_log(context_, GRIB_LOG_WARNING,
                         "%s==0 and %s==0 (setting %s=24)",
                         bits_per_value_,
                         decimal_scale_factor_,
                         bits_per_value_);

        bits_per_value = 24;
        if ((err = grib_set_long_internal(gh, bits_per_value_, bits_per_value)) != GRIB_SUCCESS)
            return err;
    }

    if (bits_per_value == 0 || (binary_scale_factor == 0 && decimal_scale_factor_get != 0)) {
        /* decimal_scale_factor is given, binary_scale_factor=0 and bits_per_value is computed */
        binary_scale_factor = 0;
        decimal_scale_factor = decimal_scale_factor_get;
        decimal = codes_power<double>(decimal_scale_factor, 10);
        min *= decimal;
        max *= decimal;

        /* bits_per_value=(long)ceil(log((double)(imax-imin+1))/log(2.0)); */
        /* See GRIB-540 for why we use ceil */
        const double coded_range = ceil(fabs(max - min));
        /* number_of_bits counts at most 32 bits. A larger range must be refused: casting it to an
           unsigned long is undefined and gave 0, i.e. a message declaring a constant field */
        err = coded_range < static_cast<double>(0x100000000ULL) ? number_of_bits(static_cast<unsigned long>(coded_range), &bits_per_value)
                                                                : GRIB_ENCODING_ERROR;
        if (err) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s %s: Range of values too large. Try a smaller value for decimal precision (less than %ld)",
                             accessor_type().c_str(), __func__, decimal_scale_factor);
            return err;
        }

        if ((err = grib_set_long_internal(gh, bits_per_value_, bits_per_value)) != GRIB_SUCCESS)
            return err;
        if (grib_get_nearest_smaller_value(gh, reference_value_, min, &reference_value) != GRIB_SUCCESS) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "Unable to find nearest_smaller_value of %g for %s", min, reference_value_);
            return GRIB_INTERNAL_ERROR;
        }
        /* divisor=1; */
    }
    else {
        int last = 127; /* 'last' should be a parameter coming from a definitions file */
        if (c->gribex_mode_on && edition_ == 1)
            last = 99;
        /* bits_per_value is given and decimal_scale_factor and binary_scale_factor are calcualated */
        if (max == min) {
            binary_scale_factor = 0;
            /* divisor=1; */
            if (grib_get_nearest_smaller_value(gh, reference_value_, min, &reference_value) != GRIB_SUCCESS) {
                grib_context_log(context_, GRIB_LOG_ERROR,
                                 "Unable to find nearest_smaller_value of %g for %s", min, reference_value_);
                return GRIB_INTERNAL_ERROR;
            }
        }
        else if (optimize_scaling_factor) {
            int compat_gribex = c->gribex_mode_on && edition_ == 1;
            if ((err = grib_optimize_decimal_factor(this, reference_value_,
                                                    max, min, bits_per_value,
                                                    compat_gribex, 1,
                                                    &decimal_scale_factor, &binary_scale_factor, &reference_value)) != GRIB_SUCCESS)
                return err;
        }
        else {
            /* printf("max=%g reference_value=%g codes_power<double>(-last,2)=%g decimal_scale_factor=%ld bits_per_value=%ld\n",
               max,reference_value,codes_power<double>(-last,2),decimal_scale_factor,bits_per_value);*/
            range = (max - min);
            unscaled_min = min;
            unscaled_max = max;
            f = (codes_power<double>(bits_per_value, 2) - 1);
            minrange = codes_power<double>(-last, 2) * f;
            maxrange = codes_power<double>(last, 2) * f;

            while (range < minrange) {
                decimal_scale_factor += 1;
                decimal *= 10;
                min = unscaled_min * decimal;
                max = unscaled_max * decimal;
                range = (max - min);
            }
            while (range > maxrange) {
                decimal_scale_factor -= 1;
                decimal /= 10;
                min = unscaled_min * decimal;
                max = unscaled_max * decimal;
                range = (max - min);
            }

            if (grib_get_nearest_smaller_value(gh, reference_value_,
                                               min, &reference_value) != GRIB_SUCCESS) {
                grib_context_log(context_, GRIB_LOG_ERROR, "Unable to find nearest_smaller_value of %g for %s", min, reference_value_);
                return GRIB_INTERNAL_ERROR;
            }

            binary_scale_factor = grib_get_binary_scale_fact(max, reference_value, bits_per_value, &err);
            if (err) return err;
        }
    }

    if ((err = grib_set_double_internal(gh, reference_value_, reference_value)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_set_long_internal(gh, changing_precision_, 0)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_set_long_internal(gh, binary_scale_factor_, binary_scale_factor)) != GRIB_SUCCESS)
        return err;
    if ((err = grib_set_long_internal(gh, decimal_scale_factor_, decimal_scale_factor)) != GRIB_SUCCESS)
        return err;

    return GRIB_SUCCESS;
}

}  // namespace eccodes::accessor
