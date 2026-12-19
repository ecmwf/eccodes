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
 * Test: apps_mars_client_cpp_test
 * Repository: https://github.com/ecmwf/mars-client-cpp
 *
 * Replicated ecCodes usage:
 * 1. src/mars/client/log/Environment.cc:73
 *        out << "eccodes " << ECCODES_VERSION_STR << " (git-sha1:"
 *            << std::string(codes_get_git_sha1()).substr(0, sha1len) << ")" ...
 *    with sha1len = 8. mars-client prints the running ecCodes version and the
 *    first 8 characters of codes_get_git_sha1() in its environment log
 *    ("mars-client --version"-style output). Depends on:
 *      - eccodes_version.h providing ECCODES_VERSION_STR,
 *      - codes_get_git_sha1() returning a printable, non-empty string whose
 *        first 8 characters are stable within one process.
 * 2. src/mars/client/fieldset/Field.h:27 and FieldState.h:24
 *        typedef struct grib_handle codes_handle;
 *    mars-client handles GRIB messages only through the opaque handle type
 *    (it forwards them to metkit/mir), so the test only relies on the
 *    forward-declared "struct grib_handle" being sufficient to hold and pass
 *    handles obtained/destroyed through the public C API.
 * 3. src/mars/client/fieldset/FieldStateFile.cc:103
 *        long numberOfDataPoints = codesHandle().getLong("numberOfDataPoints");
 *    (metkit::codes::CodesHandle is a thin wrapper around the C API, i.e.
 *    codes_get_long). mars-client reads "numberOfDataPoints" from every GRIB
 *    field it loads from a file to size its field buffers.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

/* Aspect 1: Environment.cc version/SHA logging */
static int test_environment_log(void)
{
    /* Environment.cc includes "eccodes.h" and "eccodes_version.h" and prints
     * ECCODES_VERSION_STR. The header must define a non-empty version string. */
    CHECK(sizeof(ECCODES_VERSION_STR) > 1);
    CHECK(ECCODES_VERSION_STR[0] >= '0' && ECCODES_VERSION_STR[0] <= '9');

    const char* sha1 = codes_get_git_sha1();
    CHECK(sha1 != NULL);
    /* Environment.cc does std::string(codes_get_git_sha1()).substr(0, sha1len)
     * with sha1len = 8: the result must be a usable NUL-terminated C string
     * (it may legitimately be empty in a build without git metadata). */
    size_t len = strlen(sha1);
    CHECK(len <= 40); /* a git SHA1 has at most 40 hex chars */
    for (size_t i = 0; i < len; ++i) {
        char c = sha1[i];
        CHECK((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
    }
    /* Two log lines in the same process must show the same SHA1. */
    const char* sha1_again = codes_get_git_sha1();
    CHECK(sha1_again != NULL);
    CHECK(strcmp(sha1, sha1_again) == 0);
    return 0;
}

/* Aspect 3: FieldStateFile.cc getLong("numberOfDataPoints") */
static int test_number_of_data_points(const char* data_dir)
{
    /* mars-client reads GRIB fields with codes_handle_new_from_file() and then
     * asks for "numberOfDataPoints" (FieldStateFile.cc:103). */
    char path[1024];
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", data_dir);
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);

    int err = 0;
    codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    CHECK(err == 0);
    CHECK(h != NULL);
    CHECK(fclose(f) == 0);

    /* Number of data points of this regular lat/lon field (stable). */
    long numberOfDataPoints = 0;
    CHECK(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints) == GRIB_SUCCESS);
    CHECK(numberOfDataPoints == 496);

    /* Field.h/FieldState.h only ever use "struct grib_handle" opaquely:
     * release it with the public API. */
    codes_handle_delete(h);
    return 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2); /* the data directory */

    if (test_environment_log() != 0)
        return 1;
    if (test_number_of_data_points(argv[1]) != 0)
        return 1;

    return 0;
}
