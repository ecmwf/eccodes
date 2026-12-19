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
 * Test for: skinnywms (https://github.com/ecmwf/skinnywms)
 *
 * skinnywms uses ecCodes directly through ctypes bindings to the C library
 * (skinnywms/grib_bindings/bindings.py: `dll = ctypes.CDLL("libeccodes.so")`,
 * calling the legacy `grib_*` C entry points, not the Python eccodes module).
 *
 * Replicated files (paths relative to the skinnywms repo root):
 *  - skinnywms/grib_bindings/bindings.py:
 *      grib_handle_new_from_file (CFile.next, line ~250), grib_handle_new_from_message_copy,
 *      grib_handle_delete, grib_keys_iterator_new/next/get_name/get_string/delete
 *      (grib_iterate, ALL_KEYS=0, e.g. namespace "mars"), grib_get_size, grib_get_long,
 *      grib_get_double, grib_get_string (1024-byte buffer), grib_get_long_array,
 *      grib_get_double_array, grib_get_native_type (grib_get dispatches through
 *      TYPE_GETTERS = (None, long, double, string, bytes)), grib_get_error_message,
 *      grib_get_gaussian_latitudes (allocates 2*N doubles).
 *  - skinnywms/grib_bindings/GribFile.py:
 *      GribFile.next() records ftell() before each handle (byte_offset used by Magics as
 *      grib_field_position/grib_file_address_mode="byte_offset"), GribFile.at_offset() does
 *      fseek(offset) and reads the field there again.
 *  - skinnywms/grib_bindings/GribField.py:
 *      GribField.__getitem__/__getattr__ -> grib_get (native type dispatch);
 *      grib_values(): grib_get_double_array("values") + bitmapPresent/missingValue -> NaN;
 *      grib_pl_array()/pl_array_size -> grib_get_long_array("pl"), grib_get_size("pl");
 *      RegularGG/ReducedGG.latitudes -> grib_get_gaussian_latitudes(N); RegularLL
 *      latitudes/longitudes via np.linspace(first,last,Nj|Ni); reduced_grid() lon=360*n/pl;
 *      GRID_TYPES dispatch on "gridType" (regular_ll/regular_gg/reduced_ll/reduced_gg/
 *      rotated_ll/lambert/space_view, anything else raises); assert scanningMode == 0;
 *      grib_get_keys_values(handle, "mars") for the MARS request and "mars.number" for
 *      ensemble members; grib_get_metadata() over a fixed key list that swallows missing
 *      keys (centre, channel, level, levelist, levtype, long_name, originatingCentre, param,
 *      paramId, parameterUnits, shortName, standard_name, type, units);
 *      step/stepUnits for valid_date; Ni/Nj/numberOfDataPoints geometry keys.
 *
 * The tests below exercise the same grib_* C API entry points, keys, data files and
 * code paths, and check concrete results (key values, sizes, decoded values).
 * Only public API is used (the grib_* names, as called by the app's ctypes bindings).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

/* Replicates bindings.grib_get(): dispatch on grib_get_native_type through TYPE_GETTERS.
 * Returns the native type (1=long, 2=double, 3=string) and fills the matching out value.
 * Any error from the underlying getter is returned in *err. */
static int skinny_get(codes_handle* h, const char* key, long* lval, double* dval,
                      char* sval, size_t sval_len, int* err)
{
    int ntype = 0;
    *err = grib_get_native_type(h, key, &ntype);
    if (*err)
        return ntype;
    *lval = 0;
    *dval = 0;
    sval[0] = '\0';
    if (ntype == GRIB_TYPE_LONG) {
        *err = grib_get_long(h, key, lval);
    }
    else if (ntype == GRIB_TYPE_DOUBLE) {
        *err = grib_get_double(h, key, dval);
    }
    else if (ntype == GRIB_TYPE_STRING) {
        size_t len = sval_len;
        *err = grib_get_string(h, key, sval, &len);
    }
    return ntype;
}

/* grib_get_metadata (GribField.metadata): fixed key list, missing keys are skipped */
static const char* const metadata_names[] = {
    "centre",
    "channel",
    "level",
    "levelist",
    "levtype",
    "long_name",
    "originatingCentre",
    "param",
    "paramId",
    "parameterUnits",
    "shortName",
    "standard_name",
    "type",
    "units",
};
#define METADATA_NAMES_COUNT (sizeof(metadata_names) / sizeof(metadata_names[0]))

/* GRID_TYPES keys from GribField.py */
static const char* const supported_grid_types[] = {
    "regular_ll",
    "regular_gg",
    "reduced_ll",
    "reduced_gg",
    "rotated_ll",
    "lambert",
    "space_view",
};

int main(int argc, char** argv)
{
    char path[4096];
    FILE* f;
    codes_handle* h = NULL;
    int err = 0;

    if (argc < 2) {
        fprintf(stderr, "usage: %s <data_dir>\n", argv[0]);
        return 1;
    }

    /*=====================================================================
     * GribFile iteration + byte offsets (GribFile.py next/at_offset)
     *=====================================================================*/
    snprintf(path, sizeof(path), "%s/small_ensemble.grib1", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);

    {
        long offsets[16];
        long numbers[16];
        int count = 0;
        long off;
        int i;

        while ((off = ftell(f), (h = grib_handle_new_from_file(NULL, f, &err)) != NULL)) {
            long num = 0;
            char sval[1024];
            double dval;
            long lval;

            CHECK(err == 0);
            CHECK(count < 16);
            /* GribField.__getitem__("mars.number"): ensemble member number */
            skinny_get(h, "mars.number", &lval, &dval, sval, sizeof(sval), &err);
            CHECK(err == 0);
            num = lval;

            offsets[count] = off;
            numbers[count] = num;
            count++;
            grib_handle_delete(h);
        }
        CHECK(err == 0);
        CHECK(count == 5); /* small_ensemble.grib1 has 5 ensemble members (pf type) */

        /* MARS request dict (GribField.mars_request -> grib_get_keys_values("mars")):
         * keys iterator with namespace "mars" must produce date/time/step/param/type */
        fpos_t pos0;
        CHECK(fgetpos(f, &pos0) == 0);
        CHECK(fseek(f, offsets[0], SEEK_SET) == 0);
        h = grib_handle_new_from_file(NULL, f, &err);
        CHECK(h != NULL && err == 0);
        {
            grib_keys_iterator* ki = grib_keys_iterator_new(h, GRIB_KEYS_ITERATOR_ALL_KEYS, "mars");
            const char* found_date = NULL;
            const char* found_type = NULL;
            const char* found_stream = NULL;
            char vbuf[1024];
            CHECK(ki != NULL);
            while (grib_keys_iterator_next(ki)) {
                const char* name = grib_keys_iterator_get_name(ki);
                size_t len = sizeof(vbuf);
                CHECK(grib_keys_iterator_get_string(ki, vbuf, &len) == 0);
                if (strcmp(name, "date") == 0) {
                    found_date = "date";
                    CHECK(strcmp(vbuf, "20090130") == 0);
                }
                else if (strcmp(name, "type") == 0) {
                    found_type = "type";
                    CHECK(strcmp(vbuf, "pf") == 0);
                }
                else if (strcmp(name, "stream") == 0) {
                    found_stream = "stream";
                    CHECK(strcmp(vbuf, "enfo") == 0);
                }
            }
            CHECK(found_date && found_type && found_stream);
            grib_keys_iterator_delete(ki);
        }
        grib_handle_delete(h);

        /* GribFile.at_offset(offset): fseek back and re-read the same field.
         * The byte offsets recorded during iteration must address the same fields. */
        for (i = 1; i < count; i++) {
            long lval;
            double dval;
            char sval[1024];
            CHECK(offsets[i] > offsets[i - 1]);
            CHECK(fseek(f, offsets[i], SEEK_SET) == 0);
            h = grib_handle_new_from_file(NULL, f, &err);
            CHECK(h != NULL && err == 0);
            skinny_get(h, "mars.number", &lval, &dval, sval, sizeof(sval), &err);
            CHECK(err == 0);
            CHECK(lval == numbers[i]); /* at_offset returns the same ensemble member */
            grib_handle_delete(h);
        }
        /* offsets[i] == numbers[i] - 1 for this file (members are 1..5 in order) */
        for (i = 0; i < count; i++)
            CHECK(numbers[i] == i + 1);
        CHECK(fsetpos(f, &pos0) == 0);
    }
    fclose(f);

    /*=====================================================================
     * grib_get_metadata + native type dispatch (GribField.metadata)
     *=====================================================================*/
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib1", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    h = grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL && err == 0);

    {
        size_t found = 0;
        size_t i;
        for (i = 0; i < METADATA_NAMES_COUNT; i++) {
            long lval;
            double dval;
            char sval[1024];
            int ntype = skinny_get(h, metadata_names[i], &lval, &dval, sval, sizeof(sval), &err);
            if (err) {
                /* grib_get_metadata swallows keys missing in the file:
                 * e.g. "channel"/"levelist" do not exist in this surface field */
                const char* msg = grib_get_error_message(err);
                CHECK(msg != NULL && msg[0] != '\0');
                continue;
            }
            found++;
            CHECK(ntype == GRIB_TYPE_LONG || ntype == GRIB_TYPE_DOUBLE || ntype == GRIB_TYPE_STRING);
        }
        CHECK(found == 10); /* 4 of the 14 metadata keys are missing here */

        /* Concrete values seen by the app's metadata dict */
        {
            long lval = 0;
            double dval = 0;
            char sval[1024];
            CHECK(skinny_get(h, "shortName", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
            CHECK(err == 0 && strcmp(sval, "2t") == 0);
            CHECK(skinny_get(h, "units", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
            CHECK(err == 0 && strcmp(sval, "K") == 0);
            CHECK(skinny_get(h, "centre", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
            CHECK(err == 0 && strcmp(sval, "ecmf") == 0);
            CHECK(skinny_get(h, "param", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
            CHECK(err == 0 && strcmp(sval, "167.128") == 0);
            CHECK(skinny_get(h, "paramId", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_LONG);
            CHECK(err == 0 && lval == 167);
            CHECK(skinny_get(h, "levtype", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
            CHECK(err == 0 && strcmp(sval, "sfc") == 0); /* SingleLevel branch */
            CHECK(skinny_get(h, "type", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
            CHECK(err == 0 && strcmp(sval, "an") == 0);
            CHECK(skinny_get(h, "parameterUnits", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
            CHECK(err == 0 && strcmp(sval, "K") == 0);

            /* Native types as seen by TYPE_GETTERS dispatch (bindings.grib_get_native_type) */
            {
                int ntmp = 0;
                CHECK(grib_get_native_type(h, "paramId", &ntmp) == 0 && ntmp == GRIB_TYPE_LONG);
                CHECK(grib_get_native_type(h, "shortName", &ntmp) == 0 && ntmp == GRIB_TYPE_STRING);
                CHECK(grib_get_native_type(h, "latitudeOfFirstGridPointInDegrees", &ntmp) == 0 && ntmp == GRIB_TYPE_DOUBLE);
            }
        }

        /* Date/time/step for GribField.base_date/valid_date/get_timedelta */
        {
            long lval = 0;
            double dval = 0;
            char sval[1024];
            int nt;
            nt = skinny_get(h, "date", &lval, &dval, sval, sizeof(sval), &err);
            CHECK(nt == GRIB_TYPE_LONG && err == 0 && lval == 20080206);
            nt = skinny_get(h, "time", &lval, &dval, sval, sizeof(sval), &err);
            CHECK(nt == GRIB_TYPE_LONG && err == 0 && lval == 1200); /* 12:00 UTC */
            nt = skinny_get(h, "step", &lval, &dval, sval, sizeof(sval), &err);
            CHECK(nt == GRIB_TYPE_LONG && err == 0 && lval == 0);
            nt = skinny_get(h, "stepUnits", &lval, &dval, sval, sizeof(sval), &err);
            CHECK(nt == GRIB_TYPE_LONG && err == 0 && lval == 1); /* get_timedelta: hours */
            nt = skinny_get(h, "scanningMode", &lval, &dval, sval, sizeof(sval), &err);
            CHECK(nt == GRIB_TYPE_LONG && err == 0 && lval == 0); /* Regular.array assert */
        }

        /* RegularLL geometry + linspace latitudes/longitudes (RegularLL.coordinates) */
        {
            long Ni = 0, Nj = 0, ndp = 0;
            double lat1 = 0, lat2 = 0, lon1 = 0, lon2 = 0;
            long lval;
            double* lats;
            double* lons;
            int i;

            CHECK(grib_get_long(h, "Ni", &Ni) == 0 && Ni == 16);
            CHECK(grib_get_long(h, "Nj", &Nj) == 0 && Nj == 31);
            CHECK(grib_get_long(h, "numberOfDataPoints", &ndp) == 0 && ndp == 496);
            CHECK(grib_get_double(h, "latitudeOfFirstGridPointInDegrees", &lat1) == 0);
            CHECK(grib_get_double(h, "latitudeOfLastGridPointInDegrees", &lat2) == 0);
            CHECK(grib_get_double(h, "longitudeOfFirstGridPointInDegrees", &lon1) == 0);
            CHECK(grib_get_double(h, "longitudeOfLastGridPointInDegrees", &lon2) == 0);
            CHECK(fabs(lat1 - 60.0) < 1e-9);

            /* np.linspace(lat1, lat2, Nj) */
            lats = (double*)malloc(Nj * sizeof(double));
            CHECK(lats != NULL);
            for (i = 0; i < Nj; i++)
                lats[i] = lat1 + (lat2 - lat1) * i / (double)(Nj - 1);
            CHECK(fabs(lats[0] - lat1) < 1e-12 && fabs(lats[Nj - 1] - lat2) < 1e-12);
            CHECK(lat1 > lat2 && lats[1] < lats[0]); /* scanningMode == 0: north to south */
            free(lats);

            /* np.linspace(lon1, lon2, Ni) */
            lons = (double*)malloc(Ni * sizeof(double));
            CHECK(lons != NULL);
            for (i = 0; i < Ni; i++)
                lons[i] = lon1 + (lon2 - lon1) * i / (double)(Ni - 1);
            CHECK(fabs(lons[Ni - 1] - lon2) < 1e-12);
            free(lons);

            /* "N" (Gaussian) does not exist on a lat/lon grid */
            CHECK(grib_get_long(h, "N", &lval) != 0);

            /* GribField.values: grib_get_double_array("values") */
            {
                size_t n = 0;
                double* values;
                double vmin, vmax;
                CHECK(grib_get_size(h, "values", &n) == 0);
                CHECK(n == (size_t)ndp); /* values size == numberOfDataPoints */
                values = (double*)malloc(n * sizeof(double));
                CHECK(values != NULL);
                CHECK(grib_get_double_array(h, "values", values, &n) == 0);
                CHECK(fabs(values[0] - 279.0) < 1e-3); /* app plots these values */
                CHECK(fabs(values[n - 1] - 300.881836) < 1e-3);
                vmin = vmax = values[0];
                for (i = 1; i < (int)n; i++) {
                    if (values[i] < vmin) vmin = values[i];
                    if (values[i] > vmax) vmax = values[i];
                }
                CHECK(fabs(vmin - 270.466797) < 1e-3);
                CHECK(fabs(vmax - 311.098633) < 1e-3);
                free(values);
            }
        }
    }

    /*=====================================================================
     * grib_handle_new_from_message_copy (bindings.py, CFile.next_grib path)
     *=====================================================================*/
    {
        const void* buf = NULL;
        size_t size = 0;
        codes_handle* copy = NULL;
        long paramId = 0;
        size_t n = 0, n2 = 0;
        double v0 = 0, v0c = 0;
        double* values;

        CHECK(grib_get_message(h, &buf, &size) == 0);
        CHECK(buf != NULL && size > 0);
        copy = grib_handle_new_from_message_copy(NULL, buf, size);
        CHECK(copy != NULL);
        CHECK(grib_get_long(copy, "paramId", &paramId) == 0 && paramId == 167);
        CHECK(grib_get_size(h, "values", &n) == 0);
        CHECK(grib_get_size(copy, "values", &n2) == 0 && n2 == n);
        values = (double*)malloc(n * sizeof(double));
        CHECK(values != NULL);
        CHECK(grib_get_double_array(h, "values", values, &n) == 0);
        v0 = values[0];
        CHECK(grib_get_double_array(copy, "values", values, &n) == 0);
        v0c = values[0];
        CHECK(fabs(v0 - v0c) < 1e-12); /* message copy decodes identically */
        free(values);
        grib_handle_delete(copy);
    }
    grib_handle_delete(h);
    fclose(f);

    /*=====================================================================
     * RegularGG: grib_get_gaussian_latitudes (RegularGG.latitudes)
     *=====================================================================*/
    snprintf(path, sizeof(path), "%s/regular_gaussian_surface.grib1", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    h = grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL && err == 0);
    {
        long N = 0, Ni = 0, Nj = 0, ndp = 0;
        double* lats;
        int i;
        size_t n = 0;
        double* values;

        CHECK(grib_get_long(h, "N", &N) == 0 && N == 32);
        CHECK(grib_get_long(h, "Ni", &Ni) == 0 && Ni == 128);
        CHECK(grib_get_long(h, "Nj", &Nj) == 0 && Nj == 64);
        CHECK(grib_get_long(h, "numberOfDataPoints", &ndp) == 0 && ndp == 8192);

        /* bindings.grib_get_gaussian_latitudes allocates np.empty((N*2,)) doubles */
        lats = (double*)malloc(2 * N * sizeof(double));
        CHECK(lats != NULL);
        CHECK(grib_get_gaussian_latitudes(N, lats) == 0);
        CHECK(fabs(lats[0] - 87.863799) < 1e-5);
        CHECK(fabs(lats[2 * N - 1] + 87.863799) < 1e-5);
        for (i = 0; i < 2 * N; i++) {
            CHECK(fabs(lats[i] + lats[2 * N - 1 - i]) < 1e-9); /* symmetric */
            if (i > 0)
                CHECK(lats[i] < lats[i - 1]); /* descending */
        }
        free(lats);

        CHECK(grib_get_size(h, "values", &n) == 0 && n == (size_t)ndp);
        values = (double*)malloc(n * sizeof(double));
        CHECK(values != NULL);
        CHECK(grib_get_double_array(h, "values", values, &n) == 0);
        CHECK(fabs(values[0] - 245.524796) < 1e-5);
        CHECK(fabs(values[n - 1] - 236.634171) < 1e-5);
        free(values);
    }
    grib_handle_delete(h);
    fclose(f);

    /*=====================================================================
     * ReducedGG: pl array + reduced_grid lon generation (Reduced.coordinates)
     *=====================================================================*/
    snprintf(path, sizeof(path), "%s/reduced_gaussian_surface.grib1", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    h = grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL && err == 0);
    {
        size_t pl_size = 0, n = 0;
        long* pl;
        long sum = 0, ndp = 0, N = 0;
        size_t i;
        double* values;

        CHECK(grib_get_long(h, "N", &N) == 0 && N == 32); /* Gaussian N */
        CHECK(grib_get_size(h, "pl", &pl_size) == 0);     /* pl_array_size */
        CHECK(pl_size == 64);                             /* Nj latitude rows */
        pl = (long*)malloc(pl_size * sizeof(long));
        CHECK(pl != NULL);
        CHECK(grib_get_long_array(h, "pl", pl, &pl_size) == 0);
        CHECK(pl[0] == 20 && pl[1] == 27 && pl[pl_size - 1] == 20);
        for (i = 0; i < pl_size; i++)
            sum += pl[i];
        CHECK(grib_get_long(h, "numberOfDataPoints", &ndp) == 0);
        CHECK(sum == ndp); /* sum(pl) == numberOfDataPoints */

        /* reduced_grid(): lon = 360.0 * n / pl for the first row (pl == 20) */
        CHECK(fabs(360.0 * 1 / (double)pl[0] - 18.0) < 1e-12);

        /* On reduced grids "Ni" is missing but grib_get_long returns
         * GRIB_MISSING_LONG with no error (what the app's cache_key sees) */
        {
            long Ni = 0;
            CHECK(grib_get_long(h, "Ni", &Ni) == 0);
            CHECK(Ni == (long)GRIB_MISSING_LONG);
        }

        CHECK(grib_get_size(h, "values", &n) == 0 && n == (size_t)ndp);
        values = (double*)malloc(n * sizeof(double));
        CHECK(values != NULL);
        CHECK(grib_get_double_array(h, "values", values, &n) == 0);
        CHECK(fabs(values[0] - 245.533463) < 1e-5);
        CHECK(fabs(values[n - 1] - 236.681900) < 1e-5);
        free(values);
        free(pl);
    }
    grib_handle_delete(h);
    fclose(f);

    /*=====================================================================
     * grib_values bitmap handling (GribField.values): missing -> NaN
     *=====================================================================*/
    snprintf(path, sizeof(path), "%s/simple_bitmap.grib", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    h = grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL && err == 0);
    {
        long bitmapPresent = 0, numberOfMissing = 0;
        double missingValue = 0;
        size_t n = 0;
        double* values;
        size_t nmissing = 0;
        size_t i;

        CHECK(grib_get_long(h, "bitmapPresent", &bitmapPresent) == 0 && bitmapPresent == 1);
        CHECK(grib_get_long(h, "numberOfMissing", &numberOfMissing) == 0);
        CHECK(grib_get_double(h, "missingValue", &missingValue) == 0);
        CHECK(grib_get_size(h, "values", &n) == 0);
        values = (double*)malloc(n * sizeof(double));
        CHECK(values != NULL);
        CHECK(grib_get_double_array(h, "values", values, &n) == 0);
        /* app: array[array == missingValue] = np.nan -> those become NaN */
        for (i = 0; i < n; i++) {
            if (values[i] == missingValue)
                values[i] = NAN;
            if (isnan(values[i]))
                nmissing++;
        }
        CHECK(nmissing == (size_t)numberOfMissing && nmissing == 5965);
        free(values);
    }
    grib_handle_delete(h);
    fclose(f);

    /*=====================================================================
     * GRIB2 + PressureLevel branch (multi.grib2, levelist on isobaric surface)
     *=====================================================================*/
    snprintf(path, sizeof(path), "%s/multi.grib2", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    h = grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL && err == 0);
    {
        long levelist = 0;
        char sval[1024];
        double dval = 0;
        long lval = 0;
        CHECK(grib_get_long(h, "levelist", &levelist) == 0 && levelist == 100);
        CHECK(skinny_get(h, "levtype", &lval, &dval, sval, sizeof(sval), &err) == GRIB_TYPE_STRING);
        CHECK(err == 0 && strcmp(sval, "pl") == 0); /* PressureLevel branch */
        CHECK(grib_get_long(h, "step", &lval) == 0 && lval == 6);
    }
    grib_handle_delete(h);
    fclose(f);

    /*=====================================================================
     * Unsupported grid type (GribField.__init__ raises for e.g. rotated_ll)
     *=====================================================================*/
    snprintf(path, sizeof(path), "%s/timeRangeIndicator_5.grib", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    h = grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL && err == 0);
    {
        char sval[1024];
        long lval = 0;
        int i, supported = 0;
        size_t len = sizeof(sval);
        CHECK(grib_get_string(h, "gridType", sval, &len) == 0);
        CHECK(strcmp(sval, "rotated_ll") == 0);
        for (i = 0; i < (int)(sizeof(supported_grid_types) / sizeof(supported_grid_types[0])); i++)
            if (strcmp(sval, supported_grid_types[i]) == 0)
                supported = 1;
        /* rotated_ll IS in GRID_TYPES (mapped to RegularLL), but Regular.array
         * asserts grib.scanningMode == 0, which fails for this field -> error path */
        CHECK(supported); /* gridType dispatch finds rotated_ll -> RegularLL */
        /* This field has scanningMode != 0: RegularLL.array's
         * `assert grib.scanningMode == 0` trips -> GribField.array fails */
        CHECK(grib_get_long(h, "scanningMode", &lval) == 0 && lval == 64);
    }
    grib_handle_delete(h);
    fclose(f);

    return 0;
}
