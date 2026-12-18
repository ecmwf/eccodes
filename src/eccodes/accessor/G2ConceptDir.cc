/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "G2ConceptDir.h"

namespace eccodes::accessor
{

void G2ConceptDir::init(const long len, grib_arguments* arg)
{
    Gen::init(len, arg);
    grib_handle* h = get_enclosing_handle();

    this->preferLocal_ = arg->get_name(0);
    this->masterDir_ = arg->get_name(1);
    this->localDir_ = arg->get_name(2);
    datasetForLocal_ = arg->get_name(3);
    mode_ = arg->get_long(h, 4);
    ECCODES_ASSERT(mode_ == 1 || mode_ == 2);
    length_ = 0;
    flags_ |= GRIB_ACCESSOR_FLAG_READ_ONLY;
    flags_ |= GRIB_ACCESSOR_FLAG_EDITION_SPECIFIC;
}

long G2ConceptDir::get_native_type()
{
    return GRIB_TYPE_STRING;
}

int G2ConceptDir::unpack_string(char* v, size_t* len)
{
    grib_handle* h = get_enclosing_handle();
    int err = 0;
    long preferLocal = 0;
    char masterDir[128] = { 0 };
    char localDir[128] = { 0 };
    char datasetForLocal[128] = { 0 };

    err = grib_get_long(h, preferLocal_, &preferLocal);
    if (err) return err;

    size_t size = sizeof(masterDir);
    err = grib_get_string(h, masterDir_, masterDir, &size);
    if (err) return err;

    size = sizeof(localDir);
    err = grib_get_string(h, localDir_, localDir, &size);
    if (err) return err;

    size = sizeof(datasetForLocal);
    bool datasetForLocalExists = true;
    err = grib_get_string(h, datasetForLocal_, datasetForLocal, &size);
    if (err) {
        if (err == GRIB_NOT_FOUND) {
            // This can happen if accessor is called before section 4
            datasetForLocalExists = false;
            err = 0;
        }
        else {
            return err;
        }
    }

    char result[256] = { 0 };
    if (preferLocal) {
        // ECC-806: Local concepts precedence order
        if (mode_ == 1) {
            snprintf(result, sizeof(result), "%s", masterDir);  // conceptsDir1
        }
        else {
            snprintf(result, sizeof(result), "%s", localDir);  // conceptsDir2
        }
    }
    else {
        if (mode_ == 1) {
            snprintf(result, sizeof(result), "%s", localDir);  // conceptsDir1
        }
        else {
            snprintf(result, sizeof(result), "%s", masterDir);  // conceptsDir2
        }
    }

    // Override if datasetForLocal exists and is not unknown
    if (datasetForLocalExists && !STR_EQUAL(datasetForLocal, "unknown")) {
        if (mode_ == 1) {
            snprintf(result, sizeof(result), "%s", masterDir);  // conceptsDir1
        }
        else {
            snprintf(result, sizeof(result), "grib2/localConcepts/%s", datasetForLocal);  // conceptsDir2
        }
    }

    size = strlen(result);
    ECCODES_ASSERT(size > 0);
    if (*len < size + 1) {  // with the terminating NUL
        *len = size + 1;
        return GRIB_BUFFER_TOO_SMALL;
    }
    memcpy(v, result, size + 1);
    *len = size + 1;
    return err;
}

}  // namespace eccodes::accessor
