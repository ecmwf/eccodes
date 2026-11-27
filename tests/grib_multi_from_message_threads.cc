/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

// Multi-field messages decoded from memory: each thread reads its own copy of the input,
// and one thread reads two buffers alternately. Every reader must get all the fields

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
#include "eccodes.h"

static std::vector<unsigned char> input;

struct Reader
{
    std::vector<unsigned char> buffer;
    void* next;
    size_t left;
    long count;

    Reader() :
        buffer(input), next(buffer.data()), left(buffer.size()), count(0) {}

    // Returns false at the end of the buffer
    bool read_one()
    {
        int err = 0;
        codes_handle* h = codes_grib_handle_new_from_multi_message(NULL, &next, &left, &err);
        if (err) {
            fprintf(stderr, "Error: %s\n", codes_get_error_message(err));
            exit(1);
        }
        if (!h) return false;
        long n = 0;
        CODES_CHECK(codes_get_long(h, "numberOfDataPoints", &n), 0);
        codes_handle_delete(h);
        ++count;
        return true;
    }
};

static long expected = 0;

static void decode_buffers(int n)
{
    for (int i = 0; i < n; i++) {
        Reader r;
        while (r.read_one()) {}
        if (r.count != expected) {
            fprintf(stderr, "Error: %ld fields decoded instead of %ld\n", r.count, expected);
            exit(1);
        }
    }
}

int main(int argc, char** argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s file number_of_threads\n", argv[0]);
        return 1;
    }
    FILE* f = fopen(argv[1], "rb");
    if (!f) {
        perror(argv[1]);
        return 1;
    }
    long size = -1;
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
        perror(argv[1]);
        return 1;
    }
    input.resize(size);
    if (fread(input.data(), 1, input.size(), f) != input.size()) {
        perror(argv[1]);
        return 1;
    }
    fclose(f);
    const int num_threads = (int)strtol(argv[2], NULL, 10);

    codes_grib_multi_support_on(NULL);

    // Reference: one buffer
    Reader ref;
    while (ref.read_one()) {}
    expected = ref.count;
    printf("Fields in %s: %ld\n", argv[1], expected);

    // Two buffers read alternately by one thread
    Reader a, b;
    bool more_a = true, more_b = true;
    while (more_a || more_b) {
        if (more_a) more_a = a.read_one();
        if (more_b) more_b = b.read_one();
    }
    if (a.count != expected || b.count != expected) {
        fprintf(stderr, "Error: alternate buffers: %ld and %ld fields instead of %ld\n", a.count, b.count, expected);
        return 1;
    }

    // One buffer per thread
    std::vector<std::thread> threads;
    for (int i = 0; i < num_threads; i++)
        threads.emplace_back(decode_buffers, 10);
    for (auto& t : threads)
        t.join();

    printf("OK\n");
    return 0;
}
