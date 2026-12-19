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
 * Test for app "ecmwf_science_skills" -- repository: ecmwf-science-skills.
 *
 * Replicates the GRIB readers of its HPC monitoring scripts (eccodes Python
 * bindings):
 *   plugins/ecmwf-science/skills/forecast-fields-checker/scripts/monitor.py::read_grib
 *   plugins/ecmwf-science/skills/oper-forecast-fields-monitoring/scripts/fieldcheck.py
 *   - loop of codes_grib_new_from_file until None
 *   - fields keyed by (int(codes_get(h, "endStep")), codes_get(h, "shortName"))
 *   - codes_get_values(h); if codes_get(h, "bitmapPresent"):
 *     v = np.where(v == codes_get(h, "missingValue"), nan, v)
 *   - grid of the first message: codes_get_array "latitudes"/"longitudes"
 *     (double) and "pl" (native long, .astype(np.int64) in the app),
 *     int(codes_get(h, "N"))
 *   - codes_release(h) in a finally block
 * A reduced Gaussian field is used so that "pl" is defined (one row length
 * per latitude row, sum(pl) == number of values).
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

static int get_lng_arr(codes_handle* h, const char* k, long** out, size_t* n)
{
    if (codes_get_size(h, k, n) != GRIB_SUCCESS) return 1;
    *out = (long*)malloc((*n ? *n : 1) * sizeof(long));
    if (!*out) return 1;
    return codes_get_long_array(h, k, *out, n) != GRIB_SUCCESS;
}

/* monitor.py::read_grib body replicated for one message; grid read only on
 * the first message, as the app does (grid is None after the first) */
static int read_msg(codes_handle* h, long* endStep, char* shortName, size_t snLen, int* hasBitmap, int first)
{
    CHECK(codes_get_long(h, "endStep", endStep) == GRIB_SUCCESS); /* int(codes_get(h,"endStep")) */
    size_t len = snLen;
    CHECK(codes_get_string(h, "shortName", shortName, &len) == GRIB_SUCCESS);
    double* vals = NULL;
    size_t nv = 0;
    CHECK(get_dbl_arr(h, "values", &vals, &nv) == 0); /* python codes_get_values */
    long bitmap = 0;
    CHECK(codes_get_long(h, "bitmapPresent", &bitmap) == GRIB_SUCCESS);
    *hasBitmap = (bitmap != 0);
    if (bitmap) {
        /* app: v = np.where(v == codes_get(h, "missingValue"), nan, v);
         * codes_get without ktype -> native type (as the binding resolves it) */
        int mt = 0;
        CHECK(codes_get_native_type(h, "missingValue", &mt) == GRIB_SUCCESS);
        double mv = 0;
        if (mt == GRIB_TYPE_LONG) {
            long mvl = 0;
            CHECK(codes_get_long(h, "missingValue", &mvl) == GRIB_SUCCESS);
            mv = (double)mvl;
        }
        else {
            CHECK(codes_get_double(h, "missingValue", &mv) == GRIB_SUCCESS);
        }
        CHECK(mv == 9999.0);
        int nMissing = 0;
        for (size_t i = 0; i < nv; ++i) {
            if (vals[i] == mv)
                nMissing++; /* masked out by the app */
            else
                CHECK(isfinite(vals[i]) != 0);
        }
        CHECK(nMissing == 2); /* the two bitmap points of the fixture */
    }
    free(vals);
    if (first) {
        /* app: grid = {"lat": ..., "lon": ..., "pl": ...astype(int64), "N": int(...)} */
        long Nj = 0, N = 0;
        CHECK(codes_get_long(h, "Nj", &Nj) == GRIB_SUCCESS);
        CHECK(codes_get_long(h, "N", &N) == GRIB_SUCCESS);
        CHECK(N > 0);
        double *lats = NULL, *lons = NULL;
        long* pl = NULL;
        size_t nla = 0, nlo = 0, npl = 0;
        CHECK(get_dbl_arr(h, "latitudes", &lats, &nla) == 0);
        CHECK(get_dbl_arr(h, "longitudes", &lons, &nlo) == 0);
        CHECK(get_lng_arr(h, "pl", &pl, &npl) == 0);
        CHECK(nla == nv && nlo == nv); /* one coordinate per value */
        CHECK(npl == (size_t)Nj);      /* one row length per latitude row */
        long total = 0;
        for (size_t i = 0; i < npl; ++i)
            total += pl[i];
        CHECK(total == (long)nv); /* sum(pl) == number of values (reduced GG) */
        CHECK(isfinite(lats[0]) != 0 && isfinite(lons[0]) != 0);
        free(lats);
        free(lons);
        free(pl);
    }
    return 0;
}

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    /* input: three reduced-GG fields, different endSteps; the third carries a
     * bitmap with two missing points (set like test_medium_range_points does:
     * bitmapPresent, then missingValue, then values) */
    FILE* out = fopen("esm_in.grib", "wb");
    CHECK(out != NULL);
    const long endSteps[3] = { 12, 24, 36 };
    for (int i = 0; i < 3; ++i) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "reduced_gg_sfc_grib2");
        CHECK(h != NULL);
        CHECK(codes_set_long(h, "endStep", endSteps[i]) == GRIB_SUCCESS);
        if (i == 2) {
            CHECK(codes_set_long(h, "bitmapPresent", 1) == GRIB_SUCCESS);
            CHECK(codes_set_long(h, "missingValue", 9999) == GRIB_SUCCESS);
            size_t nv = 0;
            CHECK(codes_get_size(h, "values", &nv) == GRIB_SUCCESS);
            double* vals = (double*)malloc(nv * sizeof(double));
            CHECK(vals != NULL);
            for (size_t v = 0; v < nv; ++v)
                vals[v] = (double)v * 0.25;
            vals[3] = 9999.0;
            vals[10] = 9999.0;
            CHECK(codes_set_double_array(h, "values", vals, nv) == GRIB_SUCCESS);
            free(vals);
        }
        const void* msg = NULL;
        size_t msgLen = 0;
        CHECK(codes_get_message(h, &msg, &msgLen) == GRIB_SUCCESS);
        fwrite(msg, 1, msgLen, out);
        codes_handle_delete(h);
    }
    fclose(out);

    FILE* f = fopen("esm_in.grib", "rb");
    CHECK(f != NULL);
    int count = 0, err = 0;
    char firstShortName[32] = { 0 };
    for (;;) {
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        if (!h) {
            CHECK(err == GRIB_SUCCESS || err == GRIB_END_OF_FILE);
            break;
        }
        long endStep = 0;
        char shortName[32] = { 0 };
        int hasBitmap = 0;
        CHECK(read_msg(h, &endStep, shortName, sizeof(shortName), &hasBitmap, count == 0) == 0);
        CHECK(endStep == endSteps[count]); /* dict key (endStep, shortName) */
        if (count == 0)
            snprintf(firstShortName, sizeof(firstShortName), "%s", shortName);
        else
            CHECK(strcmp(firstShortName, shortName) == 0); /* same parameter */
        CHECK(hasBitmap == (count == 2));
        codes_handle_delete(h);
        count++;
    }
    fclose(f);
    CHECK(count == 3); /* three fields kept under their (endStep, shortName) keys */
    CHECK(remove("esm_in.grib") == 0);
    return 0;
}
