/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "ToString.h"

namespace eccodes::accessor
{

void ToString::init(const long len, grib_arguments* arg)
{
    Gen::init(len, arg);
    grib_handle* hand = get_enclosing_handle();

    key_ = arg->get_name(0);
    start_ = arg->get_long(hand, 1);
    str_length_ = arg->get_long(hand, 2);

    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
    Gen::length_ = 0;
}

int ToString::value_count(long* count)
{
    *count = 1;
    return 0;
}

size_t ToString::string_length()
{
    if (str_length_)
        return str_length_;

    size_t size = 0;
    grib_get_string_length(get_enclosing_handle(), key_, &size);
    return size;
}

void ToString::dump(eccodes::Dumper* dumper)
{
    dumper->dump_string(this, NULL);
}

long ToString::get_native_type()
{
    return GRIB_TYPE_STRING;
}

int ToString::unpack_string(char* val, size_t* len)
{
    int err = 0;
    char buff[512] = { 0 };
    size_t length = string_length();

    if (*len < length + 1) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Buffer too small for %s. It is %zu bytes long (len=%zu)",
                         accessor_type().c_str(), name_, length + 1, *len);
        *len = length + 1;
        return GRIB_BUFFER_TOO_SMALL;
    }

    size_t size = sizeof(buff);
    err = grib_get_string(get_enclosing_handle(), key_, buff, &size);
    if (err)
        return err;
    if (length > size) {
        /*err=GRIB_STRING_TOO_SMALL;*/
        length = size;
    }

    // The substring begins at start_, so only size - start_ characters can be copied
    const size_t start = (size_t)start_;
    if (start >= size)
        length = 0;
    else if (length > size - start)
        length = size - start;

    memcpy(val, buff + start, length);

    val[length] = 0;
    *len = length;
    return GRIB_SUCCESS;
}

int ToString::unpack_long(long* v, size_t* len)
{
    if (*len < 1) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Wrong size for %s, it contains %d values", name_, 1);
        *len = 0;
        return GRIB_ARRAY_TOO_SMALL;
    }
    char val[GRIB_STRING_LENGTH] = { 0 };
    size_t l = sizeof(val);
    char* last = NULL;
    int err = unpack_string(val, &l);

    if (err)
        return err;

    *v = strtol(val, &last, 10);
    *len = 1;
    if (*last) {
        err = GRIB_WRONG_CONVERSION;
    }

    return err;
}

int ToString::unpack_double(double* v, size_t* len)
{
    if (*len < 1) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Wrong size for %s, it contains %d values", name_, 1);
        *len = 0;
        return GRIB_ARRAY_TOO_SMALL;
    }
    size_t l = 1;
    long val = 0;
    int err = unpack_long(&val, &l);

    *v = (double)val;
    *len = 1;
    return err;
}

long ToString::next_offset()
{
    return offset_ + Gen::length_;
}

}  // namespace eccodes::accessor
