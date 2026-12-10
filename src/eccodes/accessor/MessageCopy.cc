/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "MessageCopy.h"

namespace eccodes::accessor
{

void MessageCopy::init(const long length, grib_arguments* args)
{
    Gen::init(length, args);
    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
    length_ = 0;
}

void MessageCopy::dump(eccodes::Dumper* dumper)
{
    dumper->dump_string(this, NULL);
}

long MessageCopy::get_native_type()
{
    return GRIB_TYPE_STRING;
}

int MessageCopy::unpack_string(char* val, size_t* len)
{
    size_t slen = get_enclosing_handle()->buffer->ulength;
    size_t i;
    const unsigned char* v = 0;

    /* The copy is null-terminated so needs one more byte than the message */
    if (*len < slen + 1) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Buffer too small for %s. It is %zu bytes long (len=%zu)",
                         accessor_type().c_str(), name_, slen + 1, *len);
        *len = slen + 1;
        return GRIB_BUFFER_TOO_SMALL;
    }
    v = get_enclosing_handle()->buffer->data;
    /* Replace unprintable characters with space in the returned string only:
     * the message buffer may belong to the user and must not be modified */
    for (i = 0; i < slen; i++)
        val[i] = (v[i] > 126) ? 32 : v[i];
    val[i] = 0;

    *len = slen;

    return GRIB_SUCCESS;
}

size_t MessageCopy::string_length()
{
    return get_enclosing_handle()->buffer->ulength;
}

long MessageCopy::byte_count()
{
    return length_;
}

}  // namespace eccodes::accessor
