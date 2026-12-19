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
 * Replicates the ecCodes usage of https://github.com/ecmwf/polytope-server
 *   workers/polytope-fe-worker/dynamic_grid/local.py:
 *     - codes_new_from_message(msg_bytes) on the first field of an FDB list
 *       (here: a Lambert conformal LAM message built from the regular_ll_sfc_grib2
 *       sample by switching gridDefinitionTemplateNumber to 33 = "lambert_lam")
 *     - get_gridspec_lambert_conformal(): codes_get of md5GridSection,
 *       shapeOfTheEarth, NV, Nx, Ny, LoV, DxInMetres/Dx, DyInMetres/Dy,
 *       latitudeOfFirstGridPoint, longitudeOfFirstGridPoint, Latin1, Latin2, LaD;
 *       _get_grid_spacing() falls back from DxInMetres to Dx on error
 *     - the raw coded values are in units of 1e-6 degrees (app divides by 1000000),
 *       while shapeOfTheEarth 0/6 select the spherical earth radii
 *     - get_gridspec_and_hash() dispatches on codes_get(gid, "gridType"):
 *       "lambert_lam" -> lambert gridspec, "icon" -> hash only, else error
 * Depends on: template switch to gridDefinitionTemplateNumber=33, raw micro-degree
 * scale of the projection keys, DxInMetres in metres, gridType string values.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

/* local.py: _get_grid_spacing(gid, "DxInMetres", "Dx"): first key wins if it yields
 * a positive value, otherwise fall back to the second key */
static double get_grid_spacing(codes_handle* gid, const char* metric_key, const char* fallback_key)
{
    double spacing = 0;
    if (codes_get_double(gid, metric_key, &spacing) != GRIB_SUCCESS)
        spacing = 0; /* app catches the exception */
    if (spacing > 0)
        return spacing;
    CHECK_ERR(codes_get_double(gid, fallback_key, &spacing));
    return spacing;
}

int main()
{
    /* Build a LAM message: template 3.33 (gridType "lambert_lam"). The app reads such
     * messages from FDB; here the in-memory bytes go through codes_new_from_message
     * exactly like local.py get_first_grib_message(). */
    codes_handle* build = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(build);
    CHECK_ERR(codes_set_long(build, "gridDefinitionTemplateNumber", 33));
    CHECK_ERR(codes_set_long(build, "Nx", 12));
    CHECK_ERR(codes_set_long(build, "Ny", 31));
    CHECK_ERR(codes_set_long(build, "LoV", 15000000));
    CHECK_ERR(codes_set_long(build, "Latin1", 10000000));
    CHECK_ERR(codes_set_long(build, "Latin2", 30000000));
    CHECK_ERR(codes_set_long(build, "LaD", 25000000));
    CHECK_ERR(codes_set_long(build, "Dx", 2000000));
    CHECK_ERR(codes_set_long(build, "Dy", 2000000));
    CHECK_ERR(codes_set_long(build, "latitudeOfFirstGridPoint", 35000000));
    CHECK_ERR(codes_set_long(build, "longitudeOfFirstGridPoint", 60000000));
    const void* msg = NULL;
    size_t len = 0;
    CHECK_ERR(codes_get_message(build, &msg, &len));
    /* codes_get_message returns a pointer into the handle: copy before releasing */
    unsigned char* msgcopy = (unsigned char*)malloc(len);
    CHECK(msgcopy);
    memcpy(msgcopy, msg, len);
    codes_handle_delete(build);

    codes_handle* gid = codes_handle_new_from_message(NULL, msgcopy, len);
    CHECK(gid);

    /* get_gridspec_and_hash: grid_type == "lambert_lam" -> lambert branch */
    char gridType[32];
    size_t gsize = sizeof(gridType);
    CHECK_ERR(codes_get_string(gid, "gridType", gridType, &gsize));
    CHECK(strcmp(gridType, "lambert_lam") == 0);

    /* get_gridspec_lambert_conformal */
    char md5[64];
    size_t msize = sizeof(md5);
    CHECK_ERR(codes_get_string(gid, "md5GridSection", md5, &msize));
    CHECK(msize == 33); /* 32 hex characters + NUL */

    long shape = 0, nv = 0, nx = 0, ny = 0;
    CHECK_ERR(codes_get_long(gid, "shapeOfTheEarth", &shape));
    CHECK_ERR(codes_get_long(gid, "NV", &nv));
    CHECK_ERR(codes_get_long(gid, "Nx", &nx));
    CHECK_ERR(codes_get_long(gid, "Ny", &ny));
    CHECK(shape == 6); /* local.py: radius = 6371229 for shapeOfTheEarth == 6 */
    CHECK(nx == 12 && ny == 31);

    double LoV = 0, lat1 = 0, lon1 = 0, latin1 = 0, latin2 = 0, lad = 0;
    CHECK_ERR(codes_get_double(gid, "LoV", &LoV));
    CHECK_ERR(codes_get_double(gid, "latitudeOfFirstGridPoint", &lat1));
    CHECK_ERR(codes_get_double(gid, "longitudeOfFirstGridPoint", &lon1));
    CHECK_ERR(codes_get_double(gid, "Latin1", &latin1));
    CHECK_ERR(codes_get_double(gid, "Latin2", &latin2));
    CHECK_ERR(codes_get_double(gid, "LaD", &lad));
    /* local.py divides the raw coded values by 1000000: they are in micro-degrees */
    CHECK(LoV / 1000000.0 == 15.0);
    CHECK(lat1 / 1000000.0 == 35.0);
    CHECK(lon1 / 1000000.0 == 60.0);
    CHECK(latin1 / 1000000.0 == 10.0);
    CHECK(latin2 / 1000000.0 == 30.0);
    CHECK(lad / 1000000.0 == 25.0);

    /* _get_grid_spacing(gid, "DxInMetres", "Dy") / (..., "DyInMetres", "Dy"):
     * DxInMetres (metres) is present and positive -> used; Dx fallback is raw
     * coded (mm), never taken here */
    CHECK(get_grid_spacing(gid, "DxInMetres", "Dx") == 2000.0);
    CHECK(get_grid_spacing(gid, "DyInMetres", "Dy") == 2000.0);

    /* Cross-check against the degree-valued keys the app does not read but which
     * pin the micro-degree scale of the raw ones */
    double LoVdeg = 0, lat1deg = 0, lon1deg = 0;
    CHECK_ERR(codes_get_double(gid, "LoVInDegrees", &LoVdeg));
    CHECK_ERR(codes_get_double(gid, "latitudeOfFirstGridPointInDegrees", &lat1deg));
    CHECK_ERR(codes_get_double(gid, "longitudeOfFirstGridPointInDegrees", &lon1deg));
    CHECK(fabs(LoV / 1000000.0 - LoVdeg) < 1e-6);
    CHECK(fabs(lat1 / 1000000.0 - lat1deg) < 1e-6);
    CHECK(fabs(lon1 / 1000000.0 - lon1deg) < 1e-6);
    codes_handle_delete(gid);
    free(msgcopy);

    /* Dispatch on an unsupported grid type: the regular_ll sample is neither
     * lambert_lam nor icon, so get_gridspec_and_hash() raises ValueError */
    codes_handle* reg = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(reg);
    gsize = sizeof(gridType);
    CHECK_ERR(codes_get_string(reg, "gridType", gridType, &gsize));
    CHECK(strcmp(gridType, "lambert_lam") != 0 && strcmp(gridType, "icon") != 0);
    codes_handle_delete(reg);

    return 0;
}
