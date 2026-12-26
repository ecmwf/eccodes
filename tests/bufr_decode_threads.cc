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
 * Decode the BUFR messages of a file with OpenMP threads, then serially, and compare.
 *
 * This is also an example of how to decode many BUFR messages in parallel:
 *   1. find the offset and size of every message (codes_extract_offsets_sizes_malloc)
 *   2. read the whole file into memory
 *   3. decode each message in a loop parallelised with OpenMP: every iteration creates its own
 *      handle on the message in memory (no copy), unpacks it, reads the values and deletes the
 *      handle. Handles are never shared between threads.
 *
 * The parallel pass runs first, so that the definitions and BUFR tables are loaded concurrently
 * by the threads (cold start). The serial pass is the reference: for each message, the decoding
 * status, the number of values, a checksum of all numeric values and a checksum of all key names
 * must be identical.
 *
 * Usage: bufr_decode_threads file [num_threads]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef _OPENMP
#include <omp.h>
#endif

#include "eccodes.h"

typedef struct
{
    int err;           /* Decoding status */
    size_t num_values; /* Size of numericValues */
    uint64_t values;   /* Checksum of numericValues */
    uint64_t keys;     /* Checksum of the key names */
} result_t;

/* FNV-1a */
static uint64_t hash_bytes(uint64_t h, const void* data, size_t size)
{
    const unsigned char* p = (const unsigned char*)data;
    for (size_t i = 0; i < size; i++)
        h = (h ^ p[i]) * 1099511628211ULL;
    return h;
}

static void decode_message(const unsigned char* message, size_t size, result_t* r)
{
    r->err        = 0;
    r->num_values = 0;
    r->values     = 1469598103934665603ULL;
    r->keys       = 1469598103934665603ULL;

    /* The handle points to the message in memory, it is owned by this thread only */
    codes_handle* h = codes_handle_new_from_message(NULL, message, size);
    if (!h) {
        r->err = CODES_INVALID_MESSAGE;
        return;
    }

    r->err = codes_set_long(h, "unpack", 1);
    if (r->err == 0) {
        size_t n = 0;
        if (codes_get_size(h, "numericValues", &n) == 0 && n > 0) {
            double* values = (double*)malloc(n * sizeof(double));
            r->err         = codes_get_double_array(h, "numericValues", values, &n);
            r->num_values  = n;
            r->values      = hash_bytes(r->values, values, n * sizeof(double));
            free(values);
        }

        bufr_keys_iterator* kiter = codes_bufr_keys_iterator_new(h, 0);
        while (codes_bufr_keys_iterator_next(kiter)) {
            const char* name = codes_bufr_keys_iterator_get_name(kiter);
            r->keys          = hash_bytes(r->keys, name, strlen(name) + 1);
        }
        codes_bufr_keys_iterator_delete(kiter);
    }

    codes_handle_delete(h);
}

int main(int argc, char** argv)
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s file [num_threads]\n", argv[0]);
        return 1;
    }
    const char* filename = argv[1];
#ifdef _OPENMP
    if (argc == 3) omp_set_num_threads(atoi(argv[2]));
    int num_threads = omp_get_max_threads();
#else
    int num_threads = 1;
#endif

    /* Offsets and sizes of all the messages */
    off_t* offsets   = NULL;
    size_t* sizes    = NULL;
    int num_messages = 0;
    int err          = codes_extract_offsets_sizes_malloc(NULL, filename, PRODUCT_BUFR, &offsets, &sizes, &num_messages, 1);
    if (err) {
        fprintf(stderr, "%s: cannot extract offsets: %s\n", filename, codes_get_error_message(err));
        return 1;
    }

    /* The whole file in memory */
    FILE* in = fopen(filename, "rb");
    if (!in) {
        perror(filename);
        return 1;
    }
    fseek(in, 0, SEEK_END);
    long file_size = ftell(in);
    fseek(in, 0, SEEK_SET);
    unsigned char* buffer = (unsigned char*)malloc(file_size);
    if (fread(buffer, 1, file_size, in) != (size_t)file_size) {
        perror(filename);
        return 1;
    }
    fclose(in);

    result_t* par = (result_t*)calloc(num_messages, sizeof(result_t));
    result_t* seq = (result_t*)calloc(num_messages, sizeof(result_t));

    /* Parallel pass first: definitions and tables are loaded by the threads */
#pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < num_messages; i++)
        decode_message(buffer + offsets[i], sizes[i], &par[i]);

    /* Serial reference */
    for (int i = 0; i < num_messages; i++)
        decode_message(buffer + offsets[i], sizes[i], &seq[i]);

    int num_errors = 0, num_different = 0;
    size_t num_values = 0;
    for (int i = 0; i < num_messages; i++) {
        if (seq[i].err) num_errors++;
        if (par[i].err != seq[i].err || par[i].num_values != seq[i].num_values ||
            par[i].values != seq[i].values || par[i].keys != seq[i].keys) {
            fprintf(stderr, "Message %d (offset %ld) differs: err %d/%d, values %zu/%zu\n", i + 1,
                    (long)offsets[i], par[i].err, seq[i].err, par[i].num_values, seq[i].num_values);
            num_different++;
        }
        num_values += seq[i].num_values;
    }

    printf("%s: %d messages, %zu values, %d threads, %d not decoded, %d different\n",
           filename, num_messages, num_values, num_threads, num_errors, num_different);

    free(par);
    free(seq);
    free(buffer);
    free(offsets);
    free(sizes);

    return num_different ? 1 : 0;
}
