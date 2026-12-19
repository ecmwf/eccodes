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
 * Repository: data-transfer-service (https://github.com/ecmwf/data-transfer-service)
 *
 * Replicates the Python ecCodes usage of the FDB datastore test helpers
 * (pyproject extra "pyfdb" depends on eccodes>=2.38.0):
 *
 * - tests/helpers.py GribFixture: codes_grib_new_from_file +
 *     codes_get_string(msgid, k) for k in ("class","expver","stream","date","time")
 *     to build the MARS request that names the dataset.
 * - tests/helpers.py grib_messages(): codes_grib_new_from_file loop until None
 *     with codes_release per message.
 * - tests/worker/test_datastores.py fields_of(): for the FDB index dimensions
 *     k in ("levtype","date","time","step","param") it reads
 *     codes_get_string(msg, "mars.<k>") from the "mars" namespace, and only
 *     adds "levelist" when codes_is_defined(msg, "mars.levelist") (surface
 *     fields have no levelist; pressure-level fields do).
 * - tests/worker/test_datastores.py redated(): codes_set_long(msg,"dataDate",day)
 *     followed by codes_get_message(msg), concatenating the messages into one
 *     in-memory blob which is written and re-read.
 * - src/dts/worker/adapters/datastores/fdb/pyfdb.py _require_grib(): the first
 *     four bytes of a batch must be b"GRIB", and _chunks_end() compares the
 *     last four bytes of a message with _GRIB_END = b"7777".
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

static int get_string(codes_handle* h, const char* key, char* buf, size_t cap)
{
    size_t len = cap;
    int err = codes_get_string(h, key, buf, &len);
    return err;
}

int main(int argc, char** argv)
{
    int err = 0;
    char path[1024];

    CHECK(argc >= 2);
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib1", argv[1]);

    /* ---- GribFixture: the keys that name the request in the dataset catalogue ---- */
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err); /* codes_grib_new_from_file */
    CHECK(err == 0 && h != NULL);
    fclose(f);

    char sbuf[64];
    CHECK(get_string(h, "class", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "od") == 0);
    CHECK(get_string(h, "expver", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "0001") == 0);
    CHECK(get_string(h, "stream", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "oper") == 0);
    CHECK(get_string(h, "date", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "20080206") == 0);
    CHECK(get_string(h, "time", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "1200") == 0);

    /* ---- fields_of(): the MARS keys of each field, as the FDB dimensions.
       The app prefixes every key with "mars." and treats levelist as optional. ---- */
    CHECK(get_string(h, "mars.levtype", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "sfc") == 0);
    CHECK(get_string(h, "mars.date", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "20080206") == 0);
    CHECK(get_string(h, "mars.time", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "1200") == 0);
    CHECK(get_string(h, "mars.step", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "0") == 0);
    CHECK(get_string(h, "mars.param", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "167.128") == 0);
    /* a surface field carries no levelist: codes_is_defined gates the read */
    CHECK(codes_is_defined(h, "mars.levelist") == 0);

    /* a pressure-level field does: the app expects the dimension on levtype=pl */
    codes_handle* hp = codes_handle_clone(h);
    CHECK(hp != NULL);
    CHECK(apps_set_string(hp, "typeOfLevel", "isobaricInhPa") == 0);
    CHECK(codes_set_long(hp, "level", 500) == 0);
    CHECK(codes_is_defined(hp, "mars.levelist") == 1);
    CHECK(get_string(hp, "mars.levelist", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "500") == 0);
    CHECK(get_string(hp, "mars.levtype", sbuf, sizeof(sbuf)) == 0 && strcmp(sbuf, "pl") == 0);
    codes_handle_delete(hp);

    /* ---- redated(): rewrite the date of every message and concatenate the
       messages into one in-memory blob (b"".join(messages)). ---- */
    static const long days[3] = { 20261022, 20261023, 20261025 };
    unsigned char* blob = NULL;
    size_t blobs = 0, blobn = 0;
    for (int i = 0; i < 3; i++) {
        codes_handle* hm = codes_handle_clone(h);
        CHECK(hm != NULL);
        CHECK(codes_set_long(hm, "dataDate", days[i]) == 0);
        const void* msg = NULL;
        size_t len = 0;
        CHECK(codes_get_message(hm, &msg, &len) == 0);
        /* _require_grib: data[:4] == b"GRIB" */
        CHECK(len > 4 && memcmp(msg, "GRIB", 4) == 0);
        /* _chunks_end: the last four bytes are the end of message marker b"7777" */
        CHECK(memcmp((char*)msg + len - 4, "7777", 4) == 0);
        if (blobs + len > blobn) {
            blobn = (blobs + len) * 2;
            blob = (unsigned char*)realloc(blob, blobn);
            CHECK(blob != NULL);
        }
        memcpy(blob + blobs, msg, len);
        blobs += len;
        codes_handle_delete(hm);
    }
    codes_handle_delete(h);

    /* write the blob and re-read it exactly like path.write_bytes + grib_messages */
    snprintf(path, sizeof(path), "temp.apps_data_transfer_service.grib");
    FILE* fout = fopen(path, "wb");
    CHECK(fout != NULL);
    CHECK(fwrite(blob, 1, blobs, fout) == blobs);
    fclose(fout);
    free(blob);

    f = fopen(path, "rb");
    CHECK(f != NULL);
    int n = 0;
    codes_count_in_file(NULL, f, &n);
    CHECK(n == 3); /* codes_count_in_file agrees with the message loop */
    int i = 0;
    while (1) {
        codes_handle* hm = codes_grib_handle_new_from_file(NULL, f, &err);
        if (!hm) break;
        long day = 0;
        CHECK(codes_get_long(hm, "dataDate", &day) == 0);
        CHECK(i < 3 && day == days[i]); /* each message keeps the date redated() gave it */
        char ds[32];
        CHECK(get_string(hm, "mars.date", ds, sizeof(ds)) == 0); /* the index dimension follows */
        CHECK(atoi(ds) == day);
        codes_handle_delete(hm); /* released when the next message is asked for */
        i++;
    }
    fclose(f);
    CHECK(i == 3);
    CHECK(remove(path) == 0);
    return 0;
}
