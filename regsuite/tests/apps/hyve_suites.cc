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
 * Test for app "hyve_suites" -- repository: hyve-suites.
 *
 * Replicates the GRIB fixtures its pytest suite builds with the eccodes
 * Python bindings:
 *   tests/test_normalise_reanalysis.py (water-balance accumulation fields):
 *     eccodes.codes_grib_new_from_samples("regular_ll_sfc_grib2")
 *     eccodes.codes_set(handle, "productDefinitionTemplateNumber", 8)
 *     eccodes.codes_set(handle, "dataDate", date)
 *     eccodes.codes_set(handle, "dataTime", time)
 *     eccodes.codes_set(handle, "lengthOfTimeRange", window_hours)
 *     eccodes.codes_set(handle, "endStep", window_hours)
 *     eccodes.codes_write(handle, out); eccodes.codes_release(handle)
 *   tests/test_medium_range_points.py (and test_crps_pipeline_medium_range.py,
 *     which build GRIB from the same sample): eccodes.codes_set(h, key, value)
 *     on identification keys, then eccodes.codes_set(h, "bitmapPresent", 1),
 *     eccodes.codes_set(h, "missingValue", 9999),
 *     eccodes.codes_set_values(h, values.ravel()), eccodes.codes_write(h, f)
 * ecCodes aspects protected: sample creation, PDT 0 -> 8 (statistics),
 * dataDate/dataTime/lengthOfTimeRange/endStep round-trip, bitmap +
 * missingValue round-trip through packing, message write out.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

/* test_normalise_reanalysis.py fixture: a PDT 8 (statistical) field on the
 * regular_ll sample with an averaging window */
static int make_pdt8(const char* path)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(h != NULL);
    CHECK(codes_set_long(h, "productDefinitionTemplateNumber", 8) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "dataDate", 20250102) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "dataTime", 1200) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "lengthOfTimeRange", 24) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "endStep", 24) == GRIB_SUCCESS);
    FILE* f = fopen(path, "wb");
    CHECK(f != NULL);
    const void* msg = NULL;
    size_t msgLen = 0;
    CHECK(codes_get_message(h, &msg, &msgLen) == GRIB_SUCCESS); /* python codes_write */
    fwrite(msg, 1, msgLen, f);
    fclose(f);
    codes_handle_delete(h); /* python codes_release */
    return 0;
}

/* verification read of the fixture */
static int check_pdt8(const char* path)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int err = 0;
    codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL);
    long pdt = 0, dataDate = 0, dataTime = 0, lotr = 0, endStep = 0, startStep = 0;
    CHECK(codes_get_long(h, "productDefinitionTemplateNumber", &pdt) == GRIB_SUCCESS);
    CHECK(codes_get_long(h, "dataDate", &dataDate) == GRIB_SUCCESS);
    CHECK(codes_get_long(h, "dataTime", &dataTime) == GRIB_SUCCESS);
    CHECK(codes_get_long(h, "lengthOfTimeRange", &lotr) == GRIB_SUCCESS);
    CHECK(codes_get_long(h, "endStep", &endStep) == GRIB_SUCCESS);
    CHECK(codes_get_long(h, "startStep", &startStep) == GRIB_SUCCESS);
    CHECK(pdt == 8); /* statistics (averaging) template kept */
    CHECK(dataDate == 20250102);
    CHECK(dataTime == 1200);
    CHECK(lotr == 24 && endStep == 24); /* the 24 h water-balance window */
    CHECK(startStep == 0);
    codes_handle_delete(h);
    fclose(f);
    return 0;
}

/* test_medium_range_points.py: bitmap + missingValue round-trip */
static int roundtrip_bitmap(const char* path)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(h != NULL);
    CHECK(codes_set_long(h, "bitmapPresent", 1) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "missingValue", 9999) == GRIB_SUCCESS);
    size_t nv = 0;
    CHECK(codes_get_size(h, "values", &nv) == GRIB_SUCCESS);
    double* vals = (double*)malloc(nv * sizeof(double));
    CHECK(vals != NULL);
    for (size_t i = 0; i < nv; ++i)
        vals[i] = (double)i * 0.25;
    vals[3] = 9999.0; /* masked points, as in the app's masked arrays */
    vals[10] = 9999.0;
    CHECK(codes_set_double_array(h, "values", vals, nv) == GRIB_SUCCESS); /* codes_set_values */
    free(vals);
    FILE* f = fopen(path, "wb");
    CHECK(f != NULL);
    const void* msg = NULL;
    size_t msgLen = 0;
    CHECK(codes_get_message(h, &msg, &msgLen) == GRIB_SUCCESS);
    fwrite(msg, 1, msgLen, f);
    fclose(f);
    codes_handle_delete(h);

    f = fopen(path, "rb");
    CHECK(f != NULL);
    int err = 0;
    h = codes_grib_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL);
    long bitmap = 0, missingValue = 0;
    CHECK(codes_get_long(h, "bitmapPresent", &bitmap) == GRIB_SUCCESS);
    CHECK(codes_get_long(h, "missingValue", &missingValue) == GRIB_SUCCESS);
    CHECK(bitmap == 1 && missingValue == 9999);
    size_t got = nv;
    double* back = (double*)malloc(nv * sizeof(double));
    CHECK(back != NULL);
    CHECK(codes_get_double_array(h, "values", back, &got) == GRIB_SUCCESS);
    CHECK(got == nv);
    CHECK(back[3] == 9999.0 && back[10] == 9999.0); /* missing points survive */
    CHECK(fabs(back[0]) < 0.01 && fabs(back[nv - 1] - (double)(nv - 1) * 0.25) < 0.01);
    free(back);
    codes_handle_delete(h);
    fclose(f);
    return 0;
}

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    CHECK(make_pdt8("hyve_pdt8.grib") == 0);
    CHECK(check_pdt8("hyve_pdt8.grib") == 0);
    CHECK(remove("hyve_pdt8.grib") == 0);
    CHECK(roundtrip_bitmap("hyve_bitmap.grib") == 0);
    CHECK(remove("hyve_bitmap.grib") == 0);
    return 0;
}
