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
 * Repository: https://github.com/ecmwf/earthkit-geo
 * Python application: its direct ecCodes use goes through the Python bindings ("eccodes",
 * a thin wrapper of the C API), replicated here with their C equivalents.
 *
 * Replicated call sites (paths relative to the repo root):
 *   tests/grid/test_grid_from_data.py (class TestEncodedSamples._field)
 *     - eccodes.codes_grib_new_from_samples(f"regular_ll_sfc_grib{edition}")
 *       -> codes_grib_handle_new_from_samples
 *     - codes_set("Ni"/"Nj", ints), codes_set_values([0.0] * ni*nj) ("numberOfDataPoints is
 *       read only: it follows the values"), then codes_set of the four corners and of
 *       iDirectionIncrementInDegrees/jDirectionIncrementInDegrees (floats)
 *       -> codes_set_long, codes_set_double_array, codes_set_double, in the same order
 *     - eccodes.codes_get_message(message) -> codes_get_message + codes_get_message_copy
 *       (the Python call returns an owned copy of the encoded bytes)
 *     - the bytes are re-read as a field by earthkit-data -> codes_handle_new_from_message
 *     - the assertions on what survives the encoding: angleSubdivisions == 1000 (GRIB1) /
 *       1000000 (GRIB2), the stored iDirectionIncrementInDegrees (a twelfth of a degree is
 *       0.083 on GRIB1's thousandths, |stored - wanted| <= 1/angleSubdivisions), the
 *       round-tripped corners and the shape of the message; and the "coarser store than
 *       the span" case (increment 2.0 stored as 2.0)
 *   tests/regrid/regrid_mir/test_mir_area.py (test_regrid_grib_area_in_output_spec)
 *     - eccodes.codes_new_from_message(out) on GRIB bytes in memory
 *       -> codes_handle_new_from_message
 *     - eccodes.codes_get(handle, "gridType"/"Nj"/"Ni"/"numberOfDataPoints") without a
 *       type: the binding reads with the type codes_get_native_type gives
 *       (string/long/long/long) -> codes_get_string, codes_get_long
 *     - eccodes.codes_release(handle) -> codes_handle_delete
 *   tests/test_eccodes_grid_spec.py
 *     - sets ECCODES_ECKIT_GEO=1 and reads the "gridSpec" key of a GRIB2 message. That key
 *       only exists when ecCodes is built with eckit-geo (accessor GridSpec.cc is compiled
 *       under HAVE_ECKIT_GEO); the ecCodes builds used here have eckit-geo off, where the
 *       key answers GRIB_NOT_IMPLEMENTED, so this call site is NOT replicated. The env
 *       var is still set, as the app does.
 *
 * Aspects protected: the sample names regular_ll_sfc_grib{1,2}; the order the app sets
 * Ni/Nj, the values, the corners and the increments in; GRIB1 angles encoded in thousandths
 * and GRIB2 angles in millionths of a degree (angleSubdivisions, and 1/12 rounding to
 * 0.083); the keys a message built this way answers (gridType, Ni, Nj, numberOfDataPoints,
 * corners, increments); reading keys of a message held in memory and releasing the handle.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "apps_test.h"

/* The corners of TestEncodedSamples._CORNERS: the samples scan north to south,
 * so the first latitude is the northern one */
static const double g_north = 11.0, g_west = 0.0, g_south = 10.0, g_east = 1.0;

/* Replicates TestEncodedSamples._field: a regular lat/lon message made in memory out of
 * the ecCodes sample, of that shape and increment, filled and encoded like the app does.
 * On success returns through out_msg/out_len a buffer owned by the caller (as the Python
 * codes_get_message does) and leaves no handle behind. */
static int make_regular_ll_message(int edition, long ni, long nj,
                                   double north, double west, double south, double east,
                                   double increment, void** out_msg, size_t* out_len)
{
    char sample[64];
    codes_handle* h = NULL;
    double* zeros = NULL;
    const void* msg = NULL;
    size_t msg_len = 0;
    long nvals = ni * nj;
    long i;
    int err;

    snprintf(sample, sizeof(sample), "regular_ll_sfc_grib%d", edition);
    h = codes_grib_handle_new_from_samples(NULL, sample);
    CHECK(h != NULL);

    /* Ni and Nj before the values; numberOfDataPoints follows the values */
    CHECK(codes_set_long(h, "Ni", ni) == 0);
    CHECK(codes_set_long(h, "Nj", nj) == 0);

    zeros = (double*)malloc((size_t)nvals * sizeof(double));
    CHECK(zeros != NULL);
    for (i = 0; i < nvals; i++)
        zeros[i] = 0.0;
    CHECK(codes_set_double_array(h, "values", zeros, (size_t)nvals) == 0);
    free(zeros);

    CHECK(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", north) == 0);
    CHECK(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", west) == 0);
    CHECK(codes_set_double(h, "latitudeOfLastGridPointInDegrees", south) == 0);
    CHECK(codes_set_double(h, "longitudeOfLastGridPointInDegrees", east) == 0);
    CHECK(codes_set_double(h, "iDirectionIncrementInDegrees", increment) == 0);
    CHECK(codes_set_double(h, "jDirectionIncrementInDegrees", increment) == 0);

    err = codes_get_message(h, &msg, &msg_len);
    CHECK(err == 0 && msg != NULL && msg_len > 0);
    *out_len = msg_len;
    *out_msg = malloc(msg_len);
    CHECK(*out_msg != NULL);
    CHECK(codes_get_message_copy(h, *out_msg, out_len) == 0);
    codes_handle_delete(h);
    return 0;
}

/* What TestEncodedSamples asserts on the encoded message: the app re-reads the bytes of
 * codes_get_message with earthkit-data, so everything it checks is a key of the message
 * as ecCodes encodes it. Reads go through the types the Python binding picks with
 * codes_get_native_type: string for gridType, long for angleSubdivisions/Ni/Nj/
 * numberOfDataPoints, double for the angles. */
static int check_encoded_grid(void* msg, size_t msg_len, int edition, long ni, long nj, double increment)
{
    codes_handle* h = codes_handle_new_from_message(NULL, msg, msg_len);
    CHECK(h != NULL);

    /* test_mir_area.py: eccodes.codes_get(handle, "gridType") == "regular_ll" */
    char grid_type[32] = { 0 };
    size_t len = sizeof(grid_type);
    CHECK(codes_get_string(h, "gridType", grid_type, &len) == 0);
    CHECK(strcmp(grid_type, "regular_ll") == 0);

    /* angleSubdivisions == 1000 (GRIB1 milli-degrees) / 1000000 (GRIB2 micro-degrees) */
    long subdivisions = 0;
    CHECK(codes_get_long(h, "angleSubdivisions", &subdivisions) == 0);
    CHECK(subdivisions == (edition == 1 ? 1000 : 1000000));

    /* "a fraction of a degree is the increment the span gives": the stored increment is
     * the wanted one within the step of the edition's angle encoding */
    double dx = 0.0, dy = 0.0;
    CHECK(codes_get_double(h, "iDirectionIncrementInDegrees", &dx) == 0);
    CHECK(codes_get_double(h, "jDirectionIncrementInDegrees", &dy) == 0);
    {
        const double step = 1.0 / (double)subdivisions;
        CHECK(fabs(dx - increment) <= step + 1e-12);
        CHECK(fabs(dy - increment) <= step + 1e-12);
    }
    if (edition == 1 && fabs(increment - 1.0 / 12.0) < 1e-15) {
        /* "GRIB1 rounds a twelfth of a degree to a thousandth": stored as 0.083, which
         * the app takes care not to mistake for the 1/12 the grid means */
        CHECK(fabs(dx - 0.083) < 1e-12);
    }

    /* the shape of the message the app makes: Ni/Nj/numberOfDataPoints and the values */
    long rni = 0, rnj = 0, ndp = 0;
    size_t nvalues = 0;
    CHECK(codes_get_long(h, "Ni", &rni) == 0 && rni == ni);
    CHECK(codes_get_long(h, "Nj", &rnj) == 0 && rnj == nj);
    CHECK(codes_get_long(h, "numberOfDataPoints", &ndp) == 0 && ndp == ni * nj);
    CHECK(codes_get_size(h, "values", &nvalues) == 0 && nvalues == (size_t)(ni * nj));

    /* the corners survive the encoding of either edition (thousandths / millionths) */
    double r_north = 0, r_west = 0, r_south = 0, r_east = 0;
    CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &r_north) == 0);
    CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &r_west) == 0);
    CHECK(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &r_south) == 0);
    CHECK(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &r_east) == 0);
    CHECK(fabs(r_north - g_north) < 1e-9 && fabs(r_west - g_west) < 1e-9);
    CHECK(fabs(r_south - g_south) < 1e-9 && fabs(r_east - g_east) < 1e-9);

    codes_handle_delete(h);
    return 0;
}

int main(int argc, char** argv)
{
    /* tests/test_eccodes_grid_spec.py: os.environ["ECCODES_ECKIT_GEO"] = "1". The
     * "gridSpec" key it then reads needs an eckit-geo build, which this ecCodes is not,
     * so that call site is not exercised here (see the header comment). */
    setenv("ECCODES_ECKIT_GEO", "1", 1);

    /* The app ships no GRIB file of its own for these paths: it builds its messages from
     * the ecCodes samples, so the data directory argument is not needed. */
    printf("data dir: %s (unused; the app makes its messages from ecCodes samples)\n",
           argc > 1 ? argv[1] : "<none>");

    struct
    {
        long ni;
        double increment;
        const char* what;
    } cases[] = {
        { 13, 1.0 / 12.0, "a twelfth of a degree" },
        { 4, 1.0 / 3.0, "a third of a degree" },
        { 11, 0.1, "a tenth of a degree" },
    };
    int editions[2] = { 1, 2 };
    int e, c;

    for (e = 0; e < 2; e++) {
        for (c = 0; c < 3; c++) {
            void* msg = NULL;
            size_t len = 0;
            const int ed = editions[e];
            printf("encoded sample %s, grib%d, %ld points, %s\n", ed == 1 ? "regular_ll_sfc_grib1" : "regular_ll_sfc_grib2",
                   ed, cases[c].ni, cases[c].what);
            if (make_regular_ll_message(ed, cases[c].ni, cases[c].ni, g_north, g_west, g_south, g_east,
                                        cases[c].increment, &msg, &len) != 0)
                return 1;
            if (check_encoded_grid(msg, len, ed, cases[c].ni, cases[c].ni, cases[c].increment) != 0) {
                free(msg);
                return 1;
            }
            free(msg);
        }
    }

    /* "a coarser store than the span contradicts it": 2 degrees on a grid spanning 5. The
     * app asserts the stored increment and then rejects the contradiction itself; here the
     * message must simply carry the 2.0 it was given, of either edition. */
    for (e = 0; e < 2; e++) {
        void* msg = NULL;
        size_t len = 0;
        const int ed = editions[e];
        codes_handle* h = NULL;
        double dx = 0.0;
        if (make_regular_ll_message(ed, 6, 6, 35.0, 0.0, 10.0, 25.0, 2.0, &msg, &len) != 0)
            return 1;
        h = codes_handle_new_from_message(NULL, msg, len);
        CHECK(h != NULL);
        CHECK(codes_get_double(h, "iDirectionIncrementInDegrees", &dx) == 0);
        CHECK(fabs(dx - 2.0) < 1e-12); /* the app: metadata("iDirectionIncrementInDegrees") == 2.0 */
        codes_handle_delete(h);
        free(msg);
    }

    /* tests/regrid/regrid_mir/test_mir_area.py: the message MIR returns is read from
     * memory and checked for gridType regular_ll, (Nj, Ni) == (48, 71) and
     * numberOfDataPoints == 48*71 (area 72,-25,25,45 in 1-degree steps). MIR is not
     * available here, so the equivalent regular_ll message of that target grid is built
     * the way the app builds messages elsewhere, and the reading calls are replicated. */
    {
        void* msg = NULL;
        size_t len = 0;
        codes_handle* h = NULL;
        char grid_type[32] = { 0 };
        size_t slen = sizeof(grid_type);
        long rni = 0, rnj = 0, ndp = 0;
        if (make_regular_ll_message(2, 71, 48, 72.0, -25.0, 25.0, 45.0, 1.0, &msg, &len) != 0)
            return 1;
        CHECK(len > 4 && memcmp(msg, "GRIB", 4) == 0);
        h = codes_handle_new_from_message(NULL, msg, len);
        CHECK(h != NULL);
        CHECK(codes_get_string(h, "gridType", grid_type, &slen) == 0);
        CHECK(strcmp(grid_type, "regular_ll") == 0);
        CHECK(codes_get_long(h, "Nj", &rnj) == 0 && rnj == 48);
        CHECK(codes_get_long(h, "Ni", &rni) == 0 && rni == 71);
        CHECK(codes_get_long(h, "numberOfDataPoints", &ndp) == 0 && ndp == 48 * 71);
        codes_handle_delete(h);
        free(msg);
    }

    return 0;
}
