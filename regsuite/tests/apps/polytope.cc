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
 * Replicates the ecCodes usage of https://github.com/ecmwf/polytope
 *
 * polytope is a Python service. Its production code (the polytope_feature package) never calls
 * ecCodes: it reads GRIB through earthkit-data / pygribjump / FDB (no codes_/gribapi call site in
 * polytope_feature or rust/src). ecCodes is used directly in the test suite, where it is the
 * reference implementation the app validates its own grid mappers against.
 * The Python bindings are thin wrappers of the C API, so the calls below are replicated in C.
 *
 * Call sites replicated:
 *  - tests/helper_functions.py:find_nearest_latlon() -- the central helper, also copy-pasted into
 *    examples/octahedral_grid_box_example.py and tests/test_cyclic_nearest.py:
 *        while True: message = codes_grib_new_from_file(f); if message is None: break
 *        nearest = codes_grib_find_nearest(message, target_lat, target_lon)
 *    -> codes_grib_handle_new_from_file loop terminated by a NULL handle, then one nearest point
 *       per query: gribapi.py:grib_find_nearest() defaults to npoints=1 and calls
 *       codes_grib_nearest_find_multiple(handle, is_lsm=0, &lat, &lon, npoints=1, ...) once. Only
 *       the npoints=4 branch of the binding uses codes_grib_nearest_new + codes_grib_nearest_find
 *       (the 4 surrounding points, unsorted, arrays of size 4); polytope never asks for it. The
 *       SAME_GRID/SAME_DATA flags are internal to codes_grib_nearest_find_multiple.
 *  - the fields of the returned nearest point that the tests read:
 *    [0]["lat"], [0]["lon"], [0]["value"], [0]["index"]
 *    (e.g. tests/test_regular_grid.py:121-134, tests/test_reduced_ll_grid.py:120-129,
 *     tests/test_local_swiss_grid.py:100-108, tests/test_wave_spectra_data.py:117-125,
 *     tests/test_orca_irregular_grid.py:79-82).
 *    Every test asserts the returned lat/lon match the grid point polytope selected within
 *    tol=1e-8 and the returned value equals polytope's own extracted value exactly
 *    (assert eccodes_value == result_tree, the value it read from the same field), and tests/test_healpix_nested_grid.py:170 asserts
 *    [0]["index"] == mapper.unmap(lat, lon)[0] -- i.e. index is the 0-based scanning-order index
 *    into the "values" array.
 *  - the grid types the nearest check is exercised on: regular_ll (era5-levels-members.grib),
 *    reduced_gg/octahedral (foo.grib, wave.grib) and regular_gg
 *    (tests/test_regular_grid.py, tests/test_octahedral_grid.py, tests/test_regular_reduced_grid.py,
 *     tests/test_wave_spectra_data.py).
 *  - tests/conftest.py:_minimal_schema_identifier(): codes_get of "date", "time", "levtype",
 *    "step", "param" + codes_release. The binding picks the Python type from
 *    codes_get_native_type(), and the app depends on the native types: date/time/step must be
 *    integers ("step" is turned into a plain integer after stripping its unit), "levtype" must be
 *    a string, and the keys must be present in every message of an FDB store.
 *  - tests/test_cyclic_nearest.py queries the same physical point as both 283.55 and -76.45, so
 *    ecCodes has to accept a longitude outside [0,360) and report a real grid point for it;
 *    tests/test_orca_irregular_grid.py subtracts 360 from the returned longitude, so the returned
 *    longitudes must lie in [0,360].
 *
 * The nearest checks below are semantic rather than version-pinned: a query exactly at a grid
 * point must be answered with that grid point, at distance ~0. The data values, and the date,
 * time, levtype, step and param of the first message, are the ones ecCodes produces for these
 * data files.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

/* tol used by every polytope test that compares an ecCodes latitude/longitude with its own */
static const double TOL = 1e-8;

/* every query here is exactly at a grid point, so the distance (in km) that the nearest search
 * reports for the answer is 0 -- or a sub-metre rounding when the longitude was wrapped by 360 */
static const double MAX_NEAREST_DISTANCE_KM = 1e-3;

/* one element of the list codes_grib_find_nearest() returns to the app */
typedef struct
{
    double lat;
    double lon;
    double value;
    double distance;
    int index;
} nearest_point;

/* one grid point of the message, as polytope sees it through the "latitudes" and "longitudes"
 * keys (which is what its datacube axes and its mappers are built from) */
typedef struct
{
    long count;
    double* lats;
    double* lons;
    double* values;
} grid_t;

static void grid_free(grid_t* g)
{
    free(g->lats);
    free(g->lons);
    free(g->values);
    g->lats = g->lons = g->values = NULL;
}

/* tests/helper_functions.py loads the whole file into a list of messages first, then queries
 * each message. codes_grib_new_from_file() returns None at the end of the file. */
static int read_all_messages(const char* path, codes_handle*** out_handles, int* out_count)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int count = 0;
    int capacity = 8;
    codes_handle** hs = (codes_handle**)malloc(sizeof(codes_handle*) * capacity);
    CHECK(hs);
    while (1) {
        int err = 0;
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        if (h == NULL) break; /* end of file: the python loop stops here */
        CHECK_ERR(err);
        if (count == capacity) {
            codes_handle** bigger = (codes_handle**)realloc(hs, sizeof(codes_handle*) * (capacity *= 2));
            CHECK(bigger);
            hs = bigger;
        }
        hs[count++] = h;
    }
    fclose(f);
    *out_handles = hs;
    *out_count = count;
    return 0;
}

/* the grid of a message: numberOfDataPoints, latitudes, longitudes, values.
 * earthkit-data builds the polytope axes from exactly these keys. */
static int read_grid(codes_handle* h, grid_t* g)
{
    long n = 0;
    CHECK_ERR(codes_get_long(h, "numberOfDataPoints", &n));
    CHECK(n > 0);
    memset(g, 0, sizeof(*g));
    g->count = n;
    g->lats = (double*)malloc(sizeof(double) * n);
    g->lons = (double*)malloc(sizeof(double) * n);
    g->values = (double*)malloc(sizeof(double) * n);
    CHECK(g->lats && g->lons && g->values);
    size_t size = (size_t)n;
    CHECK_ERR(codes_get_double_array(h, "latitudes", g->lats, &size));
    CHECK((long)size == n);
    size = (size_t)n;
    CHECK_ERR(codes_get_double_array(h, "longitudes", g->lons, &size));
    CHECK((long)size == n);
    size = (size_t)n;
    CHECK_ERR(codes_get_double_array(h, "values", g->values, &size));
    CHECK((long)size == n);
    return 0;
}

/* one nearest point, exactly as codes_grib_find_nearest(message, lat, lon) hands it to the app:
 * gribapi.py:grib_find_nearest(npoints=1) asks for a single point and takes element 0 of the
 * result. npoints is the size of every input and output array, so scalar arguments are correct. */
static int find_nearest(codes_handle* h, double lat, double lon, nearest_point* p)
{
    double out_lat = 0, out_lon = 0, value = 0, distance = 0;
    int index = 0;
    CHECK_ERR(codes_grib_nearest_find_multiple(h, 0, &lat, &lon, 1,
                                               &out_lat, &out_lon, &value, &distance, &index));
    p->lat = out_lat;
    p->lon = out_lon;
    p->value = value;
    p->distance = distance;
    p->index = index;
    return 0;
}

/* what the polytope tests read out of a nearest point, and what they trust it for */
static int check_nearest_point(codes_handle* h, const grid_t* g, double lat, double lon, nearest_point* p)
{
    CHECK(find_nearest(h, lat, lon, p) == 0);
    CHECK(p->index >= 0 && (long)p->index < g->count); /* index is a valid "values" subscript */
    CHECK(fabs(p->lat - g->lats[p->index]) <= TOL);    /* lat/lon are the ones of that grid point */
    CHECK(fabs(p->lon - g->lons[p->index]) <= TOL);
    CHECK(p->value == g->values[p->index]);                            /* value == the decoded field value at that index */
    CHECK(p->distance >= 0 && p->distance <= MAX_NEAREST_DISTANCE_KM); /* distance is in km, and we asked for a grid point */
    CHECK(p->lon >= 0 && p->lon <= 360);                               /* test_orca_irregular_grid.py subtracts 360 from it */
    return 0;
}

/* Append the first message of a data file: polytope's inputs are plain multi-field GRIB files,
 * built here from the ecCodes test data with codes_get_message() (python: codes_get_message) */
static int append_first_message(const char* data_dir, const char* name, FILE* out)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", data_dir, name);
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int err = 0;
    codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL);
    CHECK_ERR(err);
    fclose(f);
    const void* buf = NULL;
    size_t size = 0;
    CHECK_ERR(codes_get_message(h, &buf, &size));
    CHECK(size > 0);
    CHECK(fwrite(buf, 1, size, out) == size);
    codes_handle_delete(h); /* python: codes_release */
    return 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2); /* the directory of the ecCodes test data */
    const char* data_dir = argv[1];

    /* grid types used by the polytope tests that validate against ecCodes nearest; the first
     * field is duplicated to get a multi-field file with a repeated grid, like the app's files */
    const char* names[4] = { "regular_latlon_surface.grib2", "regular_latlon_surface.grib2",
                             "reduced_gaussian_surface.grib2", "regular_gaussian_surface.grib2" };
    const char* grids[4] = { "regular_ll", "regular_ll", "reduced_gg", "regular_gg" };
    const char* tmpfile = "temp.apps_polytope.grib";

    FILE* out = fopen(tmpfile, "wb");
    CHECK(out != NULL);
    for (int i = 0; i < 4; i++)
        CHECK(append_first_message(data_dir, names[i], out) == 0);
    CHECK(fclose(out) == 0);

    codes_handle** msgs = NULL;
    int count = 0;
    CHECK(read_all_messages(tmpfile, &msgs, &count) == 0);
    CHECK(count == 4); /* the NULL handle, not an error, terminates the loop */

    /* test_regular_grid.py queries the grid points of its own mapper and expects ecCodes to
     * answer with the same point, so each probe index is also the expected answer (0, 248, 121
     * and 495 of the 16x31 regular_latlon_surface.grib2 grid) */
    const long probe_idx[4] = { 0, 248, 121, 495 };

    nearest_point first[4];
    for (int m = 0; m < count; m++) {
        char grid[64];
        size_t len = sizeof(grid);
        CHECK_ERR(codes_get_string(msgs[m], "gridType", grid, &len));
        CHECK(strcmp(grid, grids[m]) == 0); /* polytope selects its grid mapper from gridType */

        grid_t g;
        CHECK(read_grid(msgs[m], &g) == 0);

        for (int p = 0; p < 4; p++) {
            long i = (g.count > 500) ? probe_idx[p] : probe_idx[p] % g.count;
            CHECK(i < g.count);
            nearest_point got;
            CHECK(check_nearest_point(msgs[m], &g, g.lats[i], g.lons[i], &got) == 0);

            /* the nearest point of a grid point is that grid point itself */
            CHECK(got.index == i);
            CHECK(got.value == g.values[i]);

            /* the app asks the same question twice for different requests: the answer must be
             * stable, and identical for two fields that share a grid */
            nearest_point again;
            CHECK(find_nearest(msgs[m], g.lats[i], g.lons[i], &again) == 0);
            CHECK(again.index == got.index);
            CHECK(again.value == got.value);
            if (m == 1) CHECK(again.index == first[p].index && again.value == first[p].value);
            if (m == 0) first[p] = again;

            /* test_cyclic_nearest.py asks for the same point as a longitude outside [0,360) as
             * well: ecCodes must report the same real grid point of the message */
            nearest_point wrapped;
            CHECK(check_nearest_point(msgs[m], &g, g.lats[i], g.lons[i] + 360.0, &wrapped) == 0);
            CHECK(wrapped.index == got.index);
            CHECK(wrapped.value == got.value);
        }
        grid_free(&g);
    }
    for (int m = 0; m < count; m++)
        codes_handle_delete(msgs[m]);
    free(msgs);

    /* tests/conftest.py:_minimal_schema_identifier(): the keys of the FDB schema, read with
     * codes_get() which converts following codes_get_native_type(). A change of any of these
     * native types would change the strings the app writes into its FDB schema. */
    {
        int err = 0;
        FILE* f = fopen(tmpfile, "rb");
        CHECK(f != NULL);
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        fclose(f);
        CHECK(h != NULL);
        CHECK_ERR(err);

        int type = 0;
        long date = 0;
        long time = 0;
        long step = 0;
        long param = 0;
        char levtype[64];
        size_t len = sizeof(levtype);

        CHECK_ERR(codes_get_native_type(h, "date", &type));
        CHECK(type == CODES_TYPE_LONG); /* python: str(codes_get(...,"date")) -> "20080206" */
        CHECK_ERR(codes_get_long(h, "date", &date));
        CHECK(date == 20080206);

        CHECK_ERR(codes_get_native_type(h, "time", &type));
        CHECK(type == CODES_TYPE_LONG); /* python: "%04d" -> "1200" */
        CHECK_ERR(codes_get_long(h, "time", &time));
        CHECK(time == 1200);

        CHECK_ERR(codes_get_native_type(h, "levtype", &type));
        CHECK(type == CODES_TYPE_STRING);
        CHECK_ERR(codes_get_string(h, "levtype", levtype, &len));
        CHECK(strcmp(levtype, "sfc") == 0);

        CHECK_ERR(codes_get_native_type(h, "step", &type));
        CHECK(type == CODES_TYPE_LONG);
        CHECK_ERR(codes_get_long(h, "step", &step));
        CHECK(step == 0);
        /* the app strips a unit with re.sub(r"[^0-9]", "", str(v)): digits only must remain */
        len = sizeof(levtype);
        CHECK_ERR(codes_get_string(h, "step", levtype, &len));
        CHECK(strcmp(levtype, "0") == 0);

        CHECK_ERR(codes_get_native_type(h, "param", &type));
        CHECK(type == CODES_TYPE_LONG); /* python: str(...) -> "167" */
        CHECK_ERR(codes_get_long(h, "param", &param));
        CHECK(param == 167);

        codes_handle_delete(h); /* python: codes_release(message) */
    }

    CHECK(remove(tmpfile) == 0);
    return 0;
}
