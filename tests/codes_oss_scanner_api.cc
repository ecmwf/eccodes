/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

// API calls used by codes_oss_scanner.sh for crafted messages reported by the Anthropic OSS Scanner.
// The buffers are allocated with their exact size so that the address sanitizer catches any overflow.
//
// Usage:
//   codes_oss_scanner_api string   FILE PRODUCT KEY BUFLEN   codes_get_string with a buffer of BUFLEN bytes
//   codes_oss_scanner_api all_keys FILE                      codes_get_string of every key (keys iterator)
//   codes_oss_scanner_api floats   FILE KEY                  codes_get_float_array
//   codes_oss_scanner_api message  FILE                      values of a handle created from a message in memory
//   codes_oss_scanner_api set_spec FILE                      codes_grib_util_set_spec to the same regular_ll grid
//   codes_oss_scanner_api dump_threads FILE MODE             codes_dump_content of BUFR FILE in 4 threads at once
//   codes_oss_scanner_api threads_enabled                    exit 0 if ecCodes is built with thread support
//
// PRODUCT is grib, bufr, metar or gts. Errors are printed, the exit status is 0 unless the call fails to run.

#include "eccodes.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

static ProductKind product_kind(const char* name)
{
    if (strcmp(name, "bufr") == 0) return PRODUCT_BUFR;
    if (strcmp(name, "metar") == 0) return PRODUCT_METAR;
    if (strcmp(name, "gts") == 0) return PRODUCT_GTS;
    return PRODUCT_GRIB;
}

static int get_string(const char* path, ProductKind kind, const char* key, size_t buflen)
{
    FILE* in = fopen(path, "rb");
    if (!in) return 2;
    int err = 0;
    codes_handle* h = NULL;
    while ((h = codes_handle_new_from_file(NULL, in, kind, &err)) != NULL) {
        char* buf = (char*)malloc(buflen);
        size_t len = buflen;
        err = codes_get_string(h, key, buf, &len);
        if (err)
            printf("%s: %s\n", key, codes_get_error_message(err));
        else
            printf("%s=%s length=%zu\n", key, buf, len);
        free(buf);
        codes_handle_delete(h);
    }
    fclose(in);
    return 0;
}

static int all_keys(const char* path)
{
    FILE* in = fopen(path, "rb");
    if (!in) return 2;
    int err = 0;
    codes_handle* h = NULL;
    while ((h = codes_handle_new_from_file(NULL, in, PRODUCT_GRIB, &err)) != NULL) {
        codes_keys_iterator* kiter = codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS, NULL);
        while (codes_keys_iterator_next(kiter)) {
            const char* name = codes_keys_iterator_get_name(kiter);
            char* value = (char*)malloc(1024);
            size_t vlen = 1024;
            err = codes_get_string(h, name, value, &vlen);
            if (err)
                printf("%s: %s\n", name, codes_get_error_message(err));
            else
                printf("%s = %s\n", name, value);
            free(value);
        }
        codes_keys_iterator_delete(kiter);
        codes_handle_delete(h);
    }
    fclose(in);
    return 0;
}

static int floats(const char* path, const char* key)
{
    FILE* in = fopen(path, "rb");
    if (!in) return 2;
    int err = 0;
    codes_handle* h = codes_handle_new_from_file(NULL, in, PRODUCT_GRIB, &err);
    fclose(in);
    if (!h) return 1;
    size_t n = 0;
    err = codes_get_size(h, key, &n);
    if (!err) {
        std::vector<float> values(n);
        err = codes_get_float_array(h, key, values.data(), &n);
        if (!err) printf("%s: %zu values\n", key, n);
    }
    if (err) printf("%s: %s\n", key, codes_get_error_message(err));
    codes_handle_delete(h);
    return 0;
}

static int message(const char* path)
{
    FILE* in = fopen(path, "rb");
    if (!in) return 2;
    if (fseek(in, 0, SEEK_END) != 0) {
        fclose(in);
        return 2;
    }
    const long size = ftell(in);
    rewind(in);
    if (size <= 0) {
        fclose(in);
        return 2;
    }
    std::vector<unsigned char> data(size);
    if (fread(data.data(), 1, size, in) != (size_t)size) return 2;
    fclose(in);
    codes_handle* h = codes_handle_new_from_message(NULL, data.data(), size);
    if (!h) {
        printf("not a valid message\n");
        return 0;
    }
    size_t n = 0;
    int err = codes_get_size(h, "values", &n);
    if (!err) {
        std::vector<double> values(n);
        err = codes_get_double_array(h, "values", values.data(), &n);
        if (!err) printf("values: %zu values\n", n);
    }
    if (err) printf("values: %s\n", codes_get_error_message(err));
    codes_handle_delete(h);
    return 0;
}

static int set_spec(const char* path)
{
    FILE* in = fopen(path, "rb");
    if (!in) return 2;
    int err = 0;
    codes_handle* h = codes_handle_new_from_file(NULL, in, PRODUCT_GRIB, &err);
    fclose(in);
    if (!h) return 1;
    size_t n = 0;
    if ((err = codes_get_size(h, "values", &n)) != 0) return 1;
    std::vector<double> values(n);
    if ((err = codes_get_double_array(h, "values", values.data(), &n)) != 0) return 1;

    codes_util_grid_spec spec = {};
    spec.grid_type = CODES_UTIL_GRID_SPEC_REGULAR_LL;
    codes_get_long(h, "bitmapPresent", &spec.bitmapPresent);
    codes_get_double(h, "missingValue", &spec.missingValue);
    codes_get_long(h, "Ni", &spec.Ni);
    codes_get_long(h, "Nj", &spec.Nj);
    codes_get_double(h, "iDirectionIncrementInDegrees", &spec.iDirectionIncrementInDegrees);
    codes_get_double(h, "jDirectionIncrementInDegrees", &spec.jDirectionIncrementInDegrees);
    codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &spec.latitudeOfFirstGridPointInDegrees);
    codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &spec.longitudeOfFirstGridPointInDegrees);
    codes_get_double(h, "latitudeOfLastGridPointInDegrees", &spec.latitudeOfLastGridPointInDegrees);
    codes_get_double(h, "longitudeOfLastGridPointInDegrees", &spec.longitudeOfLastGridPointInDegrees);
    codes_util_packing_spec packing = {};
    packing.packing = CODES_UTIL_PACKING_SAME_AS_INPUT;
    packing.accuracy = CODES_UTIL_ACCURACY_SAME_BITS_PER_VALUES_AS_INPUT;
    codes_handle* out = codes_grib_util_set_spec(h, &spec, &packing, 0, values.data(), n, &err);
    if (out) {
        printf("re-encoded\n");
        codes_handle_delete(out);
    }
    else {
        printf("not re-encoded: %s\n", codes_get_error_message(err));
    }
    codes_handle_delete(h);
    return 0;
}

static void dump_file(const char* path, const char* mode)
{
    for (int pass = 0; pass < 5; ++pass) {
        FILE* in = fopen(path, "rb");
        FILE* out = fopen("/dev/null", "w");
        if (!in || !out) return;
        int err = 0;
        codes_handle* h = NULL;
        while ((h = codes_handle_new_from_file(NULL, in, PRODUCT_BUFR, &err)) != NULL) {
            codes_set_long(h, "unpack", 1);
            codes_dump_content(h, out, mode, 0, NULL);
            codes_handle_delete(h);
        }
        fclose(out);
        fclose(in);
    }
}

static int dump_threads(const char* path, const char* mode)
{
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back(dump_file, path, mode);
    for (auto& t : threads)
        t.join();
    printf("dumped in 4 threads\n");
    return 0;
}

int main(int argc, char** argv)
{
    if (argc >= 6 && strcmp(argv[1], "string") == 0)
        return get_string(argv[2], product_kind(argv[3]), argv[4], (size_t)strtoul(argv[5], NULL, 10));
    if (argc >= 3 && strcmp(argv[1], "all_keys") == 0)
        return all_keys(argv[2]);
    if (argc >= 4 && strcmp(argv[1], "floats") == 0)
        return floats(argv[2], argv[3]);
    if (argc >= 3 && strcmp(argv[1], "message") == 0)
        return message(argv[2]);
    if (argc >= 3 && strcmp(argv[1], "set_spec") == 0)
        return set_spec(argv[2]);
    if (argc >= 4 && strcmp(argv[1], "dump_threads") == 0)
        return dump_threads(argv[2], argv[3]);
    if (argc >= 2 && strcmp(argv[1], "threads_enabled") == 0) {
#ifdef ECCODES_OSS_SCANNER_THREADS
        return 0;
#else
        return 1;  // ecCodes is not thread-safe: dump_threads would race
#endif
    }
    fprintf(stderr, "usage: %s string|all_keys|floats|message|set_spec|dump_threads|threads_enabled ...\n", argv[0]);
    return 2;
}
