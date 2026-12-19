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
 * Test for app "fire_watch" -- repository: fire-watch.
 *
 * Replicates tests/e2e-data/gfas_e2e/reference.py::read_grib(), which decodes a
 * GFAS GRIB file with the eccodes Python bindings:
 *   - loop of codes_grib_new_from_file(handle) until None (clean EOF)
 *   - codes_get(gid, "shortName") -> string filter on the requested variable
 *   - codes_get(gid, "bitmapPresent") must be 0 (GFAS fields carry no bitmap;
 *     the app asserts rather than trust it)
 *   - str(codes_get(gid, "date")) -> integer YYYYMMDD date key, used as the
 *     dict key; duplicate dates for one variable are an error
 *   - codes_get_values(gid), codes_get_array(gid, "latitudes"/"longitudes")
 *   - codes_release(gid) in a finally block, also for skipped messages
 *     (the Python binding maps codes_release to codes_handle_delete in C)
 * The app then checks the decoded values for NaNs and maps longitudes > 180
 * down by 360.
 *
 * ecCodes aspects protected: message iteration from a FILE*, per-key reads by
 * native type (string/long), computed geography keys, the values array and
 * clean handle release.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

static int get_dbl_arr(codes_handle* h, const char* k, double** out, size_t* n)
{
    if (codes_get_size(h, k, n) != GRIB_SUCCESS) return 1;
    *out = (double*)malloc((*n ? *n : 1) * sizeof(double));
    if (!*out) return 1;
    return codes_get_double_array(h, k, *out, n) != GRIB_SUCCESS;
}

/* reference.py::read_grib replicated on a two-field file: one "2t" (kept),
 * one "t" (skipped by the shortName filter) */
static int read_grib(const char* path)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int seen = 0;
    long seen_date = 0;
    int err = 0;
    for (;;) {
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        if (!h) {
            CHECK(err == GRIB_SUCCESS || err == GRIB_END_OF_FILE); /* python: codes_grib_new_from_file -> None at EOF */
            break;
        }
        char shortName[64] = { 0 };
        size_t len = sizeof(shortName);
        CHECK(codes_get_string(h, "shortName", shortName, &len) == GRIB_SUCCESS);
        if (strcmp(shortName, "2t") != 0) {
            codes_handle_delete(h); /* app: finally: codes_release(gid), then continue */
            continue;
        }
        long bitmap = 0;
        CHECK(codes_get_long(h, "bitmapPresent", &bitmap) == GRIB_SUCCESS);
        CHECK(bitmap == 0); /* app asserts GFAS fields carry no bitmap */
        long date = 0;
        CHECK(codes_get_long(h, "date", &date) == GRIB_SUCCESS);
        CHECK(date == 20250601);  /* app: str(codes_get(gid, "date")) -> YYYYMMDD */
        CHECK(seen_date != date); /* app raises on a duplicate field for one date */
        seen_date = date;
        double *vals = NULL, *lats = NULL, *lons = NULL;
        size_t nv = 0, nla = 0, nlo = 0;
        CHECK(get_dbl_arr(h, "values", &vals, &nv) == 0); /* python codes_get_values */
        CHECK(get_dbl_arr(h, "latitudes", &lats, &nla) == 0);
        CHECK(get_dbl_arr(h, "longitudes", &lons, &nlo) == 0);
        CHECK(nv == nla && nv == nlo); /* one coordinate per field value */
        for (size_t i = 0; i < nv; ++i)
            CHECK(isfinite(vals[i]) != 0); /* app raises if any NaN survives decoding */
        double latFirst = 0, lonFirst = 0;
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &latFirst) == GRIB_SUCCESS);
        CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &lonFirst) == GRIB_SUCCESS);
        CHECK(fabs(lats[0] - latFirst) < 1e-6 && fabs(lons[0] - lonFirst) < 1e-6);
        CHECK(lons[nlo - 1] <= 360.0); /* app maps lons > 180 down by 360 */
        free(vals);
        free(lats);
        free(lons);
        codes_handle_delete(h);
        seen++;
    }
    fclose(f);
    CHECK(seen == 1); /* one kept field: the app's dict has one entry per date */
    return 0;
}

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv; /* data dir unused: the input is built from samples */
    /* input: two GFAS-like daily fields for the same date, different paramIds
     * (167 = "2t" kept, 130 = "t" skipped) */
    const long paramIds[2] = { 167, 130 };
    FILE* out = fopen("fire_watch_in.grib", "wb");
    CHECK(out != NULL);
    for (int i = 0; i < 2; ++i) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
        CHECK(h != NULL);
        CHECK(codes_set_long(h, "paramId", paramIds[i]) == GRIB_SUCCESS);
        CHECK(codes_set_long(h, "dataDate", 20250601) == GRIB_SUCCESS);
        const void* msg = NULL;
        size_t msgLen = 0;
        CHECK(codes_get_message(h, &msg, &msgLen) == GRIB_SUCCESS); /* python codes_write */
        fwrite(msg, 1, msgLen, out);
        codes_handle_delete(h);
    }
    fclose(out);
    int rc = read_grib("fire_watch_in.grib");
    CHECK(remove("fire_watch_in.grib") == 0);
    return rc;
}
