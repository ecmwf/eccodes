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
 * Repository: ecquote-tools (https://github.com/ecmwf/ecquote-tools)
 *
 * Replicates the Python (gribapi) usage that builds the cost-model resources:
 *
 * - resources/create-json.py: grib_new_from_file, grib_get("gridType"/"Ni"/"Nj"),
 *     grib_get_long_array("pl") with the KeyValueNotFoundError fallback (pl is
 *     absent on regular_ll), grib_get_double_array("distinctLatitudes"), and the
 *     pl reconstruction: regular_ll -> [Ni]*Nj, gaussian -> [n*2]*n with n the
 *     number of distinct latitudes.
 * - resources/create-wave-mask.py: grib_get_values, gridType, the
 *     i/jDirectionIncrementInDegrees, Ni/Nj, missingValue, the pl array for the
 *     reduced_ll branch and the land/sea mask logic bits = values != missingValue
 *     with the transition index scan (start/indexes in the JSON output).
 * - scripts/postproc.py: grib_get over a fixed list of keys
 *     (gridType,totalLength,numberOfValues,numberOfDataPoints,
 *     numberOfMissingValues, the four grid corners in degrees, the two
 *     increments, section0Length..section8Length, bitsPerValue, stream) with a
 *     KeyValueNotFoundError -> null fallback; the values feed the reference
 *     tests/postproc.txt that validates the ecquote section-size model.
 *     The grib it inspects is the edition-2 output of the pipeline
 *     (create-postproc-txt.sh: grib_set -s edition=2 tmp.grib tmp2.grib).
 * - resources/create-gaussian.sh / create-reduced-ll.sh drive create-json.py on
 *     gaussian and reduced-ll fields; the same files come from the data dir here.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

static const char* datadir = NULL;

static codes_handle* open_first(const char* file, int* err)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", datadir, file);
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    codes_handle* h = codes_grib_handle_new_from_file(NULL, f, err);
    fclose(f);
    return h;
}

/* grib_get with the native type (what pyeccodes codes_get does per key) */
static int get_key(codes_handle* h, const char* key, char* out, size_t cap)
{
    int type = 0;
    int err = codes_get_native_type(h, key, &type);
    if (err) return err;
    if (type == CODES_TYPE_LONG) {
        long v = 0;
        err = codes_get_long(h, key, &v);
        if (!err) snprintf(out, cap, "%ld", v);
    }
    else if (type == CODES_TYPE_DOUBLE) {
        double v = 0;
        err = codes_get_double(h, key, &v);
        if (!err) snprintf(out, cap, "%g", v);
    }
    else {
        size_t len = cap;
        err = codes_get_string(h, key, out, &len);
    }
    return err;
}

int main(int argc, char** argv)
{
    int err = 0;

    CHECK(argc >= 2);
    datadir = argv[1];

    /* ================= create-json.py ================= */

    /* gaussian field: pl long array + distinctLatitudes double array */
    {
        codes_handle* h = open_first("reduced_gaussian_surface.grib2", &err);
        CHECK(h != NULL);
        char sbuf[64];
        size_t slen = sizeof(sbuf);
        CHECK(codes_get_string(h, "gridType", sbuf, &slen) == 0);
        CHECK(strcmp(sbuf, "reduced_gg") == 0);

        size_t npl = 0;
        CHECK(codes_get_size(h, "pl", &npl) == 0 && npl > 0);
        long* pl = (long*)malloc(npl * sizeof(long));
        CHECK(codes_get_long_array(h, "pl", pl, &npl) == 0); /* grib_get_long_array("pl") */

        size_t nlat = 0;
        CHECK(codes_get_size(h, "distinctLatitudes", &nlat) == 0);
        CHECK(nlat == npl); /* the lats list must cover every row */

        long sum = 0;
        for (size_t i = 0; i < npl; i++)
            sum += pl[i];
        long nv = 0;
        CHECK(codes_get_long(h, "numberOfValues", &nv) == 0);
        CHECK(sum == nv); /* pl describes every value of the field */
        /* the app keeps the gaussian fallback pl=[n*2]*n only when pl is absent;
           on these fields pl is present, so only the real pl must be consistent */

        free(pl);
        codes_handle_delete(h);
    }

    /* regular_ll field: pl is absent -> KeyValueNotFoundError -> pl = [] and the
       app rebuilds pl as [Ni]*Nj */
    {
        codes_handle* h = open_first("regular_latlon_surface.grib2", &err);
        CHECK(h != NULL);
        char sbuf[64];
        size_t slen = sizeof(sbuf);
        CHECK(codes_get_string(h, "gridType", sbuf, &slen) == 0);
        CHECK(strcmp(sbuf, "regular_ll") == 0);

        size_t npl = 8;
        long dummy[8];
        err = codes_get_long_array(h, "pl", dummy, &npl);
        CHECK(err == CODES_NOT_FOUND); /* except gribapi.errors.KeyValueNotFoundError */
        size_t npl2 = 0;
        CHECK(codes_get_size(h, "pl", &npl2) == CODES_NOT_FOUND); /* same for the size probe */

        long ni = 0, nj = 0, nv = 0;
        CHECK(codes_get_long(h, "Ni", &ni) == 0);
        CHECK(codes_get_long(h, "Nj", &nj) == 0);
        CHECK(codes_get_long(h, "numberOfValues", &nv) == 0);
        CHECK(ni == 16 && nj == 31 && nv == ni * nj); /* the [Ni]*Nj fallback sums to the data */
        codes_handle_delete(h);
    }

    /* ================= create-wave-mask.py ================= */

    /* regular_ll with a bitmap: the mask bits = values != missingValue */
    {
        codes_handle* h = open_first("gen_bitmap.grib", &err);
        CHECK(h != NULL);
        char sbuf[64];
        size_t slen = sizeof(sbuf);
        CHECK(codes_get_string(h, "gridType", sbuf, &slen) == 0);
        CHECK(strcmp(sbuf, "regular_ll") == 0);

        long ni = 0, nj = 0, nomiss = 0;
        CHECK(codes_get_long(h, "Ni", &ni) == 0 && ni == 127);
        CHECK(codes_get_long(h, "Nj", &nj) == 0 && nj == 47);
        CHECK(codes_get_long(h, "numberOfMissing", &nomiss) == 0 && nomiss == 5965);
        size_t nvalues = 0;
        CHECK(codes_get_size(h, "values", &nvalues) == 0 && (long)nvalues == ni * nj); /* size=len(values) */
        long nv = (long)nvalues;

        double mv = 0;
        CHECK(codes_get_double(h, "missingValue", &mv) == 0 && mv == 9999.0);

        double* values = (double*)malloc(nv * sizeof(double));
        size_t vsz = nv;
        CHECK(codes_get_double_array(h, "values", values, &vsz) == 0); /* grib_get_values */

        long nset = 0;
        for (long i = 0; i < nv; i++) {
            if (values[i] != mv) nset++; /* bits = values != missingValue */
        }
        CHECK(nset == nv - nomiss); /* the non-missing points are the land sea mask */

        /* the app's transition scan over bits */
        int prev = values[0] != mv;
        int start = prev;
        long flips = 0;
        for (long i = 1; i < nv; i++) {
            int x = values[i] != mv;
            if (x != prev) {
                flips++;
                prev = x;
            }
        }
        CHECK(flips % 2 == 0 || !prev); /* runs of True end inside the array or at its end */
        (void)start;
        free(values);
        codes_handle_delete(h);
    }

    /* reduced_ll: the pl branch (name = reduced-<jDir with . -> _>) */
    {
        codes_handle* h = open_first("reduced_latlon_surface.grib2", &err);
        CHECK(h != NULL);
        char sbuf[64];
        size_t slen = sizeof(sbuf);
        CHECK(codes_get_string(h, "gridType", sbuf, &slen) == 0);
        CHECK(strcmp(sbuf, "reduced_ll") == 0);

        double jdir = 0;
        CHECK(codes_get_double(h, "jDirectionIncrementInDegrees", &jdir) == 0);
        CHECK(jdir == 0.36);
        {
            char name[64];
            snprintf(name, sizeof(name), "reduced-%s", "0_36");
            char fbuf[64];
            snprintf(fbuf, sizeof(fbuf), "%g", jdir); /* str(0.36) == "0.36" */
            CHECK(strcmp(fbuf, "0.36") == 0);
            CHECK(strcmp(name, "reduced-0_36") == 0);
        }

        size_t npl = 0;
        CHECK(codes_get_size(h, "pl", &npl) == 0 && npl == 501); /* one row per latitude */
        long* pl = (long*)malloc(npl * sizeof(long));
        CHECK(codes_get_long_array(h, "pl", pl, &npl) == 0);
        long sum = 0;
        for (size_t i = 0; i < npl; i++)
            sum += pl[i];
        free(pl);
        /* create-wave-mask.py: "pl": int(sum(pl)) and "size": len(values) */
        long ndp = 0;
        CHECK(codes_get_long(h, "numberOfDataPoints", &ndp) == 0 && ndp == 313362);
        CHECK(sum == ndp);
        size_t nval = 0;
        CHECK(codes_get_size(h, "values", &nval) == 0 && (long)nval == sum);

        long nomiss = 0, nocoded = 0;
        CHECK(codes_get_long(h, "numberOfMissing", &nomiss) == 0 && nomiss == 98701);
        /* with a bitmap, numberOfValues counts the coded (non-missing) values */
        CHECK(codes_get_long(h, "numberOfValues", &nocoded) == 0 && nocoded == 214661);
        CHECK(ndp - nomiss == nocoded);
        codes_handle_delete(h);
    }

    /* ================= scripts/postproc.py ================= */

    /* the reference key list on the edition-2 message of the pipeline.
       grib1 input, codes_set edition=2 == the app's `grib_set -s edition=2`. */
    {
        codes_handle* in = open_first("regular_latlon_surface.grib1", &err);
        CHECK(in != NULL);
        codes_handle* h = codes_handle_clone(in);
        CHECK(h != NULL);
        CHECK(codes_set_long(h, "edition", 2) == 0);

        struct
        {
            const char* key;
            const char* value;
        } expect[] = {
            { "gridType", "regular_ll" },
            { "totalLength", "1188" },
            { "numberOfValues", "496" },
            { "numberOfDataPoints", "496" },
            { "numberOfMissingValues", "0" },
            { "latitudeOfFirstGridPointInDegrees", "60" },
            { "longitudeOfFirstGridPointInDegrees", "0" },
            { "latitudeOfLastGridPointInDegrees", "0" },
            { "longitudeOfLastGridPointInDegrees", "30" },
            { "iDirectionIncrementInDegrees", "2" },
            { "jDirectionIncrementInDegrees", "2" },
            { "section0Length", "16" },
            { "section1Length", "21" },
            { "section2Length", "17" },
            { "section3Length", "72" },
            { "section4Length", "34" },
            { "section5Length", "21" },
            { "section6Length", "6" },
            { "section7Length", "997" },
            { "section8Length", "4" },
            { "bitsPerValue", "16" },
            { "stream", "oper" },
        };
        char got[64];
        for (size_t i = 0; i < sizeof(expect) / sizeof(expect[0]); i++) {
            /* try/except KeyValueNotFoundError: x[k] = gribapi.grib_get(h, k) */
            int e = get_key(h, expect[i].key, got, sizeof(got));
            if (e != 0) {
                fprintf(stderr, "postproc key %s returned err=%d\n", expect[i].key, e);
                return 1;
            }
            if (strcmp(got, expect[i].value) != 0) {
                fprintf(stderr, "postproc key %s: got %s expected %s\n", expect[i].key, got, expect[i].value);
                return 1;
            }
        }
        codes_handle_delete(h);
        codes_handle_delete(in);
    }

    return 0;
}
