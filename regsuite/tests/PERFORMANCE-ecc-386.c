/*
 * Description: Reads a GRIB message from file, measures read time.
 *
 */
#include <stdio.h>
#include "grib_api.h"

#define NREPEAT 1000

void usage(char* prog)
{
    printf("usage: %s filename\n", prog);
    exit(1);
}

int main(int argc, char** argv)
{
    if (argc < 2) usage(argv[0]);

    FILE* in = fopen(argv[1], "r");
    if (!in) {
        printf("ERROR: unable to open file %s\n", argv[1]);
        return 1;
    }

    /* create new handle from a message in a file*/
    int err = 0;
    grib_handle* h = grib_handle_new_from_file(0, in, &err);
    if (h == NULL) {
        printf("Error: unable to create handle from file.\n");
    }

    /* get the size of the values array*/
    size_t values_len = 0;
    GRIB_CHECK(grib_get_size(h, "values", &values_len), 0);

    double* values = malloc(values_len * sizeof(double));

    /* get data values*/
    int i = 0;
    for (i = 0; i < NREPEAT; i++)
        GRIB_CHECK(grib_get_double_array(h, "values", values, &values_len), 0);

    free(values);
    grib_handle_delete(h);
    fclose(in);
    return 0;
}
