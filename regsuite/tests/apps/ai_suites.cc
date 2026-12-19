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
 * Usage of ecCodes by https://github.com/ecmwf/ai-suites (Python bindings), replicated with the
 * C API: ai_suites/scripts/aifs_pointdb/make_pointdb.py, which turns a GRIB file of fields on one
 * grid into a point database
 *   - grib_headers (l.50): codes_count_in_file, then codes_grib_new_from_file that many times
 *   - extract_values (l.37): codes_get_double_array(gid, "values")
 *   - coord_table (l.61-62): "latitudes" and "longitudes", longitudes above 180 shifted by -360
 *   - make_dbname/prepare_grib (l.250, l.295-299): codes_get_string of param, date, time, expver
 *     and step; an undefined key raises (caught, stored as "0"); "numberOfDataPoints" must be
 *     the same for all fields
 * The tools of the suites are in ai_suites.sh.
 */

#include "apps_test.h"

int main(int argc, char** argv)
{
    CHECK(argc == 2);  // data directory
    const std::string input = std::string(argv[1]) + "/regular_latlon_surface.grib2";

    // A file of two fields on the same grid
    std::vector<codes_handle*> fields;
    RUN(apps_read_all(input.c_str(), PRODUCT_GRIB, fields));
    CHECK_EQ(fields.size(), 1);
    FILE* out = fopen("ai_suites_pointdb.grib2", "wb");
    CHECK(out != NULL);
    RUN(apps_write_message(fields[0], out));
    RUN(apps_write_message(fields[0], out));
    fclose(out);
    apps_delete_all(fields);

    // grib_headers: the count of messages, then as many handles
    FILE* f = fopen("ai_suites_pointdb.grib2", "rb");
    CHECK(f != NULL);
    int count = 0;
    CHECK_ERR(codes_count_in_file(NULL, f, &count));
    CHECK_EQ(count, 2);
    for (int i = 0; i < count; ++i) {
        int err = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK_ERR(err);
        CHECK(h != NULL);
        fields.push_back(h);
    }
    fclose(f);

    for (codes_handle* h : fields) {
        // prepare_grib: the size of the records of the database
        long npoints = 0;
        CHECK_ERR(codes_get_long(h, "numberOfDataPoints", &npoints));
        CHECK_EQ(npoints, 496);

        // extract_values and coord_table: one value, latitude and longitude per point
        std::vector<double> values(npoints), lats(npoints), lons(npoints);
        size_t n = npoints;
        CHECK_ERR(codes_get_double_array(h, "values", values.data(), &n));
        CHECK_EQ(n, npoints);
        CHECK_ERR(codes_get_double_array(h, "latitudes", lats.data(), &n));
        CHECK_EQ(n, npoints);
        CHECK_ERR(codes_get_double_array(h, "longitudes", lons.data(), &n));
        CHECK_EQ(n, npoints);
        for (double lon : lons) {
            if (lon > 180)
                lon -= 360;
            CHECK(lon >= -180 && lon <= 180);
        }

        // make_dbname: the dimensions of the database as strings
        const char* expected[][2] = { { "param", "167" }, { "date", "20080206" }, { "time", "1200" }, { "step", "0" } };
        for (auto& key : expected) {
            char value[64];
            size_t len = sizeof(value);
            CHECK_ERR(codes_get_string(h, key[0], value, &len));
            CHECK_STR(value, key[1]);
        }
        char expver[64];
        size_t len = sizeof(expver);
        CHECK_ERR(codes_get_string(h, "expver", expver, &len));
        CHECK_EQ(strlen(expver), 4);

        // prepare_grib: an undefined key is an error (stored as "0" by the app)
        char value[64];
        len = sizeof(value);
        CHECK_ERR_IS(codes_get_string(h, "noSuchKey", value, &len), CODES_NOT_FOUND);
    }
    apps_delete_all(fields);
    CHECK(remove("ai_suites_pointdb.grib2") == 0);
    return 0;
}
