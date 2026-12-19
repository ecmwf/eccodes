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
 * Replicates the ecCodes usage of https://github.com/ecmwf/zfdb-http
 *   z3fdb-web-service/z3fdb_web_service/mock_data.py, build_grib_messages():
 *     - codes_grib_new_from_file on a packaged template message (rebuilt here from
 *       the regular_ll_sfc_grib1 sample: like the packaged template.grib it carries
 *       the ECMWF mars concepts type/class/expver/stream/levtype)
 *     - codes_get of numberOfDataPoints / numberOfValues / numberOfMissing, and the
 *       invariant count_data_points == count_values, count_missing == 0
 *     - codes_set_string of the COMMON_KEYS dict: type=an, class=ea, expver=0001,
 *       stream=oper, levtype=sfc
 *     - codes_set_values of range(0, count_values) once, then per message only
 *       codes_set of date / time / paramId (DATES x TIMES x PARAMETERS cross product)
 *     - codes_write per message, codes_release of the single handle
 * Depends on: one handle re-encoded per message; values kept from the initial
 * codes_set_values while only identification keys change.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

/* mock_data.py constants */
static const long DATES[] = { 20200101, 20200102, 20200103, 20200104 };
static const long TIMES[] = { 0, 300, 600, 900, 1200, 1500, 1800, 2100 };
static const long PARAMETERS[] = { 167, 131, 132 };
static const char* COMMON_KEYS[] = { "type", "class", "expver", "stream", "levtype" };
static const char* COMMON_VALUES[] = { "an", "ea", "0001", "oper", "sfc" };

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
    /* Stand-in for the packaged mock_data/template.grib */
    codes_handle* tpl = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
    CHECK(tpl);
    CHECK(append_message_bytes(tpl, "z3fdb_template.grib") == 0);
    codes_handle_delete(tpl);

    FILE* tf = fopen("z3fdb_template.grib", "rb");
    CHECK(tf);
    int err = 0;
    codes_handle* gid = codes_grib_handle_new_from_file(NULL, tf, &err);
    CHECK(gid && err == GRIB_SUCCESS);

    long ndp = 0, nval = 0, nmiss = 0;
    CHECK_ERR(codes_get_long(gid, "numberOfDataPoints", &ndp));
    CHECK_ERR(codes_get_long(gid, "numberOfValues", &nval));
    CHECK_ERR(codes_get_long(gid, "numberOfMissing", &nmiss));
    CHECK(ndp == nval);
    CHECK(nmiss == 0);

    /* mock_data.py: for key, value in COMMON_KEYS.items(): ec.codes_set_string(gid, key, value) */
    for (size_t k = 0; k < 5; ++k)
        CHECK_ERR(apps_set_string(gid, COMMON_KEYS[k], COMMON_VALUES[k]));
    CHECK_ERR(apps_set_string(gid, "levtype", "sfc"));

    /* mock_data.py: ec.codes_set_values(gid, list(range(0, count_values))) */
    double* vals = (double*)malloc((size_t)nval * sizeof(double));
    CHECK(vals);
    for (long i = 0; i < nval; ++i)
        vals[i] = (double)i;
    CHECK_ERR(codes_set_double_array(gid, "values", vals, (size_t)nval));

    /* One message per (date, time, parameter); only date/time/paramId are re-set */
    long count = 0;
    for (size_t d = 0; d < sizeof(DATES) / sizeof(DATES[0]); ++d) {
        for (size_t t = 0; t < sizeof(TIMES) / sizeof(TIMES[0]); ++t) {
            for (size_t p = 0; p < sizeof(PARAMETERS) / sizeof(PARAMETERS[0]); ++p) {
                CHECK_ERR(codes_set_long(gid, "date", DATES[d]));
                CHECK_ERR(codes_set_long(gid, "time", TIMES[t]));
                CHECK_ERR(codes_set_long(gid, "paramId", PARAMETERS[p]));
                CHECK(append_message_bytes(gid, "z3fdb_test_data.grib") == 0);
                ++count;
            }
        }
    }
    CHECK(count == 96); /* mock_data.py: 4 dates x 8 times x 3 parameters */
    codes_handle_delete(gid);
    fclose(tf);

    /* The mock FDB serves these messages back; verify the identification keys and
     * that the values survived the per-message re-encoding. */
    FILE* vf = fopen("z3fdb_test_data.grib", "rb");
    CHECK(vf);
    int nmsg = 0;
    CHECK_ERR(codes_count_in_file(NULL, vf, &nmsg));
    CHECK(nmsg == 96);
    /* first message: 20200101, 0, 167; last: 20200104, 2100, 132 */
    for (int i = 0; i < nmsg; ++i) {
        codes_handle* m = codes_grib_handle_new_from_file(NULL, vf, &err);
        CHECK(m && err == GRIB_SUCCESS);
        long date = 0, time = 0, paramId = 0;
        CHECK_ERR(codes_get_long(m, "date", &date));
        CHECK_ERR(codes_get_long(m, "time", &time));
        CHECK_ERR(codes_get_long(m, "paramId", &paramId));
        CHECK(date == DATES[(size_t)i / 24]);
        CHECK(time == TIMES[((size_t)i / 3) % 8]);
        CHECK(paramId == PARAMETERS[(size_t)i % 3]);
        /* values were set once, before the loop; the app reads whole arrays */
        size_t vsize = nval;
        CHECK_ERR(codes_get_double_array(m, "values", vals, &vsize));
        CHECK(vsize == (size_t)nval);
        CHECK(vals[0] == 0.0 && vals[1] == 1.0);
        codes_handle_delete(m);
    }
    fclose(vf);

    free(vals);
    CHECK(remove("z3fdb_template.grib") == 0);
    CHECK(remove("z3fdb_test_data.grib") == 0);
    return 0;
}
