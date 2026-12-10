/*
 * (C) Copyright 2025- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities
 * granted to it by virtue of its status as an intergovernmental organisation nor
 * does it submit to any jurisdiction.
 */


#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Grid.h"
#include "eckit/spec/Custom.h"
#include "eckit/testing/Test.h"
#include "eckit/types/FloatCompare.h"

#include "eccodes/eccodes.h"
#include "eccodes/geo/GribFromSpec.h"
#include "eccodes/geo/GribToSpec.h"

#define CHECK(a) CODES_CHECK(a, nullptr)


bool get_string(const grib_handle* h, const char* key, std::string& value)
{
    char buffer[10240];
    size_t size = sizeof(buffer);
    ASSERT(h);
    int err = codes_get_string(h, key, buffer, &size);

    if (err == CODES_NOT_FOUND) {
        return false;
    }

    ASSERT(err == 0);

    value = buffer;
    return true;
}


void set_string(grib_handle* h, const char* key, const std::string& value)
{
    size_t length = value.length();
    CHECK(codes_set_string(h, key, value.c_str(), &length));
}


bool exists(const char* path)
{
    std::unique_ptr<FILE, decltype(&std::fclose)> file(std::fopen(path, "rb"), &std::fclose);
    return file != nullptr;
}


struct grib_file_t
{
    int err = 0;
    std::unique_ptr<FILE, decltype(&std::fclose)> file;
    std::unique_ptr<codes_handle, decltype(&codes_handle_delete)> handle;

    grib_file_t(const char* path) : file(std::fopen(path, "rb"), &std::fclose), handle(codes_grib_handle_new_from_file(nullptr, file.get(), &err), &codes_handle_delete)
    {
        ASSERT(err == CODES_SUCCESS && handle != nullptr && handle.get() != nullptr);
    }
};


CASE("gridType=reduced_gg")
{
    const ::eckit::spec::Custom spec{ { "grid", "o2" } };

    for (const auto* name : {
             "GRIB1",
             "GRIB2",
         }) {
        auto* sample = codes_grib_handle_new_from_samples(nullptr, name);
        EXPECT(sample != nullptr);

        auto* h = eccodes::geo::GribFromSpec::set(sample, spec);
        EXPECT(h != nullptr);

        long valid = 0;
        set_string(h, "messageValidityChecks", "grid");
        CHECK(codes_get_long(h, "isMessageValid", &valid));
        EXPECT(valid == 1);

        std::string type;
        get_string(h, "gridType", type);
        EXPECT(type == "reduced_gg");

        std::string gridName;
        get_string(h, "gridName", gridName);
        EXPECT(gridName == "O2");

        long N = 0;
        CHECK(codes_get_long(h, "N", &N));
        EXPECT(N == 2);

        long numberOfDataPoints = 0;
        CHECK(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints));
        EXPECT(numberOfDataPoints == 88);

        size_t pl_size = 0;
        CHECK(codes_get_size(h, "pl", &pl_size));

        std::vector<long> pl(pl_size, 0);
        auto size = pl_size;
        CHECK(codes_get_long_array(h, "pl", pl.data(), &size));
        ASSERT(pl_size == size);

        std::vector<long> pl_expected{ 20L, 24, 24, 20 };
        EXPECT(pl == pl_expected);

        std::vector<double> area(4);
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &area[0]));
        CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &area[1]));
        CHECK(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &area[2]));
        CHECK(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &area[3]));

        EXPECT(eckit::types::is_strictly_greater(90., area[0]));
        EXPECT(eckit::types::is_approximately_equal(area[1], 0.));
        EXPECT(eckit::types::is_strictly_greater(area[2], -90.));
        EXPECT(eckit::types::is_strictly_greater(360., area[3]));

        codes_handle_delete(h);
    }
}


CASE("gridType=regular_ll")
{
    SECTION("1/1")
    {
        const ::eckit::spec::Custom spec{ { "grid", "1/1" } };

        for (const auto* name : {
                 "GRIB1",
                 "GRIB2",
             }) {
            auto* sample = codes_grib_handle_new_from_samples(nullptr, name);
            EXPECT(sample != nullptr);

            auto* h = eccodes::geo::GribFromSpec::set(sample, spec);
            EXPECT(h != nullptr);

            long valid = 0;
            set_string(h, "messageValidityChecks", "grid");
            CHECK(codes_get_long(h, "isMessageValid", &valid));
            EXPECT(valid == 1);

            std::string type;
            get_string(h, "gridType", type);
            EXPECT(type == "regular_ll");

            long Ni = 0;
            long Nj = 0;
            long numberOfDataPoints = 0;
            CHECK(codes_get_long(h, "Ni", &Ni));
            CHECK(codes_get_long(h, "Nj", &Nj));
            CHECK(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints));

            EXPECT(Ni * Nj == numberOfDataPoints);

            std::vector<double> area(4);
            CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &area[0]));
            CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &area[1]));
            CHECK(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &area[2]));
            CHECK(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &area[3]));

            EXPECT(eckit::types::is_approximately_equal(area[0], 90.));
            EXPECT(eckit::types::is_approximately_equal(area[1], 0.));
            EXPECT(eckit::types::is_approximately_equal(area[2], -90.));
            EXPECT(eckit::types::is_approximately_equal(area[3], 360. - 1., 0.5 * 1e-6));

            codes_handle_delete(h);
        }
    }


    SECTION("special cases")
    {
        if (!exists("mtg2-d.grib2")) {
            return;  // test data not available
        }

        grib_file_t file("mtg2-d.grib2");

        struct test_t
        {
            const std::string user;
            const std::string spec;
            const std::vector<size_t> shape;
        };

        for (const auto& test : std::vector<test_t>{
                 { "{grid:[0,0]}", R"({"area":[90,0,90,0],"grid":[0,0]})", { 1, 1 } },
                 { "{area:[0,0,0,0], grid:[0,0]}", R"({"area":[0,0,0,0],"grid":[0,0]})", { 1, 1 } },
                 { "{area:[0,0,0,0], grid:[1,1]}", R"({"area":[0,0,0,0],"grid":[0,0]})", { 1, 1 } },
                 { "{area:[60,0,60,30], grid:[2,2]}", R"({"area":[60,0,60,30],"grid":[2,0]})", { 1, 16 } },
                 { "{area:[60,0,0,0], grid:[2,2]}", R"({"area":[60,0,0,0],"grid":[0,2]})", { 31, 1 } },
                 { "{area:[60,0,0,30], grid:[2,2]}", R"({"area":[60,0,0,30],"grid":[2,2]})", { 31, 16 } },
             }) {
            std::unique_ptr<const ::eckit::geo::Grid> grid(::eckit::geo::GridFactory::make_from_string(test.user));

            EXPECT(test.shape == grid->shape());
            EXPECT(test.spec == grid->spec_str());

            size_t len_user = test.user.length();
            size_t len_buffer = 500;
            std::string buffer(len_buffer, '\0');

            EXPECT(CODES_SUCCESS == codes_set_string(file.handle.get(), "gridSpec", test.user.data(), &len_user));
            EXPECT(CODES_SUCCESS == codes_get_string(file.handle.get(), "gridSpec", buffer.data(), &len_buffer));
            EXPECT(test.spec == std::string(buffer.data(), len_buffer));
        }
    }


    SECTION("scanningMode=96")
    {
        if (!exists("scanningMode=96.grib")) {
            return;  // test data not available
        }

        grib_file_t file("scanningMode=96.grib");
        auto h = file.handle.get();

        long scanningMode = 0;
        EXPECT(CODES_SUCCESS == codes_get_long(h, "scanningMode", &scanningMode) && scanningMode == 96);

        size_t values_len = 0;
        EXPECT(CODES_SUCCESS == codes_get_size(h, "values", &values_len) && values_len == 6);

        std::vector<double> values(values_len);
        EXPECT(CODES_SUCCESS == codes_get_double_array(h, "values", values.data(), &values_len));

        eccodes::geo::GribToSpec spec(h);
        std::unique_ptr<const ::eckit::geo::Grid> grid(::eckit::geo::GridFactory::build(spec));
        ASSERT(grid);

        EXPECT(grid->order() == "j+i+");

        auto is_vector_approximately_equal = [](const std::vector<double>& a, const std::vector<double>& b, double eps) {
            if (a.size() != b.size()) { return false; }
            for (size_t i = 0; i < a.size(); ++i) {
                if (!eckit::types::is_approximately_equal(a[i], b[i], eps)) { return false; }
            }
            return true;
        };

        auto [lats, lons] = grid->to_latlons();

        EXPECT(is_vector_approximately_equal(values, { 0, 1, 2, 3, 4, 5 }, 1e-6));
        EXPECT(is_vector_approximately_equal(lats, { 0, 1, 0, 1, 0, 1 }, ::eckit::geo::PointLonLat::EPS));
        EXPECT(is_vector_approximately_equal(lons, { 0, 0, 1, 1, 2, 2 }, ::eckit::geo::PointLonLat::EPS));
    }
}


CASE("gridType=reduced_ll")
{
    const ::eckit::spec::Custom spec{ { "type", "reduced_ll" }, { "pl", std::vector<long>{ 0, 10, 0 } }, { "area", std::vector<double>{ 90., 0., -90., 360. } } };

    for (const auto* name : {
             "GRIB1",
             "GRIB2",
         }) {
        auto* sample = codes_grib_handle_new_from_samples(nullptr, name);
        EXPECT(sample != nullptr);

        auto* h = eccodes::geo::GribFromSpec::set(sample, spec);
        EXPECT(h != nullptr);

        long valid = 0;
        set_string(h, "messageValidityChecks", "grid");
        CHECK(codes_get_long(h, "isMessageValid", &valid));
        EXPECT(valid == 1);

        std::string type;
        get_string(h, "gridType", type);
        EXPECT(type == "reduced_ll");

        long Nj = 3;
        long numberOfDataPoints = 10;
        CHECK(codes_get_long(h, "Nj", &Nj));
        CHECK(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints));

        std::vector<double> area(4);
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &area[0]));
        CHECK(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &area[1]));
        CHECK(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &area[2]));
        CHECK(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &area[3]));

        EXPECT(eckit::types::is_approximately_equal(area[0], 90.));
        EXPECT(eckit::types::is_approximately_equal(area[1], 0.));
        EXPECT(eckit::types::is_approximately_equal(area[2], -90.));
        EXPECT(eckit::types::is_approximately_equal(area[3], 324.));

        codes_handle_delete(h);
    }
}


CASE("gridType=transverse_mercator, albers (GRIB2 templates, set directly)")
{
    // as decoded (GribToSpec), see grib_eckit_geo_projections.sh
    const std::vector<std::string> specs{
        R"({"false_xy":[400000,-100000],"order":"i+j+","projection":{"figure":{"a":6377563.4,"b":6356256.91},"k_0":0.999601244926453,"lat_0":49,"lon_0":-2,"reverse":true,"type":"tmerc"},"x":[500000,506000,2000],"y":[200000,206000,3000]})",
        R"({"false_xy":[400000,-100000],"order":"i-j-","projection":{"figure":{"a":6377563.4,"b":6356256.91},"k_0":0.999601244926453,"lat_0":49,"lon_0":-2,"reverse":true,"type":"tmerc"},"x":[506000,500000,-2000],"y":[206000,200000,-3000]})",
        R"({"order":"i+j+","projection":{"figure":"grs80","lat_0":23,"lat_1":29.5,"lat_2":45.5,"lon_0":264,"reverse":true,"type":"aea"},"x":[0,1500000,50000],"y":[0,1400000,50000]})",
    };
    for (const auto& spec_str : specs) {
        std::unique_ptr<const eckit::geo::Grid> grid(eckit::geo::GridFactory::make_from_string(spec_str));
        const std::string type = grid->projection().type() == "tmerc" ? "transverse_mercator" : "albers";

        const std::vector<const char*> names{ "GRIB1", "GRIB2" };
        for (const auto* name : names) {
            auto* sample = codes_grib_handle_new_from_samples(nullptr, name);
            EXPECT(sample != nullptr);

            auto* h = eccodes::geo::GribFromSpec::set(sample, grid->spec());
            EXPECT(h != nullptr);

            long valid = 0;
            set_string(h, "messageValidityChecks", "grid");
            CHECK(codes_get_long(h, "isMessageValid", &valid));
            EXPECT(valid == 1);

            long edition = 0;
            CHECK(codes_get_long(h, "edition", &edition));
            EXPECT(edition == 2);

            std::string gridType;
            get_string(h, "gridType", gridType);
            EXPECT(gridType == type);

            // decoded back, the same grid (to the encoding precision)
            std::string gridSpec;
            get_string(h, "gridSpec", gridSpec);
            std::unique_ptr<const eckit::geo::Grid> back(eckit::geo::GridFactory::make_from_string(gridSpec));

            EXPECT(back->size() == grid->size());
            EXPECT(back->order() == grid->order());

            const auto ll1 = grid->to_latlons();
            const auto ll2 = back->to_latlons();
            for (size_t i = 0; i < ll1.first.size(); ++i) {
                EXPECT(eckit::types::is_approximately_equal(ll1.first[i], ll2.first[i], 1e-6));
                EXPECT(eckit::types::is_approximately_equal(ll1.second[i], ll2.second[i], 1e-6));
            }

            codes_handle_delete(h);
        }
    }
}


CASE("gridType=space_view (GRIB2 template, set directly)")
{
    // as decoded (GribToSpec), see grib_eckit_geo_projections.sh
    const std::vector<std::string> specs{
        R"({"dx":3622,"dy":3622,"nr":6.6107,"nx":16,"ny":16,"type":"space_view","xo":1500,"xp":1856,"yo":1700,"yp":1856})",
        R"({"dx":3622,"dy":3610,"figure":"wgs84","lon_0":-75,"nr":6.6107,"nx":16,"ny":12,"type":"space_view","xo":2400,"xp":1856,"yo":1200,"yp":1856})",
        R"({"dx":3622,"dy":3610,"figure":{"a":6378140,"b":6356755},"nr":6.6107,"nx":16,"ny":16,"order":"i-j+","type":"space_view","xo":1500,"xp":1856,"yo":1700,"yp":1856})",
        R"({"dx":5434,"dy":5434,"figure":"iau1965","lon_0":140.7,"nr":6.61071,"nx":16,"ny":16,"type":"space_view","xo":2600,"xp":2750,"yo":2700,"yp":2750})",
    };
    for (const auto& spec_str : specs) {
        std::unique_ptr<const eckit::geo::Grid> grid(eckit::geo::GridFactory::make_from_string(spec_str));
        EXPECT(grid->spec_str() == spec_str);

        const std::vector<const char*> names{ "GRIB1", "GRIB2" };
        for (const auto* name : names) {
            auto* sample = codes_grib_handle_new_from_samples(nullptr, name);
            EXPECT(sample != nullptr);

            auto* h = eccodes::geo::GribFromSpec::set(sample, grid->spec());
            EXPECT(h != nullptr);

            long valid = 0;
            set_string(h, "messageValidityChecks", "grid");
            CHECK(codes_get_long(h, "isMessageValid", &valid));
            EXPECT(valid == 1);

            long edition = 0;
            CHECK(codes_get_long(h, "edition", &edition));
            EXPECT(edition == 2);

            std::string gridType;
            get_string(h, "gridType", gridType);
            EXPECT(gridType == "space_view");

            // decoded back, the same grid (the parameters are as encoded)
            std::string gridSpec;
            get_string(h, "gridSpec", gridSpec);
            EXPECT(gridSpec == spec_str);

            codes_handle_delete(h);
        }
    }
}


int main(int argc, char* argv[])
{
    const char* ev_name = "ECCODES_ECKIT_GEO";
    const char* ev_val = getenv(ev_name);
    if (ev_val && atol(ev_val) != 0) {
        return eckit::testing::run_tests(argc, argv);
    }
    printf("%s: This test is disabled (env. variable %s is not set)", argv[0], ev_name);
    return 0;
}
