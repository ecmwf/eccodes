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
 * Replicates the ecCodes usage of vtb (github.com/ecmwf/vtb), the verification
 * test bed. VTB drives earthkit-data but keeps a low-level write fallback that
 * calls the Python bindings (thin wrappers of the C API) directly
 * (vtb/vtb/interfaces/earthkit_api.py):
 *
 *  - with_readable_date() ("clone the field message and fix dataDate"):
 *      import eccodes
 *      handle = eccodes.codes_new_from_message(message_bytes(field))
 *      eccodes.codes_set(handle, "dataDate", int(data_date))
 *      message = eccodes.codes_get_message(handle)
 *      eccodes.codes_release(handle)
 *      -> the message bytes are fed back to earthkit as a new field
 *
 *  - write_grib() (the write fallback, per field of a template message):
 *      handle = eccodes.codes_new_from_message(msg)   # msg = template field message
 *      for key, value in block.items():               # earthkit metadata keys
 *          eccodes.codes_set(handle, key, value)
 *      if numpy.isnan(row).any():
 *          eccodes.codes_set(handle, "missingValue", _MISSING_VALUE)  # 9999.0
 *          eccodes.codes_set(handle, "bitmapPresent", 1)
 *          row = numpy.where(numpy.isnan(row), _MISSING_VALUE, row)
 *      eccodes.codes_set_values(handle, row)
 *      eccodes.codes_write(handle, fo)                # message written to the file
 *      eccodes.codes_release(handle)
 *
 * Depends on: codes_handle_new_from_message, codes_get_message (the buffer is
 * owned by the handle), codes_set of long/string/double header keys (dataDate,
 * dataTime, stepRange), the missingValue/bitmapPresent bitmap encoding, setting
 * the full grid of values, writing the message to a file and reading it back.
 */

#include "apps_test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* _MISSING_VALUE of vtb/vtb/interfaces/earthkit_api.py */
static const double MISSING_VALUE = 9999.0;

static const char INPUT_FILE[] = "regular_latlon_surface.grib2";
static const char OUTPUT_FILE[] = "vtb_write_fallback.grib2";

/* with_readable_date(): codes_new_from_message + codes_set("dataDate") +
   codes_get_message -> new field from the message bytes */
static int test_with_readable_date(const void* tpl_msg, size_t tpl_size)
{
    codes_handle* h = NULL;
    codes_handle* h2 = NULL;
    const void* message = NULL;
    size_t message_size = 0;
    long dataDate = 0;

    h = codes_handle_new_from_message(/* context */ NULL, tpl_msg, tpl_size);
    CHECK(h != NULL);

    /* eccodes.codes_set(handle, "dataDate", int(data_date)) -- a long key */
    CHECK_ERR(codes_set_long(h, "dataDate", 20240101));

    /* message = eccodes.codes_get_message(handle); the buffer is owned by the
       handle, earthkit only reads it (codes_get_message_copy would also do) */
    CHECK_ERR(codes_get_message(h, &message, &message_size));
    CHECK(message != NULL);
    CHECK(message_size > 0);

    /* _ekd().from_source("memory", message) -> the field keeps its new date */
    h2 = codes_handle_new_from_message(NULL, message, message_size);
    CHECK(h2 != NULL);
    CHECK_ERR(codes_get_long(h2, "dataDate", &dataDate));
    CHECK(dataDate == 20240101);
    codes_handle_delete(h2);

    codes_handle_delete(h);
    return 0;
}

/* write_grib(): clone the template message, set the header keys, encode the
   values (NaN -> bitmap-encoded missing value) and write the message */
static int test_write_grib(const void* tpl_msg, size_t tpl_size,
                           const double* tpl_values, size_t n_values)
{
    FILE* f = NULL;
    codes_handle* h = NULL;
    const void* message = NULL;
    size_t message_size = 0;
    double* row = NULL;
    size_t len = 0;
    int has_nan = 0;
    size_t i = 0;
    /* header_blocks/extra of write_grib(): earthkit metadata keys per field */
    struct
    {
        const char* key;
        long lvalue;
        const char* svalue;
    } blocks[2][3] = {
        { { "dataDate", 20240101, NULL }, { "dataTime", 1200, NULL }, { NULL, 0, NULL } },
        { { "dataDate", 20240101, NULL }, { "dataTime", 1200, NULL }, { "stepRange", 0, "6" } },
    };

    row = (double*)malloc(n_values * sizeof(double));
    CHECK(row != NULL);

    f = fopen(OUTPUT_FILE, "wb");
    CHECK(f != NULL);

    for (i = 0; i < 2; ++i) {
        size_t j = 0;
        int k = 0;

        h = codes_handle_new_from_message(NULL, tpl_msg, tpl_size);
        CHECK(h != NULL);

        for (k = 0; k < 3; ++k) {
            if (blocks[i][k].key == NULL)
                break;
            if (blocks[i][k].svalue) {
                /* python: eccodes.codes_set(handle, key, str) */
                len = strlen(blocks[i][k].svalue) + 1;
                CHECK_ERR(codes_set_string(h, blocks[i][k].key, blocks[i][k].svalue, &len));
            }
            else {
                /* python: eccodes.codes_set(handle, key, int) */
                CHECK_ERR(codes_set_long(h, blocks[i][k].key, blocks[i][k].lvalue));
            }
        }

        /* second field carries NaNs, as in the vtb write fallback */
        has_nan = (i == 1);
        for (j = 0; j < n_values; ++j)
            row[j] = (has_nan && (j == 0 || j == 7)) ? NAN : tpl_values[j];
        if (has_nan) {
            CHECK_ERR(codes_set_double(h, "missingValue", MISSING_VALUE));
            CHECK_ERR(codes_set_long(h, "bitmapPresent", 1));
            for (j = 0; j < n_values; ++j)
                if (isnan(row[j]))
                    row[j] = MISSING_VALUE;
        }

        /* eccodes.codes_set_values(handle, row): the full grid */
        CHECK_ERR(codes_set_double_array(h, "values", row, n_values));

        /* eccodes.codes_write(handle, fo) */
        CHECK_ERR(codes_get_message(h, &message, &message_size));
        CHECK(fwrite(message, 1, message_size, f) == message_size);

        codes_handle_delete(h);
        h = NULL;
    }

    fclose(f);
    free(row);
    return 0;
}

/* read back what write_grib() produced */
static int test_read_back(const double* tpl_values, size_t n_values)
{
    FILE* f = NULL;
    codes_handle* h = NULL;
    int err = 0;
    long l = 0;
    char stepRange[80];
    size_t len = sizeof(stepRange);
    double* vals = NULL;
    size_t size = 0;
    int msg_index = 0;

    f = fopen(OUTPUT_FILE, "rb");
    CHECK(f != NULL);

    while ((h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err)) != NULL) {
        CHECK(err == 0);
        ++msg_index;

        CHECK_ERR(codes_get_long(h, "dataDate", &l));
        CHECK(l == 20240101);
        CHECK_ERR(codes_get_long(h, "dataTime", &l));
        CHECK(l == 1200);
        len = sizeof(stepRange);
        CHECK_ERR(codes_get_string(h, "stepRange", stepRange, &len));
        CHECK(strcmp(stepRange, msg_index == 2 ? "6" : "0") == 0);

        size = 0;
        CHECK_ERR(codes_get_size(h, "values", &size));
        CHECK(size == n_values);
        vals = (double*)malloc(size * sizeof(double));
        CHECK(vals != NULL);
        len = size;
        CHECK_ERR(codes_get_double_array(h, "values", vals, &len));

        if (msg_index == 2) {
            /* the NaNs were bitmap-encoded as missing values */
            CHECK_ERR(codes_get_long(h, "bitmapPresent", &l));
            CHECK(l == 1);
            CHECK(vals[0] == MISSING_VALUE);
            CHECK(vals[7] == MISSING_VALUE);
            CHECK(fabs(vals[1] - tpl_values[1]) < 1e-8);
        }
        else {
            /* field without NaN: the template values are unchanged */
            CHECK(fabs(vals[0] - tpl_values[0]) < 1e-8);
        }

        free(vals);
        vals = NULL;
        codes_handle_delete(h);
        h = NULL;
    }
    CHECK(err == GRIB_END_OF_FILE || err == 0);
    CHECK(msg_index == 2);

    fclose(f);
    return 0;
}

int main(int argc, char* argv[])
{
    FILE* in = NULL;
    void* file_buffer = NULL;
    long file_size = 0;
    codes_handle* h = NULL;
    const void* tpl_msg = NULL;
    void* msg_buf = NULL;
    size_t tpl_size = 0;
    double* tpl_values = NULL;
    size_t tpl_sizev = 0;
    long dataDate = 0;
    int err = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <data directory>\n", argv[0]);
        return 1;
    }

    /* The template message: a field read by earthkit in the vtb workflow */
    {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", argv[1], INPUT_FILE);
        in = fopen(path, "rb");
        CHECK(in != NULL);
        CHECK(fseek(in, 0, SEEK_END) == 0);
        file_size = ftell(in);
        CHECK(file_size > 0);
        CHECK(fseek(in, 0, SEEK_SET) == 0);
        file_buffer = malloc((size_t)file_size);
        CHECK(file_buffer != NULL);
        CHECK(fread(file_buffer, 1, (size_t)file_size, in) == (size_t)file_size);
        fclose(in);
    }

    /* earthkit field -> raw message bytes -> codes_new_from_message */
    h = codes_handle_new_from_message(NULL, file_buffer, (size_t)file_size);
    CHECK(h != NULL);
    CHECK_ERR(codes_get_long(h, "dataDate", &dataDate));
    CHECK(dataDate == 20080206);
    tpl_sizev = 0;
    CHECK_ERR(codes_get_size(h, "values", &tpl_sizev));
    CHECK(tpl_sizev == 496); /* 16 x 31 regular lat/lon grid */
    tpl_values = (double*)malloc(tpl_sizev * sizeof(double));
    CHECK(tpl_values != NULL);
    tpl_size = tpl_sizev;
    CHECK_ERR(codes_get_double_array(h, "values", tpl_values, &tpl_size));
    CHECK(tpl_size == tpl_sizev);
    CHECK(fabs(tpl_values[0]) < 400.0); /* a temperature in K */
    /* the template message bytes, as field.metadata("message") provides them */
    {
        size_t msg_size = 0;
        CHECK_ERR(codes_get_message_size(h, &msg_size));
        msg_buf = malloc(msg_size);
        CHECK(msg_buf != NULL);
        tpl_size = msg_size;
        CHECK_ERR(codes_get_message_copy(h, msg_buf, &tpl_size));
        CHECK(tpl_msg == NULL && msg_buf != NULL);
        tpl_msg = msg_buf;
    }
    codes_handle_delete(h);
    h = NULL;

    err = test_with_readable_date(tpl_msg, tpl_size);
    if (err == 0)
        err = test_write_grib(tpl_msg, tpl_size, tpl_values, tpl_sizev);
    if (err == 0)
        err = test_read_back(tpl_values, tpl_sizev);

    free(tpl_values);
    free(msg_buf);
    free(file_buffer);
    if (err != 0)
        return 1;
    CHECK(remove("vtb_write_fallback.grib2") == 0);
    return 0;
}
