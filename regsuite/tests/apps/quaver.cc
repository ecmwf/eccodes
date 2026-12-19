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
 * Test for app "quaver" -- repository: quaver.
 *
 * Replicates validate/bcorr/independent_bias.py::read(), which loads every
 * message of the retrieved forecast/analysis/bias GRIB files with the eccodes
 * Python bindings:
 *   - loop of eccodes.codes_grib_new_from_file(f) until None
 *   - fields keyed by tuple(eccodes.codes_get(h, k)), k = ("dataDate","step",
 *     "number") for the ensemble forecasts (type=pf, PDT 1) and ("dataDate",)
 *     for the analyses (codes_get without ktype -> native type)
 *   - grid identity read on every message: "gridType" (string), "Ni"/"Nj"
 *     (long), "latitudeOfFirstGridPointInDegrees",
 *     "longitudeOfFirstGridPointInDegrees", "iDirectionIncrementInDegrees"
 *     (double); the app asserts all files share one grid
 *   - eccodes.codes_get_values(h), codes_release in a finally block
 * Values are checked to the app's TOLERANCE = 0.01 K (a 16-bit packing step);
 * the forecasts use the app's grid=1.5/1.5.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

typedef struct
{
    char gridType[32];
    long Ni, Nj;
    double latF, lonF, dInc;
} Grid;

/* independent_bias.py::read replicated; records the key tuple of each message
 * and checks the grid tuple against the first one ("grid in (None, this)") */
static int read_file(const char* path, Grid* g, long* dates, long* steps, long* numbers, int* count, int want_number)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int err = 0, n = 0;
    for (;;) {
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        if (!h) {
            CHECK(err == GRIB_SUCCESS || err == GRIB_END_OF_FILE);
            break;
        }
        CHECK(codes_get_long(h, "dataDate", &dates[n]) == GRIB_SUCCESS);
        CHECK(codes_get_long(h, "step", &steps[n]) == GRIB_SUCCESS);
        if (want_number)
            CHECK(codes_get_long(h, "number", &numbers[n]) == GRIB_SUCCESS); /* pf members */
        char gt[32] = { 0 };
        size_t l = sizeof(gt);
        CHECK(codes_get_string(h, "gridType", gt, &l) == GRIB_SUCCESS);
        Grid this_grid;
        memset(&this_grid, 0, sizeof(this_grid));
        snprintf(this_grid.gridType, sizeof(this_grid.gridType), "%s", gt);
        CHECK(codes_get_long(h, "Ni", &this_grid.Ni) == GRIB_SUCCESS);
        CHECK(codes_get_long(h, "Nj", &this_grid.Nj) == GRIB_SUCCESS);
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &this_grid.latF) == GRIB_SUCCESS);
        CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &this_grid.lonF) == GRIB_SUCCESS);
        CHECK(codes_get_double(h, "iDirectionIncrementInDegrees", &this_grid.dInc) == GRIB_SUCCESS);
        if (g->Ni == 0)
            *g = this_grid;
        else
            CHECK(memcmp(g, &this_grid, sizeof(Grid)) == 0); /* app asserts grids do not differ */
        size_t nv = 0;
        CHECK(codes_get_size(h, "values", &nv) == GRIB_SUCCESS);
        double* vals = (double*)malloc(nv * sizeof(double)); /* python codes_get_values */
        CHECK(vals != NULL);
        size_t got = nv;
        CHECK(codes_get_double_array(h, "values", vals, &got) == GRIB_SUCCESS);
        CHECK(got == nv && nv == (size_t)(this_grid.Ni * this_grid.Nj));
        if (want_number && numbers[n] == 2)
            CHECK(fabs(vals[0] - 2.0) < 0.01); /* values survive packing to TOLERANCE */
        free(vals);
        codes_handle_delete(h); /* app: finally: eccodes.codes_release(h) */
        n++;
    }
    fclose(f);
    *count = n;
    return 0;
}

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    /* input: fc = 3 ensemble members (number 1..3), one date/step;
     * an = 2 analysis fields on the following dates */
    FILE* out = fopen("quaver_fc.grib", "wb");
    CHECK(out != NULL);
    for (int m = 1; m <= 3; ++m) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
        CHECK(h != NULL);
        CHECK(codes_set_long(h, "productDefinitionTemplateNumber", 1) == GRIB_SUCCESS); /* type=pf */
        CHECK(codes_set_long(h, "number", m) == GRIB_SUCCESS);
        CHECK(codes_set_long(h, "dataDate", 20250601) == GRIB_SUCCESS);
        CHECK(codes_set_long(h, "step", 24) == GRIB_SUCCESS);
        size_t nv = 0;
        CHECK(codes_get_size(h, "values", &nv) == GRIB_SUCCESS);
        double* vals = (double*)malloc(nv * sizeof(double));
        CHECK(vals != NULL);
        for (size_t i = 0; i < nv; ++i)
            vals[i] = m + (double)i * 0.001;
        CHECK(codes_set_double_array(h, "values", vals, nv) == GRIB_SUCCESS);
        free(vals);
        const void* msg = NULL;
        size_t msgLen = 0;
        CHECK(codes_get_message(h, &msg, &msgLen) == GRIB_SUCCESS);
        fwrite(msg, 1, msgLen, out);
        codes_handle_delete(h);
    }
    fclose(out);
    out = fopen("quaver_an.grib", "wb");
    CHECK(out != NULL);
    for (int d = 0; d < 2; ++d) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
        CHECK(h != NULL);
        CHECK(codes_set_long(h, "dataDate", 20250602 + d) == GRIB_SUCCESS);
        CHECK(codes_set_long(h, "step", 0) == GRIB_SUCCESS);
        const void* msg = NULL;
        size_t msgLen = 0;
        CHECK(codes_get_message(h, &msg, &msgLen) == GRIB_SUCCESS);
        fwrite(msg, 1, msgLen, out);
        codes_handle_delete(h);
    }
    fclose(out);

    Grid fcGrid, anGrid;
    memset(&fcGrid, 0, sizeof(fcGrid));
    memset(&anGrid, 0, sizeof(anGrid));
    long dates[8] = { 0 }, steps[8] = { 0 }, numbers[8] = { 0 };
    int count = 0;
    CHECK(read_file("quaver_fc.grib", &fcGrid, dates, steps, numbers, &count, 1) == 0);
    CHECK(count == 3); /* one dict entry per (dataDate, step, number) */
    CHECK(dates[0] == 20250601 && steps[0] == 24 && numbers[0] == 1);
    CHECK(numbers[1] == 2 && numbers[2] == 3); /* members kept apart by the key tuple */
    CHECK(read_file("quaver_an.grib", &anGrid, dates, steps, numbers, &count, 0) == 0);
    CHECK(count == 2);
    CHECK(dates[0] == 20250602 && dates[1] == 20250603);
    CHECK(memcmp(&fcGrid, &anGrid, sizeof(Grid)) == 0); /* app: fc_grid == an_grid */
    CHECK(strcmp(fcGrid.gridType, "regular_ll") == 0);
    CHECK(fcGrid.dInc > 0); /* grid tuple read consistently (app retrieves 1.5/1.5) */

    CHECK(remove("quaver_fc.grib") == 0);
    CHECK(remove("quaver_an.grib") == 0);
    return 0;
}
