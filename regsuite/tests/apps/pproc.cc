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
 * Repository: https://github.com/ecmwf/pproc  (python package pproc/; the eccodes-python
 * bindings are a thin wrapper of the C API, so every call below is the C equivalent of a
 * Python call site).
 *
 * Replicated call sites
 *   pproc/src/pproc/clustereps/__main__.py:113-166 write_cluster_attr_grib()
 *     eccodes.GRIBMessage.from_samples("clusters_grib1")  -> codes_grib_handle_new_from_samples
 *     sample.set("totalNumberOfClusters"|"controlForecastCluster", ...)
 *     message.set("clusterNumber"|"numberOfForecastsInCluster"|"operationalForecastCluster"|
 *                 "representativeMember"|"climatologicalRegime"|"step"|"startStep"|"endStep"|
 *                 "stepRange", ...)                                  -> codes_set_long / string
 *     message.set_array("ensembleForecastNumbers", members) -> codes_set_long_array
 *     message.set_array("values", data) + target.write(message)
 *                                                       -> codes_set_double_array + get_message
 *   pproc/src/pproc/common/grib_helpers.py:20-61 construct_message()
 *     eccodes.codes_handle_clone(template._handle)             -> codes_clone
 *     out_grib.set({"edition": 2, ...}) in two passes   -> the GRIB1 -> GRIB2 edition switch,
 *     edition 2 defaults to packingType "grid_ccsds"    -> codes_set_string("packingType")
 *     out_grib.set_missing(key)                         -> codes_set_missing
 *   pproc/src/pproc/common/io.py:101-145 missing_to_nan()/nan_to_missing(),
 *   pproc/src/pproc/common/io.py:367-390 write_grib()
 *     get_array("values"), get("bitmapPresent"), get("missingValue"), set("missingValue"),
 *     set("bitmapPresent",1) and the assertion len(data[data == missing]) ==
 *     get("numberOfMissing"), plus get("bitsPerValue")
 *   pproc/src/pproc/pts.py:192-223 and 427-443 main()
 *     codes_grib_new_from_file(f), codes_get(h,"numberOfDataPoints"),
 *     codes_get(h,"md5GridSection") (the grid identity used as the k-d-tree cache file name),
 *     codes_grib_iterator_new/next/delete, codes_set(h,"accuracy"|"dataDate"|"dataTime"|
 *     "stepRange"|"paramId"), codes_set_values(h,val), codes_write(h,f), codes_release(h)
 *   pproc/src/pproc/wind850.py:131-140 wind_norm_ens()
 *     set("marsType","em"), set("indicatorOfParameter","010") (a *string* for a coded long),
 *     set("gribTablesVersionNo",128), set_array("values", ...)
 *   pproc/src/pproc/common/dataset.py:129-146 FilteredReader._match(), common/io.py:83-100
 *   extract()
 *     message.get(key) / message.get(key, default, ktype=tp): the default is used exactly when
 *     ecCodes answers "key/value not found" -> the CODES_NOT_FOUND error code and
 *     codes_is_defined(); the native type of a key decides which codes_get_* Python uses
 *
 * Aspects protected: the clusters_grib1 sample and the ECMWF cluster local keys (with the
 * ensembleForecastNumbers array), cloning, the edition switch and what it hides, the
 * missing-value/bitmap/numberOfMissing consistency the app asserts, the GRIB1 point iterator and
 * md5GridSection, GRIB1 "accuracy" as the bits-per-value knob, string-coded GRIB1 parameter keys,
 * and the error code of a get on an absent key.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "apps_test.h"

/* The harness passes -DECCODES_APPS_HAVE_AEC/-DECCODES_APPS_HAVE_JPEG; default them so the
 * file also compiles standalone */
#ifndef ECCODES_APPS_HAVE_AEC
    #define ECCODES_APPS_HAVE_AEC 0
#endif
#ifndef ECCODES_APPS_HAVE_JPEG
    #define ECCODES_APPS_HAVE_JPEG 0
#endif

/* Python codes_get(key) raises; codes_get(key, default) swallows "not found". The app uses both,
 * so both the success code and the exact error code matter */

/* codes_set_string needs the length in/out; Python codes_set hides it */
static int set_key(codes_handle* h, const char* key, const char* value)
{
    size_t len = strlen(value) + 1;
    return codes_set_string(h, key, value, &len);
}

static int get_key(codes_handle* h, const char* key, char* buf, size_t bufsize)
{
    size_t len = bufsize;
    return codes_get_string(h, key, buf, &len);
}

/* pproc/common/io.py FileTarget.write(): f.write(message.get_buffer()) */
static int write_message(codes_handle* h, FILE* f)
{
    const void* msg = 0;
    size_t size = 0;
    CHECK_ERR(codes_get_message(h, &msg, &size));
    CHECK(size > 8);
    CHECK(fwrite(msg, 1, size, f) == size);
    return 0;
}

/* ----------------------------------------------------------------- clustereps/__main__.py */
static int test_clustereps(void)
{
    codes_handle* sample = 0;
    codes_handle* h = 0;
    codes_handle* h2 = 0;
    FILE* f = 0;
    const char* out = "./pproc_clusters.grib";
    long members[5] = { 3, 7, 12, 41, 55 };
    long* got = 0;
    double* values = 0;
    long n = 0, v = 0;
    int nmsg = 0, err = 0;
    size_t size = 0;

    /* __main__.py:113 from_samples("clusters_grib1"): the sample must exist and carry the keys */
    sample = codes_grib_handle_new_from_samples(0, "clusters_grib1");
    CHECK(sample != 0);
    CHECK_ERR(codes_get_long(sample, "edition", &v));
    CHECK_EQ(v, 1);
    CHECK_ERR(codes_get_long(sample, "localDefinitionNumber", &v));
    CHECK_EQ(v, 32);
    CHECK_ERR(codes_get_long(sample, "totalNumber", &v));
    CHECK_EQ(v, 4);
    CHECK_ERR(codes_get_long(sample, "numberOfDataPoints", &n));
    CHECK_EQ(n, 29040);
    /* get_size of an array key (io.py:55 get_size("values") does the same) */
    CHECK_ERR(codes_get_size(sample, "ensembleForecastNumbers", &size));
    CHECK_EQ(size, 18);

    /* __main__.py:114-116: keys set once on the sample, then inherited by every cluster copy */
    CHECK_ERR(codes_set_long(sample, "totalNumberOfClusters", 5));
    CHECK_ERR(codes_set_long(sample, "controlForecastCluster", 2));

    f = fopen(out, "wb");
    CHECK(f != 0);

    /* __main__.py:121 message = sample.copy() */
    h = codes_handle_clone(sample);
    CHECK(h != 0);
    CHECK_ERR(codes_get_long(h, "totalNumberOfClusters", &v));
    CHECK_EQ(v, 5);
    CHECK_ERR(codes_get_long(h, "controlForecastCluster", &v));
    CHECK_EQ(v, 2);

    CHECK_ERR(codes_set_long(h, "clusterNumber", 2));
    /* __main__.py:124 the member list is an array key; its length is the cluster size */
    CHECK_ERR(codes_set_long_array(h, "ensembleForecastNumbers", members, 5));
    CHECK_ERR(codes_get_size(h, "ensembleForecastNumbers", &size));
    CHECK_EQ(size, 5);
    CHECK_ERR(codes_get_long(h, "numberOfForecastsInCluster", &v));
    CHECK_EQ(v, 5);
    CHECK_ERR(codes_set_long(h, "operationalForecastCluster", 1));
    CHECK_ERR(codes_set_long(h, "representativeMember", 12));
    CHECK_ERR(codes_set_long(h, "climatologicalRegime", 20));

    /* __main__.py:128-132: for a range the app sets startStep, endStep and stepRange. The
     * clusters_grib1 sample is GRIB1 with timeRangeIndicator=0, where P1 is the only coded step:
     * the three sets therefore collapse into one value, the last one written (stepRange "240-264"
     * leaves step/startStep/endStep all at 240). Pinned here because the product's output files
     * are identified by {stepRange} in their names. */
    CHECK_ERR(codes_set_long(h, "startStep", 240));
    CHECK_ERR(codes_set_long(h, "endStep", 264));
    CHECK_ERR(codes_get_long(h, "step", &v));
    CHECK_EQ(v, 264);
    CHECK_ERR(set_key(h, "stepRange", "240-264"));
    CHECK_ERR(codes_get_long(h, "step", &v));
    CHECK_EQ(v, 240);
    CHECK_ERR(codes_get_long(h, "endStep", &v));
    CHECK_EQ(v, 240);

    values = (double*)malloc(sizeof(double) * (size_t)n);
    CHECK(values != 0);
    for (v = 0; v < n; v++)
        values[v] = 1.5 + 0.25 * (double)(v % 7);
    CHECK_ERR(codes_set_double_array(h, "values", values, (size_t)n));
    if (write_message(h, f))
        return 1;

    /* __main__.py:145-166 the ncl_dummy placeholders: everything zeroed, single step */
    h2 = codes_handle_clone(sample);
    CHECK(h2 != 0);
    CHECK_ERR(codes_set_long(h2, "clusteringMethod", 0));
    CHECK_ERR(codes_set_long(h2, "representativeMember", 0));
    CHECK_ERR(codes_set_long(h2, "climatologicalRegime", 0));
    CHECK_ERR(codes_set_long(h2, "clusterNumber", 6));
    CHECK_ERR(codes_set_long(h2, "step", 120));
    CHECK_ERR(codes_set_double_array(h2, "values", values, (size_t)n));
    if (write_message(h2, f))
        return 1;
    free(values);
    fclose(f);
    codes_handle_delete(h);
    codes_handle_delete(h2);
    codes_handle_delete(sample);

    /* read the product back: what clustereps/io.py and the next suite step see */
    f = fopen(out, "rb");
    CHECK(f != 0);
    CHECK_ERR(codes_count_in_file(0, f, &nmsg)); /* pproc counts messages before slicing a fileset */
    CHECK_EQ(nmsg, 2);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);
    CHECK_ERR(codes_get_long(h, "clusterNumber", &v));
    CHECK_EQ(v, 2);
    CHECK_ERR(codes_get_long(h, "startStep", &v));
    CHECK_EQ(v, 240);
    CHECK_ERR(codes_get_long(h, "endStep", &v));
    CHECK_EQ(v, 240);
    CHECK_ERR(codes_get_long(h, "climatologicalRegime", &v));
    CHECK_EQ(v, 20);
    got = (long*)malloc(sizeof(long) * 5);
    CHECK(got != 0);
    size = 5;
    CHECK_ERR(codes_get_long_array(h, "ensembleForecastNumbers", got, &size));
    CHECK_EQ(size, 5);
    CHECK_EQ(got[0], 3);
    CHECK_EQ(got[4], 55);
    free(got);
    /* io.py:107 get_array("values") -> the whole array; codes_get_size answers its length */
    {
        double first = 0;
        size_t len = 0;
        CHECK_ERR(codes_get_size(h, "values", &len));
        CHECK_EQ(len, 29040);
        CHECK_ERR(codes_get_double_element(h, "values", 0, &first));
        CHECK_CLOSE(first, 1.5, 1e-6);
        CHECK_ERR(codes_get_double_element(h, "values", 6, &first));
        CHECK_CLOSE(first, 3.0, 1e-6); /* 1.5 + 0.25 * (6 % 7): the pattern of the written data */
    }
    codes_handle_delete(h);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);
    CHECK_ERR(codes_get_long(h, "clusterNumber", &v));
    CHECK_EQ(v, 6);
    CHECK_ERR(codes_get_long(h, "step", &v));
    CHECK_EQ(v, 120);
    codes_handle_delete(h);
    fclose(f);
    return 0;
}

/* ------------------------------------- common/grib_helpers.py construct_message + io.write_grib */
static int test_construct_message(int aec)
{
    codes_handle* tmpl = 0;
    codes_handle* h = 0;
    codes_handle* h2 = 0;
    FILE* f = 0;
    const char* out = "./pproc_construct.grib";
    double values[8];
    double back[8];
    double missing = 0;
    long* bitmap = 0;
    long n = 0, v = 0;
    int err = 0;
    size_t size = 0;
    int i = 0;

    for (i = 0; i < 8; i++)
        values[i] = 280.0 + (double)i;
    values[3] = 1.0 / 0.0; /* the NaN of the xarray data: nan_to_missing() codes it as missing */

    tmpl = codes_grib_handle_new_from_samples(0, "GRIB1");
    CHECK(tmpl != 0);
    h = codes_handle_clone(tmpl); /* construct_message: codes_handle_clone(template_grib._handle) */
    CHECK(h != 0);

    /* io.py:141-144 nan_to_missing(): missingValue comes from the message, bitmap goes to 1 */
    CHECK_ERR(codes_get_double(tmpl, "missingValue", &missing));
    CHECK_EQ(missing, 9999);
    CHECK_ERR(codes_set_double(h, "missingValue", missing));
    CHECK_ERR(codes_set_long(h, "bitmapPresent", 1));
    values[3] = missing;
    CHECK_ERR(codes_set_double_array(h, "values", values, 8));
    /* io.py:379-383 write_grib() asserts numberOfMissing == count(data == missing) */
    CHECK_ERR(codes_get_long(h, "numberOfMissing", &n));
    CHECK_EQ(n, 1);
    CHECK_ERR(codes_get_long(h, "bitmapPresent", &v));
    CHECK_EQ(v, 1);
    bitmap = (long*)malloc(sizeof(long) * 8);
    CHECK(bitmap != 0);
    size = 8;
    CHECK_ERR(codes_get_long_array(h, "bitmap", bitmap, &size));
    CHECK_EQ(bitmap[3], 0); /* the bit of the missing point */
    CHECK_EQ(bitmap[0], 1);
    free(bitmap);
    /* io.py:370 bitsPerValue is read from the template and re-set on the output */
    CHECK_ERR(codes_get_long(h, "bitsPerValue", &n));
    CHECK(n > 0);
    CHECK_ERR(codes_set_long(h, "bitsPerValue", n));
    f = fopen(out, "wb");
    CHECK(f != 0);
    if (write_message(h, f))
        return 1;

    /* construct_message(): edition is set apart from the other keys, because the edition-specific
     * ones are dropped by the switch (the app sets the pre-edition keys with check_values first) */
    CHECK_ERR(codes_set_long(h, "edition", 2));
    CHECK_ERR(codes_get_long(h, "edition", &n));
    CHECK_EQ(n, 2);
    CHECK_ERR_IS(codes_get_long(h, "indicatorOfParameter", &n), CODES_NOT_FOUND);
    CHECK(!codes_is_defined(h, "indicatorOfParameter"));
    CHECK_ERR(codes_get_long(h, "paramId", &n)); /* the edition-independent identity survives */
    CHECK_EQ(n, 129);
    CHECK_ERR(codes_get_long(h, "level", &v)); /* GRIB1 level concept, kept through the switch */
    CHECK(v >= 0);

    if (aec) {
        /* grib_helpers.py:38-39: edition 2 gets packingType grid_ccsds by default */
        char packing[64];
        CHECK_ERR(set_key(h, "packingType", "grid_ccsds"));
        CHECK_ERR(get_key(h, "packingType", packing, sizeof(packing)));
        CHECK_STR(packing, "grid_ccsds");
    }
    else {
        CHECK_ERR(set_key(h, "packingType", "grid_simple"));
    }
    CHECK_ERR(codes_set_double_array(h, "values", values, 8));
    CHECK_ERR(codes_get_long(h, "numberOfMissing", &n));
    CHECK_EQ(n, 1);
    if (write_message(h, f))
        return 1;
    fclose(f);
    codes_handle_delete(h);
    codes_handle_delete(tmpl);

    /* io.py:436-441 GribMetadata.__getstate__/__setstate__: get_buffer() -> MemoryReader(buffer) */
    f = fopen(out, "rb");
    CHECK(f != 0);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);
    {
        const void* msg = 0;
        size_t len = 0;
        CHECK_ERR(codes_get_message(h, &msg, &len));
        h2 = codes_handle_new_from_message_copy(0, msg, len);
        CHECK(h2 != 0);
        CHECK_ERR(codes_get_long(h2, "edition", &n));
        CHECK_EQ(n, 1); /* the first message written was still edition 1 */
        size = 8;
        CHECK_ERR(codes_get_double_array(h2, "values", back, &size));
        CHECK_EQ(size, 8);
        CHECK_CLOSE(back[0], 280.0, 1e-6);
        /* missing_to_nan(): the coded missing value is what the app turns into NaN */
        CHECK_CLOSE(back[3], 9999.0, 1e-6);
        codes_handle_delete(h2);
    }
    /* io.py:407-412 GribMetadata(handle, headers_only=True): pproc reads bitsPerValue from the
     * ORIGINAL handle into self.extra, because the headers-only clone carries no data
     * representation section (its bitsPerValue reads 0) */
    CHECK_ERR(codes_get_long(h, "bitsPerValue", &n));
    CHECK(n > 0);
    {
        codes_handle* headers = codes_handle_clone_headers_only(h);
        CHECK(headers != 0);
        CHECK_ERR(codes_get_long(headers, "bitsPerValue", &n));
        CHECK_EQ(n, 0); /* no data section in the clone: the app caches the value before cloning */
        CHECK_ERR(codes_get_long(headers, "numberOfDataPoints", &v));
        CHECK_EQ(v, 65160);
        codes_handle_delete(headers);
    }
    codes_handle_delete(h);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);
    CHECK_ERR(codes_get_long(h, "edition", &n));
    CHECK_EQ(n, 2);
    codes_handle_delete(h);
    fclose(f);
    return 0;
}

/* ------------------------------------------------------- common/grib_helpers.py set_missing */
static int test_set_missing(void)
{
    codes_handle* h = codes_grib_handle_new_from_samples(0, "GRIB2");
    long n = 0;
    int err = 0, is_missing = 0;
    CHECK(h != 0);
    CHECK_ERR(set_key(h, "typeOfLevel", "isobaricInhPa"));
    CHECK_ERR(codes_set_long(h, "level", 500));
    /* grib_helpers.py:56-57 out_grib.set_missing(key) for every metadata value "MISSING":
     * it works for the keys the definitions allow to be missing ... codes_is_missing returns
     * the flag (1 = missing) and reports errors through its last argument */
    CHECK_ERR(codes_set_missing(h, "scaledValueOfFirstFixedSurface"));
    is_missing = codes_is_missing(h, "scaledValueOfFirstFixedSurface", &err);
    CHECK_ERR(err);
    CHECK_EQ(is_missing, 1);
    /* ... and a Python codes_get then yields the missing value (None/MISSING_LONG) */
    CHECK_ERR(codes_get_long(h, "scaledValueOfFirstFixedSurface", &n));
    CHECK_EQ(n, CODES_MISSING_LONG);
    /* a key the message does not have: set_missing fails with "not found", the app's exception */
    CHECK_ERR_IS(codes_set_missing(h, "numberOfDays"), CODES_NOT_FOUND);
    codes_handle_delete(h);
    return 0;
}

/* ---------------------------------------------------------------------- pts.py */
static int test_pts(const char* data_dir)
{
    char path[1024];
    FILE* f = 0;
    codes_handle* h = 0;
    codes_iterator* it = 0;
    const char* out = "./pproc_pts.grib";
    double* values = 0;
    long npoints = 0, n = 0, count = 0;
    int err = 0;
    char md5[64];
    double lat = 0, lon = 0, val = 0;

    /* pts.py:187-192 the template is a GRIB1 file shipped with pproc (O320/O640/O1280 grids);
     * an octahedral reduced Gaussian GRIB1 field of the data dir stands in for it */
    sprintf(path, "%s/reduced_gaussian_surface.grib1", data_dir);
    f = fopen(path, "rb");
    CHECK(f != 0);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);

    /* pts.py:195 N = codes_get(h, "numberOfDataPoints") */
    CHECK_ERR(codes_get_long(h, "numberOfDataPoints", &npoints));
    CHECK_EQ(npoints, 6114);

    /* pts.py:198 codes_get(h,"md5GridSection") + ".tree": the grid hash is a file name */
    CHECK_ERR(get_key(h, "md5GridSection", md5, sizeof(md5)));
    CHECK_STR(md5, "af72d3ce881a5cf5139ff66d9c0821b7");

    /* pts.py:208-223 the point iterator builds the k-d tree from (lat, lon) of every point */
    err = 0;
    it = codes_grib_iterator_new(h, 0, &err);
    CHECK_ERR(err);
    CHECK(it != 0);
    while (codes_grib_iterator_next(it, &lat, &lon, &val)) {
        if (count == 0) {
            CHECK_CLOSE(lat, 87.864, 1e-3);
            CHECK_CLOSE(lon, 0.0, 1e-9);
            CHECK_CLOSE(val, 245.53346252, 1e-6);
        }
        count++;
    }
    CHECK_EQ(count, npoints);        /* every grid point visited exactly once */
    CHECK_CLOSE(lat, -87.864, 1e-3); /* the iterator stopped on the southernmost point */
    CHECK_CLOSE(lon, 342.0, 1e-9);
    CHECK_CLOSE(val, 236.68190002, 1e-6);
    CHECK_ERR(codes_grib_iterator_delete(it));

    /* pts.py:427-436: output identity and precision. In GRIB1 "accuracy" is the bits-per-value
     * knob (definitions/grib1/data.grid_simple.def: alias accuracy = bitsPerValue) */
    CHECK_ERR(codes_set_double(h, "accuracy", 12));
    CHECK_ERR(codes_get_long(h, "bitsPerValue", &n));
    CHECK_EQ(n, 12);
    CHECK_ERR(codes_set_long(h, "dataDate", 20200101));
    CHECK_ERR(codes_set_long(h, "dataTime", 600));
    CHECK_ERR(set_key(h, "stepRange", "48"));
    CHECK_ERR(codes_get_long(h, "step", &n));
    CHECK_EQ(n, 48);
    CHECK_ERR(codes_set_long(h, "paramId", 167));

    /* pts.py:438 codes_set_values(h, val): the per-point probability of the fire-danger index */
    values = (double*)malloc(sizeof(double) * (size_t)npoints);
    CHECK(values != 0);
    for (n = 0; n < npoints; n++)
        values[n] = (double)(n % 101);
    CHECK_ERR(codes_set_double_array(h, "values", values, (size_t)npoints));
    free(values);
    CHECK_ERR(codes_get_long(h, "numberOfValues", &n));
    CHECK_EQ(n, 6114);

    /* pts.py:440-443 codes_write(h, f); codes_release(h) -- the C equivalent of the Python
     * codes_write is codes_get_message() followed by fwrite() */
    fclose(f);
    f = fopen(out, "wb");
    CHECK(f != 0);
    if (write_message(h, f))
        return 1;
    codes_handle_delete(h);
    fclose(f);

    f = fopen(out, "rb");
    CHECK(f != 0);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);
    CHECK_ERR(codes_get_long(h, "dataDate", &n));
    CHECK_EQ(n, 20200101);
    CHECK_ERR(codes_get_long(h, "dataTime", &n));
    CHECK_EQ(n, 600);
    CHECK_ERR(codes_get_long(h, "step", &n));
    CHECK_EQ(n, 48);
    CHECK_ERR(codes_get_long(h, "indicatorOfParameter", &n));
    CHECK_EQ(n, 167);
    CHECK_ERR(codes_get_long(h, "bitsPerValue", &n));
    CHECK_EQ(n, 12);
    {
        double first = -1;
        /* values is an array key: Python get_array/codes_get_values, here element-wise */
        CHECK_ERR(codes_get_double_element(h, "values", 0, &first));
        CHECK_CLOSE(first, 0.0, 1e-9);
    }
    /* the grid hash must survive the rewrite: it is the cache key of the tree */
    CHECK_ERR(get_key(h, "md5GridSection", md5, sizeof(md5)));
    CHECK_STR(md5, "af72d3ce881a5cf5139ff66d9c0821b7");
    codes_handle_delete(h);
    fclose(f);
    return 0;
}

/* ------------------------------------------------------------------ wind850.py */
static int test_wind850(const char* data_dir)
{
    char path[1024];
    FILE* f = 0;
    codes_handle* h = 0;
    codes_handle* r = 0;
    const char* out = "./pproc_wind850.grib";
    double* values = 0;
    double back = 0;
    long n = 0, v = 0;
    int err = 0;
    char s[32];

    sprintf(path, "%s/reduced_gaussian_surface.grib1", data_dir);
    f = fopen(path, "rb");
    CHECK(f != 0);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);
    fclose(f);

    /* wind850.py:131-133 the em/es outputs differ from the input only in these three keys */
    CHECK_ERR(get_key(h, "marsType", s, sizeof(s)));
    CHECK_STR(s, "an");
    CHECK_ERR(set_key(h, "marsType", "em"));
    CHECK_ERR(get_key(h, "marsType", s, sizeof(s)));
    CHECK_STR(s, "em");
    /* indicatorOfParameter is set as the *coded string* "010" (not as a number) */
    CHECK_ERR(set_key(h, "indicatorOfParameter", "010"));
    CHECK_ERR(codes_set_long(h, "gribTablesVersionNo", 128));
    CHECK_ERR(codes_get_long(h, "indicatorOfParameter", &n));
    CHECK_EQ(n, 10);
    CHECK_ERR(codes_get_long(h, "gribTablesVersionNo", &n));
    CHECK_EQ(n, 128);

    /* wind850.py:134 set_array("values", mean) then target.write() */
    CHECK_ERR(codes_get_long(h, "numberOfDataPoints", &n));
    values = (double*)malloc(sizeof(double) * (size_t)n);
    CHECK(values != 0);
    for (v = 0; v < n; v++)
        values[v] = 3.5 + (double)(v % 5);
    CHECK_ERR(codes_set_double_array(h, "values", values, (size_t)n));
    f = fopen(out, "wb");
    CHECK(f != 0);
    if (write_message(h, f))
        return 1;
    fclose(f);
    free(values);
    codes_handle_delete(h);

    f = fopen(out, "rb");
    CHECK(f != 0);
    r = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(r != 0);
    CHECK_ERR(get_key(r, "marsType", s, sizeof(s)));
    CHECK_STR(s, "em");
    CHECK_ERR(codes_get_long(r, "indicatorOfParameter", &n));
    CHECK_EQ(n, 10);
    CHECK_ERR(codes_get_double_element(r, "values", 0, &back));
    CHECK_CLOSE(back, 3.5, 1e-6);
    codes_handle_delete(r);
    fclose(f);
    return 0;
}

/* ------------------------------------------------- dataset.py FilteredReader._match, io.extract */
static int test_get_keys(const char* data_dir)
{
    char path[1024];
    FILE* f = 0;
    codes_handle* h = 0;
    int type = 0, err = 0;
    long n = 0;
    double d = 0;
    char s[64];

    sprintf(path, "%s/reduced_gaussian_pressure_level.grib1", data_dir);
    f = fopen(path, "rb");
    CHECK(f != 0);
    h = codes_grib_handle_new_from_file(0, f, &err);
    CHECK(h != 0);
    fclose(f);

    /* the native type is what decides which Python codes_get variant runs */
    CHECK_ERR(codes_get_native_type(h, "paramId", &type));
    CHECK_EQ(type, CODES_TYPE_LONG);
    CHECK_ERR(codes_get_native_type(h, "values", &type));
    CHECK_EQ(type, CODES_TYPE_DOUBLE);
    CHECK_ERR(codes_get_native_type(h, "gridType", &type));
    CHECK_EQ(type, CODES_TYPE_STRING);

    CHECK_ERR(codes_get_long(h, "paramId", &n));
    CHECK_ERR(codes_get_double(h, "step", &d));
    CHECK_ERR(get_key(h, "typeOfLevel", s, sizeof(s)));
    CHECK_STR(s, "isobaricInhPa");
    /* dataset.py:137 message.get(key, notset, ktype=tp): the grouping keys of a request */
    CHECK_ERR(get_key(h, "mars.levtype", s, sizeof(s)));
    CHECK_STR(s, "pl");
    CHECK_ERR(codes_get_long(h, "level", &n));
    CHECK(n > 0);

    /* _match()/extract() on a key the message has not: "not found", answered as the default */
    CHECK_ERR_IS(codes_get_long(h, "numberOfReforecastYearsInModelClimate", &n), CODES_NOT_FOUND);
    CHECK_ERR_IS(get_key(h, "noSuchKeyAtAll", s, sizeof(s)), CODES_NOT_FOUND);
    CHECK(!codes_is_defined(h, "noSuchKeyAtAll"));
    CHECK(codes_is_defined(h, "paramId"));

    /* clustereps/io.py:66 and read_ensemble_grib: latitudes/longitudes arrays of the grid */
    {
        size_t size = 0;
        double* lat = 0;
        CHECK_ERR(codes_get_size(h, "latitudes", &size));
        CHECK_EQ(size, 6114);
        lat = (double*)malloc(sizeof(double) * size);
        CHECK(lat != 0);
        CHECK_ERR(codes_get_double_array(h, "latitudes", lat, &size));
        /* the northernmost latitude of the N=32 octahedral reduced Gaussian grid */
        CHECK_CLOSE(lat[0], 87.864, 1e-3);
        CHECK_CLOSE(lat[size - 1], -87.864, 1e-3);
        free(lat);
    }
    codes_handle_delete(h);
    return 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);  // data directory
    const char* data_dir = argv[1];
    RUN(test_clustereps());
    RUN(test_construct_message(ECCODES_APPS_HAVE_AEC));
    RUN(test_set_missing());
    RUN(test_pts(data_dir));
    RUN(test_wind850(data_dir));
    RUN(test_get_keys(data_dir));
    const char* outputs[] = { "pproc_clusters.grib", "pproc_construct.grib", "pproc_pts.grib", "pproc_wind850.grib" };
    for (const char* output : outputs)
        CHECK(remove(output) == 0);
    return 0;
}
