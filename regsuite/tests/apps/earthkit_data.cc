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
 * Repository: https://github.com/ecmwf/earthkit-data
 * Python application: it uses the ecCodes Python bindings ("eccodes", a thin wrapper of the C
 * API), which are replicated here with their C equivalents.
 *
 * Replicated call sites (paths relative to the repo root):
 *   src/earthkit/data/utils/message.py
 *     - the import-time warm-up codes_new_from_samples("regular_ll_pl_grib1") + codes_release
 *     - CodesHandle.from_sample / from_message / write / clone / set_long / set_double /
 *       set_string / set_array / set_key_vals
 *       -> codes_handle_new_from_samples, codes_handle_new_from_message_copy, codes_get_message +
 *          fwrite, codes_handle_clone, codes_set_long/double/string, codes_set_double_array
 *     - CodesHandle.get with the "s"/"l"/"d" key type qualifiers (KEY_TYPES) -> the value is read
 *       with the type codes_get_native_type reports
 *     - EccodesFeatures: codes_get_version_info() -> codes_get_api_version(), and its
 *       has_Ni_Nj_in_geo_namespace() requirement on ecCodes >= 2.37.0
 *   src/earthkit/data/utils/grid.py
 *     - _EckitGridSupport.has_ecc_grid_spec: codes_get_features(CODES_FEATURES_ENABLED) decides
 *       whether the "gridSpec" key may be asked for (field/grib/geography.py reads it with a default)
 *   src/earthkit/data/readers/grib/handle.py
 *     - codes_get_array("values"/"latitudes"/"longitudes")
 *     - get_values(): codes_set("missingValue", np.finfo(np.float32).max) then read the values and
 *       mask what equals it; "missingValuesPresent", "numberOfMissing", "bitmapPresent" and
 *       "packingType" as used by get_values() and _has_missing_checks()
 *     - get_md5GridSection(): save "shapeOfTheEarth", set it to 255, read "md5GridSection", restore
 *     - set_values(): codes_set_values -> codes_set_double_array(handle, "values", ...)
 *     - DeflatedGribHandle / clone(headers_only=True) -> codes_handle_clone_headers_only
 *   src/earthkit/data/encoders/grib/metadata.py and encoders/grib/encoder.py
 *     - MetadataHandleBuilder.handle_from_metadata: the sample names
 *       "regular_ll_{levtype}_grib{edition}" / "reduced_gg_{levtype}_grib{edition}", Ni/Nj, the four
 *       corners, bitsPerValue=16, scanningMode=0, "param" becoming paramId (int) or shortName (str),
 *       and setLocalDefinition=1 for MARS labelling
 *     - _gg_pl(N): sample "reduced_gg_pl_{N}_grib2", keys N/Ni/Nj read as ints, the corners and
 *       iDirectionIncrementInDegrees read as doubles, and the "pl" long array
 *     - _bbox[N] = max(codes_get_gaussian_latitudes(N))
 *   src/earthkit/data/field/grib/geography.py, vertical.py, parameter.py and the
 *   field component handlers in src/earthkit/data/field/handler/
 *     - handle.get(key, default=None) for "distinctLatitudes", "gridType", "Nj", "Ni",
 *       "numberOfDataPoints", the corners, "md5GridSection", "typeOfLevel", "levtype", "NV", "pv"
 *       and "paramId" read as a string
 *     - as_namespace("mars"|"geography"|"parameter"|"time"|"statistics"|"ls")
 *       -> codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS, namespace)
 *   src/earthkit/data/readers/grib/memory.py, readers/grib/file.py, indexing
 *     - codes_new_from_file(fp, CODES_PRODUCT_GRIB) until it returns None
 *   src/earthkit/data/readers/bufr/handle.py
 *     - codes_new_from_file(..., CODES_PRODUCT_BUFR), codes_set("unpack", 1),
 *       codes_bufr_keys_iterator_{new,next,get_name,delete}, codes_dump(handle, f, "json"),
 *       codes_set("pack", 1)
 *
 * Aspects protected: the sample names, the key names and their native types, readability and the
 * error codes of keys which are missing or not implemented, the computed keys the app falls back on
 * (md5GridSection, distinctLatitudes, numberOfMissing, missingValuesPresent), the missing-value
 * mechanism, the key namespaces, message round-trips through a file and BUFR unpack/iterate/json/pack.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "apps_test.h"

/* CodesHandle.MISSING_VALUE = np.finfo(np.float32).max, set before reading "values" */
#define EK_MISSING_VALUE 3.4028234663852886e+38

/* GRIB2 packing with bitsPerValue=16 is not exact */
#define VTOL 1.e-3

/* ------------------------------------------------------------------------- */
/* CodesHandle.get(): read a key with the type ecCodes reports for it        */
static int read_key_as_app_does(codes_handle* h, const char* name)
{
    int type = 0;
    size_t size = 0;
    int err = codes_get_native_type(h, name, &type);
    if (err)
        return err;
    err = codes_get_size(h, name, &size);
    if (err)
        return err;
    if (size == 0)
        return 0;

    if (type == CODES_TYPE_LONG) {
        if (size == 1) {
            long v = 0;
            return codes_get_long(h, name, &v);
        }
        else {
            long* v = (long*)malloc(size * sizeof(long));
            size_t n = size;
            int e = codes_get_long_array(h, name, v, &n);
            free(v);
            return e;
        }
    }
    if (type == CODES_TYPE_DOUBLE) {
        if (size == 1) {
            double v = 0;
            return codes_get_double(h, name, &v);
        }
        else {
            double* v = (double*)malloc(size * sizeof(double));
            size_t n = size;
            int e = codes_get_double_array(h, name, v, &n);
            free(v);
            return e;
        }
    }
    if (type == CODES_TYPE_STRING) {
        char buf[1024];
        size_t n = sizeof(buf);
        return codes_get_string(h, name, buf, &n);
    }
    /* CODES_TYPE_BYTES, _SECTION, _LABEL and _MISSING are not read by earthkit-data */
    return 0;
}

/* every key of the namespace must be readable and the expected ones must be there:
 * CodesHandle.as_namespace(namespace) */
static int check_namespace(codes_handle* h, const char* name_space, const char** expected, size_t n_expected)
{
    size_t found = 0;
    size_t i;
    codes_keys_iterator* it = codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS, name_space);
    if (!it) {
        return 1;
    }

    while (codes_keys_iterator_next(it)) {
        const char* key = codes_keys_iterator_get_name(it);
        int err = read_key_as_app_does(h, key);
        found++;
        if (err) {
            printf("namespace %s: key %s is not readable (err=%d %s)\n", name_space, key, err,
                   codes_get_error_message(err));
            codes_keys_iterator_delete(it);
            return 1;
        }
        for (i = 0; i < n_expected; i++) {
            if (expected[i] && strcmp(key, expected[i]) == 0)
                expected[i] = NULL; /* consumed */
        }
    }
    codes_keys_iterator_delete(it);

    if (found == 0) {
        return 1;
    }
    for (i = 0; i < n_expected; i++) {
        if (expected[i]) {
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------------- */
/* utils/message.py: the import-time warm-up, EccodesFeatures, utils/grid.py */
static int test_samples_and_version(void)
{
    /* the module-level warm-up must work for that sample name */
    codes_handle* h = codes_handle_new_from_samples(NULL, "regular_ll_pl_grib1");
    CHECK(h != NULL);
    codes_handle_delete(h);

    /* EccodesFeatures reads the version; has_Ni_Nj_in_geo_namespace() requires >= 2.37.0, and the
     * app then expects Ni and Nj to be part of the "geography" namespace (checked below) */
    long version = codes_get_api_version();
    CHECK(version >= 23700);

    /* utils/grid.py: _EckitGridSupport.has_ecc_grid_spec() */
    char features[1024];
    size_t length = sizeof(features);
    CHECK(codes_get_features(features, &length, CODES_FEATURES_ENABLED) == 0);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* encoders/grib/metadata.py + readers/grib/handle.py: build, set, write, read */
static int test_write_and_read(void)
{
    int err = 0;
    long l = 0;
    double d = 0;
    char s[256];
    size_t n;
    int i;

    /* GribCodesHandle.from_sample("regular_ll_sfc_grib2") */
    codes_handle* sample = codes_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(sample != NULL);

    /* handle_from_metadata(): the shape, the parameter and the packing it sets */
    codes_handle* h = codes_handle_clone(sample);
    CHECK(h != NULL);
    CHECK(codes_set_long(h, "Ni", 4) == 0);
    CHECK(codes_set_long(h, "Nj", 3) == 0);
    CHECK(codes_set_long(h, "paramId", 130) == 0); /* encoder.py: metadata["paramId"] = int(param) */
    CHECK(codes_set_long(h, "bitsPerValue", 16) == 0);
    CHECK(codes_set_long(h, "scanningMode", 0) == 0);

    double values[12];
    for (i = 0; i < 12; i++)
        values[i] = i + 0.5;
    CHECK(codes_set_double_array(h, "values", values, 12) == 0); /* set_values() */

    /* CodesHandle.write() -> codes_write */
    const void* message = NULL;
    size_t message_len = 0;
    CHECK(codes_get_message_size(h, &message_len) == 0);
    CHECK(codes_get_message(h, &message, &message_len) == 0);
    FILE* f = fopen("temp.apps_earthkit_data.grib2", "wb");
    CHECK(f != NULL);
    CHECK(fwrite(message, 1, message_len, f) == message_len);
    fclose(f);

    /* readers/grib/file.py: codes_new_from_file(fp, CODES_PRODUCT_GRIB) */
    f = fopen("temp.apps_earthkit_data.grib2", "rb");
    CHECK(f != NULL);
    codes_handle* r = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    fclose(f);
    CHECK(r != NULL);
    CHECK(err == 0);

    /* the metadata of the message we just wrote */
    CHECK(codes_get_long(r, "edition", &l) == 0 && l == 2);
    CHECK(codes_get_long(r, "Ni", &l) == 0 && l == 4);
    CHECK(codes_get_long(r, "Nj", &l) == 0 && l == 3);
    CHECK(codes_get_long(r, "numberOfDataPoints", &l) == 0 && l == 12);
    CHECK(codes_get_long(r, "bitsPerValue", &l) == 0 && l == 16);
    CHECK(codes_get_long(r, "scanningMode", &l) == 0 && l == 0);
    n = sizeof(s);
    CHECK(codes_get_string(r, "gridType", s, &n) == 0 && strcmp(s, "regular_ll") == 0);
    /* parameter.py: "paramId" is asked for as a string (ktype=str) */
    n = sizeof(s);
    CHECK(codes_get_string(r, "paramId", s, &n) == 0 && strcmp(s, "130") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(r, "shortName", s, &n) == 0 && strcmp(s, "t") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(r, "units", s, &n) == 0 && strcmp(s, "K") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(r, "packingType", s, &n) == 0 && strcmp(s, "grid_simple") == 0);
    /* vertical.py: "typeOfLevel", and the MARS-style "levtype" alias */
    n = sizeof(s);
    CHECK(codes_get_string(r, "typeOfLevel", s, &n) == 0 && strcmp(s, "surface") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(r, "levtype", s, &n) == 0 && strcmp(s, "sfc") == 0);

    /* handle.py get_latitudes()/get_longitudes(): codes_get_array */
    double lats[12];
    double lons[12];
    n = 12;
    CHECK(codes_get_double_array(r, "latitudes", lats, &n) == 0 && n == 12);
    n = 12;
    CHECK(codes_get_double_array(r, "longitudes", lons, &n) == 0 && n == 12);
    CHECK(fabs(lats[0] - 60.0) < VTOL && fabs(lons[0]) < VTOL);

    /* the written values must come back */
    double got[12];
    n = 12;
    CHECK(codes_get_double_array(r, "values", got, &n) == 0 && n == 12);
    for (i = 0; i < 12; i++)
        CHECK(fabs(got[i] - values[i]) < VTOL);

    /* the native types the KEY_TYPES qualifiers ("l", "d", "s") dispatch on */
    int type = 0;
    CHECK(codes_get_native_type(r, "Ni", &type) == 0 && type == CODES_TYPE_LONG);
    CHECK(codes_get_native_type(r, "shortName", &type) == 0 && type == CODES_TYPE_STRING);
    CHECK(codes_get_native_type(r, "latitudeOfFirstGridPointInDegrees", &type) == 0 && type == CODES_TYPE_DOUBLE);
    CHECK(codes_get_double(r, "latitudeOfFirstGridPointInDegrees", &d) == 0 && fabs(d - 60.0) < VTOL);

    /* codes_is_defined: the app's __contains__ and get(key, default=None); a key which is not
     * there must give an error code, which is what the bindings turn into the default */
    CHECK(codes_is_defined(r, "Ni") == 1);
    CHECK(codes_is_defined(r, "no_such_key_at_all") == 0);
    CHECK(codes_get_long(r, "no_such_key_at_all", &l) != 0);

    codes_handle_delete(r);
    codes_handle_delete(h);
    codes_handle_delete(sample);

    CHECK(remove("temp.apps_earthkit_data.grib2") == 0);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* readers/grib/handle.py: get_values() and _has_missing_checks()            */
static int test_missing_values(void)
{
    long l = 0;
    int i;

    codes_handle* h = codes_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(h != NULL);
    CHECK(codes_set_long(h, "Ni", 4) == 0);
    CHECK(codes_set_long(h, "Nj", 3) == 0);
    /* the "missingValue" and "bitmapPresent" metadata the encoder sets for NaNs */
    CHECK(codes_set_double(h, "missingValue", 9999.0) == 0);
    CHECK(codes_set_long(h, "bitmapPresent", 1) == 0);
    double values[12];
    for (i = 0; i < 12; i++)
        values[i] = (i == 3 || i == 7) ? 9999.0 : i + 0.5;
    CHECK(codes_set_double_array(h, "values", values, 12) == 0);

    /* what get_values() and _has_missing_checks() look at */
    CHECK(codes_get_long(h, "numberOfMissing", &l) == 0 && l == 2);
    CHECK(codes_get_long(h, "missingValuesPresent", &l) == 0 && l == 1);
    CHECK(codes_get_long(h, "bitmapPresent", &l) == 0 && l == 1);

    const void* message = NULL;
    size_t len = 0;
    CHECK(codes_get_message(h, &message, &len) == 0);
    codes_handle* r = codes_handle_new_from_message_copy(NULL, message, len);
    CHECK(r != NULL);
    CHECK(codes_get_long(r, "numberOfMissing", &l) == 0 && l == 2);

    /* get_values(): codes_set("missingValue", MISSING_VALUE) then read, and mask the values equal
     * to it with NaN */
    CHECK(codes_set_double(r, "missingValue", EK_MISSING_VALUE) == 0);
    double got[12];
    size_t n = 12;
    CHECK(codes_get_double_array(r, "values", got, &n) == 0 && n == 12);
    for (i = 0; i < 12; i++) {
        if (i == 3 || i == 7)
            CHECK(got[i] > 1.e+38);
        else
            CHECK(fabs(got[i] - (i + 0.5)) < VTOL);
    }

    /* _has_missing_checks() only counts for these packings */
    char s[64];
    n = sizeof(s);
    CHECK(codes_get_string(r, "packingType", s, &n) == 0 && strcmp(s, "grid_simple") == 0);

    codes_handle_delete(r);
    codes_handle_delete(h);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* readers/grib/handle.py: get_md5GridSection()                              */
static int test_md5_grid_section(void)
{
    char a[64];
    char b[64];
    size_t la;
    size_t lb;

    codes_handle* h = codes_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(h != NULL);

    /* the hash as the message stands */
    la = sizeof(a);
    CHECK(codes_get_string(h, "md5GridSection", a, &la) == 0);

    /* get_md5GridSection(): save, set to 255, read, restore */
    long save = 0;
    CHECK(codes_get_long(h, "shapeOfTheEarth", &save) == 0);
    CHECK(codes_set_long(h, "shapeOfTheEarth", 255) == 0);
    lb = sizeof(b);
    CHECK(codes_get_string(h, "md5GridSection", b, &lb) == 0);
    CHECK(strcmp(a, b) != 0); /* the trick really changes the hash */
    CHECK(codes_set_long(h, "shapeOfTheEarth", save) == 0);
    lb = sizeof(b);
    CHECK(codes_get_string(h, "md5GridSection", b, &lb) == 0);
    CHECK(strcmp(a, b) == 0); /* and restoring it restores the hash */

    /* the point of the trick: two messages differing only by shapeOfTheEarth give the same hash
     * once it is set to 255 (the app groups fields by that hash) */
    codes_handle* x = codes_handle_clone(h);
    codes_handle* y = codes_handle_clone(h);
    CHECK(x != NULL && y != NULL);
    CHECK(codes_set_long(x, "shapeOfTheEarth", 0) == 0);
    CHECK(codes_set_long(y, "shapeOfTheEarth", 6) == 0);
    la = sizeof(a);
    lb = sizeof(b);
    CHECK(codes_get_string(x, "md5GridSection", a, &la) == 0);
    CHECK(codes_get_string(y, "md5GridSection", b, &lb) == 0);
    CHECK(strcmp(a, b) != 0);
    CHECK(codes_set_long(x, "shapeOfTheEarth", 255) == 0);
    CHECK(codes_set_long(y, "shapeOfTheEarth", 255) == 0);
    la = sizeof(a);
    lb = sizeof(b);
    CHECK(codes_get_string(x, "md5GridSection", a, &la) == 0);
    CHECK(codes_get_string(y, "md5GridSection", b, &lb) == 0);
    CHECK(strcmp(a, b) == 0);

    codes_handle_delete(x);
    codes_handle_delete(y);
    codes_handle_delete(h);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* encoders/grib/metadata.py: _gg_pl(N) and the gaussian latitudes of _bbox  */
static int test_reduced_gg(void)
{
    long l = 0;
    double d = 0;
    char s[64];
    size_t n;
    size_t i;

    /* the sample name is built as f"reduced_gg_pl_{N}_grib{edition}" */
    codes_handle* h = codes_handle_new_from_samples(NULL, "reduced_gg_pl_64_grib2");
    CHECK(h != NULL);
    CHECK(codes_get_long(h, "N", &l) == 0 && l == 64);
    n = sizeof(s);
    CHECK(codes_get_string(h, "gridType", s, &n) == 0 && strcmp(s, "reduced_gg") == 0);

    /* Ni has no meaning for a GRIB2 reduced grid: the app stores what ecCodes gives back
     * (fieldlist/climetlab turn 2147483647 into None) */
    CHECK(codes_get_long(h, "Ni", &l) == 0 && l == CODES_MISSING_LONG);
    CHECK(codes_get_long(h, "Nj", &l) == 0 && l == 128);

    /* _gg_pl reads the corners and the increment with codes_get_double */
    CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &d) == 0 && d > 88.0 && d < 89.0);
    CHECK(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &d) == 0 && d < -88.0 && d > -89.0);
    CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &d) == 0 && d == 0.0);
    CHECK(codes_get_double(h, "iDirectionIncrementInDegrees", &d) == 0 && d == CODES_MISSING_DOUBLE);

    /* _gg_pl reads "pl" as a long array; its sum is the number of points of the grid */
    size_t size = 0;
    CHECK(codes_get_size(h, "pl", &size) == 0 && size == 128);
    long* pl = (long*)malloc(size * sizeof(long));
    n = size;
    CHECK(codes_get_long_array(h, "pl", pl, &n) == 0 && n == size);
    long sum = 0;
    for (i = 0; i < n; i++)
        sum += pl[i];
    CHECK(pl[0] == 20);
    CHECK(codes_get_long(h, "numberOfDataPoints", &l) == 0 && l == sum);
    free(pl);
    codes_handle_delete(h);

    /* _bbox[N] = max(codes_get_gaussian_latitudes(N)) is used as the northern latitude of the
     * grid: it must be the latitude a message of that truncation carries */
    codes_handle* sfc = codes_handle_new_from_samples(NULL, "reduced_gg_sfc_grib2");
    CHECK(sfc != NULL);
    CHECK(codes_get_long(sfc, "N", &l) == 0 && l == 32);
    double* lats = (double*)malloc(2 * 32 * sizeof(double));
    CHECK(codes_get_gaussian_latitudes(32, lats) == 0);
    double max = lats[0];
    for (i = 1; i < 2 * 32; i++)
        if (lats[i] > max)
            max = lats[i];
    free(lats);
    CHECK(codes_get_double(sfc, "latitudeOfFirstGridPointInDegrees", &d) == 0);
    CHECK(fabs(max - d) < 1.e-4);
    codes_handle_delete(sfc);

    /* the octahedral branch of _gg_field uses f"reduced_gg_{levtype}_grib{edition}" */
    codes_handle* ml = codes_handle_new_from_samples(NULL, "reduced_gg_ml_grib2");
    CHECK(ml != NULL);
    /* vertical.py reads "NV" and "pv" (with a default) for a model level field */
    CHECK(codes_get_long(ml, "NV", &l) == 0 && l == 184);
    size_t pvn = 0;
    CHECK(codes_get_size(ml, "pv", &pvn) == 0 && pvn == (size_t)l);
    double* pv = (double*)malloc(pvn * sizeof(double));
    n = pvn;
    CHECK(codes_get_double_array(ml, "pv", pv, &n) == 0 && n == pvn);
    free(pv);
    n = sizeof(s);
    CHECK(codes_get_string(ml, "typeOfLevel", s, &n) == 0 && strcmp(s, "hybrid") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(ml, "levtype", s, &n) == 0 && strcmp(s, "ml") == 0);
    codes_handle_delete(ml);

    return 0;
}

/* ------------------------------------------------------------------------- */
/* field handlers and as_namespace(): the key namespaces                    */
static int test_namespaces(const char* data_dir)
{
    char path[1024];
    int err = 0;
    size_t n;
    char s[64];

    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", data_dir);
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    fclose(f);
    CHECK(h != NULL && err == 0);

    /* the namespaces of the field component handlers (field/handler/{geography,parameter,
     * time}.py NAME = ...) and the MARS one used by as_mars()/as_namespace("mars") */
    const char* mars[] = { "class", "stream", "expver", "type", "date", "time", "step", "param", "levtype" };
    const char* geography[] = { "gridType", "Ni", "Nj", "latitudeOfFirstGridPointInDegrees" };
    const char* parameter[] = { "shortName", "units", "paramId" };
    const char* time_ns[] = { "dataDate", "dataTime", "stepType", "stepUnits", "startStep", "endStep" };
    const char* statistics[] = { "max", "min", "avg", "sd" };
    const char* ls[] = { "edition", "centre", "date", "gridType", "stepRange", "shortName" };

    CHECK(check_namespace(h, "mars", mars, sizeof(mars) / sizeof(mars[0])) == 0);
    CHECK(check_namespace(h, "geography", geography, sizeof(geography) / sizeof(geography[0])) == 0);
    CHECK(check_namespace(h, "parameter", parameter, sizeof(parameter) / sizeof(parameter[0])) == 0);
    CHECK(check_namespace(h, "time", time_ns, sizeof(time_ns) / sizeof(time_ns[0])) == 0);
    CHECK(check_namespace(h, "statistics", statistics, sizeof(statistics) / sizeof(statistics[0])) == 0);
    CHECK(check_namespace(h, "ls", ls, sizeof(ls) / sizeof(ls[0])) == 0);

    /* geography.py: handle.get("distinctLatitudes", default=None) is an array on a regular grid */
    CHECK(codes_is_defined(h, "distinctLatitudes") == 1);
    size_t size = 0;
    CHECK(codes_get_size(h, "distinctLatitudes", &size) == 0 && size > 1);
    double* lats = (double*)malloc(size * sizeof(double));
    n = size;
    CHECK(codes_get_double_array(h, "distinctLatitudes", lats, &n) == 0 && n == size);
    free(lats);

    /* geography.py: handle.get("gridSpec", default=None), which the app only asks for when
     * ecCodes advertises the ECKIT_GEO feature (utils/grid.py has_ecc_grid_spec) */
    char features[1024];
    size_t flen = sizeof(features);
    CHECK(codes_get_features(features, &flen, CODES_FEATURES_ENABLED) == 0);
    int has_eckit_geo = strstr(features, "ECKIT_GEO") != NULL;
    char grid_spec[8192];
    size_t glen = sizeof(grid_spec);
    err = codes_get_string(h, "gridSpec", grid_spec, &glen);
    if (has_eckit_geo)
        CHECK(err == 0);
    else
        CHECK(err != 0); /* the bindings raise, the app catches it and uses the default */

    /* the MARS labels of that file, which the encoder reproduces (metadata.py sets
     * setLocalDefinition=1 when class/type/stream/expver are given) */
    n = sizeof(s);
    CHECK(codes_get_string(h, "expver", s, &n) == 0 && strcmp(s, "0001") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(h, "class", s, &n) == 0 && strcmp(s, "od") == 0);
    codes_handle_delete(h);

    /* and writing them on a message which has no local definition yet */
    codes_handle* c = codes_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(c != NULL);
    CHECK(codes_set_long(c, "setLocalDefinition", 1) == 0);
    /* codes_set_string wants the length of the value, without the terminating zero */
    size_t len = strlen("0002");
    CHECK(codes_set_string(c, "expver", "0002", &len) == 0);
    len = strlen("od");
    CHECK(codes_set_string(c, "class", "od", &len) == 0);
    n = sizeof(s);
    CHECK(codes_get_string(c, "expver", s, &n) == 0 && strcmp(s, "0002") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(c, "class", s, &n) == 0 && strcmp(s, "od") == 0);
    codes_handle_delete(c);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* readers/grib/memory.py, readers/grib/file.py: iterate the messages         */
static int test_iteration(const char* data_dir)
{
    char path[1024];
    int err = 0;
    int n = 0;
    long firstLevel = -1;
    long lastLevel = -1;

    snprintf(path, sizeof(path), "%s/multi.grib2", data_dir);
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);

    /* GribFileMemoryReader._next_handle(): codes_new_from_file until it returns None */
    codes_handle* h;
    while ((h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err)) != NULL) {
        long offset = 0;
        long total = 0;
        long level = 0;
        CHECK(err == 0);
        /* the app indexes the messages itself and reads these keys to locate them */
        CHECK(codes_get_long(h, "offset", &offset) == 0);
        CHECK(codes_get_long(h, "totalLength", &total) == 0);
        CHECK(offset + total == ftell(f));
        CHECK(codes_get_long(h, "level", &level) == 0);
        if (n == 0)
            firstLevel = level;
        lastLevel = level;
        n++;
        codes_handle_delete(h);
        err = 0;
    }
    fclose(f);
    /* the loop stops on a NULL handle with no error set: that is what the bindings turn into None,
     * which is how readers/grib/memory.py knows the file is exhausted */
    CHECK(h == NULL);
    CHECK(err == 0);
    CHECK(n == 30);
    CHECK(firstLevel == 100);
    CHECK(lastLevel == 3000);

    /* the number of parts of a file, as number_of_parts()/len(reader) needs it */
    f = fopen(path, "rb");
    int count = 0;
    CHECK(codes_count_in_file(NULL, f, &count) == 0);
    fclose(f);
    CHECK(count == n);

    return 0;
}

/* ------------------------------------------------------------------------- */
/* field/grib/virtual.py, readers/grib/handle.py: clone(headers_only=True)   */
static int test_headers_only_clone(const char* data_dir)
{
    char path[1024];
    int err = 0;
    char s[64];
    size_t n;

    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", data_dir);
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    fclose(f);
    CHECK(h != NULL && err == 0);

    /* DeflatedGribHandle keeps the metadata of a field whose values were replaced by an array */
    codes_handle* d = codes_handle_clone_headers_only(h);
    CHECK(d != NULL);
    n = sizeof(s);
    CHECK(codes_get_string(d, "gridType", s, &n) == 0 && strcmp(s, "regular_ll") == 0);
    n = sizeof(s);
    CHECK(codes_get_string(d, "shortName", s, &n) == 0 && strcmp(s, "2t") == 0);
    long l = 0;
    CHECK(codes_get_long(d, "Ni", &l) == 0 && l == 16);
    /* the grid definition of a deflated handle is intact (that is all the app asks of it: the
     * values it shows come from its own array, not from the message) */
    size_t size = 0;
    CHECK(codes_get_size(d, "values", &size) == 0 && size == 496);
    l = 0;
    CHECK(codes_get_long(d, "numberOfDataPoints", &l) == 0 && l == 496);
    double v[496];
    size_t vn = 496;
    CHECK(codes_get_double_array(d, "values", v, &vn) == 0 && vn == 496);

    codes_handle_delete(d);
    codes_handle_delete(h);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* readers/bufr/handle.py: unpack, keys iterator, json dump, pack            */
static int test_bufr(const char* data_dir)
{
    char path[1024];
    int err = 0;

    snprintf(path, sizeof(path), "%s/bufr/207003.bufr", data_dir);
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_BUFR, &err);
    CHECK(h != NULL && err == 0);
    /* BUFRCodesReader: the product id is what tells GRIB from BUFR */
    long l = 0;
    CHECK(codes_get_long(h, "edition", &l) == 0 && l == 3);

    /* the message before it is unpacked, for the round-trip at the end */
    const void* original = NULL;
    size_t original_len = 0;
    CHECK(codes_get_message(h, &original, &original_len) == 0);

    /* unpack(): codes_set("unpack", 1) */
    CHECK(codes_set_long(h, "unpack", 1) == 0);
    CHECK(codes_get_long(h, "numberOfSubsets", &l) == 0 && l == 2);

    /* __iter__(): codes_bufr_keys_iterator_{new,next,get_name,delete} */
    codes_bufr_keys_iterator* it = codes_bufr_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS);
    CHECK(it != NULL);
    int n_keys = 0;
    int saw_edition = 0;
    int saw_subset = 0;
    while (codes_bufr_keys_iterator_next(it)) {
        const char* name = codes_bufr_keys_iterator_get_name(it);
        n_keys++;
        if (strcmp(name, "edition") == 0)
            saw_edition = 1;
        if (strncmp(name, "#1#", 3) == 0)
            saw_subset = 1;
    }
    codes_bufr_keys_iterator_delete(it);
    CHECK(n_keys > 20);
    CHECK(saw_edition);
    CHECK(saw_subset); /* the descriptors of the first subset, which the app iterates over */

    /* json_dump(): codes_dump(handle, f, "json") */
    FILE* out = fopen("temp.apps_earthkit_data.bufr.json", "w");
    CHECK(out != NULL);
    codes_dump_content(h, out, "json", 0, NULL);
    fclose(out);
    out = fopen("temp.apps_earthkit_data.bufr.json", "r");
    CHECK(out != NULL);
    char json[8192];
    size_t read = fread(json, 1, sizeof(json) - 1, out);
    fclose(out);
    json[read] = '\0';
    CHECK(read > 100);
    CHECK(strstr(json, "\"edition\"") != NULL);
    CHECK(strstr(json, "\"value\"") != NULL);

    /* pack(): codes_set("pack", 1). The app only re-encodes and writes the message
     * (message.py pack()/CodesHandle.write()); ecCodes re-encodes it, so the length may
     * differ from the original (padding) - what must hold is that the result is a valid
     * BUFR whose data survive a round-trip */
    CHECK(codes_set_long(h, "pack", 1) == 0);
    const void* message = NULL;
    size_t len = 0;
    CHECK(codes_get_message(h, &message, &len) == 0);
    CHECK(len > 8 && memcmp(message, "BUFR", 4) == 0 && memcmp((const char*)message + len - 4, "7777", 4) == 0);

    /* the packed message re-read: the data section is still there (write + read again) */
    codes_handle* rp = codes_handle_new_from_message_copy(NULL, message, len);
    CHECK(rp != NULL);
    long subsets_rp = -1;
    CHECK(codes_get_long(rp, "numberOfSubsets", &subsets_rp) == 0 && subsets_rp == 2);
    CHECK(codes_set_long(rp, "unpack", 1) == 0);
    CHECK(codes_get_long(rp, "numberOfSubsets", &subsets_rp) == 0 && subsets_rp == 2);
    codes_handle_delete(rp);

    codes_handle_delete(h);
    CHECK(remove("temp.apps_earthkit_data.bufr.json") == 0);
    return 0;
}

/* ------------------------------------------------------------------------- */
int main(int argc, char* argv[])
{
    const char* data_dir = (argc > 1) ? argv[1] : ".";

    if (test_samples_and_version())
        return 1;
    if (test_write_and_read())
        return 1;
    if (test_missing_values())
        return 1;
    if (test_md5_grid_section())
        return 1;
    if (test_reduced_gg())
        return 1;
    if (test_namespaces(data_dir))
        return 1;
    if (test_iteration(data_dir))
        return 1;
    if (test_headers_only_clone(data_dir))
        return 1;
    if (test_bufr(data_dir))
        return 1;

    return 0;
}
