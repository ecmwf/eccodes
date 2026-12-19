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
 * Repository: cads-adaptors (https://github.com/ecmwf/cads-adaptors)
 *
 * Replicates the Python ecCodes usage of the CAMS regional (CAMS Europe)
 * adaptor, which processes Meteo-France GRIB2 fields:
 *
 * - cads_adaptors/adaptors/cams_regional_fc/area_subset.py
 *     area_subset_fileobj()/area_subset_handle(): codes_grib_new_from_file loop,
 *     codes_get_long on the microdegree grid keys (latitudeOfFirstGridPoint,
 *     longitudeOfFirstGridPoint, latitudeOfLastGridPoint, longitudeOfLastGridPoint,
 *     jDirectionIncrement, iDirectionIncrement, Nj, Ni, scanningMode),
 *     codes_get_array("values"), codes_clone, codes_set of the grid keys plus
 *     numberOfValues, codes_set_array("values"), codes_write.
 * - cads_adaptors/adaptors/cams_regional_fc/grib2request.py
 *     grib2request(): codes_get(msg,"level",ktype=str) and codes_get with
 *     ktype=int for dataDate/dataTime/endStep plus the representation keys
 *     typeOfProcessedData, parameterNumber, productDefinitionTemplateNumber;
 *     failure to read a required key raises (KeyValueNotFoundError).
 * - cads_adaptors/adaptors/cams_regional_fc/convert_grib_to_netcdf.py
 *     _convert_grib_to_netcdf()/write_msg(): codes_get of the same keys plus
 *     the *InDegrees doubles, codes_get_values, codes_set(msg,"missingValue",...)
 *     before reading the values back.
 * - cads_adaptors/adaptors/cams_regional_fc/assert_valid_grib.py
 *     assert_valid_grib(): codes_is_defined() over the grid keys and "values".
 * - cads_adaptors/adaptors/cams_regional_fc/process_grib_files.py
 *     data_processor(): codes_get(msg,"typeOfLevel") == "surface" then
 *     codes_set(msg,"typeOfLevel","heightAboveGround") + codes_set(msg,"level",0)
 *     and codes_get_message of the altered field.
 * - cads_adaptors/adaptors/cams_regional_fc/cacher.py: codes_get_message of the
 *     messages read from a file (used to write them to the cache).
 *
 * Note: cads_adaptors/adaptors/cams_regional_fc/convert_grib.py also runs a
 * subprocess with ECCODES_DEFINITION_PATH=<dataset>/eccodes_definitions; those
 * definitions belong to the dataset config, not to the repository, so only the
 * grib_to_netcdf part is replicated in cads_adaptors.sh.
 */

#include <stdlib.h>

#include "apps_test.h"

/* snap()/shift_lon() helpers copied from area_subset.py (integer microdegrees) */
static long snap_md(long microdeg)
{
    return (microdeg / 1000 + (microdeg >= 0 ? 0 : -1)) * 1000; /* round() of exact halves: grid here is whole degrees */
}

static long shift_lon_md(long lon, long min)
{
    while (lon >= min + 360000000L)
        lon -= 360000000L;
    while (lon < min)
        lon += 360000000L;
    return lon;
}

/* area_subset_handle() from area_subset.py, applied to the [N,W,S,E] area */
static int area_subset_handle(codes_handle* h, const double area[4], codes_handle** out, long* npts)
{
    int err = 0;
    long grid_limits[4] = { 0, 0, 0, 0 };
    long grid_incr[2] = { 0, 0 };
    long grid_size[2] = { 0, 0 };
    long scanning = 0;
    codes_handle* h2 = NULL;

    /* "Code assumes scanning mode 0" (area_subset.py) */
    err = codes_get_long(h, "scanningMode", &scanning);
    CHECK(err == 0);
    CHECK(scanning == 0);

    /* grid keys are read as integer microdegrees (codes_get_long) */
    err = codes_get_long(h, "latitudeOfFirstGridPoint", &grid_limits[0]);
    CHECK(err == 0);
    err = codes_get_long(h, "longitudeOfFirstGridPoint", &grid_limits[1]);
    CHECK(err == 0);
    err = codes_get_long(h, "latitudeOfLastGridPoint", &grid_limits[2]);
    CHECK(err == 0);
    err = codes_get_long(h, "longitudeOfLastGridPoint", &grid_limits[3]);
    CHECK(err == 0);
    err = codes_get_long(h, "jDirectionIncrement", &grid_incr[0]);
    CHECK(err == 0);
    err = codes_get_long(h, "iDirectionIncrement", &grid_incr[1]);
    CHECK(err == 0);
    err = codes_get_long(h, "Nj", &grid_size[0]);
    CHECK(err == 0);
    err = codes_get_long(h, "Ni", &grid_size[1]);
    CHECK(err == 0);

    /* the values (codes_get_array("values")) */
    size_t n = 0;
    double* values = NULL;
    err = codes_get_size(h, "values", &n);
    CHECK(err == 0);
    values = (double*)malloc(n * sizeof(double));
    CHECK(values != NULL);
    err = codes_get_double_array(h, "values", values, &n);
    CHECK(err == 0);

    long area_md[4];
    for (int i = 0; i < 4; i++)
        area_md[i] = (long)(area[i] * 1000000.0 + 0.5);
    area_md[1] = shift_lon_md(area_md[1], -180000000L);
    area_md[3] = shift_lon_md(area_md[3], -180000000L);

    int lat_dirn = grid_limits[2] > grid_limits[0] ? 1 : -1;
    long area_extracted[4] = { 90000000L, 180000000L, -90000000L, -180000000L };
    long grid_size_new[2] = { 0, 0 };
    for (long irow = 0; irow < grid_size[0]; irow++) {
        long lat = snap_md(irow * grid_incr[0] * lat_dirn + grid_limits[0]);
        if (lat >= area_md[2] && lat <= area_md[0]) {
            grid_size_new[0]++;
            if (lat < area_extracted[0]) area_extracted[0] = lat;
            if (lat > area_extracted[2]) area_extracted[2] = lat;
        }
    }
    for (long icol = 0; icol < grid_size[1]; icol++) {
        long lon = snap_md(shift_lon_md(icol * grid_incr[1] + grid_limits[1], -180000000L));
        if (lon >= area_md[1] && lon <= area_md[3]) {
            grid_size_new[1]++;
            if (lon < area_extracted[1]) area_extracted[1] = lon;
            if (lon > area_extracted[3]) area_extracted[3] = lon;
        }
    }
    long npnts_new = grid_size_new[0] * grid_size_new[1];
    CHECK(npnts_new != 0);

    /* extract the values inside the area, like the deque loop in the app */
    double* new_values = (double*)malloc(npnts_new * sizeof(double));
    long iv = 0;
    for (long irow = 0; irow < grid_size[0]; irow++) {
        long lat = snap_md(irow * grid_incr[0] * lat_dirn + grid_limits[0]);
        for (long icol = 0; icol < grid_size[1]; icol++) {
            long lon = snap_md(shift_lon_md(icol * grid_incr[1] + grid_limits[1], -180000000L));
            if (lat >= area_md[2] && lat <= area_md[0] && lon >= area_md[1] && lon <= area_md[3]) {
                CHECK(iv < npnts_new);
                new_values[iv++] = values[irow * grid_size[1] + icol];
            }
        }
    }
    CHECK(iv == npnts_new); /* "Did not extract expected number of points" */

    /* clone the handle and set the new grid + values (codes_clone/codes_set/codes_set_array) */
    h2 = codes_handle_clone(h);
    CHECK(h2 != NULL);
    long frstLat = lat_dirn == 1 ? area_extracted[0] : area_extracted[2];
    long lastLat = lat_dirn == 1 ? area_extracted[2] : area_extracted[0];
    long frstLon = shift_lon_md(area_extracted[1], 0);
    long lastLon = shift_lon_md(area_extracted[3], 0);
    CHECK(codes_set_long(h2, "latitudeOfFirstGridPoint", frstLat) == 0);
    CHECK(codes_set_long(h2, "longitudeOfFirstGridPoint", frstLon) == 0);
    CHECK(codes_set_long(h2, "latitudeOfLastGridPoint", lastLat) == 0);
    CHECK(codes_set_long(h2, "longitudeOfLastGridPoint", lastLon) == 0);
    CHECK(codes_set_long(h2, "Nj", grid_size_new[0]) == 0);
    CHECK(codes_set_long(h2, "Ni", grid_size_new[1]) == 0);
    CHECK(codes_set_long(h2, "numberOfValues", npnts_new) == 0);
    CHECK(codes_set_double_array(h2, "values", new_values, (size_t)npnts_new) == 0);

    free(values);
    free(new_values);
    *out = h2;
    *npts = npnts_new;
    return 0;
}

int main(int argc, char** argv)
{
    int err = 0;
    char path[1024];
    FILE* f = NULL;
    codes_handle* h = NULL;
    size_t slen;

    CHECK(argc == 2);
    const char* inpath = argv[1];

    /* --- area_subset.py: subset a Meteo-France style GRIB2 regular_ll field --- */
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", inpath);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    h = codes_grib_handle_new_from_file(NULL, f, &err); /* codes_grib_new_from_file */
    CHECK(err == 0 && h != NULL);
    fclose(f);

    /* the grid the test assumes for regular_latlon_surface.grib2 (16x31, 2 deg, N->S) */
    long v = 0;
    CHECK(codes_get_long(h, "latitudeOfFirstGridPoint", &v) == 0 && v == 60000000);
    CHECK(codes_get_long(h, "longitudeOfFirstGridPoint", &v) == 0 && v == 0);
    CHECK(codes_get_long(h, "Ni", &v) == 0 && v == 16);
    CHECK(codes_get_long(h, "Nj", &v) == 0 && v == 31);

    /* full-field values as reference for the subset check */
    size_t nref = 0;
    CHECK(codes_get_size(h, "values", &nref) == 0 && nref == 16 * 31);
    double* refvalues = (double*)malloc(nref * sizeof(double));
    CHECK(codes_get_double_array(h, "values", refvalues, &nref) == 0);

    /* grib2request.py: read the keys it reverse-engineers, with the app's types.
       Put the field on a pressure level with a forecast step, as in the CAMS data. */
    slen = strlen("isobaricInhPa");
    CHECK(codes_set_string(h, "typeOfLevel", "isobaricInhPa", &slen) == 0);
    CHECK(codes_set_long(h, "level", 500) == 0);
    CHECK(codes_set_long(h, "dataDate", 20210304) == 0);
    CHECK(codes_set_long(h, "dataTime", 1200) == 0);
    CHECK(codes_set_long(h, "step", 3) == 0);
    slen = strlen("fc");
    CHECK(codes_set_string(h, "typeOfProcessedData", "fc", &slen) == 0);

    /* request["level"] = codes_get(msg, "level", ktype=str): string conversion of a long key */
    char sbuf[64];
    slen = sizeof(sbuf);
    CHECK(codes_get_string(h, "level", sbuf, &slen) == 0);
    CHECK(strcmp(sbuf, "500") == 0);
    /* dataDate/dataTime/endStep are read as ints */
    CHECK(codes_get_long(h, "dataDate", &v) == 0 && v == 20210304);
    CHECK(codes_get_long(h, "dataTime", &v) == 0 && v == 1200);
    CHECK(codes_get_long(h, "endStep", &v) == 0 && v == 3);
    /* typeOfProcessedData is matched against the string in the dataset config */
    slen = sizeof(sbuf);
    CHECK(codes_get_string(h, "typeOfProcessedData", sbuf, &slen) == 0);
    CHECK(strcmp(sbuf, "fc") == 0);
    /* parameterNumber and productDefinitionTemplateNumber are read as ints */
    CHECK(codes_get_long(h, "parameterNumber", &v) == 0 && v == 0);
    CHECK(codes_get_long(h, "productDefinitionTemplateNumber", &v) == 0 && v == 0);
    /* the app's failure mode when a required key is absent: KeyValueNotFoundError */
    CHECK(codes_get_long(h, "constituentType", &v) == CODES_NOT_FOUND);

    /* convert_grib_to_netcdf.py reads the grid through the *InDegrees doubles */
    double d = 0;
    CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &d) == 0 && d == 60.0);
    CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &d) == 0 && d == 0.0);
    CHECK(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &d) == 0 && d == 0.0);
    CHECK(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &d) == 0 && d == 30.0);
    /* keys which must be constant across the file are compared with == in Python */
    CHECK(codes_get_long(h, "Nj", &v) == 0 && v == 31);

    /* convert_grib_to_netcdf.py write_msg(): codes_set(msg,"missingValue",fill/scale)
       then codes_get_values(msg); the fill value must be readable back unchanged */
    CHECK(codes_set_double(h, "missingValue", 1.0e20) == 0);
    d = 0;
    CHECK(codes_get_double(h, "missingValue", &d) == 0 && d == 1.0e20);

    /* assert_valid_grib.py: every one of these keys must be defined on a valid field */
    static const char* must_be_defined[] = {
        "latitudeOfFirstGridPoint", "longitudeOfFirstGridPoint",
        "latitudeOfLastGridPoint", "longitudeOfLastGridPoint",
        "jDirectionIncrement", "iDirectionIncrement",
        "Nj", "Ni",
        "scanningMode", "values"
    };
    for (size_t i = 0; i < sizeof(must_be_defined) / sizeof(must_be_defined[0]); i++) {
        CHECK(codes_is_defined(h, must_be_defined[i]) == 1); /* 'Message has no "key"' guard */
    }

    /* process_grib_files.py: a surface field is put at 0 m above ground */
    slen = strlen("surface");
    CHECK(codes_set_string(h, "typeOfLevel", "surface", &slen) == 0);
    slen = sizeof(sbuf);
    CHECK(codes_get_string(h, "typeOfLevel", sbuf, &slen) == 0);
    CHECK_STR(sbuf, "surface");
    slen = strlen("heightAboveGround");
    CHECK(codes_set_string(h, "typeOfLevel", "heightAboveGround", &slen) == 0);
    CHECK(codes_set_long(h, "level", 0) == 0);
    slen = sizeof(sbuf);
    CHECK(codes_get_string(h, "typeOfLevel", sbuf, &slen) == 0);
    CHECK_STR(sbuf, "heightAboveGround");
    CHECK(codes_get_long(h, "level", &v) == 0 && v == 0);

    /* area_subset_fileobj(): subset the field and codes_write it to the output file */
    double area[4] = { 58.0, 2.0, 56.0, 6.0 };
    long npts = 0;
    codes_handle* h2 = NULL;
    RUN(area_subset_handle(h, area, &h2, &npts));
    CHECK(npts == 6);
    CHECK(codes_get_long(h2, "Ni", &v) == 0 && v == 3);
    CHECK(codes_get_long(h2, "Nj", &v) == 0 && v == 2);
    CHECK(codes_get_long(h2, "numberOfValues", &v) == 0 && v == 6);
    CHECK(codes_get_long(h2, "latitudeOfFirstGridPoint", &v) == 0 && v == 58000000);
    CHECK(codes_get_long(h2, "latitudeOfLastGridPoint", &v) == 0 && v == 56000000);
    CHECK(codes_get_long(h2, "longitudeOfFirstGridPoint", &v) == 0 && v == 2000000);
    CHECK(codes_get_long(h2, "longitudeOfLastGridPoint", &v) == 0 && v == 6000000);

    FILE* fout = fopen("cads_adaptors_subset.grib2", "wb");
    CHECK(fout != NULL);
    RUN(apps_write_message(h2, fout)); /* codes_write */
    fclose(fout);
    codes_handle_delete(h2);

    /* cacher.py: codes_get_message of what was read back from the file == bytes on disk */
    f = fopen("cads_adaptors_subset.grib2", "rb");
    CHECK(f != NULL);
    codes_handle* h3 = codes_grib_handle_new_from_file(NULL, f, &err);
    CHECK(err == 0 && h3 != NULL);
    const void* msg = NULL;
    size_t msglen = 0;
    CHECK(codes_get_message(h3, &msg, &msglen) == 0);
    CHECK(fseek(f, 0, SEEK_END) == 0);
    CHECK(msglen == (size_t)ftell(f)); /* the app stores these bytes in the cache */
    /* the sub-area survived the round trip */
    CHECK(codes_get_long(h3, "Ni", &v) == 0 && v == 3);
    CHECK(codes_get_long(h3, "Nj", &v) == 0 && v == 2);
    /* the subset values must match the original grid points (rows 58,56 x cols 2,4,6) */
    size_t n3 = 0;
    CHECK(codes_get_size(h3, "values", &n3) == 0 && n3 == 6);
    double* vals = (double*)malloc(n3 * sizeof(double));
    CHECK(codes_get_double_array(h3, "values", vals, &n3) == 0);
    {
        long rows[2] = { 1, 2 }; /* (60-58)/2, (60-56)/2 */
        long cols[3] = { 1, 2, 3 };
        int k = 0;
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 3; j++, k++) {
                double expect = refvalues[rows[i] * 16 + cols[j]];
                double diff = vals[k] - expect;
                if (diff < 0) diff = -diff;
                CHECK(diff < 0.05); /* decoded value within tolerance of the input point */
            }
        }
    }
    free(vals);
    codes_handle_delete(h3);
    fclose(f);

    codes_handle_delete(h);
    free(refvalues);
    CHECK(remove("cads_adaptors_subset.grib2") == 0);
    return 0;
}
