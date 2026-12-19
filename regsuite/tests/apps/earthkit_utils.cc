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
 * Replicates the ecCodes usage of https://github.com/ecmwf/earthkit-utils
 *   tests/test_fieldlist_ufunc.py, _grib_message():
 *     - codes_grib_new_from_samples("regular_ll_sfc_grib2")
 *     - codes_set(handle, "Ni", 4), codes_set(handle, "Nj", 3)
 *     - codes_set(handle, "param", str(param_id))   (concept key, string form)
 *     - codes_set_array(handle, "values", float64 array)
 *     - codes_get_message(handle) -> in-memory GRIB consumed by earthkit-data,
 *       codes_release(handle)
 * Depends on: sample by name, resizing the grid via Ni/Nj before setting values,
 * the "param" concept accepting a string parameter number, message extraction.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

int main()
{
    /* test_fieldlist_ufunc.py: "167" is 2t, "168" is 2d */
    const long param_ids[] = { 167, 168 };

    for (size_t p = 0; p < sizeof(param_ids) / sizeof(param_ids[0]); ++p) {
        /* eccodes.codes_grib_new_from_samples("regular_ll_sfc_grib2") */
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
        CHECK(h);

        /* eccodes.codes_set(handle, "Ni", 4) / codes_set(handle, "Nj", 3):
         * shrink the 16x31 sample grid to 4x3 = 12 points */
        CHECK_ERR(codes_set_long(h, "Ni", 4));
        CHECK_ERR(codes_set_long(h, "Nj", 3));

        /* eccodes.codes_set(handle, "param", str(param_id)): string form of the concept.
         * codes_set_string takes the string length on input, like the Python binding. */
        char param_str[16];
        snprintf(param_str, sizeof(param_str), "%ld", param_ids[p]);
        size_t plen = strlen(param_str);
        CHECK_ERR(codes_set_string(h, "param", param_str, &plen));
        long paramId = 0;
        CHECK_ERR(codes_get_long(h, "paramId", &paramId));
        CHECK(paramId == param_ids[p]); /* earthkit reads metadata.paramId from it */

        /* eccodes.codes_set_array(handle, "values", np.asarray(values, dtype="float64")) */
        const long n = 12;
        double values[12];
        for (long i = 0; i < n; ++i)
            values[i] = (double)i;
        CHECK_ERR(codes_set_double_array(h, "values", values, (size_t)n));
        long nvalues = 0;
        CHECK_ERR(codes_get_long(h, "numberOfValues", &nvalues));
        CHECK(nvalues == n); /* Ni/Nj resize took effect */

        /* eccodes.codes_get_message(handle): the raw message is the test input.
         * The C API returns a pointer into the handle (the Python binding copies
         * it), so copy before releasing the handle. */
        const void* msg = NULL;
        size_t len = 0;
        CHECK_ERR(codes_get_message(h, &msg, &len));
        unsigned char* msgcopy = (unsigned char*)malloc(len);
        CHECK(msgcopy);
        memcpy(msgcopy, msg, len);
        codes_handle_delete(h);

        /* earthkit-data reads the message back: codes_new_from_message equivalent */
        codes_handle* m = codes_handle_new_from_message(NULL, msgcopy, len);
        CHECK(m);
        CHECK_ERR(codes_get_long(m, "paramId", &paramId));
        CHECK(paramId == param_ids[p]);
        char shortName[8];
        size_t slen = sizeof(shortName);
        CHECK_ERR(codes_get_string(m, "shortName", shortName, &slen));
        CHECK(strcmp(shortName, p == 0 ? "2t" : "2d") == 0);
        long Ni = 0, Nj = 0;
        CHECK_ERR(codes_get_long(m, "Ni", &Ni));
        CHECK_ERR(codes_get_long(m, "Nj", &Nj));
        CHECK(Ni == 4 && Nj == 3);
        size_t vsize = 0, lsize = 0, lasize = 0, losize = 0;
        double back[12];
        CHECK_ERR(codes_get_size(m, "values", &vsize));
        CHECK(vsize == (size_t)n);
        lsize = lasize = losize = vsize;
        CHECK_ERR(codes_get_double_array(m, "values", back, &lsize));
        CHECK(lsize == (size_t)n);
        for (long i = 0; i < n; ++i)
            CHECK(back[i] == values[i]); /* values survive the message round-trip */
        double lats[12], lons[12];
        CHECK_ERR(codes_get_double_array(m, "latitudes", lats, &lasize));
        CHECK_ERR(codes_get_double_array(m, "longitudes", lons, &losize));
        CHECK(lasize == (size_t)n && losize == (size_t)n); /* geography follows Ni/Nj */
        codes_handle_delete(m);
        free(msgcopy);
    }

    return 0;
}
