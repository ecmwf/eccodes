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
 * Checks shared by the C/C++ tests of tests/apps. Each check prints its location and returns 1
 * from the enclosing function, which returns int (0: success). main() returns the result of the
 * test functions, so a failed check fails the test.
 */

#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>  // CHECK_STR
#include <vector>

#include "eccodes.h"

// The condition holds
#define CHECK(cond)                                                                  \
    do {                                                                             \
        if (!(cond)) {                                                               \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            return 1;                                                                \
        }                                                                            \
    } while (0)

// The condition holds, in a function that returns a pointer (NULL on failure)
#define CHECK_OR_NULL(cond)                                                          \
    do {                                                                             \
        if (!(cond)) {                                                               \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            return NULL;                                                             \
        }                                                                            \
    } while (0)

// The ecCodes call (or error code) is CODES_SUCCESS
#define CHECK_ERR(call)                                                   \
    do {                                                                  \
        const int check_err_ = (call);                                    \
        if (check_err_ != CODES_SUCCESS) {                                \
            fprintf(stderr, "%s:%d: %s: %s\n", __FILE__, __LINE__, #call, \
                    codes_get_error_message(check_err_));                 \
            return 1;                                                     \
        }                                                                 \
    } while (0)

// The ecCodes call (or error code) returns the given error code
#define CHECK_ERR_IS(call, expected)                                                            \
    do {                                                                                        \
        const int check_err_ = (call);                                                          \
        if (check_err_ != (expected)) {                                                         \
            fprintf(stderr, "%s:%d: %s: got %d (%s), expected %s\n", __FILE__, __LINE__, #call, \
                    check_err_, codes_get_error_message(check_err_), #expected);                \
            return 1;                                                                           \
        }                                                                                       \
    } while (0)

// Two integers are equal
#define CHECK_EQ(a, b)                                                                              \
    do {                                                                                            \
        const long check_a_ = (long)(a), check_b_ = (long)(b);                                      \
        if (check_a_ != check_b_) {                                                                 \
            fprintf(stderr, "%s:%d: CHECK_EQ failed: %s = %ld, expected %ld\n", __FILE__, __LINE__, \
                    #a, check_a_, check_b_);                                                        \
            return 1;                                                                               \
        }                                                                                           \
    } while (0)

// Two numbers agree within an absolute tolerance
#define CHECK_CLOSE(a, b, tol)                                                                   \
    do {                                                                                         \
        const double check_a_ = (a), check_b_ = (b);                                             \
        if (!(fabs(check_a_ - check_b_) <= (tol))) {                                             \
            fprintf(stderr, "%s:%d: CHECK_CLOSE failed: %s = %.17g, %s = %.17g, tolerance %s\n", \
                    __FILE__, __LINE__, #a, check_a_, #b, check_b_, #tol);                       \
            return 1;                                                                            \
        }                                                                                        \
    } while (0)

// Two strings (C strings or std::string) are equal
#define CHECK_STR(a, b)                                                                          \
    do {                                                                                         \
        const std::string check_a_(a), check_b_(b);                                              \
        if (check_a_ != check_b_) {                                                              \
            fprintf(stderr, "%s:%d: CHECK_STR failed: %s = \"%s\", expected \"%s\"\n", __FILE__, \
                    __LINE__, #a, check_a_.c_str(), check_b_.c_str());                           \
            return 1;                                                                            \
        }                                                                                        \
    } while (0)

// A test function (returning 0 on success) succeeds
#define RUN(test)                                                             \
    do {                                                                      \
        if ((test) != 0) {                                                    \
            fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #test); \
            return 1;                                                         \
        }                                                                     \
    } while (0)

// Helpers for the messages of a file

// Append the message of a handle to a file (codes_write of the Python bindings)
static inline int apps_write_message(codes_handle* h, FILE* out)
{
    const void* msg = NULL;
    size_t len = 0;
    CHECK_ERR(codes_get_message(h, &msg, &len));
    CHECK(fwrite(msg, 1, len, out) == len);
    return 0;
}

// The handles of all messages of a file (codes_new_from_file until None)
static inline int apps_read_all(const char* path, ProductKind product, std::vector<codes_handle*>& handles)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int err = 0;
    while (codes_handle* h = codes_handle_new_from_file(NULL, f, product, &err))
        handles.push_back(h);
    fclose(f);
    CHECK_ERR(err);  // the end of the file is a NULL handle without an error
    return 0;
}

// Delete the handles of apps_read_all
static inline void apps_delete_all(std::vector<codes_handle*>& handles)
{
    for (codes_handle* h : handles)
        codes_handle_delete(h);
    handles.clear();
}

// codes_set_string with the length of the string (codes_set of a str in the Python bindings)
static inline int apps_set_string(codes_handle* h, const char* key, const char* value)
{
    size_t len = strlen(value);
    return codes_set_string(h, key, value, &len);
}

// FNV-1a hash (64 bits) of bytes, to compare data bit by bit; h continues a hash
static const uint64_t APPS_HASH_START = 1469598103934665603ULL;
static inline uint64_t apps_hash(const void* data, size_t n, uint64_t h = APPS_HASH_START)
{
    const unsigned char* p = (const unsigned char*)data;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}
