/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "Lookup.h"

namespace eccodes::accessor
{

void Lookup::init(const long len, grib_arguments* arg)
{
    Long::init(len, arg);
    length_ = 0;
    llength_ = len;
    loffset_ = arg->get_long(get_enclosing_handle(), 0);
    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
    real_name_ = arg->get_expression(1);
}

void Lookup::post_init()
{
    if (real_name_) {
        grib_dependency_observe_expression(this, real_name_);
    }
}

void Lookup::dump(eccodes::Dumper* dumper)
{
    unsigned char bytes[1024] = { 0 };
    char msg[1024] = { 0 };
    char buf[2048] = { 0 };
    unsigned long v = 0;

    size_t llen = llength_;
    if (unpack_bytes(bytes, &llen) != GRIB_SUCCESS)
        llen = 0;
    bytes[llen] = 0;
    for (size_t i = 0; i < llen; i++) {
        msg[i] = isprint(bytes[i]) ? bytes[i] : '?';
        v <<= 8;
        v |= bytes[i];
    }

    msg[llen] = 0;

    snprintf(buf, sizeof(buf), "%s %lu %ld-%ld", msg, v, (long)offset_ + loffset_, (long)llength_);

    dumper->dump_long(this, buf);
}

int Lookup::unpack_string(char* v, size_t* len)
{
    unsigned char bytes[1024] = { 0 };

    size_t llen = llength_;
    if (llen >= sizeof(bytes))
        return GRIB_INTERNAL_ERROR;
    if (*len < llen + 1) {  // with the terminating NUL
        *len = llen + 1;
        return GRIB_BUFFER_TOO_SMALL;
    }
    int err = unpack_bytes(bytes, &llen);
    if (err)
        return err;
    bytes[llen] = 0;

    for (size_t i = 0; i < llen; i++) {
        v[i] = isprint(bytes[i]) ? bytes[i] : '?';
    }

    v[llen] = 0;
    if (llen == 1 && v[0] == '?') {
        /* Try unpack as long */
        size_t length = 10;
        long lval = 0;
        err = unpack_long(&lval, &length);
        if (!err) {
            char str[5];
            int conv = snprintf(str, sizeof(str), "%ld", lval);
            if (conv == 1) {
                v[0] = str[0];
            }
        }
    }

    return GRIB_SUCCESS;
}

int Lookup::unpack_long(long* val, size_t* len)
{
    grib_handle* h = get_enclosing_handle();

    long pos = (offset_ + loffset_) * 8;

    if (len[0] < 1) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Wrong size for %s it contains %d values ", name_, 1);
        len[0] = 0;
        return GRIB_ARRAY_TOO_SMALL;
    }

    /* This is used when reparsing or rebuilding */
    if (h->loader) {
        ECCODES_ASSERT(*len == 1);
        return h->loader->lookup_long(h->context, h->loader, name_, val);
    }

    int err = check_message_boundary(offset_ + loffset_);
    if (err)
        return err;

    val[0] = grib_decode_unsigned_long(h->buffer->data, &pos, llength_ * 8);
    len[0] = 1;

    /*printf("###########lookup unpack_long: %s %ld %ld\n",name_ , pos/8, val[0]);*/

    return GRIB_SUCCESS;
}

int Lookup::unpack_bytes(unsigned char* val, size_t* len)
{
    int err = check_message_boundary(byte_offset());
    if (err)
        return err;

    return Long::unpack_bytes(val, len);
}

int Lookup::pack_long(const long* /*val*/, size_t* /*len*/)
{
    return GRIB_NOT_IMPLEMENTED;
}

long Lookup::byte_count()
{
    return llength_;
}

long Lookup::byte_offset()
{
    return loffset_;
}

// A lookup has no length of its own (length_ is 0), so the bytes it refers to
// are not covered by the message boundary check done when it is created
int Lookup::check_message_boundary(long offset)
{
    const grib_handle* h = get_enclosing_handle();

    if (offset < 0 || (size_t)(offset + llength_) > h->buffer->ulength) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "Reading %s of %s at offset %ld-%ld over message boundary (%lu)",
                         name_, accessor_type().c_str(), offset, offset + llength_, h->buffer->ulength);
        return GRIB_INVALID_MESSAGE;
    }
    return GRIB_SUCCESS;
}

int Lookup::notify_change(grib_accessor* /*changed*/)
{
    /* Forward changes */
    return grib_dependency_notify_change(this);
}

}  // namespace eccodes::accessor
