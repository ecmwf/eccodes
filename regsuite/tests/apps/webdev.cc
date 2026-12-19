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
 * Repository: webdev (https://github.com/ecmwf/webdev)
 *
 * Replicates the Python ecCodes usage of the web/eccharts services:
 *
 * - services/lib/pointlist.py PointList:
 *     make_offsets(): codes_new_from_file(f, CODES_PRODUCT_ANY) loop recording
 *       file.tell() before each message (the offsets index time-series files);
 *     get_index(): f.seek(offsets[0]) then codes_grib_find_nearest(handle,
 *       lat, lon)[0] -> (value, index);
 *     extract_from_handle(): for the first message the nearest value, for the
 *       later messages codes_get_double_elements(handle,"values",[index]) at
 *       the *saved* index of the first message.
 * - services/preprocess/fields.py grib_messages():
 *     codes_grib_new_from_file loop with f.tell() offsets and the per-message
 *     length (stored as byte ranges "locations" in the fields index);
 *     codes_keys_iterator_new(h,"mars") + iterator_next/iterator_get_name,
 *     codes_get_string for the PARAM_MAP keys (class,date,expver,levtype,step,
 *     stream,time,type,...);
 *     codes_get "centre"/"subCentre" as int (originating_centre "98_0");
 *     codes_get_string "shortName" and "paramId" (param "167.128" derived as
 *     table=int(paramId/1000) -> 0 becomes 128);
 *     probability keys (probabilityType, scaledValueOfLowerLimit,
 *     scaleFactorOfLowerLimit) read inside a try/except: on ordinary fields
 *     the reads must fail with key-not-found, which is what selects the
 *     "skip threshold" branch.
 *
 * The input file is written into the scratch directory from the
 * regular_latlon_surface.grib1 data field (a MARS-labelled field) cloned three
 * times with different uniform values and dates: a time series on one grid.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

#define NMSG 3

static int build_series(const char* datadir, const char* outpath)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib1", datadir);
    FILE* f = fopen(path, "rb");
    if (!f) return 1;
    int err = 0;
    codes_handle* src = codes_grib_handle_new_from_file(NULL, f, &err);
    fclose(f);
    if (!src) return 1;

    FILE* out = fopen(outpath, "wb");
    if (!out) return 1;
    for (int i = 0; i < NMSG; i++) {
        codes_handle* h = codes_handle_clone(src);
        if (!h) return 1;
        double values[16 * 31];
        for (int k = 0; k < 16 * 31; k++)
            values[k] = 100.0 + 10.0 * (double)i;
        int e = codes_set_double_array(h, "values", values, 16 * 31) ||
                codes_set_long(h, "dataDate", 20200101 + i);
        const void* msg = NULL;
        size_t len = 0;
        e = e || codes_get_message(h, &msg, &len);
        if (!e) {
            size_t w = fwrite(msg, 1, len, out);
            e = (w == len) ? 0 : 1;
        }
        codes_handle_delete(h);
        if (e) return 1;
    }
    fclose(out);
    codes_handle_delete(src);
    return 0;
}

int main(int argc, char** argv)
{
    int err = 0;
    char sbuf[64];
    size_t slen;

    CHECK(argc >= 2);
    CHECK(build_series(argv[1], "temp.apps_webdev_series.grib1") == 0);

    /* ================= services/lib/pointlist.py ================= */

    /* make_offsets(): the offsets of the messages, from tell() before each read */
    long offsets[NMSG];
    int nmsg = 0;
    FILE* f = fopen("temp.apps_webdev_series.grib1", "rb");
    CHECK(f != NULL);
    while (1) {
        long before = ftell(f);
        /* codes_new_from_file(f, eccodes.CODES_PRODUCT_ANY) */
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_ANY, &err);
        if (!h) break;
        CHECK(err == 0);
        CHECK(nmsg < NMSG);
        offsets[nmsg++] = before;
        codes_handle_delete(h);
    }
    fclose(f);
    CHECK(nmsg == NMSG);

    /* get_index(): seek to an offset, read the handle, find the nearest point */
    long nearest_index = 0;
    double nearest_value = 0.0;
    f = fopen("temp.apps_webdev_series.grib1", "rb");
    CHECK(f != NULL);
    CHECK(fseek(f, offsets[0], SEEK_SET) == 0);
    codes_handle* h0 = codes_handle_new_from_file(NULL, f, PRODUCT_ANY, &err);
    CHECK(err == 0 && h0 != NULL);
    {
        /* codes_grib_find_nearest(handle, lat, lon)[0] -> namedtuple(.value,.index) */
        double inlat = 40.0, inlon = 5.0;
        double outlat = 0, outlon = 0, val = 0, dist = 0;
        int idx = 0;
        CHECK(codes_grib_nearest_find_multiple(h0, 0, &inlat, &inlon, 1,
                                               &outlat, &outlon, &val, &dist, &idx) == 0);
        CHECK(val == 100.0); /* first message of the series, uniform values */
        CHECK(outlat == 40.0);
        nearest_value = val;
        nearest_index = idx;
    }
    codes_handle_delete(h0);

    /* extract_from_handle(): walk the file from the start; the value of later
       messages at the saved index is read with
       codes_get_double_elements(handle,"values",[index]) */
    CHECK(fseek(f, 0, SEEK_SET) == 0);
    int i = 0;
    double sum = 0;
    while (1) {
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_ANY, &err);
        if (!h) break;
        double v = 0;
        if (i == 0) {
            v = nearest_value;
        }
        else {
            int index = (int)nearest_index;
            CHECK(codes_get_double_elements(h, "values", &index, 1, &v) == 0);
        }
        CHECK(v == 100.0 + 10.0 * (double)i); /* message i of the series */
        sum += v;
        i++;
        codes_handle_delete(h);
    }
    fclose(f);
    CHECK(i == NMSG && sum == 330.0);

    /* ================= services/preprocess/fields.py ================= */

    /* the app indexes MARS-labelled files; use the data-dir field as-is */
    {
        char orig[1024];
        snprintf(orig, sizeof(orig), "%s/regular_latlon_surface.grib1", argv[1]);
        f = fopen(orig, "rb");
    }
    CHECK(f != NULL);
    long field_offset = ftell(f);
    h0 = codes_grib_handle_new_from_file(NULL, f, &err);
    CHECK(err == 0 && h0 != NULL);
    long field_length = ftell(f) - field_offset; /* byte range stored in the index */
    {
        long total = 0;
        CHECK(codes_get_long(h0, "totalLength", &total) == 0);
        CHECK(total == field_length); /* what polytope later serves by range */
    }

    /* codes_keys_iterator_new(h, "mars") + the PARAM_MAP lookup table */
    static const char* mapped[] = { "class", "date", "expver", "levelist", "levtype",
                                    "step", "stream", "time", "type" };
    int found[NMSG + 8];
    memset(found, 0, sizeof(found));
    codes_keys_iterator* kiter = codes_keys_iterator_new(h0, CODES_KEYS_ITERATOR_ALL_KEYS, "mars");
    CHECK(kiter != NULL);
    int nkeys = 0;
    while (codes_keys_iterator_next(kiter)) {
        const char* name = codes_keys_iterator_get_name(kiter);
        for (size_t k = 0; k < sizeof(mapped) / sizeof(mapped[0]); k++) {
            if (strcmp(name, mapped[k]) == 0) {
                /* field[new_name] = codes_get_string(h, name) */
                slen = sizeof(sbuf);
                CHECK(codes_get_string(h0, name, sbuf, &slen) == 0);
                found[k] = 1;
                if (strcmp(name, "class") == 0) CHECK(strcmp(sbuf, "od") == 0);
                if (strcmp(name, "date") == 0) CHECK(strcmp(sbuf, "20080206") == 0);
                if (strcmp(name, "expver") == 0) CHECK(strcmp(sbuf, "0001") == 0);
                if (strcmp(name, "levtype") == 0) CHECK(strcmp(sbuf, "sfc") == 0);
                if (strcmp(name, "step") == 0) CHECK(strcmp(sbuf, "0") == 0);
                if (strcmp(name, "stream") == 0) CHECK(strcmp(sbuf, "oper") == 0);
                if (strcmp(name, "time") == 0) CHECK(strcmp(sbuf, "1200") == 0);
                if (strcmp(name, "type") == 0) CHECK(strcmp(sbuf, "an") == 0);
            }
        }
        nkeys++;
    }
    codes_keys_iterator_delete(kiter);
    CHECK(nkeys > 0);
    /* "levelist" is not in the namespace of a surface field: it must not be
       yielded by the iterator, so the app never reads it (no exception) */
    for (size_t k = 0; k < sizeof(mapped) / sizeof(mapped[0]); k++) {
        int expect = strcmp(mapped[k], "levelist") != 0;
        CHECK(found[k] == expect);
    }

    /* originating_centre: codes_get(h,"centre",ktype=int) etc. */
    long centre = 0, subcentre = 0;
    CHECK(codes_get_long(h0, "centre", &centre) == 0 && centre == 98);
    CHECK(codes_get_long(h0, "subCentre", &subcentre) == 0 && subcentre == 0);

    /* param_alt / param: shortName and paramId as strings, then the
       table = int(paramId/1000) -> 128 mapping of the app */
    slen = sizeof(sbuf);
    CHECK(codes_get_string(h0, "shortName", sbuf, &slen) == 0);
    CHECK(strcmp(sbuf, "2t") == 0);
    slen = sizeof(sbuf);
    CHECK(codes_get_string(h0, "paramId", sbuf, &slen) == 0);
    CHECK(strcmp(sbuf, "167") == 0);
    {
        long pid = atol(sbuf);
        long table = pid / 1000;
        long par = pid % 1000;
        if (table == 0) table = 128;
        char param[32];
        snprintf(param, sizeof(param), "%ld.%ld", par, table);
        CHECK(strcmp(param, "167.128") == 0);
    }

    /* probability fields: on an ordinary field these reads fail and the app
       skips the threshold via its try/except (Key/value not found) */
    CHECK(codes_get_long(h0, "probabilityType", &centre) != 0);
    {
        double dv = 0;
        CHECK(codes_get_double(h0, "scaledValueOfLowerLimit", &dv) != 0);
    }
    codes_handle_delete(h0);
    fclose(f);

    CHECK(remove("temp.apps_webdev_series.grib1") == 0);
    return 0;
}
