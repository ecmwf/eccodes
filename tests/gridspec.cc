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
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "eckit/geo/Figure.h"
#include "eckit/geo/Grid.h"
#include "eckit/geo/Point.h"
#include "eckit/spec/Custom.h"
#include "eckit/testing/Test.h"
#include "eckit/types/FloatCompare.h"

#include "eccodes/eccodes.h"
#include "eccodes/geo/GribFromSpec.h"
#include "eccodes/geo/GribToSpec.h"


#define CHECK(a) CODES_CHECK(a, nullptr)


using map_count_spec_t = std::map<size_t, std::string>;


// Directory holding the "gridspec/*.grib" test data, set from the first command-line argument
static std::string DATA_DIR = ".";


struct grib_file_t
{
    struct FileCloser
    {
        // Required, because fclose carries compiler attributes that are not compatible with std::unique_ptr's deleter type requirements
        void operator()(FILE* f) const noexcept
        {
            if (f != nullptr) {
                std::fclose(f);
            }
        }
    };

    std::unique_ptr<FILE, FileCloser> file;
    std::unique_ptr<codes_handle, decltype(&codes_handle_delete)> handle;

    grib_file_t(const std::string& path) : file(std::fopen((DATA_DIR + "/" + path).c_str(), "rb")), handle(nullptr, &codes_handle_delete)
    {
        ASSERT(file);
    }

    decltype(handle)& next()
    {
        int err = 0;
        handle.reset(codes_grib_handle_new_from_file(nullptr, file.get(), &err));
        ASSERT(err == CODES_SUCCESS || not handle);
        return handle;
    }
};


bool get_string(const grib_handle* h, const char* key, std::string& value)
{
    ASSERT(h);

    char buffer[10240];
    size_t length = sizeof(buffer);
    int err = codes_get_string(h, key, buffer, &length);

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


// ECC-2336: MessageIsValid checks that a "direction increment given" flag is set if, and only if,
// the corresponding direction increment is actually encoded (i.e. not missing).
// Messages produced from a grid spec can end up with the flags cleared while the increments are
// present (notably GRIB1, where resolutionAndComponentFlags is reset and the latitude/longitude
// increment accessors do not set the flag back). Re-align the flags with the encoded increments.
void repair_message(grib_handle* h)
{
    ASSERT(h != nullptr);

    std::string gridType;
    if (!get_string(h, "gridType", gridType)) {
        return;  // cannot determine the grid: nothing to do
    }

    // Reduced grids are not checked (the increments are driven by the pl array)
    long PLPresent = 0;
    if (codes_get_long(h, "PLPresent", &PLPresent) == CODES_SUCCESS && PLPresent == 1) {
        return;
    }

    long edition = 0;
    CHECK(codes_get_long(h, "edition", &edition));

    auto increment_given = [h](const char* key) -> long {
        if (codes_is_defined(h, key) == 0) {
            return 0;
        }
        int err = 0;
        int missing = codes_is_missing(h, key, &err);
        return (err == CODES_SUCCESS && missing == 1) ? 0 : 1;
    };

    auto set_flag = [h](const char* key, long value) {
        long current = 0;
        if (codes_is_defined(h, key) != 0 && codes_get_long(h, key, &current) == CODES_SUCCESS && current != value) {
            CHECK(codes_set_long(h, key, value));
        }
    };

    // HEALPix (GRIB2, grid definition template 3.150) encodes no increments at all
    if (gridType == "healpix") {
        set_flag("iDirectionIncrementGiven", 0);
        set_flag("jDirectionIncrementGiven", 0);
        return;
    }

    // Gaussian grids have no jDirectionIncrement: N (the number of parallels between a pole and
    // the equator) is used instead, so only iDirectionIncrement drives the flags
    const bool gaussian = gridType == "regular_gg" || gridType == "rotated_gg";

    const long i_given = increment_given("iDirectionIncrement");
    const long j_given = gaussian ? 0 : increment_given("jDirectionIncrement");

    if (edition == 1) {
        // A single bit (ijDirectionIncrementGiven) covers both directions:
        // iDirectionIncrementGiven and jDirectionIncrementGiven are aliases of it
        set_flag("ijDirectionIncrementGiven", gaussian ? i_given : (i_given && j_given ? 1 : 0));
        return;
    }

    // GRIB2: separate bits 3 and 4 of resolutionAndComponentFlags
    set_flag("iDirectionIncrementGiven", i_given);
    set_flag("jDirectionIncrementGiven", j_given);
}


bool grib_to_gridspec(const std::string& path, const map_count_spec_t& specs)
{
    int count = 0;
    for (grib_file_t file(path); file.next(); ++count) {
        if (auto it = specs.find(count);
            it != specs.end() && !it->second.empty()) {
            // long numberOfDataPoints = 0;
            // CHECK(codes_get_long(file.handle.get(), "numberOfDataPoints", &numberOfDataPoints));

            char buffer[10240];
            size_t length = sizeof(buffer);

            EXPECT(CODES_SUCCESS == codes_get_string(file.handle.get(), "gridSpec", buffer, &length));

            std::string gridSpec = buffer;

            // std::cout << "count=" << count << " '" << gridSpec << "'\t(calculated) == \n"
            //           << "count=" << count << " '" << it->second << "'\t(expected)\n"
            //           << std::endl;

            // cheap test
            if (gridSpec == it->second) {
                continue;
            }

            // expensive test
            std::unique_ptr<const eckit::geo::Grid> a(eckit::geo::GridFactory::make_from_string(it->second));
            std::unique_ptr<const eckit::geo::Grid> b(eckit::geo::GridFactory::make_from_string(gridSpec));
            ASSERT(a && b);

            EXPECT(*a == *b);
        }
    }

    return true;
}


// gridSpec -> GRIB (from sample) -> gridSpec, with first/last grid points [lat1, lon1, lat2, lon2] (in the grid frame)
void gridspec_to_grib(const char* sample, const std::string& gridSpec, const std::string& gridType,
                      const std::vector<double>& first_last, const std::string& gridSpecBack)
{
    std::unique_ptr<codes_handle, decltype(&codes_handle_delete)> h(
        codes_grib_handle_new_from_samples(nullptr, sample), &codes_handle_delete);
    ASSERT(h);

    set_string(h.get(), "gridSpec", gridSpec);

    std::string value;
    EXPECT(get_string(h.get(), "gridType", value) && value == gridType);

    size_t i = 0;
    for (const auto* key : { "latitudeOfFirstGridPointInDegrees", "longitudeOfFirstGridPointInDegrees",
                             "latitudeOfLastGridPointInDegrees", "longitudeOfLastGridPointInDegrees" }) {
        double x = 0;
        CHECK(codes_get_double(h.get(), key, &x));
        EXPECT(eckit::types::is_approximately_equal(x, first_last.at(i++), 1e-6));
    }

    EXPECT(get_string(h.get(), "gridSpec", value) && value == gridSpecBack);
}


CASE("gridType=healpix")
{
    const map_count_spec_t specs{
        { 0, R"({"grid":"H2"})" },
        { 1, R"({"grid":"H2","order":"nested"})" },
        { 2, R"({"grid":"H32"})" },
        { 3, R"({"grid":"H32","order":"nested"})" },
        { 4, R"({"grid":"H1024","order":"nested"})" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=healpix.grib", specs));
}


CASE("gridType=unstructured_grid")
{
    SECTION("icon")
    {
        const map_count_spec_t specs{
            { 0, R"({"grid":"icon-grid-0012-r02b04-g"})" },
        };

        EXPECT(grib_to_gridspec("gridspec/gridType=unstructured_grid,icon.grib", specs));
    }


    SECTION("orca")
    {
        const map_count_spec_t specs{
            { 0, R"({"grid":"eORCA1_T","uid":"16076978a048410747dd7c9876677b28"})" },
            { 1, R"({"grid":"eORCA1_T"})" },
            { 2, R"({"grid":"eORCA1_U"})" },
            { 3, R"({"grid":"eORCA1_U","uid":"7378487847e050559b82d0792374a705"})" },
            { 4, R"({"grid":"eORCA1_V","uid":"d9622b55f3120eafb3dbaf5c742bc56c"})" },
            { 5, R"({"grid":"eORCA1_V"})" },
        };

        EXPECT(grib_to_gridspec("gridspec/gridType=unstructured_grid,orca.grib", specs));
    }


    SECTION("orca (encode)")
    {
        auto* sample = codes_grib_handle_new_from_samples(nullptr, "GRIB2");
        EXPECT(sample != nullptr);

        auto* h = eccodes::geo::GribFromSpec::set(sample, ::eckit::spec::Custom{ { "grid", "ORCA2_T" } });
        EXPECT(h != nullptr);

        auto str = [&h](const char* key) {
            std::string value;
            ASSERT(get_string(h, key, value));
            return value;
        };

        EXPECT(str("gridType") == "unstructured_grid");
        EXPECT(str("unstructuredGridType") == "ORCA2");
        EXPECT(str("unstructuredGridSubtype") == "T");
        EXPECT(str("uuidOfHGrid") == "d5bde4f52ff3a9bea5629cd9ac514410");

        long numberOfDataPoints = 0;
        CHECK(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints));
        EXPECT(numberOfDataPoints == 149 * 182);

        codes_handle_delete(h);
    }
}


#if 0
CASE("gridType=lambert")
{
    const map_count_spec_t specs{
        { 0, "" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=lambert.grib", specs));
}
#endif


#if 0
CASE("gridType=lambert_azimuthal_equal_area")
{
    const map_count_spec_t specs{
        { 0, "" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=lambert_azimuthal_equal_area.grib", specs));
}
#endif


#if 0
CASE("gridType=mercator")
{
    const map_count_spec_t specs{
        { 0, "" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=mercator.grib", specs));
}
#endif


#if 0
CASE("gridType=polar_stereographic")
{
    const map_count_spec_t specs{
        { 0, "" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=polar_stereographic.grib", specs));
}
#endif


CASE("gridType=reduced_gg")
{
    SECTION("global")
    {
        const map_count_spec_t specs{
            { 0, R"({"grid":"O8"})" },
            { 1, R"({"grid":"O16"})" },
            { 2, R"({"grid":"O20"})" },
            { 3, R"({"grid":"N32"})" },
            { 4, R"({"grid":"N32"})" },
            { 5, R"({"grid":"O32"})" },
            { 6, R"({"grid":"O32"})" },
            { 7, R"({"grid":"N80"})" },
            { 8, R"({"grid":"N80"})" },
            { 9, R"({"grid":"O80"})" },
            { 10, R"({"grid":"N128","pl":[18,30,36,48,54,60,72,80,90,90,96,108,120,120,128,144,144,144,160,160,180,180,180,192,192,200,216,216,216,240,240,240,240,250,250,256,270,270,288,288,288,300,300,320,320,320,320,360,360,360,360,360,360,360,360,384,384,384,384,384,400,400,400,400,432,432,432,432,432,432,432,450,450,450,450,450,480,480,480,480,480,480,480,480,480,480,486,486,500,500,500,500,500,500,500,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,512,500,500,500,500,500,500,500,486,486,480,480,480,480,480,480,480,480,480,480,450,450,450,450,450,432,432,432,432,432,432,432,400,400,400,400,384,384,384,384,384,360,360,360,360,360,360,360,360,320,320,320,320,300,300,288,288,288,270,270,256,250,250,240,240,240,240,216,216,216,200,192,192,180,180,180,160,160,144,144,144,128,120,120,108,96,90,90,80,72,60,54,48,36,30,18]})" },  // N128 of a pl other than the classical
            { 11, R"({"grid":"N160"})" },
            { 12, R"({"grid":"N160"})" },
            { 13, "" },
            { 14, "" },
            { 15, R"({"grid":"N200"})" },
            { 16, R"({"grid":"N200"})" },
            { 17, R"({"grid":"N256"})" },
            { 18, "" },
            { 19, R"({"grid":"N320"})" },
            { 20, R"({"grid":"N320"})" },
            { 21, R"({"grid":"N320"})" },
            { 22, R"({"grid":"N400"})" },
            { 23, "" },
            { 24, R"({"grid":"O400"})" },
            { 25, R"({"grid":"O400"})" },
            { 26, "" },
            { 27, R"({"grid":"N640"})" },
            { 28, "" },
            { 29, R"({"grid":"N640"})" },
            { 30, R"({"grid":"N640"})" },
            { 31, R"({"grid":"N640"})" },
            { 32, R"({"grid":"O640"})" },
            { 33, "" },
            { 34, R"({"grid":"O640"})" },
            { 35, R"({"grid":"O1280"})" },
            { 36, "" },
            { 37, R"({"grid":"O1280"})" },
            { 38, R"({"grid":"O1280"})" },
            { 39, R"({"grid":"O1280"})" },
            { 40, R"({"grid":"O1280"})" },
            { 41, "" },
            { 42, "" },
            { 43, "" },
            { 44, "" },
            { 45, "" },
            { 46, "" },
            { 47, "" },
            { 48, "" },
            { 49, "" },
            { 50, "" },
            { 51, "" },
            { 52, "" },
            { 53, "" },
            { 54, "" },
            { 55, "" },
            { 56, "" },
            { 57, "" },
            { 58, "" },
            { 59, "" },
            { 60, "" },
            { 61, "" },
            { 62, "" },
            { 63, "" },
            { 64, "" },
            { 65, "" },
        };
        EXPECT(grib_to_gridspec("gridspec/gridType=reduced_gg.grib", specs));
    }


    SECTION("o2")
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
}


CASE("gridType=reduced_ll")
{
    SECTION("global")
    {
        const map_count_spec_t specs{
            { 0, "" },
        };

        EXPECT(grib_to_gridspec("gridspec/gridType=reduced_ll.grib", specs));
    }


    SECTION("custom")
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
}


CASE("gridType=reduced_rotated_gg")
{
    SECTION("GRIB to gridSpec")
    {
        const map_count_spec_t specs{
            { 0, R"({"grid":"N80","projection":{"south_pole":[30,30],"type":"rotation"}})" },
            { 1, R"({"grid":"N80"})" },
            { 2, R"({"grid":"O80","projection":{"south_pole":[30,30],"type":"rotation"}})" },
            { 3, R"({"grid":"O80"})" },
            { 4, R"({"area":[27.9625200060835,0,-13.9110027017923,40],"grid":"N320","projection":{"south_pole":[-40,-22],"type":"rotation"}})" },
        };

        EXPECT(grib_to_gridspec("gridspec/gridType=reduced_rotated_gg.grib", specs));
    }


    SECTION("gridSpec to GRIB")
    {
        const std::string spec = R"({"grid":"O80","projection":{"south_pole":[30,30],"type":"rotation"}})";
        gridspec_to_grib("reduced_gg_pl_80_grib2", spec, "reduced_rotated_gg", { 89.141519, 0, -89.141519, 358.928571 }, spec);
    }
}


CASE("gridType=regular_gg")
{
    const map_count_spec_t specs{
        { 0, "" },  // R"({"grid":"F48","area":[]})" },
        { 1, "" },  // R"({"grid":"F48","area":[]})" },
        { 2, "" },  // R"({"grid":"F60","area":[]})" },
        { 3, "" },  // R"({"grid":"F80","area":[]})" },
        { 4, "" },  // R"({"grid":"F80","area":[]})" },
        { 5, "" },  // R"({"grid":"F640","area":[]})" },
        { 6, "" },  // R"({"grid":"F2250","area":[]})" },
        { 7, R"({"grid":"F8"})" },
        { 8, R"({"grid":"F32"})" },
        { 9, R"({"grid":"F48"})" },
        { 10, R"({"grid":"F80"})" },
        { 11, R"({"grid":"F95","ni":384})" },  // Ni=384, not 4N
        { 12, R"({"grid":"F640"})" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=regular_gg.grib", specs));
}


CASE("gridType=regular_ll")
{
    SECTION("gridspec")
    {
        const map_count_spec_t specs{
            { 0, R"({"area":[1,0,0,1],"grid":[1,1]})" },
            { 1, R"({"area":[2,0,0,2],"grid":[2,2]})" },
            { 2, R"({"area":[1,0,0,1],"grid":[1,1]})" },
            { 3, R"({"area":[1,0,0,1],"grid":[0.5,0.5]})" },
            { 4, R"({"area":[1,0,0,1],"grid":[0.5,0.5]})" },
            { 5, R"({"area":[90,0,84,6],"grid":[2,2]})" },
            { 6, R"({"area":[3,0,0,3],"grid":[1,1]})" },
            { 7, R"({"grid":[10,10]})" },
            { 8, R"({"grid":[10,10]})" },
            { 9, R"({"grid":[9,9]})" },
            { 10, R"({"grid":[9,9]})" },
            { 11, R"({"grid":[9,9]})" },
            { 12, R"({"area":[69,-60,21,60],"grid":[3,3]})" },
            { 13, R"({"area":[19,6,-11,366],"grid":[5,5]})" },
            { 14, R"({"area":[72,-35,24,74],"grid":[1,1]})" },
            { 15, R"({"grid":[3,3]})" },
            { 16, R"({"area":[90,0,-78,360],"grid":[3,3]})" },
            { 17, R"({"area":[75,-65,15,65],"grid":[1,1]})" },
            { 18, R"({"area":[47.1,-12.9,33,8.1],"grid":[0.15,0.15]})" },
            { 19, R"({"area":[73.5,-27,33,45],"grid":[0.5,0.5]})" },
            { 20, R"({"grid":[2,4]})" },
            { 21, R"({"grid":[2,2]})" },
            { 22, R"({"grid":[2,2]})" },
            { 23, "" },  // jPointsAreConsecutive
            { 24, "" },  // jPointsAreConsecutive
            { 25, R"({"grid":[1.5,1.5]})" },
            { 26, R"({"grid":[1.40625098039216,0.462724935732648],"reference":[0,0.231362467866324]})" },
            { 27, R"({"grid":[1.25,0.833333333333333],"order":"i+j+"})" },
            { 28, R"({"area":[90,0,-78,360],"grid":[1,1]})" },
            { 29, R"({"grid":[1,1],"reference":[0.5,0.5]})" },
            { 30, R"({"grid":[1,1]})" },
            { 31, R"({"area":[73,-27,33,45],"grid":[0.2,0.2]})" },
            { 32, R"({"area":[73,-27,33,45],"grid":[0.1,0.1]})" },
            { 33, R"({"grid":[0.45,0.3],"order":"i+j+","reference":[0.225,0.15]})" },
            { 34, R"({"grid":[0.45,0.3],"order":"i+j+"})" },
            // { 35, R"({"area":[80.0390615702317,0.175781,-80.0390634297683,359.823707],"order":"i+j+","grid":[0.351562,0.234375]})" },
            // { 36, R"({"area":[80.0390615702317,0.175781,-80.0390634297683,359.823707],"order":"i+j+","grid":[0.351562,0.234375]})" },
            // { 37, R"({"area":[89.55,0,-90,360],"grid":[0.35,0.35]})" },
            // { 38, R"({"area":[90,-179.875,-90,180.125],"order":"i+j+","grid":[0.25,0.25]})" },
            { 39, R"({"grid":[0.1,0.1],"reference":[0.05,0.05]})" },
            { 40, R"({"grid":[0.00833333333333333,0.00833333333333333],"reference":[0.00416666666666667,0.00416666666666667]})" },
            { 41, R"({"area":[73,-27,33,45],"grid":[4,4]})" },
            { 42, R"({"area":[10,-0.5,-10,17.5],"grid":[0.5,0.5]})" },
            // { 43, R"({"area":[90,-177.5,-90,182.5],"grid":[5,5]})" },
            { 44, R"({"grid":[1.875,1.25],"order":"i+j+","reference":[0.9375,0.625]})" },
            { 45, R"({"grid":[1.875,1.25],"order":"i+j+","reference":[0,0.625]})" },
            { 46, R"({"grid":[1.875,1.25],"order":"i+j+","reference":[0.9375,0]})" },
            { 47, R"({"grid":[1.25,0.833333333333333],"order":"i+j+","reference":[0.625,0.416666666666667]})" },
            { 48, R"({"grid":[0.5625,0.375],"order":"i+j+","reference":[0.28125,0.1875]})" },

            { 50, R"({"area":[20,20,17,24],"grid":[1,1]})" },
            { 51, R"({"area":[20,20,17,24],"grid":[1,1],"order":"i-j-"})" },
            { 52, R"({"area":[20,20,17,24],"grid":[1,1],"order":"i+j+"})" },
        };

        EXPECT(grib_to_gridspec("gridspec/gridType=regular_ll.grib", specs));
    }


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
            if (valid != 1) {
                std::cerr << "Message is not valid, attempting to repair..." << std::endl;
                repair_message(h);
                CHECK(codes_get_long(h, "isMessageValid", &valid));
                EXPECT(valid == 1);
            }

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
        grib_file_t file("gridspec/gridType=regular_ll,isECMWFPostGRIB2MigrationMessage=1.grib");
        ASSERT(file.next());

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
        grib_file_t file("gridspec/gridType=regular_ll,scanningMode=96.grib");
        ASSERT(file.next());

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


CASE("gridType=rotated_gg")
{
    SECTION("GRIB to gridSpec")
    {
        const map_count_spec_t specs{
            { 0, R"({"grid":"F48","projection":{"south_pole":[30,30],"type":"rotation"}})" },
            { 1, R"({"grid":"F48"})" },
            { 2, R"({"grid":"F80"})" },
            { 3, R"({"grid":"F80","projection":{"south_pole":[30,30],"type":"rotation"}})" },
        };

        EXPECT(grib_to_gridspec("gridspec/gridType=rotated_gg.grib", specs));
    }


    SECTION("gridSpec to GRIB")
    {
        const std::string spec = R"({"grid":"F48","projection":{"south_pole":[30,30],"type":"rotation"}})";
        gridspec_to_grib("regular_gg_sfc_grib2", spec, "rotated_gg", { 88.572169, 0, -88.572169, 358.125 }, spec);
    }


    SECTION("coordinates")
    {
        // first points of the first message (F48, south pole at [30,30])
        const std::vector<::eckit::geo::PointLonLat> points_ref{
            { -150.00000000000000, -28.57216851400726 },
            { -150.05319064425672, -28.57292230625801 },
            { -150.10632666115495, -28.57518290821670 },
            { -150.15935347266884, -28.57894799620847 },
            { -150.21221659941676, -28.58421369979395 },
            { -150.26486170993135, -28.59097460529629 },
            { -150.31723466986631, -28.59922376073626 },
            { -150.36928159111906, -28.60895268217335 },
            { -150.42094888084813, -28.62015136144922 },
            { -150.47218329036292, -28.63280827532991 },
        };

        grib_file_t file("gridspec/gridType=rotated_gg.grib");
        ASSERT(file.next());

        std::unique_ptr<const ::eckit::geo::Grid> grid(
            ::eckit::geo::GridFactory::build(eccodes::geo::GribToSpec(file.handle.get())));
        ASSERT(grid);

        const auto points = grid->to_points();
        for (size_t i = 0; i < points_ref.size(); ++i) {
            EXPECT(::eckit::geo::points_equal(points[i], points_ref[i], 1e-6));
        }
    }
}


CASE("gridType=rotated_ll")
{
    SECTION("GRIB to gridSpec")
    {
        // south pole at [0,-90] is not a rotation
        const map_count_spec_t specs{
            { 0, R"({"area":[90,0,-78,360],"grid":[3,3]})" },
            { 1, R"({"area":[69,-60,21,60],"grid":[3,3]})" },
            { 2, R"({"area":[90,0,-78,360],"grid":[3,3],"projection":{"south_pole":[30,30],"type":"rotation"}})" },
            { 3, R"({"area":[69,-60,21,60],"grid":[3,3],"projection":{"south_pole":[30,30],"type":"rotation"}})" },
            { 4, R"({"area":[5.5,-3.8,-8.5,7.7],"grid":[0.02,0.02],"order":"i+j+","projection":{"south_pole":[10,-47],"type":"rotation"}})" },
            { 5, R"({"grid":[3,3]})" },
            { 6, R"({"grid":[3,3],"projection":{"south_pole":[30,30],"type":"rotation"}})" },
        };

        EXPECT(grib_to_gridspec("gridspec/gridType=rotated_ll.grib", specs));
    }


    SECTION("gridSpec to GRIB")
    {
        const std::string spec = R"({"area":[26.65,5.75,-13.25,30.45],"grid":[0.1,0.1],"projection":{"south_pole":[320,-22],"type":"rotation"}})";
        gridspec_to_grib("regular_ll_sfc_grib2", spec, "rotated_ll", { 26.65, 5.75, -13.25, 30.45 },
                         R"({"area":[26.65,5.75,-13.25,30.45],"grid":[0.1,0.1],"projection":{"south_pole":[320,-22],"type":"rotation"},"reference":[0.05,0.05]})");
    }
}


CASE("gridType=sh")
{
    const map_count_spec_t specs{
        { 0, R"({"grid":"T19"})" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=sh.grib", specs));
}


CASE("shapeOfTheEarth")
{
    // GRIB2 Code table 3.2 (shape of the reference system) round trip:
    //   gridSpec (with a figure) -> GRIB -> gridSpec, entirely in memory

    struct test_t
    {
        const std::string figure;    // gridSpec "figure" value, empty for none (the default figure)
        const long shapeOfTheEarth;  // as encoded from the gridSpec above
        const std::string back;      // gridSpec "figure" value, as decoded back from the GRIB
        const double a;              // eckit::geo::Figure built back from the GRIB
        const double b;
        const long shapeOfTheEarth_back;  // as re-encoded from the gridSpec decoded back
    };

    // NOTE: figures "earth" (shapeOfTheEarth=6) and "grib1" (shapeOfTheEarth=0) are both default; "grib1" is not reachable from a gridSpec
    for (const auto& test : std::vector<test_t>{
             { R"("grib1")", 6, "", 6371229., 6371229., 6 },
             { R"({"r":6000000})", 1, R"({"r":6000000})", 6000000., 6000000., 1 },
             { R"("iau1965")", 2, R"("iau1965")", 6378160., 6356775., 2 },
             { R"({"a":6378137,"b":6356752})", 7, R"({"a":6378137,"b":6356752})", 6378137., 6356752., 7 },
             { R"("grs80")", 4, R"("grs80")", 6378137., 6356752.314140, 4 },
             { R"("wgs84")", 5, R"("wgs84")", 6378137., 6356752.314245, 5 },
             { "", 6, "", 6371229., 6371229., 6 },
             { R"("wgs84_sphere")", 8, R"("wgs84_sphere")", 6371200., 6371200., 8 },
             { R"("sun")", 11, R"("sun")", 695990000., 695990000., 11 },
         }) {
        auto gridspec_with = [](const std::string& figure) {
            return figure.empty() ? R"({"area":[60,0,0,30],"grid":[2,2]})"
                                  : R"({"area":[60,0,0,30],"figure":)" + figure + R"(,"grid":[2,2]})";
        };

        auto figure_spec = [](const std::string& figure) {
            return R"({"figure":)" + (figure.empty() ? R"("earth")" : figure) + "}";
        };

        const auto user = gridspec_with(test.figure);

        std::unique_ptr<codes_handle, decltype(&codes_handle_delete)> h(
            codes_grib_handle_new_from_samples(nullptr, "regular_ll_sfc_grib2"), &codes_handle_delete);
        ASSERT(h);

        set_string(h.get(), "gridSpec", user);

        long shapeOfTheEarth = -1;
        ASSERT(CODES_SUCCESS == codes_get_long(h.get(), "shapeOfTheEarth", &shapeOfTheEarth));

        EXPECT_EQUAL(shapeOfTheEarth, test.shapeOfTheEarth);

        // the figure is only part of the gridSpec if it isn't a default figure
        std::string gridSpec;
        EXPECT(get_string(h.get(), "gridSpec", gridSpec));
        EXPECT_EQUAL(gridSpec, gridspec_with(test.back));

        // the decoded gridSpec builds a grid carrying that same figure...
        std::unique_ptr<const ::eckit::geo::Grid> grid(::eckit::geo::GridFactory::make_from_string(gridSpec));
        ASSERT(grid);

        std::unique_ptr<const ::eckit::spec::Custom> spec(grid->figure().spec());
        EXPECT_EQUAL(spec->str(), figure_spec(test.back));

        EXPECT(::eckit::types::is_approximately_equal(grid->figure().a(), test.a));
        EXPECT(::eckit::types::is_approximately_equal(grid->figure().b(), test.b));

        // ...which re-encodes to the same shape of the reference system
        std::unique_ptr<codes_handle, decltype(&codes_handle_delete)> h2(
            codes_grib_handle_new_from_samples(nullptr, "regular_ll_sfc_grib2"), &codes_handle_delete);
        ASSERT(h2);

        set_string(h2.get(), "gridSpec", grid->spec_str());

        long shapeOfTheEarth2 = -1;
        ASSERT(CODES_SUCCESS == codes_get_long(h2.get(), "shapeOfTheEarth", &shapeOfTheEarth2));

        EXPECT_EQUAL(shapeOfTheEarth2, test.shapeOfTheEarth_back);
    }
}


CASE("figure")
{
    struct test_t
    {
        const std::string path;
        const std::vector<std::pair<size_t, std::string>> figures;  // [(count, figure), (count, figure), ...]
    };

    for (const auto& test : std::vector<test_t>{
             { "gridType=healpix.grib", { { 4, R"("grib1")" }, { 1, R"("earth")" } } },
             { "gridType=reduced_gg,N320.area.grib", { { 1, R"("earth")" } } },
             { "gridType=reduced_ll.grib", { { 4, R"("grib1")" } } },
             { "gridType=reduced_rotated_gg.grib", { { 5, R"("grib1")" } } },
             { "gridType=regular_gg.grib", { { 7, R"("grib1")" }, { 1, R"("earth")" }, { 5, R"("grib1")" } } },
             { "gridType=regular_ll,isECMWFPostGRIB2MigrationMessage=1.grib", { { 1, R"("grib1")" } } },
             { "gridType=regular_ll,scanningMode=96.grib", { { 1, R"("earth")" } } },
             { "gridType=regular_ll.grib", { { 2, R"("grib1")" }, { 1, R"("earth")" }, { 1, R"("grib1")" }, { 1, R"("earth")" }, { 1, R"("grib1")" }, { 1, R"("earth")" }, { 1, R"("grib1")" }, { 1, R"("earth")" }, { 2, R"("grib1")" }, { 1, R"("earth")" }, { 2, R"("grib1")" }, { 1, R"("earth")" }, { 7, R"("grib1")" }, { 1, R"("earth")" }, { 2, R"("grib1")" }, { 1, R"("earth")" }, { 1, R"("grib1")" }, { 1, R"("earth")" }, { 7, R"("grib1")" }, { 2, R"("earth")" }, { 5, R"("grib1")" }, { 1, R"("earth")" }, { 1, R"("grib1")" }, { 3, R"({"R":6371229})" }, { 1, R"("earth")" }, { 2, R"({"R":6371229})" }, { 3, R"("grib1")" } } },
             { "gridType=rotated_gg.grib", { { 4, R"("grib1")" } } },
             { "gridType=sh.grib", { { 1, R"("grib1")" } } },
             { "gridType=unstructured_grid,icon.grib", { { 1, R"("earth")" } } },
             { "gridType=unstructured_grid,orca.grib", { { 6, R"("earth")" } } },
         }) {
        std::vector<std::string> figures;
        for (const auto& [n, figure] : test.figures) {
            figures.insert(figures.end(), n, figure);
        }

        size_t count = 0;
        for (grib_file_t file("gridspec/" + test.path); file.next(); ++count) {
            ASSERT(count < figures.size());
            auto* h = file.handle.get();

            std::unique_ptr<const ::eckit::geo::Figure> expected(
                ::eckit::geo::FigureFactory::make_from_string(R"({"figure":)" + figures[count] + "}"));
            ASSERT(expected);

            // the figure, as decoded from the GRIB
            long edition = 0;
            CHECK(codes_get_long(h, "edition", &edition));

            eccodes::geo::GribToSpec spec(h);
            EXPECT(spec.has("figure"));

            std::unique_ptr<const ::eckit::geo::Figure> figure(::eckit::geo::FigureFactory::build(spec));
            ASSERT(figure);

            EXPECT(*figure == *expected);
            EXPECT(edition == 2 || figure->is_default());

            // the figure, as part of the gridSpec (only if not a default figure)
            std::string gridSpec;
            EXPECT(get_string(h, "gridSpec", gridSpec));

            const bool has_figure = gridSpec.find(R"("figure":)") != std::string::npos;
            EXPECT(has_figure == !expected->is_default());

            if (has_figure) {
                std::unique_ptr<const ::eckit::geo::Grid> grid(::eckit::geo::GridFactory::make_from_string(gridSpec));
                ASSERT(grid);

                EXPECT(grid->figure() == *expected);
            }
        }

        EXPECT_EQUAL(count, figures.size());
    }
}


#if 0
CASE("gridType=space_view")
{
    const map_count_spec_t specs{
        { 0, "" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=space_view.grib", specs));
}
#endif


#if 0
CASE("gridType=transverse_mercator")
{
    const map_count_spec_t specs{
        { 0, "" },
    };

    EXPECT(grib_to_gridspec("gridspec/gridType=transverse_mercator.grib", specs));
}
#endif


int main(int argc, char* argv[])
{
    const auto* ev_name = "ECCODES_ECKIT_GEO";
    const auto* ev_val = getenv(ev_name);
    if (ev_val != nullptr && atol(ev_val) != 0) {
        // Usage: gridspec [<test-data-directory>]
        if (argc > 1) {
            DATA_DIR = argv[1];
            argc = 1;  // consume it, the rest is for eckit's test runner
        }

        return eckit::testing::run_tests(argc, argv);
    }

    std::printf("%s: This test is disabled (env. variable %s is not set)", argv[0], ev_name);
    return 0;
}
