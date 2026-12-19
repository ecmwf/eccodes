/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

/* Test replicating the direct ecCodes (Python) usage of the ECMWF repository
 * 'metview-python' (module metview).
 *
 * Replicated files (paths relative to the repo root) and the ecCodes features they
 * depend on:
 *
 * - metview/metviewpy/fieldset.py (CodesHandle/GribFile/Field/Fieldset):
 *     * codes_count_in_file / codes_handle_new_from_file(PRODUCT_GRIB) iteration
 *       (GribFile.__init__ / _next_handle -> eccodes.codes_count_in_file,
 *        eccodes.codes_new_from_file(file, CODES_PRODUCT_GRIB))
 *     * codes_set_double(handle, "missingValue", 1e34) at every handle creation
 *       (CodesHandle.MISSING_VALUE = 1e34 in CodesHandle.__init__)
 *     * get_any(): list of keys with optional ":s/:l/:d/:n/:na" type suffix, default
 *       type "s" (codes_get_string); "n"/"na" use codes_get_native_type /
 *       codes_get_size (eccodes binding picks long/double/string by native type);
 *       undefined keys are swallowed (call_get_func default=None) -> codes_is_defined
 *     * codes_get_double_array(h, "values") (codes_get_values in get_values), with
 *       bitmapPresent handling; codes_get_double_array("latitudes"/"longitudes")
 *     * codes_handle_clone (Field.grib_set / clone), codes_set_long/string/double_array
 *       (set_any), codes_get_message + fwrite (CodesHandle.write -> eccodes.codes_write)
 *     * encode_values(): bitmapPresent=1, bitsPerValue=24
 *       (BITS_PER_VALUE_FOR_WRITING), NaN -> 1e34 before setting "values"
 * - metview/metviewpy/indexer.py (GribIndexer.DEFAULT_KEYS / keys_ecc, _scan):
 *     per-message key scan: "shortName:s","paramId:l","date:l","time:l","step:l",
 *     "level:l","typeOfLevel:s","number:l","experimentVersionNumber:s","marsClass:s",
 *     "marsStream:s","marsType:s"
 * - metview/metviewpy/utils.py (_smooth_core): grib_get(["gridType","Ni",
 *     "generatingProcessIdentifier"]) with the default string type; regular_ll check;
 *     deacc: grib_set_long(["generatingProcessIdentifier", 148]) on a derived field
 * - metview/plotting.py: grib_get_string("shortName"/"units"),
 *     grib_get(["units", "paramId"])
 *
 * Aspects exercised: file iteration/counting, typed scalar/array get/set, native type
 * selection, undefined-key tolerance, missingValue/bitmapPresent/bitsPerValue,
 * clone, write.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"


#define MISSING_VALUE              1e34 /* CodesHandle.MISSING_VALUE */
#define BITS_PER_VALUE_FOR_WRITING 24   /* fieldset.py module constant */

/* metview/metviewpy/fieldset.py CodesHandle.get_any:
 * key spec "key[:s|l|d|n|na]"; default type "s". On an undefined key the Python app
 * gets its None default (call_get_func try/except) -> *out_missing = 1. */
static int get_any_key(codes_handle* h, const char* keyspec_in,
                       char* sbuf, size_t sbuf_size,
                       long* lout, double* dout,
                       double** aout, size_t* asize,
                       int* out_missing)
{
    char buf[64];
    char* sep;
    const char* key = keyspec_in;
    int type = 0; /* 0=s 1=l 2=d 5=n 6=na */

    *sbuf = '\0';
    *lout = 0;
    *dout = 0.0;
    *aout = NULL;
    *asize = 0;
    *out_missing = 0;

    snprintf(buf, sizeof(buf), "%s", keyspec_in);
    sep = strchr(buf, ':');
    if (sep) {
        *sep = '\0';
        key = buf;
        if (strcmp(sep + 1, "l") == 0)
            type = 1;
        else if (strcmp(sep + 1, "d") == 0)
            type = 2;
        else if (strcmp(sep + 1, "na") == 0)
            type = 6;
        else if (strcmp(sep + 1, "n") == 0)
            type = 5;
    }

    /* call_get_func(default=None): eccodes raises for undefined or missing keys */
    if (!codes_is_defined(h, key)) {
        *out_missing = 1;
        return 0;
    }

    if (type == 5 || type == 6) {
        /* the eccodes-python binding chooses the getter from the native type;
         * get_any() upgrades "n" to the array getter when codes_get_size > 1 */
        int nt = 0;
        size_t size = 0;
        CHECK(codes_get_native_type(h, key, &nt) == GRIB_SUCCESS);
        CHECK(codes_get_size(h, key, &size) == GRIB_SUCCESS);
        if (type == 5 && size <= 1)
            type = (nt == CODES_TYPE_LONG) ? 1 : (nt == CODES_TYPE_DOUBLE) ? 2
                                                                           : 0;
        else
            type = 6;
    }

    if (type == 6) {
        /* same sequence as the Python binding codes_get_array: get_size, then read */
        size_t n = 0;
        CHECK(codes_get_size(h, key, &n) == GRIB_SUCCESS);
        double* a = (double*)malloc(n * sizeof(double));
        CHECK(a != NULL);
        CHECK(codes_get_double_array(h, key, a, &n) == GRIB_SUCCESS);
        *aout = a;
        *asize = n;
    }
    else if (type == 1)
        CHECK(codes_get_long(h, key, lout) == GRIB_SUCCESS);
    else if (type == 2)
        CHECK(codes_get_double(h, key, dout) == GRIB_SUCCESS);
    else {
        size_t n = sbuf_size;
        CHECK(codes_get_string(h, key, sbuf, &n) == GRIB_SUCCESS);
    }
    return 0;
}

int main(int argc, char** argv)
{
    char path[600];
    FILE* f;
    codes_handle* h;
    int err = 0;
    int ncount = 0;
    long iter_count = 0;
    char sval[128];
    long lval;
    double dval;
    double* arr;
    size_t arr_size, slen;
    int missing;

    if (argc < 2) {
        fprintf(stderr, "usage: %s <data dir>\n", argv[0]);
        return 1;
    }

    /* ---- fieldset.py GribFile: codes_count_in_file then iterate with
     * codes_new_from_file(CODES_PRODUCT_GRIB) until the end of file ---- */
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    CHECK(codes_count_in_file(0, f, &ncount) == GRIB_SUCCESS);
    CHECK(ncount == 1); /* single 2t message */

    while ((h = codes_handle_new_from_file(0, f, PRODUCT_GRIB, &err)) != NULL) {
        ++iter_count;
        CHECK(err == GRIB_SUCCESS);

        /* CodesHandle.__init__: codes_set(handle, "missingValue", 1e34) */
        CHECK(codes_set_double(h, "missingValue", MISSING_VALUE) == GRIB_SUCCESS);

        /* ---- indexer.py GribIndexer._scan: fs.grib_get(keys_ecc, "key") ---- */
        CHECK(get_any_key(h, "shortName:s", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(!missing && strcmp(sval, "2t") == 0); /* shortName of the sample */
        CHECK(get_any_key(h, "paramId:l", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(!missing && lval == 167);
        CHECK(get_any_key(h, "date:l", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(!missing && lval == 20080206);
        CHECK(get_any_key(h, "time:l", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(!missing && lval == 1200);
        CHECK(get_any_key(h, "step:l", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(!missing && lval == 0);
        CHECK(get_any_key(h, "level:l", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(!missing && lval == 2);
        CHECK(get_any_key(h, "typeOfLevel:s", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(!missing && strcmp(sval, "heightAboveGround") == 0);
        CHECK(get_any_key(h, "number:l", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
        CHECK(missing == 1); /* not an ensemble field: Python app keeps None in the index */

        /* ---- utils.py _smooth_core: fs.grib_get(["gridType", "Ni",
         * "generatingProcessIdentifier"]) — default type "s", Ni parsed with int() ---- */
        slen = sizeof(sval);
        CHECK(codes_get_string(h, "gridType", sval, &slen) == GRIB_SUCCESS);
        CHECK(strcmp(sval, "regular_ll") == 0); /* smoothing only for regular_ll grids */
        slen = sizeof(sval);
        CHECK(codes_get_string(h, "Ni", sval, &slen) == GRIB_SUCCESS);
        {
            long ncol = atol(sval);
            size_t vsize = 0, latsize = 0, lonsize = 0;
            double *values = NULL, *lat = NULL, *lon = NULL;
            CHECK(ncol == 16);

            /* Field.values(): codes_get_values(h) -> double array of Ni*Nj */
            CHECK(codes_get_long(h, "bitmapPresent", &lval) == GRIB_SUCCESS);
            CHECK(lval == 0); /* no bitmap: get_values returns no NaNs */
            CHECK(codes_get_size(h, "values", &vsize) == GRIB_SUCCESS);
            CHECK(vsize == (size_t)(ncol * 31)); /* Ni * Nj */
            values = (double*)malloc(vsize * sizeof(double));
            CHECK(values != NULL);
            CHECK(codes_get_double_array(h, "values", values, &vsize) == GRIB_SUCCESS);

            /* Field.latitudes()/longitudes(): codes_get_double_array */
            CHECK(codes_get_size(h, "latitudes", &latsize) == GRIB_SUCCESS);
            lat = (double*)malloc(latsize * sizeof(double));
            CHECK(codes_get_double_array(h, "latitudes", lat, &latsize) == GRIB_SUCCESS);
            CHECK(codes_get_size(h, "longitudes", &lonsize) == GRIB_SUCCESS);
            lon = (double*)malloc(lonsize * sizeof(double));
            CHECK(codes_get_double_array(h, "longitudes", lon, &lonsize) == GRIB_SUCCESS);
            CHECK(latsize == vsize && lonsize == vsize);
            /* grid corners of the sample file (stable, independent of packing) */
            CHECK(fabs(lat[0] - 60.0) < 1e-6);
            CHECK(fabs(lat[vsize - 1] - 0.0) < 1e-6);
            CHECK(fabs(lon[0] - 0.0) < 1e-6);
            CHECK(fabs(lon[1] - 2.0) < 1e-6);
            free(lat);
            free(lon);

            /* get_any() "na" path (codes_get_array with size>1): "values" is native double */
            CHECK(get_any_key(h, "values:na", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
            CHECK(!missing && arr_size == vsize && fabs(arr[0] - values[0]) < 1e-12);
            free(arr);

            /* ---- Field.grib_set/clone (codes_handle_clone) + encode_values +
             * deacc generatingProcessIdentifier override + CodesHandle.write ---- */
            {
                codes_handle* hc = codes_handle_clone(h);
                size_t i;
                double* in = (double*)malloc(vsize * sizeof(double));
                double* back = NULL;
                size_t backsize = 0;
                const void* msg = NULL;
                size_t msglen = 0;
                CHECK(hc != NULL);
                CHECK(codes_set_double(hc, "missingValue", MISSING_VALUE) == GRIB_SUCCESS);

                /* encode_values: set_long("bitmapPresent",1); set_long("bitsPerValue",24);
                 * NaN -> 1e34; set_double_array("values", ...) */
                CHECK(codes_set_long(hc, "bitmapPresent", 1) == GRIB_SUCCESS);
                for (i = 0; i < vsize; ++i)
                    in[i] = values[i];
                in[0] = MISSING_VALUE;
                in[7] = MISSING_VALUE;
                CHECK(codes_set_long(hc, "bitsPerValue", BITS_PER_VALUE_FOR_WRITING) == GRIB_SUCCESS);
                CHECK(codes_set_double_array(hc, "values", in, vsize) == GRIB_SUCCESS);
                back = (double*)malloc(vsize * sizeof(double));
                backsize = vsize;
                CHECK(codes_get_double_array(hc, "values", back, &backsize) == GRIB_SUCCESS);
                CHECK(backsize == vsize);
                CHECK(fabs(back[0] - MISSING_VALUE) < 1e-10); /* get_values maps these to NaN */
                CHECK(fabs(back[7] - MISSING_VALUE) < 1e-10);
                CHECK(fabs(back[1] - values[1]) < 1e-3);

                /* utils.py deacc: r = r.grib_set_long(["generatingProcessIdentifier", 148])
                 * applied on the clone; source field keeps its original value */
                CHECK(codes_set_long(hc, "generatingProcessIdentifier", 148) == GRIB_SUCCESS);
                CHECK(codes_get_long(hc, "generatingProcessIdentifier", &lval) == GRIB_SUCCESS);
                CHECK(lval == 148);
                CHECK(codes_get_long(h, "generatingProcessIdentifier", &lval) == GRIB_SUCCESS);
                CHECK(lval == 130);

                /* CodesHandle.write: eccodes.codes_write -> codes_get_message + fwrite */
                CHECK(codes_get_message(hc, &msg, &msglen) == GRIB_SUCCESS);
                {
                    FILE* fout = fopen("temp.metview_python_test.grib", "wb");
                    codes_handle* hr;
                    FILE* fin;
                    int rcount = 0;
                    CHECK(fout != NULL);
                    CHECK(fwrite(msg, 1, msglen, fout) == msglen);
                    fclose(fout);
                    fin = fopen("temp.metview_python_test.grib", "rb");
                    CHECK(fin != NULL);
                    CHECK(codes_count_in_file(0, fin, &rcount) == GRIB_SUCCESS);
                    CHECK(rcount == 1);
                    hr = codes_handle_new_from_file(0, fin, PRODUCT_GRIB, &err);
                    CHECK(hr != NULL);
                    /* CodesHandle.__init__ sets missingValue on every handle it creates,
                     * including one re-opened with GribFile/CodesHandle(h) */
                    CHECK(codes_set_double(hr, "missingValue", MISSING_VALUE) == GRIB_SUCCESS);
                    slen = sizeof(sval);
                    CHECK(codes_get_string(hr, "shortName", sval, &slen) == GRIB_SUCCESS);
                    CHECK(strcmp(sval, "2t") == 0);
                    CHECK(codes_get_long(hr, "bitsPerValue", &lval) == GRIB_SUCCESS);
                    CHECK(lval == BITS_PER_VALUE_FOR_WRITING);
                    CHECK(codes_get_long(hr, "bitmapPresent", &lval) == GRIB_SUCCESS);
                    CHECK(lval == 1);
                    {
                        double* rvals = (double*)malloc(vsize * sizeof(double));
                        size_t rsize = vsize;
                        CHECK(codes_get_double_array(hr, "values", rvals, &rsize) == GRIB_SUCCESS);
                        CHECK(rsize == vsize);
                        CHECK(fabs(rvals[0] - MISSING_VALUE) < 1e-10);
                        CHECK(fabs(rvals[1] - values[1]) < 1e-3);
                        free(rvals);
                    }
                    codes_handle_delete(hr);
                    fclose(fin);
                    remove("temp.metview_python_test.grib");
                }
                free(back);
                free(in);
                codes_handle_delete(hc); /* CodesHandle.__del__ -> codes_release */
            }
            free(values);
        }

        /* ---- plotting.py: mv.grib_get_string(ref[0], "units") ---- */
        slen = sizeof(sval);
        CHECK(codes_get_string(h, "units", sval, &slen) == GRIB_SUCCESS);
        CHECK(strcmp(sval, "K") == 0);

        codes_handle_delete(h);
    }
    CHECK(iter_count == ncount);
    fclose(f);

    /* ---- same scan on a GRIB1 message: indexer.py also indexes GRIB1 and reads
     * experimentVersionNumber / marsType (GRIB1 local keys) as "s" ---- */
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib1", argv[1]);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    CHECK(codes_count_in_file(0, f, &ncount) == GRIB_SUCCESS);
    CHECK(ncount == 1);
    h = codes_handle_new_from_file(0, f, PRODUCT_GRIB, &err);
    CHECK(h != NULL);
    CHECK(codes_set_double(h, "missingValue", MISSING_VALUE) == GRIB_SUCCESS);
    slen = sizeof(sval);
    CHECK(codes_get_string(h, "shortName", sval, &slen) == GRIB_SUCCESS);
    CHECK(strcmp(sval, "2t") == 0);
    CHECK(codes_get_long(h, "level", &lval) == GRIB_SUCCESS);
    CHECK(lval == 0); /* grib_set_long-style "level:l" on a surface field */
    slen = sizeof(sval);
    CHECK(codes_get_string(h, "typeOfLevel", sval, &slen) == GRIB_SUCCESS);
    CHECK(strcmp(sval, "surface") == 0);
    slen = sizeof(sval);
    CHECK(codes_get_string(h, "experimentVersionNumber", sval, &slen) == GRIB_SUCCESS);
    CHECK(strcmp(sval, "0001") == 0);
    slen = sizeof(sval);
    CHECK(codes_get_string(h, "marsType", sval, &slen) == GRIB_SUCCESS);
    CHECK(strcmp(sval, "an") == 0);
    CHECK(get_any_key(h, "marsClass:s", sval, sizeof(sval), &lval, &dval, &arr, &arr_size, &missing) == 0);
    CHECK(!missing && strcmp(sval, "od") == 0); /* GRIB1 sample gets MARS labelling from local defs */
    codes_handle_delete(h);
    fclose(f);

    return 0;
}
