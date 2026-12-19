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
 * Repository: ecmwf-wdqms / wdqms (https://github.com/ecmwf/wdqms)
 *
 * Replicates the ecCodes usage of the wdqms C tools (they link libeccodes and
 * compile against the legacy grib_api.h names, which modern ecCodes still
 * exports as aliases through eccodes.h -> grib_api.h; here we use the codes_*
 * API equivalents):
 *
 * - tools/src/service-helpers/uv2json.c: grib_handle_new_from_file loop;
 *   grib_get_long(paramId -> map 167->2, 132->3, step, Ni, Nj, year..second,
 *   level, scanningMode); grib_get_double(geography keys); builds a
 *   "%ld-%02ld-%02ldT%02ld:%02ld:%02ld.000Z" refTime string from the temporal
 *   keys; grib_get_size/grib_get_double_array("values"); grib_handle_delete.
 * - tools/src/service-helpers/probability.c, percentile.c:
 *   grib_count_in_file; grib_handle_clone of the first field as result;
 *   grib_get_long(bitmapPresent); grib_set_double(missingValue, 1e37);
 *   grib_set_long(bitmapPresent,1); grib_set_double_array(values);
 *   grib_set_long(paramId,201255) / (generatingProcessIdentifier,255);
 *   grib_get_message + fwrite; grib_get_error_message on failure.
 * - tools/src/service-helpers/compute2.c: read two files in lockstep,
 *   bitmapPresent/missingValue handling, get_size/get_double_array on both,
 *   element-wise arithmetic, count/size consistency asserts.
 * - tools/src/spotdb/uv_2_dirspeed.c: paired u/v read,
 *   speed=sqrt(u*u+v*v), dir=atan2(-u,-v)*180/pi (+360 if negative),
 *   grib_set_double_array into each handle, grib_get_message, fwrite.
 * - tools/src/spotdb/gram_build.c: grib_iterator_new/next/delete over all
 *   points to store lat/lon of every grid point.
 * - tools/src/spotdb/gram_find.c: grib_nearest_new/find(4 nearest, flags=0)/
 *   delete on a geomask GRIB; uses values, lats, lons and distances of the
 *   4 nearest points.
 * - tools/src/spotdb/eps_sea_state_wind_rose.c: grib_handle_new_from_file walk
 *   of an EPS file; grib_get_long(step, perturbationNumber) per member and
 *   member/step ordering checks (never writes perturbationNumber).
 *
 * Aspect protected: GRIB decoding of regular lat/lon fields, geometry and
 * time keys, values get/set with requantisation, clone, message rewrite,
 * iterator and nearest APIs, key-not-found error codes used in logging.
 *
 * Input: argv[1] = data directory; a copy of regular_latlon_surface.grib2
 * (paramId 167/2t, 16x31 regular_ll, WMO scanning, 2008-02-06 12Z) is created
 * in cwd, exactly as the apps feed GRIBs to these tools.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"


/* like the GRIB_CHECK macro in the wdqms tools: log grib_get_error_message */

#define M_PI_         (3.14159265358979323846)
#define MISSING_VALUE 1e37 /* static double MISSING_VALUE = 1e37 in probability.c */

/* uv2json.c: the app renumbers param ids for its frontend */
static long map_param_id(long paramId)
{
    if (paramId == 167)
        return 2; /* 2t */
    if (paramId == 132)
        return 3; /* msl */
    return paramId;
}

int main(int argc, char** argv)
{
    const char* data_dir = argc > 1 ? argv[1] : ".";
    char path[4096];
    FILE* f;
    int err = 0;
    codes_handle *h, *h2;

    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", data_dir);
    f = fopen(path, "rb");
    CHECK(f != 0); /* input data must exist */

    /* ---- uv2json.c: iterate the file, read header keys, get all values ---- */
    h = codes_handle_new_from_file(0, f, PRODUCT_GRIB, &err);
    CHECK(h != 0);
    CHECK_ERR(err);
    fclose(f);

    {
        long ltmp;
        double dtmp;
        char refTime[1024];
        long year, month, day, hour, minute, second;

        /* protects the paramId key + app-side 167->2 mapping */
        CHECK(codes_get_long(h, "paramId", &ltmp) == 0);
        CHECK(map_param_id(ltmp) == 2);
        /* the app reads step/Ni/Nj/scanningMode/level as long */
        CHECK(codes_get_long(h, "step", &ltmp) == 0 && ltmp == 0);
        CHECK(codes_get_long(h, "Ni", &ltmp) == 0 && ltmp == 16);
        CHECK(codes_get_long(h, "Nj", &ltmp) == 0 && ltmp == 31);
        CHECK(codes_get_long(h, "scanningMode", &ltmp) == 0 && ltmp == 0);
        CHECK(codes_get_long(h, "level", &ltmp) == 0 && ltmp == 2);
        /* geometry as double */
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &dtmp) == 0 && dtmp == 60.);
        CHECK(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &dtmp) == 0 && dtmp == 0.);
        CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &dtmp) == 0 && dtmp == 0.);
        CHECK(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &dtmp) == 0 && dtmp == 30.);
        CHECK(codes_get_double(h, "iDirectionIncrementInDegrees", &dtmp) == 0 && dtmp == 2.);
        CHECK(codes_get_double(h, "jDirectionIncrementInDegrees", &dtmp) == 0 && dtmp == 2.);
        /* time keys used to build the ISO refTime string */
        CHECK(codes_get_long(h, "year", &year) == 0);
        CHECK(codes_get_long(h, "month", &month) == 0);
        CHECK(codes_get_long(h, "day", &day) == 0);
        CHECK(codes_get_long(h, "hour", &hour) == 0);
        CHECK(codes_get_long(h, "minute", &minute) == 0);
        CHECK(codes_get_long(h, "second", &second) == 0);
        snprintf(refTime, sizeof(refTime), "%ld-%02ld-%02ldT%02ld:%02ld:%02ld.000Z",
                 year, month, day, hour, minute, second);
        CHECK(strcmp(refTime, "2008-02-06T12:00:00.000Z") == 0);

        /* size + values fetched as in the tool */
        size_t size, count;
        double* values;
        CHECK(codes_get_size(h, "values", &size) == 0);
        CHECK(size == 16 * 31);
        values = (double*)malloc(size * sizeof(double));
        count = size;
        CHECK(codes_get_double_array(h, "values", values, &count) == 0);
        CHECK(count == size);
        /* surface temperatures in a plausible range (values decode stable) */
        CHECK(fabs(values[0] - 279.) < 1e-4);
        CHECK(fabs(values[size - 1] - 300.882) < 1e-3);
        {
            double mn = 1e300, mx = -1e300;
            size_t i;
            for (i = 0; i < size; i++) {
                if (values[i] < mn) mn = values[i];
                if (values[i] > mx) mx = values[i];
            }
            CHECK(mn > 260. && mn < 280.); /* min ~270.5 */
            CHECK(mx > 305. && mx < 320.); /* max ~311.1 */
        }
        free(values);
    }

    /* wdqms tools propagate/encode ecCodes error codes with grib_get_error_message;
     * reading an undefined key must keep returning NOT_FOUND (-10) */
    {
        long dummy = 0;
        err = codes_get_long(h, "nonexistentKeyForWdqms", &dummy);
        CHECK(err == GRIB_NOT_FOUND);
        CHECK(strlen(codes_get_error_message(GRIB_NOT_FOUND)) > 0);
    }

    /* ---- compute2.c style: two files read in lockstep, element-wise op ---- */
    {
        size_t n1, n2, c1, c2;
        double *v1, *v2;
        codes_handle* clone;

        /* probability.c/percentile.c count the fields first */
        f = fopen(path, "rb");
        int numfields = 0;
        CHECK(codes_count_in_file(0, f, &numfields) == 0);
        CHECK(numfields == 1);
        codes_handle* first = codes_handle_new_from_file(0, f, PRODUCT_GRIB, &err);
        fclose(f);
        CHECK(first != 0);
        /* the clone becomes the output field */
        clone = codes_handle_clone(first);
        CHECK(clone != 0);

        CHECK(codes_get_size(h, "values", &n1) == 0);
        CHECK(codes_get_size(first, "values", &n2) == 0);
        CHECK(n1 == n2);
        v1 = (double*)malloc(n1 * sizeof(double));
        v2 = (double*)malloc(n2 * sizeof(double));
        c1 = n1;
        c2 = n2;
        CHECK(codes_get_double_array(h, "values", v1, &c1) == 0);
        CHECK(codes_get_double_array(first, "values", v2, &c2) == 0);
        CHECK(c1 == c2 && c1 == n1);
        CHECK(v1[0] == v2[0]); /* same field read twice: arithmetic base */
        /* set constant u=10, v=-10 wind components from these handles */
        {
            size_t i;
            for (i = 0; i < n1; i++) {
                v1[i] = 10.0;
                v2[i] = -10.0;
            }
        }
        CHECK(codes_set_double_array(clone, "values", v1, n1) == 0);
        CHECK(codes_set_long(clone, "paramId", 131) == 0); /* u */
        CHECK(codes_set_long(h, "paramId", 132) == 0);     /* v (132->3 mapping in uv2json) */

        /* uv2json renumbering on the modified handle */
        {
            long pid;
            CHECK(codes_get_long(h, "paramId", &pid) == 0);
            CHECK(map_param_id(pid) == 3);
        }
        free(v1);
        free(v2);
        codes_handle_delete(first);

        /* write the u copy: probability.c rewrites the clone with 201255 */
        CHECK(codes_set_long(clone, "paramId", 201255) == 0);
        CHECK(codes_set_long(clone, "generatingProcessIdentifier", 255) == 0);
        {
            const void* buffer;
            size_t bufsize;
            CHECK(codes_get_message(clone, &buffer, &bufsize) == 0);
            snprintf(path, sizeof(path), "temp.wdqms_u.grib2");
            f = fopen(path, "wb");
            CHECK(f && fwrite(buffer, 1, bufsize, f) == bufsize);
            fclose(f);
        }
        /* percentile.c-style bitmap handling on the result */
        {
            long bitmap = 0;
            CHECK(codes_get_long(clone, "bitmapPresent", &bitmap) == 0);
            CHECK(bitmap == 0);
            CHECK(codes_set_double(clone, "missingValue", MISSING_VALUE) == 0);
            CHECK(codes_set_long(clone, "bitmapPresent", 1) == 0);
            CHECK(codes_set_double(clone, "missingValue", MISSING_VALUE) == 0);
            CHECK(codes_get_long(clone, "bitmapPresent", &bitmap) == 0 && bitmap == 1);
        }
        codes_handle_delete(clone);
    }

    /* ---- reread the written u file: message rewrite + requantisation ---- */
    snprintf(path, sizeof(path), "temp.wdqms_u.grib2");
    f = fopen(path, "rb");
    CHECK(f != 0);
    h2 = codes_handle_new_from_file(0, f, PRODUCT_GRIB, &err);
    fclose(f);
    CHECK(h2 != 0);
    {
        long ltmp;
        size_t size, count;
        double* values;
        CHECK(codes_get_long(h2, "paramId", &ltmp) == 0 && ltmp == 201255);
        CHECK(codes_get_long(h2, "generatingProcessIdentifier", &ltmp) == 0 && ltmp == 255);
        CHECK(codes_get_long(h2, "level", &ltmp) == 0 && ltmp == 2); /* preserved */
        CHECK(codes_get_size(h2, "values", &size) == 0 && size == 16 * 31);
        values = (double*)malloc(size * sizeof(double));
        count = size;
        CHECK(codes_get_double_array(h2, "values", values, &count) == 0);
        /* uv_2_dirspeed.c: speed=|u|, dir from atan2(-u,-v) with set values */
        CHECK(fabs(values[0] - 10.0) < 1e-6);
        CHECK(fabs(values[size - 1] - 10.0) < 1e-6);
        { /* dir value from uv_2_dirspeed.c with u=10,v=-10 */
            double dir = atan2(-10.0, 10.0) * 180. / M_PI_;
            if (dir < 0) dir += 360.;
            CHECK(fabs(dir - 315.0) < 1e-9);
        }
        free(values);
    }
    codes_handle_delete(h2);

    /* ---- eps_sea_state_wind_rose.c: walks an EPS file member by member,
     * reading step and perturbationNumber as long and checking member/step
     * ordering (tools/src/spotdb/eps_sea_state_wind_rose.c:295-315). The 2t
     * field above is not EPS (perturbationNumber is undefined on its PDT 0,
     * the tool never opens non-EPS fields here), so use a real EPS file. ---- */
    {
        FILE* ef;
        codes_handle* eh;
        long members = 0, prev_step = -1;
        snprintf(path, sizeof(path), "%s/small_ensemble.grib1", data_dir);
        ef = fopen(path, "rb");
        CHECK(ef != 0);
        while ((eh = codes_handle_new_from_file(0, ef, PRODUCT_GRIB, &err)) != 0) {
            long num = 0, stepv = 0;
            CHECK_ERR(err);
            CHECK(codes_get_long(eh, "step", &stepv) == 0 && stepv == 24);
            CHECK(codes_get_long(eh, "perturbationNumber", &num) == 0);
            CHECK(num == members + 1); /* members must arrive in order */
            if (members > 0)
                CHECK(stepv >= prev_step);
            prev_step = stepv;
            codes_handle_delete(eh);
            members++;
        }
        CHECK(err == 0 || err == CODES_END_OF_FILE);
        fclose(ef);
        CHECK(members == 5);
    }

    /* ---- gram_build.c: iterate all points ---- */
    {
        codes_iterator* iter = codes_grib_iterator_new(h, 0, &err);
        CHECK(iter != 0);
        CHECK_ERR(err);
        size_t npts = 0;
        double lat, lon, val;
        int rc;
        double firstLat = 0, firstLon = 0;
        while ((rc = codes_grib_iterator_next(iter, &lat, &lon, &val))) {
            if (npts == 0) {
                firstLat = lat;
                firstLon = lon;
            }
            CHECK(lat >= 0. && lat <= 60.);
            CHECK(lon >= 0. && lon <= 30.);
            npts++;
        }
        CHECK(rc == 0); /* clean end of iteration */
        CHECK(npts == 16 * 31);
        CHECK(firstLat == 60. && firstLon == 0.); /* WMO scanning, north-west start */
        codes_grib_iterator_delete(iter);
    }

    /* ---- gram_find.c: 4 nearest points on the geomask field ---- */
    {
        codes_nearest* nearest = codes_grib_nearest_new(h, &err);
        CHECK(nearest != 0);
        CHECK_ERR(err);
        double outlats[4] = { 0 }, outlons[4] = { 0 }, mvals[4] = { 0 }, distances[4] = { 0 };
        int indexes[4] = { 0 };
        size_t len = 4;
        CHECK(codes_grib_nearest_find(nearest, h, 30.5, 10.4, 0,
                                      outlats, outlons, mvals, distances, indexes, &len) == 0);
        CHECK(len == 4);
        CHECK(indexes[0] >= 0 && (size_t)indexes[0] < 16 * 31);
        CHECK(mvals[0] > 260. && mvals[0] < 320.);
        { /* nearest is on the 2 deg grid around the query point */
            size_t i;
            for (i = 0; i < 4; i++) {
                CHECK(fabs(outlats[i] * 1000 - floor(outlats[i] * 1000 + .5)) < 1e-6);
                CHECK(outlats[i] >= 28. && outlats[i] <= 32.);
                CHECK(outlons[i] >= 8. && outlons[i] <= 12.);
            }
        }
        codes_grib_nearest_delete(nearest);
    }

    codes_handle_delete(h);
    remove("temp.wdqms_u.grib2");
    printf("wdqms.cc OK\n");
    return 0;
}
