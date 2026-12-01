#include <stdio.h>
#include <assert.h>
#include "eccodes.h"

/* ECC-1314: GRIB1: Memory leak if conversion to GRIB2 fails */

int main(int argc, char* argv[])
{
    FILE* in = NULL;
    codes_handle* handle = NULL;
    int err = 0;
    int status = 0;
    const char* infile = NULL;

    assert(argc == 2);

    infile = argv[1];
    in = fopen(infile, "r");
    assert(in);

    while ((handle = codes_handle_new_from_file(0, in, PRODUCT_GRIB, &err)) != NULL) {
        if ((status = codes_set_long(handle, "edition", 2)) == GRIB_SUCCESS) {
            printf("PASS: Set edition=2\n");
        }
        else {
            printf("FAIL: Set edition=2 (%s)\n", codes_get_error_message(status));
        }
        codes_handle_delete(handle);
    }

    fclose(in);
    return 0;
}
