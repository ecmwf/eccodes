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
 * climetlab (https://github.com/ecmwf/climetlab) - Python application.
 *
 * The climetlab GRIB reader/writer is a thin object-oriented layer on top of the
 * eccodes Python bindings, so its calls are replicated here with their C
 * equivalents.
 *
 * Replicated call sites (paths relative to the repo root):
 *  - src/climetlab/readers/grib/codes.py
 *      CodesHandle.from_sample                -> codes_new_from_samples(name, CODES_PRODUCT_GRIB)
 *                                                 ("regular_ll_pl_grib1", also at import time)
 *                                                 [C: codes_grib_handle_new_from_samples]
 *      CodesReader.at_offset                  -> codes_new_from_file(CODES_PRODUCT_GRIB)
 *                                                 after an explicit seek to a message offset
 *                                                 [C: codes_handle_new_from_file]
 *      CodesHandle.get / get_long/get_string/get_double
 *                                             -> codes_get_size + codes_get_long/double/string/array,
 *                                                 codes_get_values -> codes_get_double_array;
 *                                                 KeyValueNotFoundError -> CODES_NOT_FOUND
 *      CodesHandle.get("md5GridSection")      -> pin shapeOfTheEarth=255 around the computed key
 *      CodesHandle.get_data                   -> codes_grib_get_data
 *      CodesHandle.as_mars                    -> codes_keys_iterator_new(h,0,"mars") / _next /
 *                                                 get_name / _delete; key "param" read as shortName
 *      CodesHandle.clone                      -> codes_clone
 *      CodesHandle.set_values                 -> codes_set_double_array("values") +
 *                                                 codes_set_long("generatingProcessIdentifier",255)
 *      GribField.offset                       -> codes_get_long(h, "offset")  (codes.py:404,
 *                                                 parsing.py:94)
 *  - src/climetlab/readers/grib/output.py (line ~324)
 *                                             -> max(codes_get_gaussian_latitudes(N)) gives the
 *                                                 bounding box: latitudeOfFirstGridPointInDegrees
 *  - src/climetlab/sources/climetlab_testing.py:generate_grib
 *                                             -> one handle from a file, codes_set the requested
 *                                                 keys, codes_write several fields to one file
 *
 * No ecCodes tools and no Fortran are used by this repository.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

/* CodesHandle.get_long(name): None when the key is not found
 * (KeyValueNotFoundError -> CODES_NOT_FOUND) or when it holds the GRIB
 * missing-value sentinel 2147483647, which the app maps to None
 * (codes.py:62 missing_is_none). */
static void get_long(codes_handle* h, const char* name, long* value, int* found)
{
    int err = codes_get_long(h, name, value);
    *found = (err == CODES_SUCCESS && *value != 2147483647);
}

/* CodesHandle.get_string(name): None when the key is not found */
static void get_string(codes_handle* h, const char* name, char* buf, size_t size, int* found)
{
    size_t len = size;
    int err = codes_get_string(h, name, buf, &len);
    *found = (err == CODES_SUCCESS);
    buf[size - 1] = '\0';
}

/* CodesHandle.get(name): the binding dispatches on the native type; arrays go
 * to codes_get_array. Here only the scalar paths are needed (see "values" below
 * for the array path). */
static int get_scalar(codes_handle* h, const char* name, double* scalar)
{
    int type = 0;
    int err = codes_get_native_type(h, name, &type);
    if (err != CODES_SUCCESS)
        return err;
    if (type == CODES_TYPE_LONG) {
        long l = 0;
        err = codes_get_long(h, name, &l);
        if (err == CODES_SUCCESS)
            *scalar = (double)l;
        return err;
    }
    if (type == CODES_TYPE_DOUBLE)
        return codes_get_double(h, name, scalar);
    if (type == CODES_TYPE_STRING) {
        char buf[256];
        size_t len = sizeof(buf);
        err = codes_get_string(h, name, buf, &len);
        if (err == CODES_SUCCESS)
            *scalar = atof(buf);
        return err;
    }
    return CODES_WRONG_TYPE;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);
    const char* data_dir = argv[1];
    char path[4096];
    int err = 0;
    int found = 0;

    CHECK(snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib1", data_dir) < (int)sizeof(path));

    /* ------------------------------------------------------------------
     * CodesHandle.from_sample("regular_ll_pl_grib1"): climetlab builds
     * output GRIBs from sample templates (also done at import time,
     * codes.py:124). The grib1 sample must stay a GRIB 1 message.
     * ------------------------------------------------------------------ */
    {
        codes_handle* sample = codes_grib_handle_new_from_samples(NULL, "regular_ll_pl_grib1");
        CHECK(sample != NULL);
        long edition = -1;
        CHECK(codes_get_long(sample, "edition", &edition) == CODES_SUCCESS);
        CHECK_EQ(edition, 1);
        /* CodesHandle.get() dispatches on the native type */
        double ni = 0;
        CHECK(get_scalar(sample, "Ni", &ni) == CODES_SUCCESS);
        CHECK_EQ(ni, 16);
        /* output fields are adjusted by setting keys on the sample */
        CHECK(codes_set_double(sample, "latitudeOfFirstGridPointInDegrees", 90.0) == CODES_SUCCESS);
        double lat = 0;
        CHECK(codes_get_double(sample, "latitudeOfFirstGridPointInDegrees", &lat) == CODES_SUCCESS);
        CHECK_CLOSE(lat, 90.0, 1e-9);
        codes_handle_delete(sample);
    }

    /* ------------------------------------------------------------------
     * CodesReader.at_offset / GribField: read a field from a file and
     * read its metadata with the typed getters used by CodesHandle.
     * ------------------------------------------------------------------ */
    {
        FILE* f = fopen(path, "rb");
        CHECK(f != NULL);
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(h != NULL);
        CHECK(err == CODES_SUCCESS);

        /* GribField.param / shortName : CodesHandle.get (codes.py:158) */
        char shortName[64];
        get_string(h, "shortName", shortName, sizeof(shortName), &found);
        CHECK(found);
        CHECK(strcmp(shortName, "2t") == 0);

        /* GribField.shape : (Nj, Ni) for a regular lat/lon grid */
        long Ni = 0, Nj = 0;
        get_long(h, "Ni", &Ni, &found);
        CHECK(found);
        get_long(h, "Nj", &Nj, &found);
        CHECK(found);
        CHECK_EQ(Ni, 16);
        CHECK_EQ(Nj, 31);

        /* CodesHandle.get("values") -> codes_get_values, size Ni*Nj */
        size_t size = 0;
        CHECK(codes_get_size(h, "values", &size) == CODES_SUCCESS);
        CHECK_EQ(size, (size_t)(Ni * Nj));
        double* values = (double*)malloc(size * sizeof(double));
        CHECK(values != NULL);
        CHECK(codes_get_double_array(h, "values", values, &size) == CODES_SUCCESS);
        CHECK_EQ(size, (size_t)(Ni * Nj));
        /* 2t is a temperature: the decoded values must be in a plausible range */
        CHECK(values[0] > 200.0 && values[0] < 340.0);
        free(values);

        /* GribField.offset / field["_offset"] (codes.py:404, parsing.py:94):
         * the "offset" key must be the byte offset of the message in the file */
        long offset = -1;
        CHECK(codes_get_long(h, "offset", &offset) == CODES_SUCCESS);
        CHECK_EQ(offset, 0);

        /* CodesHandle.get_double / get_long for geolocation and date keys */
        double latFirst = 0;
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &latFirst) == CODES_SUCCESS);
        long date = 0;
        CHECK(codes_get_long(h, "dataDate", &date) == CODES_SUCCESS);
        CHECK(latFirst > -90.0 && latFirst < 90.0);
        CHECK_EQ(date, 20080206);

        /* CodesHandle.get_data -> codes_grib_get_data, used by the pandas and
         * tensorflow exporters (codes.py:220) */
        {
            size_t n = 0;
            CHECK(codes_get_size(h, "values", &n) == CODES_SUCCESS);
            double* lats = (double*)malloc(n * sizeof(double));
            double* lons = (double*)malloc(n * sizeof(double));
            double* vals = (double*)malloc(n * sizeof(double));
            CHECK(lats && lons && vals);
            CHECK(codes_grib_get_data(h, lats, lons, vals) == CODES_SUCCESS);
            /* the app uses these latitudes to build the (Ni, Nj) array shape */
            CHECK_CLOSE(lats[0], latFirst, 1e-6);
            CHECK(lats[n - 1] < lats[0]); /* north to south */
            free(lats);
            free(lons);
            free(vals);
        }

        /* CodesHandle.as_mars (codes.py:221): keys iterator on the "mars"
         * namespace; for key "param" the app reads shortName instead
         * (as_mars(param="shortName")); missing keys would map to None. */
        {
            codes_keys_iterator* it = codes_keys_iterator_new(h, 0, "mars");
            CHECK(it != NULL);
            int n_mars = 0;
            int has_class = 0, has_expver = 0;
            while (codes_keys_iterator_next(it)) {
                const char* key = codes_keys_iterator_get_name(it);
                CHECK(key != NULL);
                char value[256];
                size_t len = sizeof(value);
                if (strcmp(key, "param") == 0)
                    CHECK(codes_get_string(h, "shortName", value, &len) == CODES_SUCCESS);
                else
                    CHECK(codes_get_string(h, key, value, &len) == CODES_SUCCESS);
                ++n_mars;
                if (strcmp(key, "class") == 0 && strcmp(value, "od") == 0)
                    has_class = 1;
                if (strcmp(key, "expver") == 0 && strcmp(value, "0001") == 0)
                    has_expver = 1;
            }
            codes_keys_iterator_delete(it);
            /* MARS metadata shipped in the message must still be iterated */
            CHECK(n_mars > 0);
            CHECK(has_class && has_expver);
        }

        /* CodesHandle.get("md5GridSection") (codes.py:163): the shapeOfTheEarth
         * hack - the app pins shapeOfTheEarth to 255 around the computed key so
         * that grids differing only by that (inconsistent) key get the same
         * md5, then restores the saved value. */
        {
            long shape = -1;
            CHECK(codes_get_long(h, "shapeOfTheEarth", &shape) == CODES_SUCCESS);
            CHECK_ERR(codes_set_long(h, "shapeOfTheEarth", 255));
            char md5[64];
            size_t len = sizeof(md5);
            CHECK(codes_get_string(h, "md5GridSection", md5, &len) == CODES_SUCCESS);
            CHECK_EQ(strlen(md5), 32);
            CHECK_ERR(codes_set_long(h, "shapeOfTheEarth", shape));
            long shape2 = -1;
            CHECK(codes_get_long(h, "shapeOfTheEarth", &shape2) == CODES_SUCCESS);
            CHECK_EQ(shape2, shape);
            /* pinning 255 again gives the app's stable, reproducible value */
            CHECK_ERR(codes_set_long(h, "shapeOfTheEarth", 255));
            char md5b[64];
            len = sizeof(md5b);
            CHECK(codes_get_string(h, "md5GridSection", md5b, &len) == CODES_SUCCESS);
            CHECK(strcmp(md5, md5b) == 0);
        }

        /* CodesHandle.get: a missing key raises KeyValueNotFoundError and the
         * app maps it to None, i.e. the typed getters must report
         * CODES_NOT_FOUND (GribField.shape falls back to numberOfDataPoints
         * when Nj/Ni are absent) */
        {
            long value = 0;
            CHECK(codes_get_long(h, "thisKeyDoesNotExist", &value) == CODES_NOT_FOUND);
            size_t size_missing = 0;
            CHECK(codes_get_size(h, "thisKeyDoesNotExist", &size_missing) == CODES_NOT_FOUND);
        }

        /* CodesHandle.clone + set_values (codes.py:234,237): only cloned
         * handles are modified, and set_values stamps
         * generatingProcessIdentifier=255 ("unknown") on the GRIB */
        {
            codes_handle* c = codes_handle_clone(h);
            CHECK(c != NULL);
            size_t n = (size_t)(Ni * Nj);
            double* new_values = (double*)malloc(n * sizeof(double));
            CHECK(new_values != NULL);
            for (size_t i = 0; i < n; ++i)
                new_values[i] = 300.0 + (double)i;
            CHECK(codes_set_double_array(c, "values", new_values, n) == CODES_SUCCESS);
            CHECK(codes_set_long(c, "generatingProcessIdentifier", 255) == CODES_SUCCESS);

            /* CodesHandle.save / write -> codes_get_message + fwrite
             * (codes.py:281 codes_write, output.py write()) */
            const void* msg = NULL;
            size_t msg_len = 0;
            CHECK(codes_get_message(c, &msg, &msg_len) == CODES_SUCCESS);
            CHECK(msg != NULL && msg_len > 120);
            FILE* g = fopen("climetlab_clone.grib1", "wb");
            CHECK(g != NULL);
            CHECK(fwrite(msg, 1, msg_len, g) == msg_len);
            fclose(g);

            /* re-read what the app wrote: values and the modified metadata
             * must survive the round-trip */
            g = fopen("climetlab_clone.grib1", "rb");
            CHECK(g != NULL);
            codes_handle* r = codes_handle_new_from_file(NULL, g, PRODUCT_GRIB, &err);
            fclose(g);
            CHECK(r != NULL);
            double* read_back = (double*)malloc(n * sizeof(double));
            CHECK(read_back != NULL);
            size_t rn = n;
            CHECK(codes_get_double_array(r, "values", read_back, &rn) == CODES_SUCCESS);
            CHECK_EQ(rn, n);
            CHECK_CLOSE(read_back[0], 300.0, 1e-4);
            CHECK_CLOSE(read_back[n - 1], 300.0 + (double)(n - 1), 1e-2);
            long gen = 0;
            CHECK(codes_get_long(r, "generatingProcessIdentifier", &gen) == CODES_SUCCESS);
            CHECK_EQ(gen, 255);
            free(read_back);
            free(new_values);
            codes_handle_delete(r);
            /* more CodesHandle.set usage on the cloned handle */
            CHECK(codes_set_double(c, "latitudeOfFirstGridPointInDegrees", 89.5) == CODES_SUCCESS);
            size_t slen = strlen("skt");
            CHECK(codes_set_string(c, "shortName", "skt", &slen) == CODES_SUCCESS);
            CHECK(codes_set_long(c, "level", 3) == CODES_SUCCESS);
            codes_handle_delete(c);
        }

        codes_handle_delete(h);

        /* GribField.values : a bitmap makes the missing points decode to
         * missingValue; the app turns those points into NaN (parsing.py). */
        {
            char bpath[4096];
            snprintf(bpath, sizeof(bpath), "%s/gen_bitmap.grib", data_dir);
            FILE* f = fopen(bpath, "rb");
            CHECK(f != NULL);
            codes_handle* hb = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
            fclose(f);
            CHECK(hb != NULL);
            long bitmap = 0;
            CHECK(codes_get_long(hb, "bitmapPresent", &bitmap) == CODES_SUCCESS);
            CHECK_EQ(bitmap, 1);
            double missing = 0;
            CHECK(codes_get_double(hb, "missingValue", &missing) == CODES_SUCCESS);
            size_t n = 0;
            CHECK(codes_get_size(hb, "values", &n) == CODES_SUCCESS);
            double* v = (double*)malloc(n * sizeof(double));
            CHECK(v != NULL);
            CHECK(codes_get_double_array(hb, "values", v, &n) == CODES_SUCCESS);
            int n_missing = 0;
            for (size_t i = 0; i < n; ++i)
                if (v[i] == missing)
                    ++n_missing;
            /* the app turns those points into NaN: there must be some */
            CHECK(n_missing > 0);
            free(v);
            codes_handle_delete(hb);
        }
    }

    /* ------------------------------------------------------------------
     * GribField.shape on a reduced Gaussian grid (codes.py:441 area): Ni is
     * missing so CodesHandle.get_long returns None and the app falls back
     * to numberOfDataPoints; Nj is the number of Gaussian latitudes.
     * ------------------------------------------------------------------ */
    {
        char gpath[4096];
        snprintf(gpath, sizeof(gpath), "%s/reduced_gaussian_pressure_level.grib1", data_dir);
        FILE* f = fopen(gpath, "rb");
        CHECK(f != NULL);
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        fclose(f);
        CHECK(h != NULL);
        long value = 0;
        get_long(h, "Ni", &value, &found);
        CHECK(!found); /* CodesHandle.get_long -> None */
        long Nj = 0, np = 0;
        get_long(h, "Nj", &Nj, &found);
        CHECK(found);
        CHECK(codes_get_long(h, "numberOfDataPoints", &np) == CODES_SUCCESS);
        CHECK_EQ(Nj, 64);
        CHECK_EQ(np, 6114);
        codes_handle_delete(h);
    }

    /* ------------------------------------------------------------------
     * src/climetlab/readers/grib/output.py (line ~324): the bounding box of
     * a Gaussian output grid is max(codes_get_gaussian_latitudes(N)); the
     * writer then sets latitudeOfFirstGridPointInDegrees=bbox,
     * latitudeOfLastGridPointInDegrees=-bbox,
     * longitudeOfFirstGridPointInDegrees=0 and N on the handle built from
     * the sample, fills "values" and writes the message.
     * ------------------------------------------------------------------ */
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_gg_sfc_grib2");
        CHECK(h != NULL);
        long N = 0, npts = 0;
        double latFirst = 0;
        CHECK(codes_get_long(h, "N", &N) == CODES_SUCCESS);
        CHECK_EQ(N, 32);
        CHECK(codes_get_long(h, "numberOfDataPoints", &npts) == CODES_SUCCESS);
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &latFirst) == CODES_SUCCESS);

        /* codes_get_gaussian_latitudes(N) fills 2*N latitudes, north to south */
        size_t nl = (size_t)(2 * N);
        double* lats = (double*)malloc(nl * sizeof(double));
        CHECK(lats != NULL);
        CHECK(codes_get_gaussian_latitudes(N, lats) == CODES_SUCCESS);
        double bbox = lats[0];
        for (size_t i = 1; i < nl; ++i)
            if (lats[i] > bbox)
                bbox = lats[i];
        /* output.py: max(latitudes) must agree with the sample grid */
        CHECK(bbox > 0.0 && bbox < 90.0);
        CHECK_CLOSE(bbox, latFirst, 1e-6);
        CHECK_CLOSE(bbox, -lats[nl - 1], 1e-9); /* symmetric grid */
        free(lats);

        /* the writer stamps the bounding box and N on the output handle */
        CHECK(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", bbox) == CODES_SUCCESS);
        CHECK(codes_set_double(h, "latitudeOfLastGridPointInDegrees", -bbox) == CODES_SUCCESS);
        CHECK(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", 0.0) == CODES_SUCCESS);
        CHECK(codes_set_long(h, "N", N) == CODES_SUCCESS);
        double* vals = (double*)malloc((size_t)npts * sizeof(double));
        CHECK(vals != NULL);
        for (long i = 0; i < npts; ++i)
            vals[i] = 1.0;
        CHECK(codes_set_double_array(h, "values", vals, (size_t)npts) == CODES_SUCCESS);
        size_t size = 0;
        CHECK(codes_get_size(h, "values", &size) == CODES_SUCCESS);
        CHECK_EQ(size, (size_t)npts);
        const void* msg = NULL;
        size_t msg_len = 0;
        CHECK(codes_get_message(h, &msg, &msg_len) == CODES_SUCCESS);
        /* the app writes the encoded message whatever its size (a constant
         * field compresses to a short message) */
        CHECK(msg != NULL && msg_len > 0);
        free(vals);
        codes_handle_delete(h);
    }

    /* ------------------------------------------------------------------
     * src/climetlab/sources/climetlab_testing.py:generate_grib: one handle
     * read from a file, codes_set applied for every requested key/value
     * combination and each result written to the same output file
     * (eccodes.codes_set + eccodes.codes_write). The reader then walks the
     * file with codes_new_from_file until it returns None, and
     * CodesReader.at_offset re-opens a field by seeking to a byte offset
     * computed from the message lengths (totalLength here).
     * ------------------------------------------------------------------ */
    {
        FILE* f = fopen(path, "rb");
        CHECK(f != NULL);
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(h != NULL);
        long totalLength = 0;
        CHECK(codes_get_long(h, "totalLength", &totalLength) == CODES_SUCCESS);
        CHECK(totalLength > 0);

        FILE* g = fopen("climetlab_multiple.grib1", "wb");
        CHECK(g != NULL);
        static const long steps[3] = { 0, 6, 12 };
        for (int i = 0; i < 3; ++i) {
            /* eccodes.codes_set(handle, k, v) per combination */
            CHECK(codes_set_long(h, "step", steps[i]) == CODES_SUCCESS);

            size_t slen = strlen("2t");
            CHECK(codes_set_string(h, "shortName", "2t", &slen) == CODES_SUCCESS);
            /* eccodes.codes_write(handle, f) */
            const void* msg = NULL;
            size_t msg_len = 0;
            CHECK(codes_get_message(h, &msg, &msg_len) == CODES_SUCCESS);
            CHECK(fwrite(msg, 1, msg_len, g) == msg_len);
        }
        fclose(g);
        codes_handle_delete(h);
        fclose(f);

        /* CodesReader parse loop: read until the handle is NULL */
        g = fopen("climetlab_multiple.grib1", "rb");
        CHECK(g != NULL);
        int count = 0;
        long seen_step[8];
        while (count < 8) {
            codes_handle* hh = codes_handle_new_from_file(NULL, g, PRODUCT_GRIB, &err);
            if (hh == NULL)
                break;
            CHECK(err == CODES_SUCCESS);
            long step = -1;
            CHECK(codes_get_long(hh, "step", &step) == CODES_SUCCESS);
            seen_step[count] = step;
            ++count;
            codes_handle_delete(hh);
        }
        fclose(g);
        CHECK_EQ(count, 3);
        CHECK_EQ(seen_step[0], 0);
        CHECK_EQ(seen_step[1], 6);
        CHECK_EQ(seen_step[2], 12);

        /* CodesReader.at_offset: seek to the second field and read it; the
         * app computes offsets itself from the message lengths, so the
         * "offset" key must agree with them */
        g = fopen("climetlab_multiple.grib1", "rb");
        CHECK(g != NULL);
        CHECK(fseek(g, totalLength, SEEK_SET) == 0);
        codes_handle* h2 = codes_handle_new_from_file(NULL, g, PRODUCT_GRIB, &err);
        CHECK(h2 != NULL);
        long off2 = -1, step2 = -1;
        CHECK(codes_get_long(h2, "offset", &off2) == CODES_SUCCESS);
        CHECK_EQ(off2, totalLength);
        CHECK(codes_get_long(h2, "step", &step2) == CODES_SUCCESS);
        CHECK_EQ(step2, 6);
        codes_handle_delete(h2);
        fclose(g);

        CHECK(remove("climetlab_multiple.grib1") == 0);
        CHECK(remove("climetlab_clone.grib1") == 0);
    }
    return 0;
}
