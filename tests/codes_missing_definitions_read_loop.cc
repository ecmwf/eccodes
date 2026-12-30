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
 * A loop over the messages of a file which only ends at the end of the file, as many programs have.
 * With a missing definition file every read gives an error, but the file advances and the loop ends.
 * Prints "handle" or "error CODE" for each message, then "end".
 * Usage: prog FILE
 */
#include <stdio.h>

#include "eccodes.h"

int main(int argc, char** argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s FILE\n", argv[0]);
        return 1;
    }
    FILE* in = fopen(argv[1], "rb");
    if (!in) {
        perror(argv[1]);
        return 1;
    }
    /* Many more attempts than the file has messages */
    for (int i = 0; i < 1000; i++) {
        int err = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, in, PRODUCT_GRIB, &err);
        if (h) {
            printf("handle\n");
            codes_handle_delete(h);
        }
        else if (err == CODES_SUCCESS || err == CODES_END_OF_FILE) {
            printf("end\n");
            fclose(in);
            return 0;
        }
        else {
            printf("error %d\n", err);
        }
    }
    printf("no end\n");
    fclose(in);
    return 0;
}
