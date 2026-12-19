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
 * Usage of ecCodes by https://github.com/ecmwf/c3s-climate-monitoring (Python bindings),
 * replicated with the C API: src/c3s_climate_monitoring/fields.py
 *   - _thread_safe (l.31): codes_get_features(CODES_FEATURES_ENABLED), split into words, decides
 *     whether messages may be decoded in several threads
 *   - regular_grib_message (l.148-166): sample "regular_ll_sfc_grib1"; Ni, Nj, the corners and
 *     increments of a global grid from north to south starting at 0E, the MARS metadata of
 *     acquisition.py (marsClass, marsStream, marsType, experimentVersionNumber, paramId,
 *     dataDate, dataTime), bitsPerValue, then codes_set_values and codes_get_message
 * The fields are read with earthkit-data (see earthkit_data.cc); read_field relies on shortName,
 * units and the distinct latitudes from north to south, checked here on the message.
 */

#include "apps_test.h"

// _thread_safe: a list of feature names separated by spaces
static int test_features()
{
    char features[1024];
    size_t len = sizeof(features);
    CHECK_ERR(codes_get_features(features, &len, CODES_FEATURES_ENABLED));
    CHECK_EQ(len, strlen(features) + 1);
    CHECK(strchr(features, '\n') == NULL);
    return 0;
}

// regular_grib_message: a global field on a 10 degree grid
static int test_regular_grib_message()
{
    const long rows = 19, columns = 36;
    const double step = 10;
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
    CHECK(h != NULL);
    CHECK_ERR(codes_set_long(h, "Ni", columns));
    CHECK_ERR(codes_set_long(h, "Nj", rows));
    CHECK_ERR(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 90.0));
    CHECK_ERR(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", 0.0));
    CHECK_ERR(codes_set_double(h, "latitudeOfLastGridPointInDegrees", -90.0));
    CHECK_ERR(codes_set_double(h, "longitudeOfLastGridPointInDegrees", 360.0 - step));
    CHECK_ERR(codes_set_double(h, "iDirectionIncrementInDegrees", step));
    CHECK_ERR(codes_set_double(h, "jDirectionIncrementInDegrees", step));
    RUN(apps_set_string(h, "marsClass", "rd"));
    RUN(apps_set_string(h, "marsStream", "oper"));
    RUN(apps_set_string(h, "marsType", "an"));
    RUN(apps_set_string(h, "experimentVersionNumber", "test"));
    CHECK_ERR(codes_set_long(h, "paramId", 167));
    CHECK_ERR(codes_set_long(h, "dataDate", 20240101));
    CHECK_ERR(codes_set_long(h, "dataTime", 0));
    CHECK_ERR(codes_set_long(h, "bitsPerValue", 24));
    std::vector<double> values(rows * columns);
    for (size_t i = 0; i < values.size(); ++i)
        values[i] = 250.0 + i % 100;
    CHECK_ERR(codes_set_double_array(h, "values", values.data(), values.size()));
    const void* msg = NULL;
    size_t size = 0;
    CHECK_ERR(codes_get_message(h, &msg, &size));

    // read_field: the decoded message
    codes_handle* m = codes_handle_new_from_message_copy(NULL, msg, size);
    CHECK(m != NULL);
    codes_handle_delete(h);
    const struct
    {
        const char* key;
        const char* value;
    } expected[] = {
        { "edition", "1" }, { "shortName", "2t" }, { "units", "K" }, { "class", "rd" }, { "stream", "oper" }, { "type", "an" }, { "expver", "test" }, { "dataDate", "20240101" }, { "bitsPerValue", "24" }, { "gridType", "regular_ll" }
    };
    for (auto& e : expected) {
        char value[64];
        size_t len = sizeof(value);
        CHECK_ERR(codes_get_string(m, e.key, value, &len));
        CHECK_STR(value, e.value);
    }
    std::vector<double> lats(rows), lons(columns), back(values.size());
    size_t nlats = lats.size(), nlons = lons.size(), nvalues = back.size();
    CHECK_ERR(codes_get_double_array(m, "distinctLatitudes", lats.data(), &nlats));
    CHECK_ERR(codes_get_double_array(m, "distinctLongitudes", lons.data(), &nlons));
    CHECK_ERR(codes_get_double_array(m, "values", back.data(), &nvalues));
    CHECK_EQ(nlats, rows);
    CHECK_EQ(nlons, columns);
    CHECK_EQ(nvalues, rows * columns);
    CHECK_CLOSE(lats[0], 90, 1e-9);  // from north to south
    CHECK_CLOSE(lats[rows - 1], -90, 1e-9);
    CHECK_CLOSE(lons[columns - 1], 350, 1e-9);
    for (size_t i = 0; i < nvalues; ++i)
        CHECK_CLOSE(back[i], values[i], 1e-4);  // 24 bits over a range of 99
    codes_handle_delete(m);
    return 0;
}

int main()
{
    RUN(test_features());
    RUN(test_regular_grib_message());
    return 0;
}
