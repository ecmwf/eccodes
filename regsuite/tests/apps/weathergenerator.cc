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
 * Replicates the ecCodes usage of https://github.com/ecmwf/WeatherGenerator
 *   packages/readers_extra/src/weathergen/readers_extra/data_reader_offgrid.py,
 *   _gaussian_grid_points(): for a classic reduced Gaussian grid "N<n>" the number
 *   of points per latitude is taken from ecCodes:
 *     - codes_grib_new_from_samples(f"reduced_gg_pl_{num_lats}_grib2")
 *     - codes_get_array(handle, "pl")
 *     - codes_release(handle)
 *   The app then np.repeat()s its own Gaussian latitudes with the pl array, so it
 *   depends on len(pl) == 2*N and on pl summing to the number of grid points.
 * Depends on: samples named reduced_gg_pl_<N>_grib2, pl array contents of the
 * classic (non-octahedral) reduced Gaussian grids for N = 32, 80, 320.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

typedef struct
{
    long n;        /* num_lats of the "N<n>" grid name */
    long pl_first; /* pl[0] of the shipped sample */
    long ndp;      /* numberOfDataPoints = sum(pl) */
} grid_expect;

/* The grids of the samples; a change would break the point counts of the app */
static const grid_expect expect[] = {
    { 32, 20, 6114 },
    { 80, 18, 35718 },
    { 320, 18, 542080 },
};

int main()
{
    for (size_t g = 0; g < sizeof(expect) / sizeof(expect[0]); ++g) {
        char sample[64];
        snprintf(sample, sizeof(sample), "reduced_gg_pl_%ld_grib2", expect[g].n);

        /* data_reader_offgrid.py: handle = eccodes.codes_grib_new_from_samples(...) */
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, sample);
        CHECK(h); /* the app asserts the sample name exists */

        char gridType[32];
        size_t gsize = sizeof(gridType);
        CHECK_ERR(codes_get_string(h, "gridType", gridType, &gsize));
        CHECK(strcmp(gridType, "reduced_gg") == 0);

        long N = 0, octa = 0, ndp = 0, nval = 0;
        CHECK_ERR(codes_get_long(h, "N", &N));
        CHECK_ERR(codes_get_long(h, "isOctahedral", &octa));
        CHECK_ERR(codes_get_long(h, "numberOfDataPoints", &ndp));
        CHECK_ERR(codes_get_long(h, "numberOfValues", &nval));
        CHECK(N == expect[g].n);
        CHECK(octa == 0); /* classic grid: the app's "N<n>" case */
        CHECK(ndp == nval);

        /* data_reader_offgrid.py: lons_per_lat = eccodes.codes_get_array(handle, "pl") */
        size_t plsize = 0;
        CHECK_ERR(codes_get_size(h, "pl", &plsize));
        CHECK(plsize == (size_t)(2 * N)); /* one entry per Gaussian latitude */
        long* pl = (long*)malloc(plsize * sizeof(long));
        CHECK(pl);
        CHECK_ERR(codes_get_long_array(h, "pl", pl, &plsize));

        /* The app repeats its latitudes with pl: lengths and counts must agree */
        long sum = 0;
        for (size_t i = 0; i < plsize; ++i) {
            CHECK(pl[i] > 0); /* every latitude row carries points */
            sum += pl[i];
            CHECK(pl[i] == pl[plsize - 1 - i]); /* pl is symmetric about the equator */
        }
        CHECK(sum == expect[g].ndp); /* np.repeat length == number of grid points */
        CHECK(pl[0] == expect[g].pl_first);
        CHECK(sum == ndp); /* pl agrees with numberOfDataPoints */

        free(pl);
        codes_handle_delete(h);
    }

    return 0;
}
