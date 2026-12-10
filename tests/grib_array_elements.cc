/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

// The float array and the elements of an array key must be the same as its double array

#include <cstdio>
#include <cstdlib>
#include <vector>
#include "eccodes.h"

int main(int argc, char** argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s file key\n", argv[0]);
        return 1;
    }
    const char* key = argv[2];
    FILE* f = fopen(argv[1], "rb");
    if (!f) {
        perror(argv[1]);
        return 1;
    }
    int err = 0;
    codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    fclose(f);
    if (!h) {
        fprintf(stderr, "Error: cannot read %s\n", argv[1]);
        return 1;
    }

    size_t n = 0;
    CODES_CHECK(codes_get_size(h, key, &n), 0);
    if (n == 0) {
        fprintf(stderr, "Error: %s is empty\n", key);
        return 1;
    }
    std::vector<double> dvals(n);
    std::vector<float> fvals(n);
    size_t len = n;
    CODES_CHECK(codes_get_double_array(h, key, dvals.data(), &len), 0);
    len = n;
    err = codes_get_float_array(h, key, fvals.data(), &len);
    if (err == CODES_NOT_IMPLEMENTED) {
        for (size_t i = 0; i < n; i++)
            fvals[i] = (float)dvals[i];
    }
    else {
        CODES_CHECK(err, 0);
    }
    for (size_t i = 0; i < n; i++) {
        if (fvals[i] != (float)dvals[i]) {
            fprintf(stderr, "Error: %s float[%zu]=%g but double[%zu]=%g\n", key, i, fvals[i], i, dvals[i]);
            return 1;
        }
    }

    const int indexes[3] = { 0, (int)(n / 2), (int)(n - 1) };
    double elements[3] = {
        0,
    };
    CODES_CHECK(codes_get_double_elements(h, key, indexes, 3, elements), 0);
    for (int i = 0; i < 3; i++) {
        double v = 0;
        CODES_CHECK(codes_get_double_element(h, key, indexes[i], &v), 0);
        if (v != dvals[indexes[i]] || elements[i] != dvals[indexes[i]]) {
            fprintf(stderr, "Error: %s element %d=%g/%g but double[%d]=%g\n",
                    key, indexes[i], v, elements[i], indexes[i], dvals[indexes[i]]);
            return 1;
        }
    }
    // Out of range
    double v = 0;
    if (codes_get_double_element(h, key, (int)n, &v) == CODES_SUCCESS) {
        fprintf(stderr, "Error: %s element %zu should not exist\n", key, n);
        return 1;
    }

    printf("%s: %zu values OK\n", key, n);
    codes_handle_delete(h);
    return 0;
}
