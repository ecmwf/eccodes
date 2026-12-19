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
 * Repository: ecmwf-opendata (https://github.com/ecmwf/ecmwf-opendata)
 *
 * The package talks to ecCodes through the Python bindings only (eccodes-python,
 * which is a thin wrapper of the C API). Replicated call sites:
 *
 * - ecmwf/opendata/grib.py::grib_index() : the core of Client.index(), which
 *     builds the in-memory index of every retrieved file.
 *       codes_grib_new_from_file(f, headers_only=True)  -> codes_handle_new_from_file(PRODUCT_GRIB)
 *           gribapi/gribapi.py::grib_new_from_file() ignores its headers_only argument and
 *           always calls codes_handle_new_from_file(0, fileobj, CODES_PRODUCT_GRIB), so the
 *           C call below is the exact equivalent. At the end of a file it returns None:
 *           ecCodes returns a NULL handle with error == 0
 *       codes_keys_iterator_new(handle, "mars") / _next / _get_name / _delete
 *           (gribapi.grib_keys_iterator_new() calls grib_keys_iterator_new(h, 0, ns),
 *            i.e. default flags: read-only and non-dumpable keys are skipped, which the
 *            checks on "offset"/"totalLength"/"values" below protect)
 *       codes_get_string(handle, name) for every key of the "mars" namespace
 *       keys["_offset"] = codes_get_long(handle, "offset")
 *       keys["_length"] = codes_get_long(handle, "totalLength")
 *           -> the client later downloads single messages with HTTP range requests
 *              built from these byte ranges, so their values must stay exact
 *       keys["param"] = codes_get_string(handle, "shortName")
 *       stream=="mmsa" branch: codes_get_long(handle, "endStep") -> fcmonth
 * - ecmwf/opendata/grib.py::count_gribs() : codes_grib_new_from_file loop, used
 *     by the test suite and by retrieve() to check a download is complete
 * - ecmwf/opendata/bufr.py::count_bufrs() : same loop, PRODUCT_BUFR
 * - tools/get-all.py : eccodes.codes_new_from_file(g, eccodes.CODES_PRODUCT_GRIB)
 *     then eccodes.codes_get_string(h, key) for every key of the request
 *     ("param" renamed to "shortName") and assert request value == message value
 *
 * Input is data/multi.grib2 from the ecCodes test data directory (a GRIB 2 file
 * with a MARS-like namespace: 30 fields, pressure levels, several params) and
 * data/bufr/aeolus_wmo_26.bufr (11 BUFR messages). Runs in a scratch directory.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <string>
#include <vector>

#include "apps_test.h"

typedef std::map<std::string, std::string> Keys;

/* ecmwf/opendata/grib.py::grib_index */
static int build_grib_index(const char* path, std::vector<Keys>& index)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != 0);
    int err = 0;
    while (true) {
        /* codes_grib_new_from_file(f, headers_only=True); None at end of file */
        codes_handle* h = codes_handle_new_from_file(0, f, PRODUCT_GRIB, &err);
        if (err != 0) {
            CHECK(err == CODES_END_OF_FILE); /* any other error raises in the binding */
        }
        if (h == 0) { /* the binding returns None here: end of file */
            CHECK(fclose(f) == 0);
            return 0;
        }

        Keys keys;
        codes_keys_iterator* kiter = codes_keys_iterator_new(h, 0, "mars");
        CHECK(kiter != 0);
        while (codes_keys_iterator_next(kiter)) {
            const char* name = codes_keys_iterator_get_name(kiter);
            CHECK(name != 0);
            if (name[0] == '_') {
                continue; /* keys["name"].startswith("_") */
            }
            char buf[512];
            size_t len = sizeof(buf);
            CHECK(codes_get_string(h, name, buf, &len) == 0); /* codes_get_string */
            keys[name] = buf;
        }
        CHECK(codes_keys_iterator_delete(kiter) == 0);

        /* grib.py: monthly means (stream=mmsa) have no "step" in the mars namespace,
         * the index stores the month number computed from endStep instead */
        if (keys.count("step") == 0 && keys.count("fcmonth") == 0) {
            Keys::iterator stream = keys.find("stream");
            if (stream != keys.end() && stream->second == "mmsa") {
                long endStep = 0;
                CHECK(codes_get_long(h, "endStep", &endStep) == 0);
                char fcmonth[32];
                snprintf(fcmonth, sizeof(fcmonth), "%ld", (endStep + 48) / (24 * 30));
                keys["fcmonth"] = fcmonth;
            }
        }

        /* grib.py: keys["param"] = codes_get_string(handle, "shortName") -- it overwrites
         * the "param" entry coming from the mars namespace */
        {
            char buf[512];
            size_t len = sizeof(buf);
            CHECK(codes_get_string(h, "shortName", buf, &len) == 0);
            keys["param"] = buf;
        }

        /* grib.py: keys["_offset"] / keys["_length"] are the byte ranges that
         * retrieve() later asks for with HTTP Range requests */
        {
            long off = 0;
            long total = 0;
            CHECK(codes_get_long(h, "offset", &off) == 0);
            CHECK(codes_get_long(h, "totalLength", &total) == 0);
            char s[32];
            snprintf(s, sizeof(s), "%ld", off);
            keys["_offset"] = s;
            snprintf(s, sizeof(s), "%ld", total);
            keys["_length"] = s;
        }

        CHECK(codes_handle_delete(h) == 0); /* eccodes.codes_release */
        index.push_back(keys);
    }
}

/* ecmwf/opendata/grib.py::count_gribs and ecmwf/opendata/bufr.py::count_bufrs:
 * the same loop, only the product kind differs */
static int count_messages(const char* path, ProductKind product, int* count)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != 0);
    *count = 0;
    int err = 0;
    while (true) {
        codes_handle* h = codes_handle_new_from_file(0, f, product, &err);
        if (err != 0) {
            CHECK(err == CODES_END_OF_FILE);
        }
        if (h == 0) { /* count_gribs()/count_bufrs() return here */
            CHECK(fclose(f) == 0);
            return 0;
        }
        *count = *count + 1;
        CHECK(codes_handle_delete(h) == 0); /* eccodes.codes_release */
    }
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <data_dir>\n", argv[0]);
        return 1;
    }

    char path[4096];
    snprintf(path, sizeof(path), "%s/multi.grib2", argv[1]);
    FILE* f = 0;
    int err = 0;

    /* grib.py::count_gribs: reading messages until the binding gets None (the C call
     * hands back a NULL handle at the end of the file) must give the message count */
    int n = 0;
    CHECK(count_messages(path, PRODUCT_GRIB, &n) == 0);
    CHECK(n == 30);
    /* retrieve()/the test-suite use this to check a download is complete */
    f = fopen(path, "rb");
    CHECK(f != 0);
    int counted = 0;
    CHECK(codes_count_in_file(0, f, &counted) == 0);
    CHECK(fclose(f) == 0);
    CHECK(counted == n);

    /* grib.py::grib_index over the whole file */
    std::vector<Keys> idx;
    CHECK(build_grib_index(path, idx) == 0);
    CHECK(idx.size() == 30);

    /* Client.index() keeps the mars namespace as strings; these are the values
     * of the first message, read the way grib.py reads them (codes_get_string) */
    CHECK_STR(idx[0]["date"], "20061128");
    CHECK_STR(idx[0]["time"], "0600");
    CHECK_STR(idx[0]["step"], "6");
    CHECK_STR(idx[0]["levelist"], "100");
    CHECK_STR(idx[0]["levtype"], "pl");
    CHECK_STR(idx[0]["timespan"], "none");
    /* the iterator must not yield read-only keys: grib.py calls codes_get_string
     * on everything it gets and would raise on a key with no string value */
    CHECK(idx[0].count("totalLength") == 0);
    CHECK(idx[0].count("offset") == 0);
    CHECK(idx[0].count("values") == 0);
    /* keys["param"] = codes_get_string(handle, "shortName") overwrites mars param */
    CHECK_STR(idx[0]["param"], "clwmr");
    CHECK_STR(idx[1]["param"], "5wavh");
    /* no "stream" in this namespace, so the mmsa branch is not taken here */
    CHECK(idx[0].count("stream") == 0);
    CHECK(idx[0].count("fcmonth") == 0);

    /* the byte ranges are what retrieve() turns into HTTP Range requests */
    CHECK_STR(idx[0]["_offset"], "388");
    CHECK_STR(idx[0]["_length"], "3747");
    CHECK_STR(idx[1]["_offset"], "4135"); /* == 388 + 3747 : messages are contiguous */
    long sum = 0;
    for (size_t i = 0; i < idx.size(); i++) {
        sum += atol(idx[i]["_length"].c_str());
        CHECK(atol(idx[i]["_offset"].c_str()) >= 0);
    }
    f = fopen(path, "rb");
    CHECK(fseek(f, 0, SEEK_END) == 0);
    long size = ftell(f);
    CHECK(fclose(f) == 0);
    CHECK(size == atol(idx[idx.size() - 1]["_offset"].c_str()) + atol(idx[idx.size() - 1]["_length"].c_str()));
    CHECK(sum > 0 && sum <= size);

    /* tools/get-all.py: after a download it re-reads the message and asserts that
     * every key of the request comes back unchanged from codes_get_string
     * (the request key "param" being asked of the message as "shortName") */
    f = fopen(path, "rb");
    CHECK(f != 0);
    codes_handle* h = codes_handle_new_from_file(0, f, PRODUCT_GRIB, &err);
    CHECK(err == 0);
    CHECK(h != 0);
    {
        const char* request[] = { "levtype", "levelist", "date", "time", "step" };
        const char* values[] = { "pl", "100", "20061128", "0600", "6" };
        for (int i = 0; i < 5; i++) {
            char buf[64];
            size_t len = sizeof(buf);
            CHECK(codes_get_string(h, request[i], buf, &len) == 0);
            CHECK_STR(buf, values[i]);
        }
        char buf[64];
        size_t len = sizeof(buf);
        CHECK(codes_get_string(h, "param", buf, &len) == 0);
        CHECK_STR(buf, "260018"); /* the mars param of this message ... */
        len = sizeof(buf);
        CHECK(codes_get_string(h, "shortName", buf, &len) == 0);
        CHECK_STR(buf, "clwmr"); /* ... which the apps compare as shortName */
    }

    /* grib.py: the stream=="mmsa" branch turns endStep (hours) into fcmonth
     * (months); the key must survive a write/read cycle of a retrieved message */
    long endStep = 0;
    CHECK(codes_get_long(h, "endStep", &endStep) == 0);
    CHECK((endStep + 48) / (24 * 30) == 0); /* 6 h -> month 0, no branch taken */
    CHECK(codes_set_long(h, "endStep", 2160) == 0);
    const void* msg = 0;
    size_t msglen = 0;
    CHECK(codes_get_message(h, &msg, &msglen) == 0);
    {
        const char* seasonal = "temp.ecmwf_opendata_seasonal.grib2";
        FILE* o = fopen(seasonal, "wb");
        CHECK(o != 0);
        CHECK(fwrite(msg, 1, msglen, o) == msglen);
        CHECK(fclose(o) == 0);
        std::vector<Keys> s;
        CHECK(build_grib_index(seasonal, s) == 0);
        CHECK(s.size() == 1);
        CHECK_STR(s[0]["_offset"], "0");
        FILE* f2 = fopen(seasonal, "rb");
        CHECK(f2 != 0);
        int err2 = 0;
        codes_handle* h2 = codes_handle_new_from_file(0, f2, PRODUCT_GRIB, &err2);
        CHECK(err2 == 0);
        CHECK(h2 != 0);
        long endStep2 = 0;
        CHECK(codes_get_long(h2, "endStep", &endStep2) == 0);
        CHECK(endStep2 == 2160);
        CHECK((endStep2 + 48) / (24 * 30) == 3); /* 2160 h -> fcmonth 3 */
        CHECK(codes_handle_delete(h2) == 0);
        CHECK(fclose(f2) == 0);
        CHECK(remove(seasonal) == 0);
    }
    CHECK(codes_handle_delete(h) == 0);
    CHECK(fclose(f) == 0);

    /* bufr.py::count_bufrs: the very same loop, for BUFR messages */
    snprintf(path, sizeof(path), "%s/bufr/aeolus_wmo_26.bufr", argv[1]);
    int nb = 0;
    CHECK(count_messages(path, PRODUCT_BUFR, &nb) == 0);
    CHECK(nb == 11);
    f = fopen(path, "rb");
    CHECK(f != 0);
    int nbc = 0;
    CHECK(codes_count_in_file(0, f, &nbc) == 0);
    CHECK(fclose(f) == 0);
    CHECK(nbc == nb);

    return 0;
}
