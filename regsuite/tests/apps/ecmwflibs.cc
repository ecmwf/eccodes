/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

/*
 * Test for the repository 'ecmwflibs' (https://github.com/ecmwf/ecmwflibs).
 *
 * Replicated usage:
 * - ecmwflibs/_ecmwflibs.cc, function versions(): links against libeccodes and calls
 *       long s = grib_get_api_version(); // Force linking
 *   then reports "eccodes" -> ECCODES_VERSION_STR (consumed by tests/test_versions.py,
 *   which asserts that "eccodes" is in the versions mapping).
 *   Depends on: grib_get_api_version() returning the numeric API version
 *   (ECCODES_VERSION = MAJOR*10000 + MINOR*100 + REVISION) and the
 *   ECCODES_{VERSION_STR,MAJOR_VERSION,MINOR_VERSION,REVISION_VERSION} macros
 *   from <eccodes.h>.
 * - tests/test_eccodes.py, function test_versions(): opens "data.grib" and uses the
 *   Python bindings (thin wrappers of the C API):
 *       grib = codes_grib_new_from_file(f)   -> codes_handle_new_from_file(..., PRODUCT_GRIB, ...)
 *       date = codes_get(grib, "date"); assert date == 20130325
 *           (no ktype given -> binding uses codes_get_native_type; "date" is CODES_TYPE_LONG)
 *       print(codes_get(grib, "shortName"))  (native type CODES_TYPE_STRING)
 *       codes_release(grib)                  -> codes_handle_delete
 *   and iterates the file until codes_grib_new_from_file returns None at end of file
 *   (gribapi.py grib_new_from_file: NULL handle -> None, and an error other than
 *   GRIB_END_OF_FILE raises).
 *   Depends on: reading a GRIB message from a FILE*, key access by name with the
 *   native types, and a clean end-of-file (NULL handle, err 0).
 */

#include "apps_test.h"

int main()
{
    // _ecmwflibs.cc versions(): grib_get_api_version() links and agrees with the version macros
    // of eccodes.h; ECCODES_VERSION_STR is reported as the version of "eccodes"
    const long version = grib_get_api_version();
    CHECK_EQ(version, ECCODES_VERSION);
    CHECK_EQ(version, ECCODES_MAJOR_VERSION * 10000 + ECCODES_MINOR_VERSION * 100 + ECCODES_REVISION_VERSION);
    int major = -1, minor = -1, revision = -1;
    char tail = 0;
    CHECK_EQ(sscanf(ECCODES_VERSION_STR, "%d.%d.%d%c", &major, &minor, &revision, &tail), 3);
    CHECK_EQ(major, ECCODES_MAJOR_VERSION);
    CHECK_EQ(minor, ECCODES_MINOR_VERSION);
    CHECK_EQ(revision, ECCODES_REVISION_VERSION);

    // test_eccodes.py reads "data.grib", a field of 2013-03-25
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(h != NULL);
    CHECK_ERR(codes_set_long(h, "date", 20130325));
    FILE* f = fopen("ecmwflibs.grib", "wb");
    CHECK(f != NULL);
    RUN(apps_write_message(h, f));
    fclose(f);
    codes_handle_delete(h);

    f = fopen("ecmwflibs.grib", "rb");
    CHECK(f != NULL);
    int err = 0;
    codes_handle* g = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    CHECK_ERR(err);
    CHECK(g != NULL);
    // codes_get(grib, "date") == 20130325: an int (native type long)
    int type = 0;
    CHECK_ERR(codes_get_native_type(g, "date", &type));
    CHECK_EQ(type, CODES_TYPE_LONG);
    long date = 0;
    CHECK_ERR(codes_get_long(g, "date", &date));
    CHECK_EQ(date, 20130325);
    // print(codes_get(grib, "shortName")): a str
    CHECK_ERR(codes_get_native_type(g, "shortName", &type));
    CHECK_EQ(type, CODES_TYPE_STRING);
    char shortName[32];
    size_t len = sizeof(shortName);
    CHECK_ERR(codes_get_string(g, "shortName", shortName, &len));
    CHECK_STR(shortName, "t");
    codes_handle_delete(g);
    // The end of the file: None
    CHECK(codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err) == NULL);
    CHECK_ERR(err);
    fclose(f);
    CHECK(remove("ecmwflibs.grib") == 0);
    return 0;
}
