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
 * Repository: https://github.com/ecmwf/mars-client  (the "mars" C client)
 *
 * Replicates the ecCodes usage of the client (src/grib_api.h is included as
 * "grib_api.h" by the client; we use the eccodes.h names):
 *
 *  - src/grib.c   handle_to_request(): grib_handle_new_from_message_copy(0,...)
 *                 (line 160), grib_keys_iterator_new(g, ALL_KEYS, "mars"),
 *                 get_string/get_long/get_double per key, upper-casing of every
 *                 value except EXPVER, grib_get_string("identifier") to detect
 *                 pseudo-GRIB (BUDG/TIDE/HDF5) vs. real GRIB, grib_get_long
 *                 ("edition"), and the localDefinitionNumber==191 branch that
 *                 reads grib_get_size/grib_get_bytes("freeFormData").
 *  - src/field.c  from_packed(): grib_handle_new_from_file (523/557),
 *                 grib_get_size("values") (576), grib_set_double("missingValue")
 *                 (583, mars.grib_missing_value = FLT_MAX from options.c:288),
 *                 grib_get_double_array("values") (589), grib_get_long
 *                 ("bitmapPresent") (597), grib_get_long("missingValuesPresent")
 *                 (603, MISSING_VALUES_PRESENT_KEY_EXISTS is defined at line 50).
 *                 to_packed(): grib_get_long("bitsPerValue") (452), set to
 *                 best_packing()==24 (458), set missingValue (464),
 *                 set bitmapPresent (469/323), grib_get_string("typeOfGrid")
 *                 (489) and grib_set_long("computeLaplacianOperator",0) for
 *                 "sh" grids (495), grib_set_double_array("values") (499),
 *                 grib_get_message (692). copy_field(): grib_handle_clone (280).
 *  - src/wind.c   checkuv(): grib_handle_new_from_message_copy + grib_get_long
 *                 ("paramId") (91-97), grib_set_long("paramId",U/V) (260/272)
 *                 with the WIND_PARAMS families {131,132,138,155},...
 *  - src/tools.c  grib_length(): grib_get_long("totalLength") (1462);
 *                 mars_grib_api_init(): grib_gribex_mode_on(NULL) (1493) --
 *                 the client runs every operation in GRIBEX compatibility mode.
 *  - src/mars.c   grib_get_api_version() (42).
 *
 * Depends on: the "mars" keys namespace and its values/case, the identifier/
 * edition/freeFormData keys, the MARS GRIB1 encoding of missing values
 * (a value equal to the handle's missingValue becomes a bitmap hole, and holes
 * decode back to exactly the missingValue set on the handle before decoding),
 * bitsPerValue repacking, paramId <-> shortName coupling, and gribex mode.
 */

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

/* options.c:288 grib_missing_value default on Linux (3.40282347E+38F) */
#define MARS_MISSING_VALUE 3.40282347e38

/* field.c:21 upper_case() used by handle_to_request on every key name */
static void upper_case(char* p)
{
    while (*p) {
        if (islower(*p))
            *p = (char)toupper(*p);
        p++;
    }
}

static const char* g_data = 0;

static FILE* open_data(const char* name)
{
    char path[1024];
    sprintf(path, "%s/%s", g_data, name);
    return fopen(path, "rb");
}

/* ---- src/grib.c handle_to_request ---- */

#define MAX_KEYS 64

static int find_key(char names[MAX_KEYS][80], int count, const char* name)
{
    int i;
    for (i = 0; i < count; i++)
        if (strcmp(names[i], name) == 0)
            return i;
    return -1;
}

static int test_handle_to_request(void)
{
    int err = 0;
    FILE* f = open_data("regular_latlon_surface.grib1");
    codes_handle* g = 0;
    codes_handle* h = 0;
    const void* buffer = 0;
    size_t length = 0;
    long total = 0;
    char ident[80];
    size_t ilen = sizeof(ident);
    long edition = 0;
    codes_keys_iterator* ks = 0;
    char names[MAX_KEYS][80];
    char values[MAX_KEYS][80];
    int count = 0;

    CHECK(f != 0);
    /* field.c:523 grib_handle_new_from_file */
    g = codes_grib_handle_new_from_file(0, f, &err);
    fclose(f);
    CHECK(err == 0 && g != 0);

    /* field.c:692 grib_get_message: the client always hands messages around
       as packed buffers and reparses them (grib_to_request) */
    CHECK(codes_get_message(g, &buffer, &length) == 0);
    CHECK(length > 100);

    /* grib.c:160 grib_handle_new_from_message_copy(0, buffer, length) */
    h = codes_handle_new_from_message_copy(0, buffer, length);
    CHECK(h != 0);

    /* tools.c:1462 grib_length(): totalLength equals the message length */
    CHECK(codes_get_long(h, "totalLength", &total) == 0);
    CHECK((size_t)total == length);

    /* grib.c:80 identifier must be "GRIB" for real GRIB messages */
    CHECK(codes_get_string(h, "identifier", ident, &ilen) == 0);
    CHECK(strcmp(ident, "GRIB") == 0);

    /* grib.c:112 the client stores _EDITION from the "edition" key */
    CHECK(codes_get_long(h, "edition", &edition) == 0);
    CHECK(edition == 1);

    /* grib.c:42 keys iterator over the whole "mars" namespace */
    ks = codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS, "mars");
    CHECK(ks != 0);
    while (codes_keys_iterator_next(ks)) {
        long l = 0;
        double d = 0;
        size_t one = 1;
        size_t len = sizeof(values[count]);
        if (count >= MAX_KEYS) {
            return 1;
        }
        strcpy(names[count], codes_keys_iterator_get_name(ks));
        /* grib.c:48 grib_keys_iterator_get_string is used for every key */
        CHECK(codes_keys_iterator_get_string(ks, values[count], &len) == 0);
        /* grib.c:56-70 the index path additionally tries long and double */
        codes_keys_iterator_get_long(ks, &l, &one);
        one = 1;
        codes_keys_iterator_get_double(ks, &d, &one);
        /* grib.c:66-68 names are upper-cased; values too, except EXPVER */
        upper_case(names[count]);
        if (strcmp(names[count], "EXPVER") != 0)
            upper_case(values[count]);
        count++;
    }
    codes_keys_iterator_delete(ks);

    /* The MARS metadata of this operational field the client replays into the
       request (verified with grib_ls -m on the data file) */
    CHECK(find_key(names, count, "CLASS") >= 0);
    CHECK(strcmp(values[find_key(names, count, "CLASS")], "OD") == 0);
    CHECK(strcmp(values[find_key(names, count, "TYPE")], "AN") == 0);
    CHECK(strcmp(values[find_key(names, count, "STREAM")], "OPER") == 0);
    CHECK(strcmp(values[find_key(names, count, "LEVTYPE")], "SFC") == 0);
    CHECK(strcmp(values[find_key(names, count, "DATE")], "20080206") == 0);
    CHECK(strcmp(values[find_key(names, count, "TIME")], "1200") == 0);
    CHECK(strcmp(values[find_key(names, count, "STEP")], "0") == 0);
    CHECK(strcmp(values[find_key(names, count, "PARAM")], "167.128") == 0);
    CHECK(strcmp(values[find_key(names, count, "DOMAIN")], "G") == 0);
    CHECK(strcmp(values[find_key(names, count, "EXPVER")], "0001") == 0);

    codes_handle_delete(h);
    codes_handle_delete(g);
    return 0;
}

/* The client keeps the EXPVER value case as it is (grib.c:66); string keys
   must come back verbatim from ecCodes (a MARS expver is e.g. "xxxx") */
static int test_expver_case(void)
{
    int err = 0;
    FILE* f = open_data("regular_latlon_surface.grib1");
    codes_handle* h = 0;
    char v[80];
    size_t len = 4;

    CHECK(f != 0);
    h = codes_grib_handle_new_from_file(0, f, &err);
    fclose(f);
    CHECK(err == 0 && h != 0);

    CHECK(codes_set_string(h, "expver", "abcd", &len) == 0);
    len = sizeof(v);
    CHECK(codes_get_string(h, "expver", v, &len) == 0);
    CHECK(strcmp(v, "abcd") == 0);
    codes_handle_delete(h);
    return 0;
}

/* ---- src/grib.c:122 localDefinitionNumber == 191 + freeFormData ---- */

static int test_freeform(void)
{
    int err = 0;
    codes_handle* h = 0;
    codes_handle* h2 = 0;
    codes_handle* h3 = 0;
    const void* msg = 0;
    size_t msglen = 0;
    size_t len = 0;
    long local = 0;
    unsigned char buffer[1024];
    /* A MARS free-format request embedded by the server in local section 191 */
    const unsigned char request_bytes[10] = { 'c', 'l', 'a', 's', 's', '=', 'o', 'd', '1', '2' };

    h = codes_grib_handle_new_from_samples(0, "GRIB1");
    CHECK(h != 0);
    CHECK(codes_set_long(h, "localDefinitionNumber", 191) == 0);
    CHECK(codes_set_long(h, "numberOfBytesOfFreeFormatData", 10) == 0);
    CHECK(codes_get_message(h, &msg, &msglen) == 0);
    h2 = codes_handle_new_from_message_copy(0, msg, msglen);
    CHECK(h2 != 0);
    len = 10;
    CHECK(codes_set_bytes(h2, "freeFormData", (unsigned char*)request_bytes, &len) == 0);
    CHECK(codes_get_message(h2, &msg, &msglen) == 0);
    h3 = codes_handle_new_from_message_copy(0, msg, msglen);
    CHECK(h3 != 0);

    /* grib.c:122 the check the client makes before decoding the free form */
    CHECK(codes_get_long(h3, "localDefinitionNumber", &local) == 0);
    CHECK(local == 191);
    CHECK(codes_get_size(h3, "freeFormData", &len) == 0);
    CHECK(len != 0);
    CHECK(len == 10);
    len = sizeof(buffer);
    err = codes_get_bytes(h3, "freeFormData", buffer, &len);
    CHECK(err == 0);
    CHECK(len == 10);
    CHECK(memcmp(buffer, request_bytes, 10) == 0);

    codes_handle_delete(h3);
    codes_handle_delete(h2);
    codes_handle_delete(h);
    return 0;
}

/* ---- src/field.c decode (from_packed) and encode (to_packed) ---- */

static int test_values_roundtrip(void)
{
    int err = 0;
    FILE* f = open_data("regular_latlon_surface.grib1");
    codes_handle* g = 0;
    codes_handle* h = 0;
    size_t n = 0;
    size_t nn = 0;
    double* v = 0;
    double* w = 0;
    long bitmap = 0;
    long missing = 0;
    long bits = 0;
    char grid[80];
    size_t glen = sizeof(grid);
    const void* msg = 0;
    size_t msglen = 0;
    size_t i = 0;
    double maxdiff = 0;

    CHECK(f != 0);
    g = codes_grib_handle_new_from_file(0, f, &err);
    fclose(f);
    CHECK(err == 0 && g != 0);

    /* from_packed: number of values, missingValue set before decoding, and
       the two bitmap flags */
    CHECK(codes_get_size(g, "values", &n) == 0);
    CHECK(n == 496);
    CHECK(codes_set_double(g, "missingValue", MARS_MISSING_VALUE) == 0);
    v = (double*)malloc(n * sizeof(double));
    CHECK(v != 0);
    nn = n;
    CHECK(codes_get_double_array(g, "values", v, &nn) == 0);
    CHECK(nn == n);
    CHECK(codes_get_long(g, "bitmapPresent", &bitmap) == 0);
    CHECK(bitmap == 0);
    CHECK(codes_get_long(g, "missingValuesPresent", &missing) == 0);
    CHECK(missing == 0);
    CHECK(v[0] > 270 && v[0] < 290);

    /* to_packed: accuracy 24 (best_packing default), grid type check, encode */
    CHECK(codes_get_long(g, "bitsPerValue", &bits) == 0);
    CHECK(bits == 16);
    CHECK(codes_set_long(g, "bitsPerValue", 24) == 0);
    CHECK(codes_get_string(g, "typeOfGrid", grid, &glen) == 0);
    CHECK(strcmp(grid, "regular_ll") == 0);
    CHECK(codes_set_double_array(g, "values", v, n) == 0);
    CHECK(codes_get_message(g, &msg, &msglen) == 0);
    CHECK(msglen > 100);

    /* reparse the written message and decode it back the same way */
    h = codes_handle_new_from_message_copy(0, msg, msglen);
    CHECK(h != 0);
    CHECK(codes_get_long(h, "bitsPerValue", &bits) == 0);
    CHECK(bits == 24);
    w = (double*)malloc(n * sizeof(double));
    CHECK(w != 0);
    CHECK(codes_set_double(h, "missingValue", MARS_MISSING_VALUE) == 0);
    nn = n;
    CHECK(codes_get_double_array(h, "values", w, &nn) == 0);
    CHECK(nn == n);
    for (i = 0; i < n; i++) {
        double d = fabs(w[i] - v[i]);
        if (d > maxdiff)
            maxdiff = d;
    }
    CHECK(maxdiff < 0.05);

    free(w);
    free(v);
    codes_handle_delete(h);
    codes_handle_delete(g);
    return 0;
}

/* The bitmap/missing-value path of field.c: values equal to the handle's
   missingValue become holes in a bitmap on encoding (set_bitmap +
   grib_set_long("bitmapPresent",1)), and decode back to exactly the
   missingValue set on the handle before grib_get_double_array (MISSING_VALUE
   macro in field.h compares against the same constant) */
static int test_bitmap_missing(void)
{
    int err = 0;
    codes_handle* h = 0;
    codes_handle* h2 = 0;
    double vals[16];
    double out[16];
    size_t nn = 16;
    int i = 0;
    long bitmap = 0;
    long missing = 0;
    const void* msg = 0;
    size_t msglen = 0;

    h = codes_grib_handle_new_from_samples(0, "GRIB1");
    CHECK(h != 0);
    CHECK(codes_set_long(h, "Ni", 4) == 0);
    CHECK(codes_set_long(h, "Nj", 4) == 0);
    CHECK(codes_set_long(h, "bitmapPresent", 1) == 0);
    CHECK(codes_set_double(h, "missingValue", MARS_MISSING_VALUE) == 0);
    for (i = 0; i < 16; i++)
        vals[i] = (i % 3 == 0) ? MARS_MISSING_VALUE : (double)i;
    CHECK(codes_set_double_array(h, "values", vals, 16) == 0);
    CHECK(codes_get_message(h, &msg, &msglen) == 0);

    h2 = codes_handle_new_from_message_copy(0, msg, msglen);
    CHECK(h2 != 0);
    CHECK(codes_get_long(h2, "bitmapPresent", &bitmap) == 0);
    CHECK(bitmap == 1);
    CHECK(codes_get_long(h2, "missingValuesPresent", &missing) == 0);
    CHECK(missing == 1);
    CHECK(codes_set_double(h2, "missingValue", MARS_MISSING_VALUE) == 0);
    err = codes_get_double_array(h2, "values", out, &nn);
    CHECK(err == 0);
    CHECK(nn == 16);
    for (i = 0; i < 16; i++) {
        if (i % 3 == 0)
            CHECK(out[i] == MARS_MISSING_VALUE);
        else
            CHECK(fabs(out[i] - (double)i) < 0.5);
    }

    codes_handle_delete(h2);
    codes_handle_delete(h);
    return 0;
}

/* ---- src/wind.c checkuv + src/field.c copy_field (clone) ---- */

static int test_wind_paramid(void)
{
    int err = 0;
    FILE* f = open_data("regular_latlon_surface.grib1");
    codes_handle* g = 0;
    codes_handle* clone = 0;
    const void* msg = 0;
    size_t msglen = 0;
    long param = 0;
    char name[80];
    size_t nlen = sizeof(name);

    CHECK(f != 0);
    g = codes_grib_handle_new_from_file(0, f, &err);
    fclose(f);
    CHECK(err == 0 && g != 0);
    CHECK(codes_get_message(g, &msg, &msglen) == 0);

    /* wind.c:91 grib_handle_new_from_message_copy + grib_get_long("paramId") */
    clone = codes_handle_new_from_message_copy(0, msg, msglen);
    CHECK(clone != 0);
    CHECK(codes_get_long(clone, "paramId", &param) == 0);
    CHECK(param == 167); /* 2t */

    /* field.c:280 copy_field(): grib_handle_clone */
    {
        codes_handle* c = codes_handle_clone(clone);
        CHECK(c != 0);
        codes_handle_delete(c);
    }

    /* wind.c:260/272 grib_set_long("paramId", U/V of WIND_PARAMS {131,132,...}) */
    CHECK(codes_set_long(clone, "paramId", 131) == 0);
    CHECK(codes_get_long(clone, "paramId", &param) == 0);
    CHECK(param == 131);
    CHECK(codes_get_string(clone, "shortName", name, &nlen) == 0);
    CHECK(strcmp(name, "u") == 0);
    CHECK(codes_set_long(clone, "paramId", 132) == 0);
    CHECK(codes_get_long(clone, "paramId", &param) == 0);
    CHECK(param == 132);
    CHECK(codes_get_long(g, "paramId", &param) == 0);
    CHECK(param == 167); /* the original is untouched */

    codes_handle_delete(clone);
    codes_handle_delete(g);
    return 0;
}

/* src/grib.c:96 pseudo-GRIB detection: the identifier of the data/budg
   message is "BUDG", and there is no "edition" key for pseudo-GRIB */
static int test_pseudogrib(void)
{
    int err = 0;
    FILE* f = open_data("budg");
    codes_handle* h = 0;
    char ident[80];
    size_t ilen = sizeof(ident);
    long edition = 0;

    CHECK(f != 0);
    h = codes_grib_handle_new_from_file(0, f, &err);
    fclose(f);
    CHECK(err == 0 && h != 0);

    CHECK(codes_get_string(h, "identifier", ident, &ilen) == 0);
    CHECK(strcmp(ident, "BUDG") == 0);
    /* the client only reads "edition" for identifier == "GRIB": for pseudo
       GRIB the key must not exist, otherwise it would be mistaken for GRIB */
    CHECK(codes_get_long(h, "edition", &edition) != 0);

    codes_handle_delete(h);
    return 0;
}

/* ---- src/tools.c mars_grib_api_init: gribex mode (grib.c and field.c run
   with it on) and src/mars.c grib_get_api_version ---- */

static int test_gribex_mode(void)
{
    /* main() already did mars_grib_api_init's grib_gribex_mode_on(): the mode
       is ON for every client operation and stays on (tools.c:1493) */
    CHECK(codes_get_gribex_mode(0) == 1);
    codes_gribex_mode_off(0);
    CHECK(codes_get_gribex_mode(0) == 0);
    codes_gribex_mode_on(0);
    CHECK(codes_get_gribex_mode(0) == 1);
    return 0;
}

static int test_api_version(void)
{
    long version = codes_get_api_version();
    long major = version / 10000;
    CHECK(version > 0);
    /* mars-client links against eccodes >= 2, and prints this number only */
    CHECK(major == 2);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        return 1;
    }
    g_data = argv[1];

    /* tools.c:1493 the client switches GRIBEX compatibility mode on once at
       startup; everything below runs the way the client runs it */
    codes_gribex_mode_on(0);

    /* the test_* functions return 0 on success (CHECK is for truthy conditions) */
    if (test_handle_to_request()) return 1;
    if (test_expver_case()) return 1;
    if (test_freeform()) return 1;
    if (test_values_roundtrip()) return 1;
    if (test_bitmap_missing()) return 1;
    if (test_wind_paramid()) return 1;
    if (test_pseudogrib()) return 1;
    if (test_api_version()) return 1;
    if (test_gribex_mode()) return 1;

    return 0;
}
