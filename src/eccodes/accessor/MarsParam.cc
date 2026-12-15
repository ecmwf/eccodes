/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "MarsParam.h"

namespace eccodes::accessor
{

void MarsParam::init(const long l, grib_arguments* c)
{
    Ascii::init(l, c);
    int n = 0;
    paramId_ = c->get_name(n++);
    table_ = c->get_name(n++);
    param_ = c->get_name(n++);
}

// For an implementation of pack_string, see
//   src/deprecated/grib_accessor_mars_param.cc

// For an alternative implementation of unpack_string, see
//   src/deprecated/grib_accessor_mars_param.cc
//
int MarsParam::unpack_string(char* val, size_t* len)
{
    long param = 0;
    long table = 0;
    int ret = 0;

    if (table_ != NULL && (ret = grib_get_long_internal(get_enclosing_handle(), table_, &table)) != GRIB_SUCCESS)
        return ret;
    if (param_ != NULL && (ret = grib_get_long_internal(get_enclosing_handle(), param_, &param)) != GRIB_SUCCESS)
        return ret;

    /*if (table==200) table=128;*/
    char buf[64] = { 0 };
    snprintf(buf, sizeof(buf), "%ld.%ld", param, table);
    const size_t size = strlen(buf) + 1;

    if (*len < size) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Buffer too small for %s. It is %zu bytes long (len=%zu)",
                         accessor_type().c_str(), name_, size, *len);
        *len = size;
        return GRIB_BUFFER_TOO_SMALL;
    }

    memcpy(val, buf, size);
    *len = size;

    return GRIB_SUCCESS;
}

size_t MarsParam::string_length()
{
    return 7;
}

}  // namespace eccodes::accessor
