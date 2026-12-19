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
 * Repository: fieldlist (https://github.com/ecmwf/fieldlist)
 *
 * fieldlist is a Python library; its direct eccodes usage is through the Python
 * bindings (thin C wrappers), replicated here with the C API:
 *
 *  - fieldlist/readers/grib/parsing.py::_index_grib_file/parse_field
 *      eccodes.codes_grib_new_from_file(f)   -> codes_handle_new_from_file
 *      h.get_long("offset"), h.get_long("totalLength") -> codes_get_long
 *      h.get_string("paramId"), h.get("md5GridSection") -> codes_get_string
 *      with_statistics: values.mean()/std()/min()/max() computed from values
 *  - fieldlist/readers/grib/codes.py::CodesHandle
 *      get_md5GridSection(): save "shapeOfTheEarth", codes_set_long(...,255),
 *      codes_get_string("md5GridSection"), restore (works around eccodes
 *      computing md5 on the fly and inconsistent shapeOfTheEarth values)
 *      -> codes_get_long/codes_set_long/codes_get_string
 *      get_values(): codes_set("missingValue", float32 max); codes_get_values;
 *      if get_long("bitmapPresent"): missing points -> NaN
 *      -> codes_set_double + codes_get_double_array
 *      as_mars(): keys(namespace="mars"), r["param"] = get("shortName")
 *      -> codes_keys_iterator_new/next/get_name/delete
 *  - fieldlist/readers/grib/codes.py::CodesReader.at_offset
 *      file.seek(offset); codes_new_from_file -> fseek + codes_handle_new_from_file
 *      (fields are re-opened individually from the cached file by byte offset)
 *  - fieldlist/utils/summary.py GRIB_LS_KEYS / GRIB_DESCRIBE_KEYS: the ls and
 *      describe column keys read per message -> codes_get_string
 *  - fieldlist/sources/dummy_source.py::generate_grib
 *      opens its shipped dummy.grib ONCE (codes_new_from_file), then for each
 *      request combination sets keys on the same handle and writes the message
 *      (codes_write), finally codes_release. Requests in
 *      tests/sources/test_multi.py: date=20000101..20000108 (int -> codes_set_long)
 *      -> codes_get_message + fwrite
 *
 * Data: ${data_dir}/high_level_api.grib2 (5 msl fields at offsets 0,160219,
 * 320438,480657,640876, totalLength 160219, paramId 151, dataDate 20110225),
 * ${data_dir}/gen_bitmap.grib (bitmapPresent=1, 5969 points, 5965 missing).
 * The generate_grib input is created locally from the sample regular_ll_sfc_grib1
 * (the app's dummy.grib is a GRIB1 regular_ll t field with date 20000101).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#include "apps_test.h"


/* Python binding codes_get(h, key, ktype=str) -> codes_get_string */
static int get_str(const codes_handle* h, const char* key, char* buf, size_t buflen)
{
    size_t len = buflen;
    buf[0] = 0;
    return codes_get_string(h, key, buf, &len);
}

/* Expected per-message metadata of ${data_dir}/high_level_api.grib2 */
typedef struct
{
    long offset;
    long totalLength;
    const char* stepRange;
} msg_ref;
static const msg_ref refs[5] = {
    { 0, 160219, "0" },
    { 160219, 160219, "6" },
    { 320438, 160219, "12" },
    { 480657, 160219, "18" },
    { 640876, 160219, "24" },
};

/* parsing.py::parse_field + CodesHandle.get / get_md5GridSection / as_mars / get_values */
static int index_one(codes_handle* h, int msgno)
{
    char buf[256];
    long lval = 0;
    int err = 0;
    const msg_ref* r = &refs[msgno - 1];

    /* field["_offset"] = h.get_long("offset") */
    err = codes_get_long(h, "offset", &lval);
    CHECK_ERR(err);
    CHECK(lval == r->offset);
    /* field["_length"] = h.get_long("totalLength") */
    err = codes_get_long(h, "totalLength", &lval);
    CHECK_ERR(err);
    CHECK(lval == r->totalLength);
    /* field["_param_id"] = h.get_string("paramId") */
    err = get_str(h, "paramId", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strcmp(buf, "151") == 0);
    /* ls column: shortName (also the as_mars value for "param") */
    err = get_str(h, "shortName", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strcmp(buf, "msl") == 0);
    err = get_str(h, "typeOfLevel", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strcmp(buf, "meanSea") == 0);
    err = get_str(h, "stepRange", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strcmp(buf, r->stepRange) == 0);
    err = codes_get_long(h, "dataDate", &lval);
    CHECK_ERR(err);
    CHECK(lval == 20110225);

    /* CodesHandle.get_values(): codes_set(missingValue, float32max) then values;
       stats are computed by the app from the values array */
    err = codes_set_double(h, "missingValue", (double)FLT_MAX);
    CHECK_ERR(err);
    size_t n = 0;
    err = codes_get_size(h, "values", &n);
    CHECK_ERR(err);
    CHECK(n == 80000);
    double* vals = (double*)malloc(n * sizeof(double));
    CHECK(vals != NULL);
    size_t len = n;
    err = codes_get_double_array(h, "values", vals, &len);
    CHECK_ERR(err);
    CHECK(len == n);
    double mn = vals[0], mx = vals[0], sum = 0;
    for (size_t i = 0; i < n; i++) {
        if (vals[i] < mn) mn = vals[i];
        if (vals[i] > mx) mx = vals[i];
        sum += vals[i];
    }
    free(vals);
    double dmax = 0, dmin = 0, davg = 0;
    err = codes_get_double(h, "max", &dmax);
    CHECK_ERR(err);
    err = codes_get_double(h, "min", &dmin);
    CHECK_ERR(err);
    err = codes_get_double(h, "average", &davg);
    CHECK_ERR(err);
    CHECK(fabs(mx - dmax) <= 1e-3 * fabs(dmax));
    CHECK(fabs(mn - dmin) <= 1e-3 * fabs(dmin));
    CHECK(fabs(sum / (double)n - davg) <= 1e-3 * fabs(davg));

    /* get_values(): if get_long("bitmapPresent"): missing points become NaN */
    err = codes_get_long(h, "bitmapPresent", &lval);
    CHECK_ERR(err);
    CHECK(lval == 0);

    return 0;
}

/* CodesHandle.get_md5GridSection + parse_field's h.get("md5GridSection") */
static int md5_check(codes_handle* h)
{
    long shape = 0, shape2 = 0;
    char buf[256];
    int err = codes_get_long(h, "shapeOfTheEarth", &shape);
    CHECK_ERR(err);
    CHECK(shape == 6);
    /* the workaround: set shapeOfTheEarth to 255 before reading md5GridSection */
    err = codes_set_long(h, "shapeOfTheEarth", 255);
    CHECK_ERR(err);
    err = get_str(h, "md5GridSection", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strlen(buf) == 32);
    /* restore */
    err = codes_set_long(h, "shapeOfTheEarth", shape);
    CHECK_ERR(err);
    err = codes_get_long(h, "shapeOfTheEarth", &shape2);
    CHECK_ERR(err);
    CHECK(shape2 == 6);
    /* plain read (field["md5_grid_section"]) */
    err = get_str(h, "md5GridSection", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strlen(buf) == 32);
    return 0;
}

/* CodesHandle.as_mars(): keys(namespace="mars"); r["param"] = get("shortName") */
static int as_mars_check(codes_handle* h)
{
    char buf[256];
    codes_keys_iterator* kit = codes_keys_iterator_new(h, 0, "mars");
    CHECK(kit != NULL);
    int found_param = 0, found_date = 0, found_step = 0, found_stream = 0;
    while (codes_keys_iterator_next(kit)) {
        const char* name = codes_keys_iterator_get_name(kit);
        if (strcmp(name, "param") == 0) found_param = 1;
        if (strcmp(name, "date") == 0) found_date = 1;
        if (strcmp(name, "step") == 0) found_step = 1;
        if (strcmp(name, "stream") == 0) found_stream = 1;
    }
    codes_keys_iterator_delete(kit);
    CHECK(found_param == 1);
    CHECK(found_date == 1);
    CHECK(found_step == 1);
    CHECK(found_stream == 1);
    /* r["param"] = self.get("shortName") */
    int err = get_str(h, "shortName", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strcmp(buf, "msl") == 0);
    return 0;
}

/* eccodes.codes_get(h, key) without ktype: the binding uses codes_get_native_type
   (long -> int, double -> float, else string). Summary columns are read that way. */
static int get_any(codes_handle* h, const char* key, long* lv, char* buf, size_t buflen, int* is_str)
{
    int t = 0;
    *is_str = 0;
    int err = codes_get_native_type(h, key, &t);
    if (err)
        return err;
    if (t == CODES_TYPE_LONG)
        return codes_get_long(h, key, lv);
    if (t == CODES_TYPE_DOUBLE) {
        double d = 0;
        err = codes_get_double(h, key, &d);
        *lv = (long)d;
        return err;
    }
    *is_str = 1;
    return get_str(h, key, buf, buflen);
}

typedef struct
{
    const char* key;
    int is_str;
    long lv;
    const char* sv;
} key_ref;

/* fieldlist/utils/summary.py GRIB_LS_KEYS (ls columns) and GRIB_DESCRIBE_KEYS
   (describe columns), read per message from the first field of high_level_api.grib2.
   Values are the native-type values (see get_any), e.g. dataTime is the long 0,
   while its string form is "0000". */
static int ls_describe_check(codes_handle* h)
{
    char buf[256];
    static const key_ref ls_keys[] = { { "centre", 1, 0, "ecmf" },
                                       { "shortName", 1, 0, "msl" },
                                       { "typeOfLevel", 1, 0, "meanSea" },
                                       { "level", 0, 0, NULL },
                                       { "dataDate", 0, 20110225, NULL },
                                       { "dataTime", 0, 0, NULL },
                                       { "stepRange", 1, 0, "0" },
                                       { "dataType", 1, 0, "cf" },
                                       { "number", 0, 0, NULL },
                                       { "gridType", 1, 0, "regular_gg" } };
    static const key_ref desc_keys[] = { { "shortName", 1, 0, "msl" },
                                         { "typeOfLevel", 1, 0, "meanSea" },
                                         { "level", 0, 0, NULL },
                                         { "date", 0, 20110225, NULL },
                                         { "time", 0, 0, NULL },
                                         { "step", 0, 0, NULL },
                                         { "number", 0, 0, NULL },
                                         { "paramId", 0, 151, NULL },
                                         { "marsClass", 1, 0, "od" },
                                         { "marsStream", 1, 0, "enfo" },
                                         { "marsType", 1, 0, "cf" },
                                         { "experimentVersionNumber", 1, 0, "0001" } };
    long lv = 0;
    int is_str = 0;
    int err;
    for (size_t i = 0; i < sizeof(ls_keys) / sizeof(ls_keys[0]); i++) {
        err = get_any(h, ls_keys[i].key, &lv, buf, sizeof(buf), &is_str);
        CHECK_ERR(err);
        if (is_str)
            CHECK(strcmp(buf, ls_keys[i].sv) == 0);
        else
            CHECK(lv == ls_keys[i].lv);
    }
    for (size_t i = 0; i < sizeof(desc_keys) / sizeof(desc_keys[0]); i++) {
        err = get_any(h, desc_keys[i].key, &lv, buf, sizeof(buf), &is_str);
        CHECK_ERR(err);
        if (is_str)
            CHECK(strcmp(buf, desc_keys[i].sv) == 0);
        else
            CHECK(lv == desc_keys[i].lv);
    }
    return 0;
}

int main(int argc, char** argv)
{
    char path[4096];
    char buf[256];
    long lval = 0;
    int err = 0;
    if (argc < 2) {
        fprintf(stderr, "usage: %s <data_dir>\n", argv[0]);
        return 1;
    }

    /* ==== parsing.py::_index_grib_file: iterate the messages of a file ==== */
    snprintf(path, sizeof(path), "%s/high_level_api.grib2", argv[1]);
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int count = 0;
    for (;;) {
        int e2 = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &e2);
        if (h == NULL || e2 != 0)
            break;
        count++;
        if (count <= 5) {
            err = index_one(h, count);
            if (err) {
                codes_handle_delete(h);
                fclose(f);
                return err;
            }
            if (count == 1) {
                err = md5_check(h);
                if (err) {
                    codes_handle_delete(h);
                    fclose(f);
                    return err;
                }
                err = as_mars_check(h);
                if (err) {
                    codes_handle_delete(h);
                    fclose(f);
                    return err;
                }
                err = ls_describe_check(h);
                if (err) {
                    codes_handle_delete(h);
                    fclose(f);
                    return err;
                }
            }
        }
        codes_handle_delete(h);
    }
    fclose(f);
    CHECK(count == 5);

    /* ==== CodesReader.at_offset: seek to a recorded offset, open that field ==== */
    FILE* f2 = fopen(path, "rb");
    CHECK(f2 != NULL);
    CHECK(fseek(f2, 320438, SEEK_SET) == 0);
    codes_handle* h2 = codes_handle_new_from_file(NULL, f2, PRODUCT_GRIB, &err);
    CHECK_ERR(err);
    CHECK(h2 != NULL);
    err = get_str(h2, "shortName", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strcmp(buf, "msl") == 0);
    err = get_str(h2, "stepRange", buf, sizeof(buf));
    CHECK_ERR(err);
    CHECK(strcmp(buf, "12") == 0);
    codes_handle_delete(h2);
    fclose(f2);

    /* ==== CodesHandle.get_values() with a bitmap: missing points decode to
       missingValue (the app turns them into NaN); data/gen_bitmap.grib:
       bitmapPresent=1, 5969 points, 5965 missing ==== */
    snprintf(path, sizeof(path), "%s/gen_bitmap.grib", argv[1]);
    FILE* f3 = fopen(path, "rb");
    CHECK(f3 != NULL);
    codes_handle* h3 = codes_handle_new_from_file(NULL, f3, PRODUCT_GRIB, &err);
    CHECK_ERR(err);
    CHECK(h3 != NULL);
    err = codes_get_long(h3, "bitmapPresent", &lval);
    CHECK_ERR(err);
    CHECK(lval == 1);
    err = codes_set_double(h3, "missingValue", (double)FLT_MAX);
    CHECK_ERR(err);
    size_t nb = 0;
    err = codes_get_size(h3, "values", &nb);
    CHECK_ERR(err);
    CHECK(nb == 5969);
    double* bvals = (double*)malloc(nb * sizeof(double));
    CHECK(bvals != NULL);
    size_t blen = nb;
    err = codes_get_double_array(h3, "values", bvals, &blen);
    CHECK_ERR(err);
    CHECK(blen == nb);
    size_t nmiss = 0;
    for (size_t i = 0; i < nb; i++)
        if (bvals[i] == (double)FLT_MAX)
            nmiss++;
    free(bvals);
    CHECK(nmiss == 5965); /* == numberOfMissing */
    codes_handle_delete(h3);
    fclose(f3);

    /* ==== dummy_source.py::generate_grib ==== */
    /* Input: the app opens its shipped fieldlist/sources/dummy.grib (GRIB1
       regular_ll t, date 20000101); create an equivalent locally from the sample */
    codes_handle* hs = codes_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
    CHECK(hs != NULL);
    size_t nvals = 0;
    err = codes_get_size(hs, "values", &nvals);
    CHECK_ERR(err);
    double* svals = (double*)malloc(nvals * sizeof(double));
    CHECK(svals != NULL);
    size_t slen = nvals;
    err = codes_get_double_array(hs, "values", svals, &slen);
    CHECK_ERR(err);
    CHECK(slen == nvals);
    /* the app writes the handle into the target: codes_write -> message + fwrite */
    const void* msg = NULL;
    size_t msglen = 0;
    err = codes_get_message(hs, &msg, &msglen);
    CHECK_ERR(err);
    FILE* out = fopen("fieldlist_dummy.grib", "wb");
    CHECK(out != NULL);
    if (fwrite(msg, 1, msglen, out) != msglen) {
        fclose(out);
        return 1;
    }
    fclose(out);
    codes_handle_delete(hs);

    /* generate_grib opens the input file ONCE and reuses the handle */
    FILE* fin = fopen("fieldlist_dummy.grib", "rb");
    CHECK(fin != NULL);
    codes_handle* h = codes_handle_new_from_file(NULL, fin, PRODUCT_GRIB, &err);
    CHECK_ERR(err);
    CHECK(h != NULL);

    /* requests date=20000101..20000108 (tests/sources/test_multi.py);
       int value -> codes_set(handle, k, v) -> codes_set_long */
    long dates[8] = { 20000101, 20000102, 20000103, 20000104,
                      20000105, 20000106, 20000107, 20000108 };
    FILE* target = fopen("fieldlist_gen.grib", "wb");
    CHECK(target != NULL);
    for (int i = 0; i < 8; i++) {
        err = codes_set_long(h, "date", dates[i]);
        CHECK_ERR(err);
        err = codes_get_message(h, &msg, &msglen);
        CHECK_ERR(err);
        if (fwrite(msg, 1, msglen, target) != msglen) {
            fclose(target);
            return 1;
        }
    }
    fclose(target);
    codes_handle_delete(h);
    fclose(fin);

    /* verify the generated file: one message per request, date set, values kept */
    FILE* fv = fopen("fieldlist_gen.grib", "rb");
    CHECK(fv != NULL);
    int nmsg = 0;
    for (;;) {
        int e3 = 0;
        codes_handle* hv = codes_handle_new_from_file(NULL, fv, PRODUCT_GRIB, &e3);
        if (hv == NULL || e3 != 0)
            break;
        nmsg++;
        long dd = 0;
        err = codes_get_long(hv, "dataDate", &dd);
        CHECK_ERR(err);
        CHECK(dd == dates[nmsg - 1]);
        if (nmsg == 1 || nmsg == 8) {
            size_t vn = 0;
            err = codes_get_size(hv, "values", &vn);
            CHECK_ERR(err);
            CHECK(vn == slen);
            double* v2 = (double*)malloc(vn * sizeof(double));
            size_t v2len = vn;
            CHECK(v2 != NULL);
            err = codes_get_double_array(hv, "values", v2, &v2len);
            CHECK_ERR(err);
            int same = (v2len == vn);
            for (size_t i = 0; same && i < vn; i++)
                if (v2[i] != svals[i])
                    same = 0;
            free(v2);
            CHECK(same); /* values unchanged by the date updates */
        }
        codes_handle_delete(hv);
    }
    fclose(fv);
    free(svals);
    CHECK(nmsg == 8);

    CHECK(remove("fieldlist_dummy.grib") == 0);
    CHECK(remove("fieldlist_gen.grib") == 0);
    return 0;
}
