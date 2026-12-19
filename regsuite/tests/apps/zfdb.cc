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
 * Replicates the ecCodes usage of https://github.com/ecmwf/zfdb (Python bindings -> C API).
 *   tests/conftest.py, fixtures build_example_sfc_pl_grib_messages / build_grib_messages:
 *     - codes_grib_new_from_file on a template message from the repo data dir
 *       (here rebuilt from the regular_ll_sfc_grib1 sample: like the repo's
 *       template.grib it carries the ECMWF mars concepts type/class/expver/
 *       stream/levtype, which a plain GRIB2 sample does not have)
 *     - codes_get of numberOfDataPoints / numberOfValues / numberOfMissing
 *     - codes_set_string of "type", "class", "expver", "stream", "levtype"
 *     - codes_set of "date", "time", "paramId", "level"
 *     - codes_set_values with a constant value per message, codes_write, codes_release
 *   tests/z3fdb/permutation_tests/test_store_missing_values.py:
 *     - codes_get_values on bitmap-masked messages returns the "missingValue" sentinel,
 *       numberOfMissing counts the masked points
 * Depends on: message-per-key re-encoding (date/time/paramId/level), levtype sfc->pl
 * switching on one handle, bitmapPresent + missingValue round-trip.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

/* conftest.py: dates x times x parameters for sfc and pl; the value is a running counter */
static const long dates[] = { 20200101, 20200102 };
static const long times[] = { 0, 300, 600, 900, 1200, 1500, 1800, 2100 };
static const long params_sfc[] = { 165, 166 }; /* 10u/10v */
static const long params_pl[] = { 131, 132 };  /* u/v */
static const long levels[] = { 50, 100 };

/* codes_write(gid, out): codes_get_message + fwrite */
static int append_message_bytes(codes_handle* h, const char* path)
{
    const void* msg = NULL;
    size_t len = 0;
    CHECK_ERR(codes_get_message(h, &msg, &len));
    FILE* f = fopen(path, "ab");
    CHECK(f != NULL);
    CHECK(fwrite(msg, 1, len, f) == len);
    fclose(f);
    return 0;
}

int main()
{
    /* Stand-in for the repo's tests/data/template.grib */
    codes_handle* tpl = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
    CHECK(tpl);
    CHECK(append_message_bytes(tpl, "zfdb_template.grib") == 0);
    codes_handle_delete(tpl);

    /* conftest.py: gid = ec.codes_grib_new_from_file(template_grib_fd) */
    FILE* tf = fopen("zfdb_template.grib", "rb");
    CHECK(tf);
    int err = 0;
    codes_handle* gid = codes_grib_handle_new_from_file(NULL, tf, &err);
    CHECK(gid && err == GRIB_SUCCESS);

    long ndp = 0, nval = 0, nmiss = 0;
    CHECK_ERR(codes_get_long(gid, "numberOfDataPoints", &ndp));
    CHECK_ERR(codes_get_long(gid, "numberOfValues", &nval));
    CHECK_ERR(codes_get_long(gid, "numberOfMissing", &nmiss));
    CHECK(ndp == nval); /* conftest.py asserts count_data_points == count_values */
    CHECK(nmiss == 0);  /* conftest.py asserts count_missing == 0 */

    /* conftest.py: ec.codes_set_string(gid, "type", "an") etc. */
    CHECK_ERR(apps_set_string(gid, "type", "an"));
    CHECK_ERR(apps_set_string(gid, "class", "ea"));
    CHECK_ERR(apps_set_string(gid, "expver", "0001"));
    CHECK_ERR(apps_set_string(gid, "stream", "oper"));

    double* vals = (double*)malloc((size_t)nval * sizeof(double));
    CHECK(vals);

    /* sfc part: one message per (date, time, paramId), all values equal to a counter */
    CHECK_ERR(apps_set_string(gid, "levtype", "sfc"));
    long value = 0;
    for (size_t d = 0; d < sizeof(dates) / sizeof(dates[0]); ++d) {
        for (size_t t = 0; t < sizeof(times) / sizeof(times[0]); ++t) {
            for (size_t p = 0; p < sizeof(params_sfc) / sizeof(params_sfc[0]); ++p) {
                CHECK_ERR(codes_set_long(gid, "date", dates[d]));
                CHECK_ERR(codes_set_long(gid, "time", times[t]));
                CHECK_ERR(codes_set_long(gid, "paramId", params_sfc[p]));
                for (long i = 0; i < nval; ++i)
                    vals[i] = (double)value;
                CHECK_ERR(codes_set_double_array(gid, "values", vals, (size_t)nval));
                CHECK(append_message_bytes(gid, "zfdb_test_data.grib") == 0);
                ++value;
            }
        }
    }
    long offset = value;

    /* pl part: levtype switch on the same handle + codes_set(gid, "level", level).
     * The app's second enumerate() restarts at 0: values are offset + plval. */
    CHECK_ERR(apps_set_string(gid, "levtype", "pl"));
    long plval = 0;
    for (size_t d = 0; d < sizeof(dates) / sizeof(dates[0]); ++d) {
        for (size_t t = 0; t < sizeof(times) / sizeof(times[0]); ++t) {
            for (size_t l = 0; l < sizeof(levels) / sizeof(levels[0]); ++l) {
                for (size_t p = 0; p < sizeof(params_pl) / sizeof(params_pl[0]); ++p) {
                    CHECK_ERR(codes_set_long(gid, "date", dates[d]));
                    CHECK_ERR(codes_set_long(gid, "time", times[t]));
                    CHECK_ERR(codes_set_long(gid, "paramId", params_pl[p]));
                    CHECK_ERR(codes_set_long(gid, "level", levels[l]));
                    for (long i = 0; i < nval; ++i)
                        vals[i] = (double)(offset + plval);
                    CHECK_ERR(codes_set_double_array(gid, "values", vals, (size_t)nval));
                    CHECK(append_message_bytes(gid, "zfdb_test_data.grib") == 0);
                    ++plval;
                }
            }
        }
    }
    codes_handle_delete(gid);
    fclose(tf);

    /* Verify what zfdb stores/reads back from such a file */
    FILE* vf = fopen("zfdb_test_data.grib", "rb");
    CHECK(vf);
    int count = 0;
    CHECK_ERR(codes_count_in_file(NULL, vf, &count));
    CHECK(count == 96); /* 32 sfc + 64 pl messages */
    for (int i = 0; i < count; ++i) {
        codes_handle* m = codes_grib_handle_new_from_file(NULL, vf, &err);
        CHECK(m && err == GRIB_SUCCESS);
        long date = 0, time = 0, paramId = 0, level = 0;
        CHECK_ERR(codes_get_long(m, "date", &date));
        CHECK_ERR(codes_get_long(m, "time", &time));
        CHECK_ERR(codes_get_long(m, "paramId", &paramId));
        if (i < 32) {
            CHECK(date == 20200101 + (i / 16)); /* 8 times x 2 params per date */
            CHECK(paramId == (i % 2 == 0 ? 165 : 166));
        }
        else {
            CHECK(date == 20200101 + ((i - 32) / 32));
            CHECK(paramId == ((i - 32) % 2 == 0 ? 131 : 132));
            CHECK_ERR(codes_get_long(m, "level", &level));
            CHECK(level == (((i - 32) / 2) % 2 == 0 ? 50 : 100));
        }
        CHECK_ERR(codes_get_long(m, "time", &time));
        if (i < 32)
            CHECK(time == ((i % 16) / 2) * 300); /* sfc: 2 params per time */
        else
            CHECK(time == (((i - 32) % 32) / 4) * 300); /* pl: 4 (level,param) per time */
        /* zfdb reads whole value arrays (codes_get_values), not indexed access */
        size_t vsize = nval;
        CHECK_ERR(codes_get_double_array(m, "values", vals, &vsize));
        CHECK(vsize == (size_t)nval);
        CHECK(vals[0] == (double)i); /* constant value == message counter */
        codes_handle_delete(m);
    }
    fclose(vf);

    /* test_store_missing_values.py: bitmap-masked points come back as the missingValue
     * sentinel, and the sentinel is configurable at read time (zfdb maps it to a
     * user fill value instead of the raw sentinel). */
    codes_handle* mh = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(mh);
    double sentinel = 0;
    CHECK_ERR(codes_get_double(mh, "missingValue", &sentinel));
    CHECK(sentinel == 9999.0);
    CHECK_ERR(codes_set_long(mh, "bitmapPresent", 1));
    size_t nvals = 0;
    CHECK_ERR(codes_get_size(mh, "values", &nvals));
    for (size_t i = 0; i < nvals; ++i)
        vals[i] = (double)i;
    vals[3] = sentinel;
    vals[nvals - 1] = sentinel;
    CHECK_ERR(codes_set_double_array(mh, "values", vals, nvals));
    long nmissing = 0;
    CHECK_ERR(codes_get_long(mh, "numberOfMissing", &nmissing));
    CHECK(nmissing == 2); /* the two sentinel positions were masked */
    double* back = (double*)malloc(nvals * sizeof(double));
    CHECK(back);
    size_t lsize = nvals;
    CHECK_ERR(codes_get_double_array(mh, "values", back, &lsize));
    CHECK(lsize == nvals);
    CHECK(back[0] == 0.0 && back[1] == 1.0); /* unmasked values round-trip */
    CHECK(back[3] == sentinel);
    CHECK(back[nvals - 1] == sentinel);
    /* Reading with a different missingValue returns the new sentinel (zfdb's
     * "fill value rather than the raw eccodes missingValue sentinel") */
    CHECK_ERR(codes_set_double(mh, "missingValue", -32768.0));
    CHECK_ERR(codes_get_double_array(mh, "values", back, &lsize));
    CHECK(back[3] == -32768.0 && back[nvals - 1] == -32768.0);
    CHECK(back[0] == 0.0);
    free(back);
    codes_handle_delete(mh);
    free(vals);

    CHECK(remove("zfdb_template.grib") == 0);
    CHECK(remove("zfdb_test_data.grib") == 0);
    return 0;
}
