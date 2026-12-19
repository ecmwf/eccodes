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
 * Usage of ecCodes by https://github.com/ecmwf/aifs-tc-intensity-correction-real-time (Python
 * bindings), replicated with the C API:
 *   - src/tcic/features/grib.py:34-48 (read_file): codes_grib_new_from_file in a loop;
 *     codes_get of step, shortName and level (types by the native type: int, str, int); for the
 *     wanted variables and levels, codes_get_array of values, latitudes and longitudes
 *   - src/tcic/features/sst.py:115-123 (read_sst): codes_new_from_message of a downloaded field;
 *     Ni, Nj (int), the first grid point (float), the values reshaped to (Nj, Ni)
 */

#include <stdlib.h>

#include <map>

#include "apps_test.h"

// codes_get of the Python bindings returns the type of codes_get_native_type
static int check_native_type(codes_handle* h, const char* key, int expected)
{
    int type = 0;
    CHECK_ERR(codes_get_native_type(h, key, &type));
    CHECK_EQ(type, expected);
    return 0;
}

// grib.py: the features of a storm: a few variables on pressure levels
static int test_read_file()
{
    const struct
    {
        const char* shortName;
        long level, step;
    } fields[] = {
        { "z", 850, 6 }, { "t", 700, 6 }, { "q", 1000, 6 }  // q at 1000 hPa is not wanted
    };
    FILE* out = fopen("aifs_tc_intensity_correction_real_time.grib", "wb");
    CHECK(out != NULL);
    for (auto& f : fields) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_pl_grib2");
        CHECK(h != NULL);
        size_t len = strlen(f.shortName);
        CHECK_ERR(codes_set_string(h, "shortName", f.shortName, &len));
        CHECK_ERR(codes_set_long(h, "level", f.level));
        CHECK_ERR(codes_set_long(h, "step", f.step));
        RUN(apps_write_message(h, out));
        codes_handle_delete(h);
    }
    fclose(out);

    std::vector<codes_handle*> handles;
    RUN(apps_read_all("aifs_tc_intensity_correction_real_time.grib", PRODUCT_GRIB, handles));
    CHECK_EQ(handles.size(), 3);
    std::map<std::string, long> found;  // wanted variable -> level
    for (codes_handle* h : handles) {
        RUN(check_native_type(h, "step", CODES_TYPE_LONG));
        RUN(check_native_type(h, "shortName", CODES_TYPE_STRING));
        RUN(check_native_type(h, "level", CODES_TYPE_LONG));
        char var[32];
        size_t len = sizeof(var);
        long level = 0, step = 0;
        CHECK_ERR(codes_get_string(h, "shortName", var, &len));
        CHECK_ERR(codes_get_long(h, "level", &level));
        CHECK_ERR(codes_get_long(h, "step", &step));
        CHECK_EQ(step, 6);
        if (level != 850 && level != 700 && level != 500 && level != 200)
            continue;
        found[var] = level;

        size_t n = 0;
        CHECK_ERR(codes_get_size(h, "values", &n));
        std::vector<double> values(n), lats(n), lons(n);
        size_t len_values = n, len_lats = n, len_lons = n;
        CHECK_ERR(codes_get_double_array(h, "values", values.data(), &len_values));
        CHECK_ERR(codes_get_double_array(h, "latitudes", lats.data(), &len_lats));
        CHECK_ERR(codes_get_double_array(h, "longitudes", lons.data(), &len_lons));
        CHECK_EQ(len_values, n);
        CHECK_EQ(len_lats, n);
        CHECK_EQ(len_lons, n);
    }
    CHECK_EQ(found.size(), 2);
    CHECK_EQ(found["z"], 850);
    CHECK_EQ(found["t"], 700);
    apps_delete_all(handles);
    CHECK(remove("aifs_tc_intensity_correction_real_time.grib") == 0);
    return 0;
}

// sst.py: a field in memory, values reshaped with Ni and Nj
static int test_read_sst()
{
    codes_handle* sample = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(sample != NULL);
    const void* msg = NULL;
    size_t size = 0;
    CHECK_ERR(codes_get_message(sample, &msg, &size));

    codes_handle* h = codes_handle_new_from_message(NULL, msg, size);  // the message outlives h
    CHECK(h != NULL);
    RUN(check_native_type(h, "Ni", CODES_TYPE_LONG));
    RUN(check_native_type(h, "latitudeOfFirstGridPointInDegrees", CODES_TYPE_DOUBLE));
    long ni = 0, nj = 0;
    double lat0 = 0, lon0 = 0;
    CHECK_ERR(codes_get_long(h, "Ni", &ni));
    CHECK_ERR(codes_get_long(h, "Nj", &nj));
    CHECK_ERR(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &lat0));
    CHECK_ERR(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &lon0));
    CHECK_EQ(ni, 16);
    CHECK_EQ(nj, 31);
    CHECK_CLOSE(lat0, 60, 1e-9);
    CHECK_CLOSE(lon0, 0, 1e-9);
    std::vector<double> values(ni * nj);
    size_t n = values.size();
    CHECK_ERR(codes_get_double_array(h, "values", values.data(), &n));
    CHECK_EQ(n, ni * nj);  // reshape(nj, ni)
    codes_handle_delete(h);
    codes_handle_delete(sample);
    return 0;
}

int main()
{
    RUN(test_read_file());
    RUN(test_read_sst());
    return 0;
}
