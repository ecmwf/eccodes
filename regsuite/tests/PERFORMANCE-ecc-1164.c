#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

#include "eccodes.h"

int main(void)
{
    int err = 0, i = 0;
    codes_handle* h = NULL;
    double lats[4] = {
        0,
    };
    double lons[4] = {
        0,
    };
    double values[4] = {
        0,
    };
    double distances[4] = {
        0,
    };
    int indexes[4] = {
        0,
    };

    size_t size = 4;
    double lat = -40, lon = 15;
    int mode = 0;
    codes_nearest* nearest = NULL;

    h = codes_grib_handle_new_from_samples(0, "reduced_gg_pl_1280_grib2");
    assert(h);

    nearest = codes_grib_nearest_new(h, &err);
    assert(!err);

    mode = CODES_NEAREST_SAME_GRID;

    for (i = 0; i < 2000; ++i) {
        CODES_CHECK(codes_grib_nearest_find(nearest, h, lat, lon, mode, lats, lons, values, distances, indexes, &size), 0);
        assert(indexes[0] == 6979172);
        assert(indexes[1] == 6979171);
    }

    codes_handle_delete(h);
    if (nearest) codes_grib_nearest_delete(nearest);

    return 0;
}
