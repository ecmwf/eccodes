/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "Group.h"

namespace eccodes::accessor
{

void Group::init(const long len, grib_arguments* arg)
{
    Gen::init(len, arg);
    const grib_buffer* buffer = get_enclosing_handle()->buffer;

    size_t i = 0;
    const unsigned char* v;
    const char* s = arg ? arg->get_string(get_enclosing_handle(), 0) : nullptr;

    if (s && strlen(s) > 1) {
        grib_context_log(context_, GRIB_LOG_WARNING,
                         "Using only first character as group end of %s not the string %s", name_, s);
    }

    endCharacter_ = s ? s[0] : 0;

    // The group cannot extend beyond the end of the message
    const size_t maxLength = (size_t)offset_ < buffer->ulength ? buffer->ulength - offset_ : 0;

    v = buffer->data + offset_;
    i = 0;
    if (s) {
        while (i < maxLength && *v != endCharacter_) {
            v++;
            i++;
        }
    }
    else {
        while (i < maxLength && *v > 32 && *v != 61 && *v < 127) {
            v++;
            i++;
        }
    }
    length_ = i;

    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
}

int Group::value_count(long* count)
{
    *count = 1;
    return 0;
}

size_t Group::string_length()
{
    return length_;
}

void Group::dump(eccodes::Dumper* dumper)
{
    dumper->dump_string(this, NULL);
}

long Group::get_native_type()
{
    return GRIB_TYPE_STRING;
}

int Group::unpack_string(char* val, size_t* len)
{
    long i = 0;
    size_t l = length_ + 1;
    grib_handle* h = get_enclosing_handle();

    if (*len < l) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Buffer too small for %s. It is %zu bytes long (len=%zu)",
                         accessor_type().c_str(), name_, l, *len);
        *len = l;
        return GRIB_ARRAY_TOO_SMALL;
    }

    /* Replace unprintable characters with space in the returned string only:
     * the message buffer may belong to the user and must not be modified */
    for (i = 0; i < length_; i++) {
        const unsigned char c = h->buffer->data[offset_ + i];
        val[i] = (c > 126) ? 32 : c;
    }
    val[i] = 0;
    *len = i;
    return GRIB_SUCCESS;
}

int Group::unpack_long(long* v, size_t* len)
{
    if (*len < 1) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Wrong size for %s, it contains %d values", name_, 1);
        *len = 0;
        return GRIB_ARRAY_TOO_SMALL;
    }
    char val[GRIB_STRING_LENGTH] = { 0 };
    size_t l = sizeof(val);
    size_t i = 0;
    char* last = NULL;
    int err = unpack_string(val, &l);
    if (err)
        return err;

    i = 0;
    while (i < l - 1 && val[i] == ' ')
        i++;

    if (val[i] == 0) {
        *v = 0;
        *len = 1;
        return 0;
    }
    if (val[i + 1] == ' ' && i < l - 2)
        val[i + 1] = 0;

    *v = strtol(val, &last, 10);
    *len = 1;

    grib_context_log(context_, GRIB_LOG_DEBUG, "Casting string %s to long", name_);
    return GRIB_SUCCESS;
}

int Group::unpack_double(double* v, size_t* len)
{
    if (*len < 1) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Wrong size for %s, it contains %d values", name_, 1);
        *len = 0;
        return GRIB_ARRAY_TOO_SMALL;
    }
    char val[GRIB_STRING_LENGTH];
    size_t l = sizeof(val);
    char* last = NULL;
    unpack_string(val, &l);
    *v = strtod(val, &last);
    *len = 1;

    if (*last == 0) {
        grib_context_log(context_, GRIB_LOG_DEBUG, "Casting string %s to long", name_);
        return GRIB_SUCCESS;
    }

    return GRIB_NOT_IMPLEMENTED;
}

int Group::compare(grib_accessor* /*b*/)
{
    grib_context_log(context_, GRIB_LOG_ERROR, "%s:%s not implemented", __func__, name_);
    return GRIB_NOT_IMPLEMENTED;

    // int retval = 0;
    // char* aval = 0;
    // char* bval = 0;
    // int err    = 0;
    // size_t alen = 0;
    // size_t blen = 0;
    // long count  = 0;
    // err = value_count(&count);    // if (err) return err;
    // alen = count;
    // err = b->value_count(&count);    // if (err) return err;
    // blen = count;
    // if (alen != blen) return GRIB_COUNT_MISMATCH;
    // aval = (char*)grib_context_malloc(context , alen * sizeof(char));
    // bval = (char*)grib_context_malloc(b->context, blen * sizeof(char));
    // unpack_string(aval, &alen);    // b->unpack_string(bval, &blen);    // retval = GRIB_SUCCESS;
    // if (strcmp(aval, bval)) retval = GRIB_STRING_VALUE_MISMATCH;
    // grib_context_free(context , aval);
    // grib_context_free(b->context, bval);
    // return retval;
}

long Group::next_offset()
{
    return offset_ + length_;
}

}  // namespace eccodes::accessor
