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
 * Test for app "tensogram" -- repository: tensogram.
 *
 * Replicates the GRIB access of rust/tensogram-grib, which drives the ecCodes
 * C API through the `eccodes` Rust crate (a thin binding of the same calls):
 *   - src/converter.rs: CodesFile iteration over the messages of a GRIB file
 *     (codes_handle_new_from_file loop) with KeyRead of named keys by dynamic
 *     native type (DynamicKeyType in src/metadata.rs);
 *   - src/metadata.rs: read_namespace_keys() builds a keys iterator per
 *     namespace ("mars", then NON_MARS_NAMESPACES = "ls", "geography", "time",
 *     "vertical", "parameter", "statistics") and records every key with its
 *     runtime type; python/tests/test_convert_grib.py asserts the
 *     ls/geography/parameter/statistics namespaces are populated; the
 *     reconstruction scalars include "edition", "discipline", "gridType",
 *     "packingType" (RECONSTRUCT_NAMESPACES / EXTRA keys);
 *   - src/export.rs: opens a *sample by path* (the crate resolves
 *     <prefix>/share/eccodes/samples itself because the C API accepts a full
 *     path as sample name) and emits GRIB to a file;
 *   - examples/python/17_convert_grib.py: convert_grib_buffer() on in-memory
 *     bytes (codes_handle_new_from_message).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

/* metadata.rs::read_namespace_keys replicated: count the keys of one namespace */
static int count_namespace(codes_handle* h, const char* ns, int* count)
{
    codes_keys_iterator* it = codes_keys_iterator_new(h, GRIB_KEYS_ITERATOR_ALL_KEYS, ns);
    CHECK(it != NULL);
    int n = 0;
    while (codes_keys_iterator_next(it))
        n++; /* every discovered key is recorded by the app */
    codes_keys_iterator_delete(it);
    *count = n;
    return 0;
}

/* converter.rs message loop replicated on one file */
static int convert_file(const char* path, int* nmsg)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int err = 0, n = 0;
    for (;;) {
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        if (!h) {
            CHECK(err == GRIB_END_OF_FILE || err == 0);
            break;
        }
        /* metadata.rs: dynamic native type of named keys */
        int tEdition = 0, tGridType = 0;
        CHECK(codes_get_native_type(h, "edition", &tEdition) == GRIB_SUCCESS);
        CHECK(tEdition == GRIB_TYPE_LONG);
        CHECK(codes_get_native_type(h, "gridType", &tGridType) == GRIB_SUCCESS);
        CHECK(tGridType == GRIB_TYPE_STRING);
        long edition = 0, discipline = 0;
        CHECK(codes_get_long(h, "edition", &edition) == GRIB_SUCCESS);
        CHECK(edition == 2); /* the app consumes GRIB2 opendata */
        CHECK(codes_get_long(h, "discipline", &discipline) == GRIB_SUCCESS);
        CHECK(discipline >= 0);
        char gridType[32] = { 0 }, packingType[32] = { 0 };
        size_t l = sizeof(gridType);
        CHECK(codes_get_string(h, "gridType", gridType, &l) == GRIB_SUCCESS);
        CHECK(strlen(gridType) > 0);
        l = sizeof(packingType);
        CHECK(codes_get_string(h, "packingType", packingType, &l) == GRIB_SUCCESS);
        CHECK(strlen(packingType) > 0);
        double latF = 0;
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &latF) == GRIB_SUCCESS);
        CHECK(isfinite(latF) != 0);
        /* metadata.rs: the namespaces the app harvests */
        int cnt = 0;
        const char* ns[] = { "mars", "ls", "geography", "time", "vertical", "parameter", "statistics" };
        for (size_t i = 0; i < sizeof(ns) / sizeof(ns[0]); ++i) {
            CHECK(count_namespace(h, ns[i], &cnt) == 0);
            if (strcmp(ns[i], "mars") == 0 || strcmp(ns[i], "geography") == 0 ||
                strcmp(ns[i], "ls") == 0 || strcmp(ns[i], "parameter") == 0 ||
                strcmp(ns[i], "time") == 0)
                CHECK(cnt > 0); /* populated in the converted output (test_convert_grib.py) */
        }
        codes_handle_delete(h);
        n++;
    }
    fclose(f);
    *nmsg = n;
    return 0;
}

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    /* export.rs: the crate can only open a sample by *path*; resolve it the
     * way the app does, from the ecCodes samples prefix */
    const char* samp = getenv("ECCODES_SAMPLES_PATH");
    CHECK(samp != NULL);
    char samplePath[4096];
    CHECK(snprintf(samplePath, sizeof(samplePath), "%s/regular_ll_sfc_grib2.tmpl", samp) < (int)sizeof(samplePath));
    FILE* sf = fopen(samplePath, "rb");
    CHECK(sf != NULL);
    int serr = 0;
    codes_handle* h = codes_grib_handle_new_from_file(NULL, sf, &serr);
    CHECK(h != NULL); /* the crate opens the resolved sample *file* by path */
    fclose(sf);
    CHECK(codes_set_long(h, "dataDate", 20250601) == GRIB_SUCCESS);
    const void* msg = NULL;
    size_t msgLen = 0;
    CHECK(codes_get_message(h, &msg, &msgLen) == GRIB_SUCCESS); /* export: emit GRIB to file */
    FILE* out = fopen("tensogram_in.grib", "wb");
    CHECK(out != NULL);
    fwrite(msg, 1, msgLen, out);
    fclose(out);
    codes_handle_delete(h);

    int nmsg = 0;
    CHECK(convert_file("tensogram_in.grib", &nmsg) == 0);
    CHECK(nmsg == 1);

    /* 17_convert_grib.py entry point 2: convert from an in-memory buffer */
    FILE* f = fopen("tensogram_in.grib", "rb");
    CHECK(f != NULL);
    CHECK(fseek(f, 0, SEEK_END) == 0);
    long len = ftell(f);
    CHECK(fseek(f, 0, SEEK_SET) == 0);
    char* buf = (char*)malloc((size_t)len);
    CHECK(buf != NULL);
    CHECK(fread(buf, 1, (size_t)len, f) == (size_t)len);
    fclose(f);
    codes_handle* hb = codes_handle_new_from_message(NULL, buf, (size_t)len);
    CHECK(hb != NULL);
    char shortName[32] = { 0 };
    size_t sl = sizeof(shortName);
    CHECK(codes_get_string(hb, "shortName", shortName, &sl) == GRIB_SUCCESS);
    CHECK(strlen(shortName) > 0);
    long dataDate = 0;
    CHECK(codes_get_long(hb, "dataDate", &dataDate) == GRIB_SUCCESS);
    CHECK(dataDate == 20250601);
    codes_handle_delete(hb);
    free(buf);

    CHECK(remove("tensogram_in.grib") == 0);
    return 0;
}
