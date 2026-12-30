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
 * Description: in a multi-field GRIB2 message, a field with bitMapIndicator=255 (no bitmap) must not
 *              replace the bitmap kept for later fields with bitMapIndicator=254 (bitmap previously
 *              defined in the same message). Fields: 1 has a bitmap, 2 has none, 3 reuses the bitmap
 *              of field 1. Checked with the file and the memory multi-field readers.
 *              Mode "explicit" repeats the bitmap in field 3 instead, as a control.
 *              The second argument is a temporary file for the file reader.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "eccodes.h"

#define NFIELDS 3
#define NPOINTS 4
#define MISSING 9999.0

static void check(int err, const char* what)
{
    if (err) {
        fprintf(stderr, "%s: %s\n", what, codes_get_error_message(err));
        exit(1);
    }
}

static size_t get_be(const unsigned char* p, int n)
{
    size_t v = 0;
    for (int i = 0; i < n; i++)
        v = (v << 8) | p[i];
    return v;
}

static void put_be(unsigned char* p, size_t v, int n)
{
    for (int i = n - 1; i >= 0; i--, v >>= 8)
        p[i] = (unsigned char)(v & 0xff);
}

/* Field i has values 10*(i+1)+1 .. 10*(i+1)+4; fields with a bitmap have points 1 and 3 missing */
static int has_bitmap(int i)
{
    return i != 1;
}

static double expected(int i, int k)
{
    if (has_bitmap(i) && (k % 2) == 1)
        return MISSING;
    return 10.0 * (i + 1) + k + 1;
}

/* Encode one 2x2 field as a single-field GRIB2 message (caller frees) */
static unsigned char* encode_field(int i, size_t* size)
{
    double values[NPOINTS];
    const void* msg = NULL;
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    if (!h) {
        fprintf(stderr, "Cannot load sample\n");
        exit(1);
    }
    check(codes_set_long(h, "Ni", 2), "Ni");
    check(codes_set_long(h, "Nj", 2), "Nj");
    check(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 1), "lat1");
    check(codes_set_double(h, "latitudeOfLastGridPointInDegrees", 0), "lat2");
    check(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", 0), "lon1");
    check(codes_set_double(h, "longitudeOfLastGridPointInDegrees", 1), "lon2");
    check(codes_set_double(h, "iDirectionIncrementInDegrees", 1), "di");
    check(codes_set_double(h, "jDirectionIncrementInDegrees", 1), "dj");
    check(codes_set_long(h, "forecastTime", i), "forecastTime");
    check(codes_set_long(h, "bitsPerValue", 16), "bitsPerValue");
    check(codes_set_double(h, "missingValue", MISSING), "missingValue");
    check(codes_set_long(h, "bitmapPresent", has_bitmap(i)), "bitmapPresent");
    for (int k = 0; k < NPOINTS; k++)
        values[k] = expected(i, k);
    check(codes_set_double_array(h, "values", values, NPOINTS), "values");
    check(codes_get_message(h, &msg, size), "message");
    unsigned char* copy = (unsigned char*)malloc(*size);
    memcpy(copy, msg, *size);
    codes_handle_delete(h);
    return copy;
}

/* Find section 'num' of a single-field GRIB2 message (NULL if absent) */
static const unsigned char* find_section(const unsigned char* msg, size_t size, int num, size_t* len)
{
    size_t pos = 16; /* after section 0 */
    while (pos + 5 <= size - 4) {
        size_t n = get_be(msg + pos, 4);
        if (msg[pos + 4] == num) {
            *len = n;
            return msg + pos;
        }
        pos += n;
    }
    return NULL;
}

static void append(unsigned char* out, size_t* pos, const unsigned char* p, size_t n)
{
    memcpy(out + *pos, p, n);
    *pos += n;
}

/* One GRIB2 message: sections 0-3 of field 1, then sections 4-7 of each field */
static unsigned char* build_message(int reuse, size_t* total)
{
    unsigned char* fields[NFIELDS];
    size_t sizes[NFIELDS], cap = 16 + 4, pos = 0, len = 0;
    const unsigned char reused_bitmap[6] = { 0, 0, 0, 6, 6, 254 };

    for (int i = 0; i < NFIELDS; i++) {
        fields[i] = encode_field(i, &sizes[i]);
        cap += sizes[i];
    }
    unsigned char* out = (unsigned char*)malloc(cap);

    append(out, &pos, fields[0], 16);
    for (int s = 1; s <= 3; s++) {
        const unsigned char* p = find_section(fields[0], sizes[0], s, &len);
        if (p) append(out, &pos, p, len); /* section 2 is optional */
    }
    for (int i = 0; i < NFIELDS; i++) {
        for (int s = 4; s <= 7; s++) {
            const unsigned char* p = find_section(fields[i], sizes[i], s, &len);
            if (!p) {
                fprintf(stderr, "Field %d: section %d not found\n", i + 1, s);
                exit(1);
            }
            if (s == 6 && reuse && i == NFIELDS - 1)
                append(out, &pos, reused_bitmap, sizeof(reused_bitmap));
            else
                append(out, &pos, p, len);
        }
        free(fields[i]);
    }
    append(out, &pos, (const unsigned char*)"7777", 4);
    put_be(out + 8, pos, 8); /* total length of the message */
    *total = pos;
    return out;
}

static int check_field(codes_handle* h, int i, const char* reader)
{
    size_t n = 0;
    long bitmapPresent = -1;
    double values[NPOINTS];

    check(codes_get_size(h, "values", &n), "size");
    check(codes_get_long(h, "bitmapPresent", &bitmapPresent), "bitmapPresent");
    if (n != NPOINTS || bitmapPresent != has_bitmap(i)) {
        fprintf(stderr, "%s reader, field %d: %zu values, bitmapPresent=%ld (expected %d values, bitmapPresent=%d)\n",
                reader, i + 1, n, bitmapPresent, NPOINTS, has_bitmap(i));
        return 1;
    }
    check(codes_get_double_array(h, "values", values, &n), "values");
    for (int k = 0; k < NPOINTS; k++) {
        if (values[k] != expected(i, k)) {
            fprintf(stderr, "%s reader, field %d, point %d: got %g, expected %g\n",
                    reader, i + 1, k, values[k], expected(i, k));
            return 1;
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    int failed = 0, err = 0, i = 0;
    size_t size = 0;
    codes_handle* h = NULL;

    if (argc != 3 || (strcmp(argv[1], "explicit") != 0 && strcmp(argv[1], "reuse") != 0)) {
        fprintf(stderr, "Usage: %s explicit|reuse temp_file\n", argv[0]);
        return 1;
    }
    unsigned char* msg = build_message(strcmp(argv[1], "reuse") == 0, &size);

    codes_grib_multi_support_on(NULL);

    /* File reader */
    FILE* f = fopen(argv[2], "wb");
    if (!f || fwrite(msg, 1, size, f) != size || fclose(f) != 0) {
        fprintf(stderr, "Cannot write %s\n", argv[2]);
        return 1;
    }
    f = fopen(argv[2], "rb");
    if (!f) {
        fprintf(stderr, "Cannot open %s\n", argv[2]);
        return 1;
    }
    while ((h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err)) != NULL) {
        if (i < NFIELDS) failed |= check_field(h, i, "file");
        i++;
        codes_handle_delete(h);
    }
    if (err || i != NFIELDS) {
        fprintf(stderr, "file reader: %d fields, error %d\n", i, err);
        failed = 1;
    }
    codes_grib_multi_support_reset_file(NULL, f);
    fclose(f);

    /* Memory reader */
    void* data = msg;
    size_t remaining = size;
    i = 0;
    err = 0;
    while ((h = codes_grib_handle_new_from_multi_message(NULL, &data, &remaining, &err)) != NULL) {
        if (i < NFIELDS) failed |= check_field(h, i, "memory");
        i++;
        codes_handle_delete(h);
    }
    if (err || i != NFIELDS) {
        fprintf(stderr, "memory reader: %d fields, error %d\n", i, err);
        failed = 1;
    }

    codes_grib_multi_support_off(NULL);
    free(msg);
    printf("%s: %s\n", argv[1], failed ? "FAILED" : "OK");
    return failed;
}
