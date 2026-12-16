/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "CfVarName.h"

namespace eccodes::accessor
{

void CfVarName::init(const long l, grib_arguments* arg)
{
    Ascii::init(l, arg);
    defaultKey_ = arg->get_name(0);
}

int CfVarName::unpack_string(char* val, size_t* len)
{
    grib_handle* h = get_enclosing_handle();
    char defaultKey[256] = { 0 };
    size_t size = sizeof(defaultKey) / sizeof(*defaultKey);
    char* pDefaultKey = defaultKey;
    char result[300] = { 0 };

    int err = grib_get_string(h, defaultKey_, defaultKey, &size);
    if (err) return err;

    if (strlen(defaultKey) == 0 || STR_EQUAL(defaultKey, "~") || isdigit(defaultKey[0])) {
        // NetCDF variables cannot be empty or start with a digit
        long paramId = 0;
        err = grib_get_long(h, "paramId", &paramId);
        if (err)
            snprintf(result, sizeof(result), "%s", "unknown");
        else
            snprintf(result, sizeof(result), "p%ld", paramId);
    }
    else {
        snprintf(result, sizeof(result), "%s", pDefaultKey);
    }
    size = strlen(result) + 1;  // with the terminating NUL
    if (*len < size) {
        *len = size;
        return GRIB_BUFFER_TOO_SMALL;
    }
    memcpy(val, result, size);
    *len = size;
    return GRIB_SUCCESS;
}

size_t CfVarName::string_length()
{
    return 1024;
}

}  // namespace eccodes::accessor
