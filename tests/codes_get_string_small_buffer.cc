/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

// codes_get_string with a buffer which is too small for the value of the key:
// nothing is written beyond the given length, and the value is not truncated.
// Usage: codes_get_string_small_buffer file...

#include <stdio.h>
#include <string.h>

#include <set>
#include <string>
#include <vector>

#include "grib_api_internal.h"

static const size_t GUARD_SIZE = 2048;
static const unsigned char GUARD_BYTE = 0xAA;

static void no_logging(const grib_context*, int, const char*) {}

static int check_key(grib_handle* h, const char* key, const char* file)
{
    char full[8192] = { 0 };
    size_t full_len = sizeof(full);
    if (grib_get_string(h, key, full, &full_len) != GRIB_SUCCESS) return 0;
    const size_t L = strnlen(full, sizeof(full));
    if (L == 0 || L > 4000) return 0;

    int failures = 0;
    const std::set<size_t> sizes = { 1, L / 2, L - 1, L, L + 1 };
    for (const size_t n : sizes) {
        if (n == 0) continue;
        // A buffer of n bytes, followed by guard bytes
        std::vector<unsigned char> buf(n + GUARD_SIZE, GUARD_BYTE);
        size_t len = n;
        const int err = grib_get_string(h, key, (char*)buf.data(), &len);

        size_t beyond = 0;
        for (size_t i = n + GUARD_SIZE; i > n; --i) {
            if (buf[i - 1] != GUARD_BYTE) {
                beyond = i - n;
                break;
            }
        }
        if (beyond > 0) {
            printf("ERROR: %s: key=%s: %zu bytes written beyond the buffer of %zu bytes (value of %zu characters, err=%d)\n",
                   file, key, beyond, n, L, err);
            failures++;
        }
        else if (err == GRIB_SUCCESS) {
            if (memchr(buf.data(), 0, n) == NULL) {
                printf("ERROR: %s: key=%s: no terminating NUL in the buffer of %zu bytes\n", file, key, n);
                failures++;
            }
            else if (n <= L) {
                printf("ERROR: %s: key=%s: success with a buffer of %zu bytes for a value of %zu characters ('%s')\n",
                       file, key, n, L, (const char*)buf.data());
                failures++;
            }
        }
    }
    return failures;
}

int main(int argc, char** argv)
{
    ECCODES_ASSERT(argc > 1);
    // The errors of the too small buffers are expected
    grib_context_set_logging_proc(grib_context_get_default(), no_logging);

    int failures = 0;
    size_t num_keys = 0;
    for (int f = 1; f < argc; f++) {
        FILE* in = fopen(argv[f], "rb");
        ECCODES_ASSERT(in);
        int err = 0;
        grib_handle* h = NULL;
        while ((h = codes_handle_new_from_file(NULL, in, PRODUCT_ANY, &err)) != NULL) {
            std::vector<std::string> keys;
            grib_keys_iterator* kiter = grib_keys_iterator_new(h, /*flags=*/0, /*namespace=*/NULL);
            ECCODES_ASSERT(kiter);
            while (grib_keys_iterator_next(kiter))
                keys.push_back(grib_keys_iterator_get_name(kiter));
            grib_keys_iterator_delete(kiter);

            if (h->product_kind == PRODUCT_BUFR && grib_set_long(h, "unpack", 1) == GRIB_SUCCESS) {
                bufr_keys_iterator* biter = codes_bufr_keys_iterator_new(h, 0);
                ECCODES_ASSERT(biter);
                while (codes_bufr_keys_iterator_next(biter))
                    keys.push_back(codes_bufr_keys_iterator_get_name(biter));
                codes_bufr_keys_iterator_delete(biter);
            }

            for (const auto& key : keys)
                failures += check_key(h, key.c_str(), argv[f]);
            num_keys += keys.size();
            grib_handle_delete(h);
        }
        fclose(in);
    }

    printf("%zu keys, %d failures\n", num_keys, failures);
    ECCODES_ASSERT(num_keys > 0);
    return failures == 0 ? 0 : 1;
}
