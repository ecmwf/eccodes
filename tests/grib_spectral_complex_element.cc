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
 * Spectral complex packing: codes_get_double_element and codes_get_double_elements must return the
 * values of codes_get_double_array. codes_get_double_element returned other numbers: it decoded
 * the data section as simple packing (the element functions of the base class).
 * An index beyond the values must be an error.
 *   usage: grib_spectral_complex_element file...
 */

#include "eccodes.h"

#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <vector>

int main(int argc, char** argv)
{
    int failures = 0;
    for (int a = 1; a < argc; a++) {
        FILE* in = fopen(argv[a], "rb");
        assert(in);
        int err = 0, msg = 0;
        codes_handle* h = NULL;
        while ((h = codes_handle_new_from_file(NULL, in, PRODUCT_GRIB, &err)) != NULL) {
            msg++;
            char packing[64] = { 0 };
            size_t len = sizeof(packing);
            CODES_CHECK(codes_get_string(h, "packingType", packing, &len), 0);
            if (strcmp(packing, "spectral_complex") != 0) {
                codes_handle_delete(h);
                continue;
            }
            size_t n = 0;
            CODES_CHECK(codes_get_size(h, "values", &n), 0);
            std::vector<double> values(n);
            CODES_CHECK(codes_get_double_array(h, "values", values.data(), &n), 0);

            /* Unpacked coefficients (the first ones) and packed ones */
            const int indexes[] = { 0, 1, 2, 5, (int)(n / 3), (int)(n / 2), (int)n - 2, (int)n - 1 };
            const long count = sizeof(indexes) / sizeof(indexes[0]);
            for (long i = 0; i < count; i++) {
                double v = -999;
                err = codes_get_double_element(h, "values", indexes[i], &v);
                if (err != CODES_SUCCESS || memcmp(&v, &values[indexes[i]], sizeof(double)) != 0) {
                    printf("FAIL %s message %d: element %d is %.17g (%s), the array has %.17g\n", argv[a], msg, indexes[i], v,
                           codes_get_error_message(err), values[indexes[i]]);
                    failures++;
                }
            }
            double several[sizeof(indexes) / sizeof(indexes[0])];
            err = codes_get_double_elements(h, "values", indexes, count, several);
            for (long i = 0; i < count; i++) {
                if (err != CODES_SUCCESS || memcmp(&several[i], &values[indexes[i]], sizeof(double)) != 0) {
                    printf("FAIL %s message %d: elements[%ld] (index %d) is %.17g (%s), the array has %.17g\n", argv[a], msg, i, indexes[i], several[i],
                           codes_get_error_message(err), values[indexes[i]]);
                    failures++;
                }
            }
            /* An index beyond the values */
            double v = -999;
            err = codes_get_double_element(h, "values", (int)n, &v);
            if (err == CODES_SUCCESS) {
                printf("FAIL %s message %d: element %zu of %zu values must be an error\n", argv[a], msg, n, n);
                failures++;
            }
            codes_handle_delete(h);
        }
        fclose(in);
        printf("%s: %d messages\n", argv[a], msg);
    }
    if (failures) {
        printf("%d failures\n", failures);
        return 1;
    }
    return 0;
}
