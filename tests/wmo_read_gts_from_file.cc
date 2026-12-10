/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include <stdio.h>

#include "grib_api_internal.h"

#define SIZE 5 * 1024 * 1024
char buffer[SIZE];

int main(int argc, char** argv)
{
    int err = 0;
    FILE* in = NULL;
    size_t len = SIZE;

    if (argc != 2) return 1;

    in = fopen(argv[1], "rb");
    if (!in) return 1;

    err = wmo_read_gts_from_file(in, buffer, &len);
    printf("err=%d\n", err);
    if (err == GRIB_END_OF_FILE && len == 0)
        printf("end of file\n");

    printf("GTS: size: %zu err: %d (%s)\n", len, err, grib_get_error_message(err));
    ECCODES_ASSERT(err == GRIB_SUCCESS);
    ECCODES_ASSERT(len > 0 && len < SIZE);

    // A buffer which is too small must not be written to: we get an error and the required length
    char small_buffer[8];
    size_t small_len = sizeof(small_buffer);
    rewind(in);
    err = wmo_read_gts_from_file(in, small_buffer, &small_len);
    printf("GTS: size: %zu err: %d (%s)\n", small_len, err, grib_get_error_message(err));
    ECCODES_ASSERT(err == GRIB_BUFFER_TOO_SMALL);
    ECCODES_ASSERT(small_len == len);

    fclose(in);
    return 0;
}
