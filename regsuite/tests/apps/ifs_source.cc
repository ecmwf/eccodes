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
 * Replicates the ecCodes usage of the C++ programs of the IFS (https://github.com/ecmwf-ifs/ifs-source,
 * CY50R2, climfield/src), which use the C API of grib_api.h, with a check of the results. The key order of
 * every sequence is the one of the sources:
 *   InputData.cpp:159-331    setGribGrid: one grib_set_values with the keys of the product, the packing
 *                            and then the grid (subclasses replace or append keys: Lai.cpp:151-186)
 *   InputData.cpp:465-506    grib_handle_new_from_samples, grib_set_double_array("values")
 *   InputData.cpp:688-752    writeGribFile (grib_get_message, fwrite), writeMultiFile
 *   size_test.cpp:87-203     bitsPerValue before the grid keys
 *   read_modis.cpp:97        the same keys for the sample GRIB1
 *   Albedo.cpp:146-423       fields appended to a multi handle (start section 0) and written
 *   convert_grib.cpp:70-128  read with grib_multi_support_on
 *   fixsst.cpp:85-225        grib_handle_clone, missingValue and bitmapPresent as integers, the values
 *   generate_composite.cpp   grib_iterator_new/next/delete
 *   Glcc.cpp:96-640          grib_nearest_new, grib_nearest_find of four points
 *   aversd_globe.cpp:129-403 typeOfGrid in a buffer of 80 characters, pl, the keys of a Gaussian grid,
 *                            a clone with new values
 *
 * First command-line argument: the ecCodes test data directory (not used: only samples are read).
 */

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "grib_api.h"

static int failures = 0;
static int checks = 0;

static void check(bool condition, const std::string& label, const std::string& what)
{
    ++checks;
    if (!condition) {
        ++failures;
        printf("FAILED: %s: %s\n", label.c_str(), what.c_str());
    }
}

static grib_values long_value(const char* name, long v)
{
    grib_values x;
    memset(&x, 0, sizeof(x));
    x.name = name;
    x.type = GRIB_TYPE_LONG;
    x.long_value = v;
    return x;
}

static grib_values double_value(const char* name, double v)
{
    grib_values x;
    memset(&x, 0, sizeof(x));
    x.name = name;
    x.type = GRIB_TYPE_DOUBLE;
    x.double_value = v;
    return x;
}

static grib_values string_value(const char* name, const char* v)
{
    grib_values x;
    memset(&x, 0, sizeof(x));
    x.name = name;
    x.type = GRIB_TYPE_STRING;
    x.string_value = v;
    return x;
}

// InputData::setGribGrid: the keys of a regular latitude/longitude grid with cells of incr degrees,
// in the order of the array of InputData.cpp
static std::vector<grib_values> input_data_keys(long param, long bits, long date, long columns, long rows)
{
    const double incr = 360.0 / columns;
    std::vector<grib_values> v;
    v.push_back(long_value("paramId", param));
    v.push_back(long_value("centre", 98));
    v.push_back(string_value("typeOfGrid", "regular_ll"));
    v.push_back(long_value("level", 0));
    v.push_back(string_value("levelType", "sfc"));
    v.push_back(long_value("grib2LocalSectionPresent", 0));
    v.push_back(long_value("setLocalDefinition", 1));
    v.push_back(long_value("localDefinitionNumber", 1));
    v.push_back(long_value("marsClass", 1));
    v.push_back(long_value("marsType", 2));
    v.push_back(long_value("marsStream", 1025));
    v.push_back(string_value("experimentVersionNumber", "0001"));
    v.push_back(long_value("dataDate", date));
    v.push_back(long_value("dataTime", 0));
    v.push_back(long_value("bitsPerValue", bits));
    v.push_back(string_value("typeOfPacking", "grid_ieee"));
    v.push_back(double_value("latitudeOfFirstGridPointInDegrees", 90.0 - incr * 0.5));
    v.push_back(double_value("longitudeOfFirstGridPointInDegrees", 0.0 + incr * 0.5));
    v.push_back(double_value("latitudeOfLastGridPointInDegrees", -90.0 + incr * 0.5));
    v.push_back(double_value("longitudeOfLastGridPointInDegrees", 360.0 - incr * 0.5));
    v.push_back(double_value("jDirectionIncrementInDegrees", incr));
    v.push_back(double_value("iDirectionIncrementInDegrees", incr));
    v.push_back(long_value("numberOfPointsAlongAParallel", columns));
    v.push_back(long_value("numberOfPointsAlongAMeridian", rows));
    return v;
}

// grib_set_values as in InputData.cpp: the result of the call and of every key
static void set_values(grib_handle* h, std::vector<grib_values>& v, const std::string& label)
{
    const int err = grib_set_values(h, v.data(), v.size());
    check(err == 0, label, std::string("grib_set_values: ") + grib_get_error_message(err));
    for (const auto& x : v) {
        check(x.error == 0, label, std::string("key ") + x.name + ": " + grib_get_error_message(x.error));
    }
}

// InputData::writeGribFile
static void write_message(grib_handle* h, const char* path, const std::string& label)
{
    const void* buffer = NULL;
    size_t size = 0;
    const int err = grib_get_message(h, &buffer, &size);
    check(err == 0 && size > 0, label, "grib_get_message");
    FILE* out = fopen(path, "w");
    check(out != NULL, label, "cannot open the output file");
    if (out) {
        check(fwrite(buffer, 1, size, out) == size, label, "fwrite");
        fclose(out);
    }
}

static std::vector<double> field(size_t n, bool with_missing)
{
    std::vector<double> v(n);
    for (size_t i = 0; i < n; ++i) {
        v[i] = 250.0 + 30.0 * std::sin(i * 0.01) + 2.0 * std::cos(i * 0.37);
        if (with_missing && i % 17 == 3)
            v[i] = 9999.0;
    }
    return v;
}

static long get_long(grib_handle* h, const char* key, const std::string& label)
{
    long v = -999999;
    const int err = grib_get_long(h, key, &v);
    check(err == 0, label, std::string("grib_get_long ") + key + ": " + grib_get_error_message(err));
    return v;
}

static std::string get_string(grib_handle* h, const char* key, const std::string& label)
{
    char buf[80];  // as in aversd_globe.cpp
    size_t size = sizeof(buf);
    const int err = grib_get_string(h, key, buf, &size);
    check(err == 0, label, std::string("grib_get_string ") + key + ": " + grib_get_error_message(err));
    return err == 0 ? std::string(buf) : std::string();
}

static std::vector<double> get_values(grib_handle* h, const std::string& label)
{
    size_t size = 0;
    check(grib_get_size(h, "values", &size) == 0, label, "grib_get_size values");
    std::vector<double> v(size);
    if (size > 0)
        check(grib_get_double_array(h, "values", v.data(), &size) == 0, label, "grib_get_double_array values");
    return v;
}

static double largest_difference(const std::vector<double>& a, const std::vector<double>& b)
{
    if (a.size() != b.size())
        return HUGE_VAL;
    double d = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i] == 9999.0 || b[i] == 9999.0) {
            if (a[i] != b[i])
                return HUGE_VAL;
        }
        else if (std::fabs(a[i] - b[i]) > d)
            d = std::fabs(a[i] - b[i]);
    }
    return d;
}

// 1. A field of the leaf area index (Lai.cpp): IEEE packing, missing values
static void input_data(const char* sample, const char* path)
{
    const std::string label = std::string("InputData ") + sample;
    const long columns = 72, rows = 36;
    const bool grib2 = (std::string(sample) == "GRIB2");

    grib_handle* h = grib_handle_new_from_samples(NULL, sample);
    check(h != NULL, label, "grib_handle_new_from_samples");
    if (!h)
        return;
    std::vector<grib_values> v = input_data_keys(66, 16, 99990115, columns, rows);
    if (grib2) {  // Lai::setOwnGribGrid appends these keys
        v.push_back(long_value("missingValue", 9999));
        v.push_back(long_value("bitmapPresent", 1));
    }
    else {
        // read_modis.cpp (sample GRIB1): paramId 172, 24 bits, no missing values.
        // grib2LocalSectionPresent is a key of GRIB2 only: its error is not a failure of grib_set_values
        v[0] = long_value("paramId", 172);
        v[14] = long_value("bitsPerValue", 24);
    }
    const int err = grib_set_values(h, v.data(), v.size());
    for (const auto& x : v) {
        if (!grib2 && std::string(x.name) == "grib2LocalSectionPresent")
            continue;
        check(x.error == 0, label, std::string("key ") + x.name + ": " + grib_get_error_message(x.error));
    }
    if (grib2)
        check(err == 0, label, std::string("grib_set_values: ") + grib_get_error_message(err));

    const std::vector<double> values = field(columns * rows, grib2);
    check(grib_set_double_array(h, "values", values.data(), values.size()) == 0, label, "grib_set_double_array values");
    write_message(h, path, label);
    grib_handle_delete(h);

    int error = 0;
    FILE* in = fopen(path, "r");
    h = in ? grib_handle_new_from_file(0, in, &error) : NULL;
    check(h != NULL && error == 0, label, "the written message cannot be read");
    if (h) {
        check(get_long(h, "centre", label) == 98, label, "centre");
        check(get_long(h, "paramId", label) == (grib2 ? 66 : 172), label, "paramId");
        check(get_long(h, "dataDate", label) == 99990115, label, "dataDate");
        check(get_long(h, "numberOfPointsAlongAParallel", label) == columns, label, "numberOfPointsAlongAParallel");
        check(get_long(h, "numberOfPointsAlongAMeridian", label) == rows, label, "numberOfPointsAlongAMeridian");
        check(get_long(h, "bitmapPresent", label) == (grib2 ? 1 : 0), label, "bitmapPresent");
        check(get_string(h, "typeOfGrid", label) == "regular_ll", label, "typeOfGrid");
        check(get_string(h, "packingType", label) == "grid_ieee", label, "packingType is " + get_string(h, "packingType", label));
        check(get_string(h, "class", label) == "od", label, "class is " + get_string(h, "class", label));
        check(get_string(h, "type", label) == "an", label, "type is " + get_string(h, "type", label));
        check(get_string(h, "stream", label) == "oper", label, "stream is " + get_string(h, "stream", label));
        check(get_string(h, "expver", label) == "0001", label, "expver");
        double lat = 0;
        check(grib_get_double(h, "latitudeOfFirstGridPointInDegrees", &lat) == 0 && std::fabs(lat - 87.5) < 1e-6, label,
              "latitudeOfFirstGridPointInDegrees");
        double missing = 0;  // read as a double (fixsst.cpp)
        check(grib_get_double(h, "missingValue", &missing) == 0 && missing == 9999.0, label, "missingValue");
        // IEEE packing: the values as 32-bit numbers
        check(largest_difference(get_values(h, label), values) < 2e-5, label, "the values are not the ones that were set");
        grib_handle_delete(h);
    }
    if (in)
        fclose(in);
}

// 2. size_test.cpp: bitsPerValue before the grid keys, simple packing of the sample
static void size_test(const char* path)
{
    const std::string label = "size_test";
    const long columns = 360, rows = 180;
    const double incr = (1.0 / 3600) * 10;

    std::vector<grib_values> v;
    v.push_back(long_value("paramId", 129));
    v.push_back(long_value("centre", 98));
    v.push_back(long_value("bitsPerValue", 12));
    v.push_back(string_value("typeOfGrid", "regular_ll"));
    v.push_back(long_value("level", 0));
    v.push_back(string_value("levelType", "sfc"));
    v.push_back(double_value("latitudeOfFirstGridPointInDegrees", 90));
    v.push_back(double_value("longitudeOfFirstGridPointInDegrees", -180));
    v.push_back(double_value("latitudeOfLastGridPointInDegrees", 90.0 - (rows - 1) * incr));
    v.push_back(double_value("longitudeOfLastGridPointInDegrees", -180.0 + (columns - 1) * incr));
    v.push_back(double_value("jDirectionIncrementInDegrees", incr));
    v.push_back(double_value("iDirectionIncrementInDegrees", incr));
    v.push_back(long_value("numberOfPointsAlongAParallel", columns));
    v.push_back(long_value("numberOfPointsAlongAMeridian", rows));

    grib_handle* h = grib_handle_new_from_samples(NULL, "GRIB2");
    set_values(h, v, label);
    // The values of size_test.cpp (0, the last one 1) and a field with a range
    std::vector<double> values(columns * rows, 0.0);
    values.back() = 1;
    check(grib_set_double_array(h, "values", values.data(), values.size()) == 0, label, "grib_set_double_array values");
    check(get_long(h, "bitsPerValue", label) == 12, label, "bitsPerValue is not the number that was set");
    check(largest_difference(get_values(h, label), values) < 1.0 / 4096, label, "the values are not the ones that were set");
    values = field(columns * rows, false);
    check(grib_set_double_array(h, "values", values.data(), values.size()) == 0, label, "grib_set_double_array values");
    check(get_long(h, "bitsPerValue", label) == 12, label, "bitsPerValue is not the number that was set");
    check(largest_difference(get_values(h, label), values) < 2 * 64.0 / 4096, label, "the values are not the ones that were set");
    write_message(h, path, label);
    grib_handle_delete(h);
}

// 4. Albedo.cpp: twelve monthly fields from one handle in a multi handle; read with multi support
static void multi_fields(const char* path)
{
    const std::string label = "multi";
    const long columns = 8, rows = 4;

    grib_handle* h = grib_handle_new_from_samples(NULL, "GRIB2");
    grib_multi_handle* mh = grib_multi_handle_new(0);
    check(h != NULL && mh != NULL, label, "grib_multi_handle_new");
    std::vector<double> values = field(columns * rows, false);
    for (long month = 1; month <= 12; ++month) {
        std::vector<grib_values> v = input_data_keys(17, 24, 99990015 + month * 100, columns, rows);
        set_values(h, v, label);
        values[0] = month;
        check(grib_set_double_array(h, "values", values.data(), values.size()) == 0, label, "grib_set_double_array values");
        check(grib_multi_handle_append(h, 0, mh) == 0, label, "grib_multi_handle_append");
    }
    FILE* fp = fopen(path, "w");
    check(fp != NULL, label, "cannot open the output file");
    if (fp) {
        check(grib_multi_handle_write(mh, fp) == 0, label, "grib_multi_handle_write");
        fclose(fp);
    }
    grib_handle_delete(h);
    grib_multi_handle_delete(mh);

    grib_multi_support_on(0);
    int err = 0;
    long count = 0;
    FILE* in = fopen(path, "r");
    while (in && (h = grib_handle_new_from_file(0, in, &err)) != NULL) {
        ++count;
        check(get_long(h, "dataDate", label) == 99990015 + count * 100, label, "dataDate of a field");
        check(get_long(h, "paramId", label) == 17, label, "paramId of a field");
        const std::vector<double> found = get_values(h, label);
        check(found.size() == (size_t)(columns * rows) && std::fabs(found[0] - count) < 1e-4, label, "values of a field");
        grib_handle_delete(h);
    }
    check(count == 12 && err == 0, label, "number of fields in the file: " + std::to_string(count));
    if (in)
        fclose(in);
    grib_multi_support_off(0);
}

// 5. fixsst.cpp: a field is read, cloned and gets missing values
// 6. generate_composite.cpp: the iterator; 7. Glcc.cpp: the nearest points
static void clone_bitmap_iterator_nearest(const char* inpath, const char* outpath)
{
    const std::string label = "clone";
    int err = 0;
    FILE* in = fopen(inpath, "r");
    grib_handle* h_in = in ? grib_handle_new_from_file(0, in, &err) : NULL;
    check(h_in != NULL, label, "the input cannot be read");
    if (!h_in)
        return;
    check(get_long(h_in, "paramId", label) == 129, label, "paramId");
    std::vector<double> values = get_values(h_in, label);
    const size_t n = values.size();
    check(n == 360 * 180, label, "number of values");

    grib_handle* h_out = grib_handle_clone(h_in);
    check(h_out != NULL, label, "grib_handle_clone");
    check(grib_set_long(h_out, "missingValue", 9999) == 0, label, "missingValue");
    check(grib_set_long(h_out, "bitmapPresent", 1) == 0, label, "bitmapPresent");
    for (size_t i = 0; i < n; i += 7)
        values[i] = 9999;
    check(grib_set_double_array(h_out, "values", values.data(), n) == 0, label, "grib_set_double_array values");
    write_message(h_out, outpath, label);
    grib_handle_delete(h_out);
    grib_handle_delete(h_in);
    fclose(in);

    in = fopen(outpath, "r");
    grib_handle* h = in ? grib_handle_new_from_file(0, in, &err) : NULL;
    check(h != NULL, label, "the written message cannot be read");
    if (!h)
        return;
    double missing = 0;
    check(grib_get_double(h, "missingValue", &missing) == 0 && missing == 9999.0, label, "missingValue as a double");
    check(get_long(h, "bitmapPresent", label) == 1, label, "bitmapPresent");
    check(get_long(h, "bitsPerValue", label) == 12, label, "bitsPerValue of the clone");
    const std::vector<double> found = get_values(h, label);
    check(found.size() == n, label, "number of values with a bitmap");
    check(largest_difference(found, values) < 2 * 64.0 / 4096, label, "the values are not the ones that were set");

    // The iterator gives all points, in the order of the values
    grib_iterator* iter = grib_iterator_new(h, 0, &err);
    check(iter != NULL && err == 0, "iterator", "grib_iterator_new");
    if (iter) {
        double lat = 0, lon = 0, value = 0;
        size_t count = 0;
        bool same = true;
        double first_lat = 0, first_lon = 0;
        while (grib_iterator_next(iter, &lat, &lon, &value)) {
            if (count == 0) {
                first_lat = lat;
                first_lon = lon;
            }
            if (count < n && value != found[count])
                same = false;
            ++count;
        }
        grib_iterator_delete(iter);
        check(count == n, "iterator", "number of points: " + std::to_string(count));
        check(same, "iterator", "the values are not in the order of the array");
        check(std::fabs(first_lat - 90.0) < 1e-6 && std::fabs(first_lon - 180.0) < 1e-6, "iterator", "the first point");
    }

    // The four nearest points of a point between grid points
    grib_nearest* nearest = grib_nearest_new(h, &err);
    check(nearest != NULL && err == 0, "nearest", "grib_nearest_new");
    if (nearest) {
        const double incr = (1.0 / 3600) * 10;
        const double lat = 90.0 - 10.3 * incr, lon = -180.0 + 20.4 * incr;
        double lats[4] = { 0 }, lons[4] = { 0 }, vals[4] = { 0 }, distances[4] = { 0 };
        int indexes[4] = { 0 };
        size_t size = 4;
        err = grib_nearest_find(nearest, h, lat, lon, 0, lats, lons, vals, distances, indexes, &size);
        check(err == 0 && size == 4, "nearest", std::string("grib_nearest_find: ") + grib_get_error_message(err));
        if (err == 0) {
            int closest = 0;
            for (int i = 1; i < 4; ++i)
                if (distances[i] < distances[closest])
                    closest = i;
            // The closest point is row 10, column 20
            check(indexes[closest] == 10 * 360 + 20, "nearest", "index of the closest point: " + std::to_string(indexes[closest]));
            check(std::fabs(lats[closest] - (90.0 - 10 * incr)) < 1e-4, "nearest", "latitude of the closest point");
            for (int i = 0; i < 4; ++i)
                check(indexes[i] >= 0 && (size_t)indexes[i] < n && vals[i] == found[indexes[i]], "nearest",
                      "the value of a point is not values[index]");
        }
        grib_nearest_delete(nearest);
    }
    grib_handle_delete(h);
    fclose(in);
}

// 8. aversd_globe.cpp: the keys of a Gaussian template, a clone with new values
static void gaussian_template(const char* path)
{
    const std::string label = "gaussian template";
    grib_handle* h_template = grib_handle_new_from_samples(NULL, "reduced_gg_pl_640_grib2");
    check(h_template != NULL, label, "grib_handle_new_from_samples");
    if (!h_template)
        return;
    check(get_string(h_template, "typeOfGrid", label) == "reduced_gg", label, "typeOfGrid");
    size_t pl_size = 0;
    check(grib_get_size(h_template, "pl", &pl_size) == 0 && pl_size == 1280, label, "size of pl");
    std::vector<long> pl(pl_size);
    check(grib_get_long_array(h_template, "pl", pl.data(), &pl_size) == 0, label, "grib_get_long_array pl");
    long points = 0;
    for (long x : pl)
        points += x;
    check(get_long(h_template, "numberOfParallelsBetweenAPoleAndTheEquator", label) == 640, label, "N");
    check(get_long(h_template, "numberOfPointsAlongAMeridian", label) == 1280, label, "numberOfPointsAlongAMeridian");
    double first_lat = 0;
    check(grib_get_double(h_template, "latitudeOfFirstGridPointInDegrees", &first_lat) == 0 && first_lat > 89.0, label,
          "latitudeOfFirstGridPointInDegrees");
    size_t n = 0;
    check(grib_get_size(h_template, "values", &n) == 0 && (long)n == points, label, "the number of values is not the sum of pl");

    grib_handle* h_out = grib_handle_clone(h_template);
    const std::vector<double> values = field(n, false);
    check(grib_set_double_array(h_out, "values", values.data(), n) == 0, label, "grib_set_double_array values");
    write_message(h_out, path, label);
    check(largest_difference(get_values(h_out, label), values) < 0.01, label, "the values are not the ones that were set");
    grib_handle_delete(h_out);
    grib_handle_delete(h_template);
}

int main(void)
{
    const char* files[] = { "ifs_source_cc.lai.grib", "ifs_source_cc.modis.grib", "ifs_source_cc.size.grib",
                            "ifs_source_cc.multi.grib", "ifs_source_cc.clone.grib", "ifs_source_cc.gaussian.grib" };
    input_data("GRIB2", files[0]);
    input_data("GRIB1", files[1]);
    size_test(files[2]);
    multi_fields(files[3]);
    clone_bitmap_iterator_nearest(files[2], files[4]);
    gaussian_template(files[5]);
    for (const char* f : files)
        remove(f);

    printf("ifs_source.cc: %d checks, %d failed\n", checks, failures);
    return failures > 0 ? 1 : 0;
}
