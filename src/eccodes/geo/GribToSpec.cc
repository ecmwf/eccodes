/*
 * (C) Copyright 2024- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities
 * granted to it by virtue of its status as an intergovernmental organisation nor
 * does it submit to any jurisdiction.
 */


#include "eccodes/geo/GribToSpec.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <memory>
#include <numeric>
#include <ostream>
#include <sstream>
#include <tuple>
#include <vector>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Figure.h"
#include "eckit/geo/Point.h"
#include "eckit/geo/PointLonLat.h"
#include "eckit/geo/Projection.h"
#include "eckit/geo/util/mutex.h"
#include "eckit/log/JSON.h"
#include "eckit/spec/Custom.h"
#include "eckit/types/FloatCompare.h"
#include "eckit/types/Fraction.h"
#include "eckit/utils/SafeCasts.h"

#include "eccodes/geo/eckit.h"
#include "eccodes/grib_api_internal.h"


namespace eckit::geo::util
{
const std::vector<double>& gaussian_latitudes(size_t N, bool increasing);
}


namespace eccodes::geo
{


namespace
{


// A message, of its keys of known wrongly encoded messages fixed (by md5GridSection, see GribToSpec::fixes_), so that
// the processing of keys (e.g. snapping to a grid, or the scanning of projected grids) starts from the fixed values
class Message
{
public:
    Message(codes_handle* h, const GribToSpec::cache_type* fixes = nullptr) :
        h_(h), fixes_(fixes) {}

    operator codes_handle*() const { return h_; }

    int get_double(const char* key, double* value) const
    {
        if (fixes_ != nullptr) {
            if (auto it = fixes_->find(key); it != fixes_->end() && std::holds_alternative<double>(it->second)) {
                *value = std::get<double>(it->second);
                return CODES_SUCCESS;
            }
        }
        return codes_get_double(h_, key, value);
    }

    int get_long(const char* key, long* value) const
    {
        if (fixes_ != nullptr) {
            if (auto it = fixes_->find(key); it != fixes_->end() && std::holds_alternative<long>(it->second)) {
                *value = std::get<long>(it->second);
                return CODES_SUCCESS;
            }
        }
        return codes_get_long(h_, key, value);
    }

private:
    codes_handle* h_;
    const GribToSpec::cache_type* fixes_;
};


struct Condition
{
    Condition() = default;

    Condition(const Condition&) = delete;
    Condition(Condition&&) = delete;
    Condition& operator=(const Condition&) = delete;
    Condition& operator=(Condition&&) = delete;

    virtual ~Condition() = default;
    virtual bool eval(codes_handle*) const = 0;
};


template <class T>
struct ConditionT : Condition
{
    const char* key_;
    T value_;
    bool eval(codes_handle* /*unused*/) const override;

public:
    ConditionT(const char* key, const T& value) :
        key_(key), value_(value) {}
};


template <>
bool ConditionT<long>::eval(codes_handle* h) const
{
    ASSERT(h != nullptr);

    long value = 0;
    int err = codes_get_long(h, key_, &value);

    if (err == CODES_NOT_FOUND) {
        return false;
    }

    CHECK_ERROR(err, key_);
    return value_ == value;
}


// Not used, but could be useful for future extensions
//
// template <>
// bool ConditionT<double>::eval(codes_handle* h) const
// {
//     ASSERT(h != nullptr);
//
//     double value = 0;
//     int err      = codes_get_double(h, key_, &value);
//
//     if (err == CODES_NOT_FOUND) {
//         return false;
//     }
//
//     CHECK_ERROR(err, key_);
//     return value_ == value;  // Want an epsilon?
// }


template <>
bool ConditionT<std::string>::eval(codes_handle* h) const
{
    ASSERT(h != nullptr);

    char buffer[10240];
    size_t size = sizeof(buffer);
    int err = codes_get_string(h, key_, buffer, &size);

    if (err == CODES_NOT_FOUND) {
        return false;
    }

    CHECK_ERROR(err, key_);
    return value_ == buffer;
}


struct ConditionOR : Condition
{
    const std::unique_ptr<const Condition> left_;
    const std::unique_ptr<const Condition> right_;
    bool eval(codes_handle* h) const override { return left_->eval(h) || right_->eval(h); }

    ConditionOR(const Condition* left, const Condition* right) :
        left_(left), right_(right) {}
};


struct ConditionAND : Condition
{
    const std::unique_ptr<const Condition> left_;
    const std::unique_ptr<const Condition> right_;
    bool eval(codes_handle* h) const override { return left_->eval(h) && right_->eval(h); }

    ConditionAND(const Condition* left, const Condition* right) :
        left_(left), right_(right) {}
};


/*
class ConditionNOT : public Condition {
    const Condition* c_;
    bool eval(codes_handle* h) const  override { return !c_->eval(h); }
    ~ConditionNOT() override {
        delete c_;
    }

public:
    ConditionNOT(const Condition* c) : c_(c) {}
};
*/


void wrongly_encoded_grib_error(const std::string& msg)
{
    grib_context_log(nullptr, GRIB_LOG_ERROR, "%s", msg.c_str());
    throw eckit::geo::exception::GridError(msg, Here());
}


void wrongly_encoded_grib(const std::string& msg)
{
    static const bool do_abort = codes_getenv("ECCODES_GRIB_GEO_STRICT") != nullptr;
    if (do_abort) {
        wrongly_encoded_grib_error(msg);
    }

    grib_context_log(nullptr, GRIB_LOG_WARNING, "%s", msg.c_str());
}


template <class T>
Condition* is(const char* key, const T& value)
{
    return new ConditionT<T>(key, value);
}


Condition* is(const char* key, const char* value)
{
    return new ConditionT<std::string>(key, value);
}


Condition* _and(const Condition* left, const Condition* right)
{
    return new ConditionAND(left, right);
}


Condition* _or(const Condition* left, const Condition* right)
{
    return new ConditionOR(left, right);
}


/*
 Condition *_not(const Condition *c) {
    return new ConditionNOT(c);
}
*/


Condition* is_regular_gaussian()
{
    return _or(is("gridType", "regular_gg"), is("gridType", "rotated_gg"));
}


Condition* is_gaussian()
{
    const auto* key = "gridType";
    return _or(is(key, "reduced_gg"),
               _or(is(key, "regular_gg"),
                   _or(is(key, "reduced_rotated_gg"),
                       _or(is(key, "regular_rotated_gg"),
                           _or(is(key, "rotated_gg"),
                               _or(is(key, "reduced_stretched_gg"),
                                   _or(is(key, "regular_stretched_gg"),
                                       _or(is(key, "reduced_stretched_rotated_gg"),
                                           _or(is(key, "regular_stretched_rotated_gg"),
                                               _or(is(key, "stretched_gg"), is(key, "stretched_rotated_gg")))))))))));
}


/// @brief eckit::geo::figure name for a Code table 3.2 (shape of the reference system) entry, if known
bool get_figure(codes_handle* h, std::string& value)
{
    static const std::map<long, std::string> NAMED{
        { 0, "grib1" },         // sphere, R = 6 367 470 m
        { 2, "iau1965" },       // oblate spheroid, IAU 1965
        { 4, "grs80" },         // oblate spheroid, IAG-GRS80
        { 5, "wgs84" },         // oblate spheroid, WGS-84
        { 6, "earth" },         // sphere, R = 6 371 229 m
        { 8, "wgs84_sphere" },  // sphere, R = 6 371 200 m, WGS-84 datum
        { 11, "sun" },          // Sun, R = 695 990 000 m
    };

    long code = 0;
    if (codes_get_long(h, "shapeOfTheEarth", &code) != CODES_SUCCESS) {
        value = "earth";
    }
    else if (long oblate = 0; code == 0 && codes_get_long(h, "earthIsOblate", &oblate) == CODES_SUCCESS && oblate != 0) {
        value = "iau1965";  // GRIB1 oblate spheroid (resolution and component flags)
    }
    else if (code == 1) {
        double R = 0;
        ASSERT(CODES_SUCCESS == codes_get_double(h, "radiusInMetres", &R));
        value = eckit::spec::Custom{ { "R", R } }.str();
    }
    else if (code == 3 || code == 7 || code == 9) {
        double a = 0;
        double b = 0;
        ASSERT(CODES_SUCCESS == codes_get_double(h, "earthMajorAxisInMetres", &a));
        ASSERT(CODES_SUCCESS == codes_get_double(h, "earthMinorAxisInMetres", &b));
        value = eckit::spec::Custom{ { "a", a }, { "b", b } }.str();
    }
    else if (auto it = NAMED.find(code); it != NAMED.end()) {
        value = it->second;
    }
    else {
        return false;
    }

    return true;
}


const char* get_key(const std::string& name, codes_handle* h)
{
    struct P
    {
        const std::string name;
        const char* key;
        const std::unique_ptr<const Condition> condition;
        P(const std::string& _name, const char* _key, const Condition* _condition = nullptr) :
            name(_name), key(_key), condition(_condition) {}
    };

    static const std::initializer_list<P> mappings{
        { "type", "gridType" },

        { "west_east_increment", "iDirectionIncrementInDegrees_fix_for_periodic_regular_grids",
          is("gridType", "regular_ll") },
        { "west_east_increment", "iDirectionIncrementInDegrees" },
        { "south_north_increment", "jDirectionIncrementInDegrees" },

        { "west", "west_fix_for_regular_ll", _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
        { "east", "east_fix_for_regular_ll", _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
        { "south", "south_fix_for_regular_ll", _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
        { "north", "north_fix_for_regular_ll", _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
        { "south", "south_fix_for_regular_ll", is("gridType", "reduced_ll") },
        { "north", "north_fix_for_regular_ll", is("gridType", "reduced_ll") },

        { "west", "longitudeOfLastGridPointInDegrees_fix_for_regular_gaussian_grids",
          _and(is("iScansNegatively", 1L), is_regular_gaussian()) },
        { "east", "longitudeOfFirstGridPointInDegrees_fix_for_regular_gaussian_grids",
          _and(is("iScansNegatively", 1L), is_regular_gaussian()) },
        { "west", "longitudeOfLastGridPointInDegrees", is("iScansNegatively", 1L) },
        { "east", "longitudeOfFirstGridPointInDegrees", is("iScansNegatively", 1L) },
        { "west", "longitudeOfFirstGridPointInDegrees_fix_for_regular_gaussian_grids", is_regular_gaussian() },
        { "east", "longitudeOfLastGridPointInDegrees_fix_for_regular_gaussian_grids", is_regular_gaussian() },
        { "west", "longitudeOfFirstGridPointInDegrees" },
        { "east", "longitudeOfLastGridPointInDegrees_fix_for_global_reduced_grids",
          _or(is("gridType", "reduced_gg"), is("gridType", "reduced_rotated_gg")) },
        { "east", "longitudeOfLastGridPointInDegrees" },

        { "north", "latitudeOfFirstGridPointInDegrees_fix_for_gaussian_grids",
          _and(is("scanningMode", 0L), is_gaussian()) },
        { "south", "latitudeOfLastGridPointInDegrees_fix_for_gaussian_grids",
          _and(is("scanningMode", 0L), is_gaussian()) },
        { "north", "latitudeOfLastGridPointInDegrees_fix_for_gaussian_grids",
          _and(is("scanningMode", 1L), is_gaussian()) },
        { "south", "latitudeOfFirstGridPointInDegrees_fix_for_gaussian_grids",
          _and(is("scanningMode", 1L), is_gaussian()) },

        { "north", "latitudeOfLastGridPointInDegrees", is("jScansPositively", 1L) },
        { "south", "latitudeOfFirstGridPointInDegrees", is("jScansPositively", 1L) },
        { "north", "latitudeOfFirstGridPointInDegrees", is("scanningMode", 0L) },
        { "south", "latitudeOfLastGridPointInDegrees", is("scanningMode", 0L) },

        { "north", "latitudeOfLastGridPointInDegrees", is("jScansPositively", 1L) },
        { "south", "latitudeOfFirstGridPointInDegrees", is("jScansPositively", 1L) },
        { "north", "latitudeOfFirstGridPointInDegrees" },
        { "south", "latitudeOfLastGridPointInDegrees" },

        { "reference_lat", "latitudeOfFirstGridPointInDegrees" },
        { "reference_lon", "longitudeOfFirstGridPointInDegrees" },

        { "truncation", "pentagonalResolutionParameterJ" },  // Assumes triangular truncation
        { "truncation_subset", "subSetJ" },                  // Assumes triangular truncation
        { "accuracy", "bitsPerValue" },

        { "south_pole_latitude", "latitudeOfSouthernPoleInDegrees" },
        { "south_pole_longitude", "longitudeOfSouthernPoleInDegrees" },
        { "south_pole_rotation_angle", "angleOfRotationInDegrees" },
        { "rotation_angle", "angleOfRotationInDegrees" },

        { "proj", "projTargetString" },
        { "projSource", "projSourceString" },

        { "first_lat",
          "latitudeOfFirstGridPointInDegrees" },
        { "first_lon",
          "longitudeOfFirstGridPointInDegrees" },

        { "radius", "radiusInMetres" },
        { "semi_major_axis", "earthMajorAxisInMetres" },
        { "semi_minor_axis", "earthMinorAxisInMetres" },

        { "lat_0",
          "LaDInDegrees",
          _or(is("gridType", "lambert"), is("gridType", "lambert_lam")) },
        { "lon_0",
          "LoVInDegrees",
          _or(is("gridType", "lambert"), is("gridType", "lambert_lam")) },
        { "lat_1",
          "Latin1InDegrees",
          _or(is("gridType", "albers"), _or(is("gridType", "lambert"), is("gridType", "lambert_lam"))) },
        { "lat_2",
          "Latin2InDegrees",
          _or(is("gridType", "albers"), _or(is("gridType", "lambert"), is("gridType", "lambert_lam"))) },

        // This will be just called for has()
        {
            "gridded",
            "Nx",
            _or(_or(_or(is("gridType", "polar_stereographic"), is("gridType", "lambert_azimuthal_equal_area")),
                    is("gridType", "lambert")),
                is("gridType", "space_view")),
        },
        {
            "gridded",
            "Ni",
            is("gridType", "triangular_grid"),
        },
        {
            "gridded",
            "numberOfGridInReference" /*just a dummy*/,
            is("gridType", "unstructured_grid"),
        },
        { "gridded", "numberOfPointsAlongAMeridian" },  // Is that always true?
        { "gridded_regular_ll", "Ni", _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
        { "gridded_named", "gridName" },

        { "grid", "gridName",
          _or(_or(_or(_or(is("gridType", "regular_gg"), is("gridType", "reduced_gg")), is("gridType", "rotated_gg")),
                  is("gridType", "reduced_rotated_gg")),
              is("gridType", "unstructured_grid")) },

        { "spectral", "pentagonalResolutionParameterJ" },

        { "uid", "uuidOfHGrid", is("gridType", "unstructured_grid") },
        { "order", "orderingConvention", is("gridType", "healpix") },

        /// FIXME: Find something that does no clash
        { "reduced", "numberOfParallelsBetweenAPoleAndTheEquator", is("isOctahedral", 0L) },
        { "regular", "N", is("gridType", "regular_gg") },
        { "ni", "ni_fix_for_regular_gaussian_grids", _or(is("gridType", "regular_gg"), is("gridType", "rotated_gg")) },
        { "octahedral", "numberOfParallelsBetweenAPoleAndTheEquator", is("isOctahedral", 1L) },

        /// TODO: is that a good idea?
        { "param", "paramId" },
        { "statistics", "" },  // (avoid ecCodes error "statistics: Function not yet implemented")
        { "name", "" },        // of the grid, not the parameter's (the message's "name")
    };

    for (const auto& m : mappings) {
        if (name == m.name) {
            if (!m.condition || m.condition->eval(h)) {
                return m.key;
            }
        }
    }

    const auto* key = name.c_str();
    return key;
}


double get_double(const Message& h, const char* key)
{
    double value = 0;
    CHECK_CALL(h.get_double(key, &value));
    return value;
}


long get_long(const Message& h, const char* key)
{
    long value = 0;
    CHECK_CALL(h.get_long(key, &value));
    return value;
}


std::string get_string(codes_handle* h, const char* key)
{
    if (codes_is_defined(h, key) != 0) {
        char buffer[64] = {
            0,
        };
        size_t size = sizeof(buffer);

        CHECK_CALL(codes_get_string(h, key, buffer, &size));
        ASSERT(size < sizeof(buffer) - 1);

        if (std::strcmp(buffer, "MISSING") != 0) {
            return buffer;
        }
    }

    return "";
}


bool get_bool(const Message& h, const char* key)
{
    long l = 0;
    CHECK_CALL(h.get_long(key, &l));

    return l != 0;
}


template <typename T>
struct ProcessingT
{
    using fun_t = std::function<bool(const Message&, T&)>;
    fun_t fun_;
    explicit ProcessingT(fun_t&& fun) :
        fun_(fun) {}
    ~ProcessingT() = default;
    ProcessingT(const ProcessingT&) = delete;
    ProcessingT(ProcessingT&&) = delete;
    void operator=(const ProcessingT&) = delete;
    void operator=(ProcessingT&&) = delete;
    bool eval(const Message& h, T& v) const { return fun_(h, v); }
};


bool codes_is_well_defined(codes_handle* h, const char* key)
{
    int err = CODES_SUCCESS;
    return (codes_is_defined(h, key) != 0) && (codes_is_missing(h, key, &err) == 0) && (err == CODES_SUCCESS);
}


ProcessingT<double>* angular_precision()
{
    return new ProcessingT<double>([](codes_handle* h, double& value) {
        // the unit of the angles, of a basic angle and its subdivisions (as the g2grid accessor: a basic angle 0 is 1, and
        // subdivisions missing or 0 are of the edition, so basicAngle=1/subdivisions=1000000 is the GRIB2 default); angles
        // are rounded to it (exact if it divides them)
        if (codes_is_defined(h, "basicAngleOfTheInitialProductionDomain") != 0 &&
            codes_is_defined(h, "subdivisionsOfBasicAngle") != 0) {
            long basic = 0;
            CHECK_CALL(codes_get_long(h, "basicAngleOfTheInitialProductionDomain", &basic));

            long subdivisions = 0;
            if (int err = 0; codes_is_missing(h, "subdivisionsOfBasicAngle", &err) == 0 && err == CODES_SUCCESS) {
                CHECK_CALL(codes_get_long(h, "subdivisionsOfBasicAngle", &subdivisions));
            }

            if (subdivisions > 0) {
                value = static_cast<double>(basic > 0 ? basic : 1) / static_cast<double>(subdivisions);
                return true;
            }

            if (basic > 1) {
                long angleSubdivisions = 0;
                CHECK_CALL(codes_get_long(h, "angleSubdivisions", &angleSubdivisions));
                value = angleSubdivisions > 0 ? static_cast<double>(basic) / static_cast<double>(angleSubdivisions) : 0.;
                return true;
            }
        }

        // the unit of the edition (0 if unknown)
        long angleSubdivisions = 0;
        CHECK_CALL(codes_get_long(h, "angleSubdivisions", &angleSubdivisions));

        value = angleSubdivisions > 0 ? 1. / static_cast<double>(angleSubdivisions) : 0.;
        return true;
    });
}


// Gaussian latitudes (and longitudes) are matched to the angular precision, but at least to a millidegree, as by the
// ecCodes Gaussian iterators (GRIB2 messages converted from GRIB1 keep the millidegrees)
double gaussian_precision(codes_handle* h)
{
    double eps = 0.;
    ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps));
    return std::max(eps, 1e-3);
}


ProcessingT<double>* longitudeOfLastGridPointInDegrees_fix_for_global_reduced_grids()
{
    return new ProcessingT<double>([](const Message& h, double& Lon2) {
        Lon2 = 0;
        CHECK_CALL(h.get_double("longitudeOfLastGridPointInDegrees", &Lon2));

        if (codes_is_defined(h, "pl") != 0) {
            double Lon1 = 0;
            CHECK_CALL(h.get_double("longitudeOfFirstGridPointInDegrees", &Lon1));

            if (eckit::types::is_approximately_equal<double>(Lon1, 0)) {
                // get pl array maximum and sum
                // if sum equals values size the grid must be global
                size_t plSize = 0;
                CHECK_CALL(codes_get_size(h, "pl", &plSize));
                ASSERT(plSize > 0);

                std::vector<long> pl(plSize, 0);
                size_t plSizeAsRead = plSize;
                CHECK_CALL(codes_get_long_array(h, "pl", pl.data(), &plSizeAsRead));
                ASSERT(plSize == plSizeAsRead);

                long plMax = 0;
                long plSum = 0;
                for (auto& p : pl) {
                    plSum += p;
                    if (plMax < p) {
                        plMax = p;
                    }
                }
                ASSERT(plMax > 0);

                long numberOfDataPoints = 0;
                CHECK_CALL(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints));

                if (static_cast<size_t>(plSum) == numberOfDataPoints) {
                    double eps = 0.;
                    ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps));

                    eckit::Fraction Lon2_expected(360L * (plMax - 1L), plMax);

                    if (!eckit::types::is_approximately_greater_or_equal<double>(Lon2, Lon2_expected, eps)) {
                        std::ostringstream msgs;
                        msgs.precision(32);
                        msgs << "GribToSpec: wrongly encoded longitudeOfLastGridPointInDegrees:"
                             << "\n"
                                "encoded:  "
                             << Lon2
                             << "\n"
                                "expected: "
                             << static_cast<double>(Lon2_expected) << " (" << Lon2_expected << " +- " << eps << ")";

                        wrongly_encoded_grib(msgs.str());
                    }

                    Lon2 = 360.;
                }
            }
        }

        return true;
    });
}


// GRIB latitudes are encoded to the angular precision, and grids are cropped exactly: a latitude that close to a
// Gaussian latitude is that latitude (so its row is kept), and to the first or last Gaussian latitude the pole
double gaussian_latitude_snapped(long N, double lat, double eps)
{
    const auto& lats = eckit::geo::util::gaussian_latitudes(N, false);
    const auto nearest = std::min_element(lats.begin(), lats.end(), [lat](double a, double b) {
        return std::abs(a - lat) < std::abs(b - lat);
    });

    if (nearest == lats.end() || !eckit::types::is_approximately_equal(lat, *nearest, eps)) {
        return lat;
    }

    if (nearest == lats.begin()) {
        return eckit::geo::NORTH_POLE.lat();
    }

    if (nearest == lats.end() - 1) {
        return eckit::geo::SOUTH_POLE.lat();
    }

    return *nearest;
}


// Regular Gaussian grids of other than 4N longitudes (globally), by the increment (to the angular precision)
ProcessingT<long>* ni_fix_for_regular_gaussian_grids()
{
    return new ProcessingT<long>([](const Message& h, long& ni) {
        double eps = 0.;
        ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps));

        long N = 0;
        long given = 0;
        double inc = 0.;
        if (codes_get_long(h, "N", &N) != CODES_SUCCESS || N <= 0 ||
            codes_get_long(h, "iDirectionIncrementGiven", &given) != CODES_SUCCESS || given == 0 ||
            h.get_double("iDirectionIncrementInDegrees", &inc) != CODES_SUCCESS || !(inc > 0.)) {
            return false;
        }

        // 4N if within the precision (e.g. 0.141 is 360/2560, not 360/2553)
        const auto n = std::lround(360. / inc);
        if (eckit::types::is_approximately_equal(360. / static_cast<double>(4 * N), inc, eps) || n <= 0 ||
            !eckit::types::is_approximately_equal(360. / static_cast<double>(n), inc, eps)) {
            return false;
        }

        ni = n;
        return true;
    });
}


ProcessingT<double>* latitudeOfFirstGridPointInDegrees_fix_for_gaussian_grids()
{
    return new ProcessingT<double>([](const Message& h, double& lat) {
        const auto eps = gaussian_precision(h);

        long N = 0L;
        CHECK_CALL(codes_get_long(h, "N", &N));
        ASSERT(N > 0);

        CHECK_CALL(h.get_double("latitudeOfFirstGridPointInDegrees", &lat));

        lat = gaussian_latitude_snapped(N, lat, eps);
        return true;
    });
}


ProcessingT<double>* latitudeOfLastGridPointInDegrees_fix_for_gaussian_grids()
{
    return new ProcessingT<double>([](const Message& h, double& lat) {
        const auto eps = gaussian_precision(h);

        long N = 0L;
        CHECK_CALL(codes_get_long(h, "N", &N));
        ASSERT(N > 0);

        CHECK_CALL(h.get_double("latitudeOfLastGridPointInDegrees", &lat));

        lat = gaussian_latitude_snapped(N, lat, eps);
        return true;
    });
}


// GRIB longitudes are encoded to the angular precision, and grids are cropped exactly: a longitude that close to one of
// a regular Gaussian grid (of ni longitudes, 4N or as encoded) is that longitude (so its column is kept)
ProcessingT<double>* longitude_fix_for_regular_gaussian_grids(const char* key)
{
    return new ProcessingT<double>([key](const Message& h, double& lon) {
        const auto eps = gaussian_precision(h);

        long N = 0;
        CHECK_CALL(codes_get_long(h, "N", &N));
        ASSERT(N > 0);

        long ni = 4 * N;
        std::unique_ptr<ProcessingT<long>>(ni_fix_for_regular_gaussian_grids())->eval(h, ni);

        CHECK_CALL(h.get_double(key, &lon));

        const auto inc = 360. / static_cast<double>(ni);
        if (const auto snapped = std::round(lon / inc) * inc; eckit::types::is_approximately_equal(lon, snapped, eps)) {
            lon = snapped;
        }
        return true;
    });
}


ProcessingT<double>* iDirectionIncrementInDegrees_fix_for_periodic_regular_grids()
{
    return new ProcessingT<double>([](const Message& h, double& we) {
        long iScansPositively = 0L;
        CHECK_CALL(codes_get_long(h, "iScansPositively", &iScansPositively));
        ASSERT(iScansPositively == 1L);

        CHECK_CALL(h.get_double("iDirectionIncrementInDegrees", &we));
        ASSERT(we > 0.);

        double Lon1 = 0.;
        double Lon2 = 0.;
        long Ni = 0;
        CHECK_CALL(h.get_double("longitudeOfFirstGridPointInDegrees", &Lon1));
        CHECK_CALL(h.get_double("longitudeOfLastGridPointInDegrees", &Lon2));
        CHECK_CALL(codes_get_long(h, "Ni", &Ni));
        ASSERT(Ni > 0);

        Lon2 = eckit::geo::PointLonLat::normalise_angle_to_minimum(Lon2, Lon1);
        ASSERT(Lon2 >= Lon1);

        // angles are within +-1/2 precision, so (Lon2 - Lon1 + we) uses factor 3*1/2
        double eps = 0.;
        ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps));
        eps *= 1.5;

        constexpr double GLOBE = 360;

        auto Nid = static_cast<double>(Ni);
        if (eckit::types::is_approximately_equal(Lon2 - Lon1 + we, GLOBE, eps)) {
            we = GLOBE / Nid;
        }
        else if (!eckit::types::is_approximately_equal(Lon1 + (Nid - 1) * we, Lon2, eps)) {
            // TODO refactor, not really specific to "periodic regular grids", but useful
            std::ostringstream msgs;
            msgs.precision(32);
            msgs << "GribToSpec: wrongly encoded iDirectionIncrementInDegrees:"
                    "\n"
                    "encoded: "
                 << we
                 << "\n"
                    "Ni: "
                 << Ni
                 << "\n"
                    "longitudeOfFirstGridPointInDegree: "
                 << Lon1
                 << "\n"
                    "longitudeOfLastGridPointInDegrees: "
                 << Lon2;

            wrongly_encoded_grib(msgs.str());
        }

        return true;
    });
}


// The ranges of regular lat/lon grids: the latitudes, or the longitudes, as a lower bound (south or west), an increment
// and a number of points. A message encodes the first and last points and (if given) the increment, each rounded to the
// angular precision (the unit of its angles: a millidegree in GRIB1, a microdegree in GRIB2, or of a basic angle); ecCodes
// rounds the bounds outwards, others to the nearest unit. What is read is the range these keys encode together, not each
// key alone. In order, the range is:
//
// 1. on the units: it closes on them, (n - 1) * increment = upper - lower bound (the increment as given, or dividing
//    them exactly), so it is as encoded (e.g. 2.13 to 9.13 by 0.25 degree); unless a regular division of the globe (3.)
//    encoding the bounds exactly as ecCodes would (rounded outwards) is the simpler fraction of a degree, as a rounded
//    repeating fraction can close by chance (e.g. 2/3 degree as 0.666667, from -67.333334 to -65.333333);
// 2. periodic: longitudes around the globe (to 3/2 units), of the increment 360/n;
// 3. of an increment encoding the bounds exactly (as they are, rounded either way, the lower bound on the grid): a
//    regular division of the globe (360/m, m of the factors 2, 3 and 5 only, e.g. 1/3, 1/12 or 360/1024 degree), or
//    the increment given, the simpler fraction of a degree if both;
// 4. of an increment encoding the bounds approximately (the lower bound on the grid, the upper within a unit of that
//    encoded): a regular division of the globe; else the increment calculated, if exactly one (of the bounds as
//    encoded, the lower off its grid); else the increment given (if as calculated to a small tolerance, as the bounds
//    can be less precise than it);
// 5. calculated: of the increment from the bounds, as encoded (a warning, if given otherwise).
//
// A division is the simpler fraction of a degree if its denominator is smaller, and small enough not to be met by
// chance at the precision (its square at most the units of a degree: e.g. 1/3 or 1/24 degree in millidegrees, 45/128 in
// microdegrees), else the decimal or given increment is (e.g. 0.011 degree in millidegrees, not 360/32768 = 45/4096,
// though both encode as the same message). Divisions of the globe are within the rounding of the bounds (a unit each)
// and of the increment given (a unit); of several (e.g. few points in millidegrees), the one with the lower bound on it,
// then the nearest. The increments of 2. to 4. aren't on the units: the lower bound is the grid's if within a unit of a
// multiple of half the increment (e.g. 1/6 degree, encoded as 0.166 or 0.167, of a 1/3 degree grid offset by half;
// other offsets stay as encoded), and the upper bound follows from it, the increment and the number of points. The range
// of a single point is that point, of the increment given (if any).
struct RegularLLRange
{
    enum Tier
    {
        SINGLE_POINT,
        ON_THE_UNITS,
        PERIODIC,
        REGULAR_DIVISION,
        GIVEN,
        CALCULATED,
        CALCULATED_NOT_AS_GIVEN,
    };

    Tier tier = CALCULATED;

    // increments, in degrees (positive)
    double increment = 0.;
    double calculated = 0.;
    double given = 0.;

    // bounds (west/south, and east/north), in degrees
    double lower = 0.;
    double upper = 0.;

    static const char* key(bool longitude, const char* latitude_key, const char* longitude_key)
    {
        return longitude ? longitude_key : latitude_key;
    }

    bool read(const Message& h, bool longitude)
    {
        const auto* first_key = key(longitude, "latitudeOfFirstGridPointInDegrees", "longitudeOfFirstGridPointInDegrees");
        const auto* last_key = key(longitude, "latitudeOfLastGridPointInDegrees", "longitudeOfLastGridPointInDegrees");
        const auto* n_key = key(longitude, "Nj", "Ni");
        const auto* scan_key = key(longitude, "jScansPositively", "iScansNegatively");
        const auto* inc_key = key(longitude, "jDirectionIncrementInDegrees", "iDirectionIncrementInDegrees");
        const auto* inc_given_key = key(longitude, "jDirectionIncrementGiven", "iDirectionIncrementGiven");

        bool is_given = false;
        if (long flag = 0; codes_is_well_defined(h, inc_key) && codes_get_long(h, inc_given_key, &flag) == CODES_SUCCESS && flag != 0) {
            CHECK_CALL(h.get_double(inc_key, &given));
            is_given = given != CODES_MISSING_DOUBLE;
        }

        if (!codes_is_well_defined(h, first_key) || !codes_is_well_defined(h, last_key) ||
            !codes_is_well_defined(h, n_key) || !codes_is_well_defined(h, scan_key)) {
            return false;
        }

        double first = 0.;
        double last = 0.;
        long n = 0;
        long scan = 0;
        CHECK_CALL(h.get_double(first_key, &first));
        CHECK_CALL(h.get_double(last_key, &last));
        CHECK_CALL(h.get_long(n_key, &n));
        CHECK_CALL(h.get_long(scan_key, &scan));

        if (n == 0) {
            throw eckit::geo::exception::GridError("GribToSpec: number of points is zero, invalid increment", Here());
        }

        const auto first_is_lower = longitude ? scan == 0 : scan != 0;
        lower = first_is_lower ? first : last;
        upper = first_is_lower ? last : first;

        if (n == 1) {
            tier = SINGLE_POINT;
            increment = is_given ? given : 0.;
            return true;
        }

        // longitudes go around the globe from the lower to the upper bound
        longitude_ = longitude;
        around_ = longitude && upper < lower ? 360. : 0.;
        intervals_ = static_cast<double>(n - 1);
        calculated = (upper - lower + around_) / intervals_;

        ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps_));
        unit_ = std::max(eps_, 1e-6);  // (a microdegree at least, as the increments of finer units are compared)

        tier = tier_and_increment(is_given, n);

        if (tier == PERIODIC || tier == REGULAR_DIVISION || tier == GIVEN) {
            lower = lower_on(increment);

            // as encoded if the same (to a small tolerance), latitudes within the poles
            const auto upper_bound = lower + intervals_ * increment - around_;
            if (!eckit::types::is_approximately_equal(upper_bound, upper, 1e-9)) {
                upper = longitude ? upper_bound : std::min(upper_bound, 90.);
            }
        }

        return true;
    }

private:
    bool longitude_ = false;
    double around_ = 0.;
    double intervals_ = 0.;
    double eps_ = 0.;
    double unit_ = 0.;

    struct Division
    {
        long long m = 0;
        double increment = 0.;
        bool lower_on_it = false;
    };

    // A division of the globe, m of the factors 2, 3 and 5 only
    static bool regular(long long m)
    {
        static constexpr long long FACTORS[]{ 2, 3, 5 };
        for (const auto f : FACTORS) {
            while (m % f == 0) {
                m /= f;
            }
        }
        return m == 1;
    }

    // The lower bound is on a grid of the increment if within a unit of a multiple of half of it
    double nearest_on(double inc) const
    {
        const auto half = inc / 2.;
        return std::round(lower / half) * half;
    }

    bool lower_is_on(double inc) const { return std::abs(nearest_on(inc) - lower) < unit_; }

    double lower_on(double inc) const { return lower_is_on(inc) ? nearest_on(inc) : lower; }

    // A grid of the increment encodes the bounds exactly, rounded outwards (as by ecCodes), or also to the nearest unit
    bool encodes(double inc, bool outwards_only = false) const
    {
        // (the lower bound a point of the grid, so a grid of it encodes both)
        if (!(eps_ > 0.) || !lower_is_on(inc)) {
            return false;
        }

        const auto l = lower_on(inc) / eps_;
        const auto u = (lower_on(inc) + intervals_ * inc - around_) / eps_;
        const auto el = std::round(lower / eps_);
        const auto eu = std::round(upper / eps_);
        constexpr double tiny = 1e-6;

        const auto nearest = std::abs(l - el) < 0.5 - tiny && std::abs(u - eu) < 0.5 - tiny;
        const auto outwards = el - tiny <= l && l < el + 1. && eu - 1. < u && u <= eu + tiny;
        return outwards || (nearest && !outwards_only);
    }

    // A division reproduces the bounds approximately (see above), its lower bound on the grid (or the bounds as encoded
    // are as good, so of the increment calculated)
    bool reproduces(const Division& d) const
    {
        if (!d.lower_on_it) {
            return false;
        }

        const auto l = lower_on(d.increment);
        const auto u = l + intervals_ * d.increment - around_;
        const auto tolerance = unit_ * (1. + 1e-9);
        return std::abs(u - upper) <= tolerance && (longitude_ || (-90. - 1e-9 <= l && u <= 90. + 1e-9));
    }

    // The regular division of the globe of 1., 3. or 4. (encoding the bounds outwards, exactly or approximately), none
    // (m = 0) if none (or too many to look at)
    enum Match
    {
        OUTWARDS,
        EXACTLY,
        APPROXIMATELY,
    };

    Division division(bool is_given, Match match) const
    {
        const auto span = upper - lower + around_;
        auto least = (span - 2. * unit_) / intervals_;
        auto most = (span + 2. * unit_) / intervals_;
        if (is_given) {
            least = std::max(least, given - unit_);
            most = std::min(most, given + unit_);
        }

        Division best;
        if (!(0. < least && least <= most)) {
            return best;
        }

        const auto m0d = std::max(std::ceil(360. / most), 1.);
        const auto m1d = std::floor(360. / least);
        if (!(m0d <= m1d) || m1d - m0d > 100000.) {
            return best;
        }

        const auto m0 = static_cast<long long>(m0d);
        const auto m1 = static_cast<long long>(m1d);

        // the lower bound on it, the nearest, in that order
        auto rank = [this](const Division& d) {
            return std::make_tuple(d.lower_on_it, -std::abs(d.increment - calculated));
        };

        for (auto m = m0; m <= m1; ++m) {
            if (!regular(m)) {
                continue;
            }

            const auto inc = 360. / static_cast<double>(m);
            const Division d{ m, inc, lower_is_on(inc) };
            const auto matches = match == APPROXIMATELY ? reproduces(d) : encodes(inc, match == OUTWARDS);
            if (matches && (best.m == 0 || rank(best) < rank(d))) {
                best = d;
            }
        }
        return best;
    }

    // Units of the angular precision in a degree, if whole (0 otherwise)
    long long per_degree() const
    {
        const auto u = std::round(1. / eps_);
        return eps_ > 0. && u > 0. && std::abs(u - 1. / eps_) <= 1e-9 * u ? static_cast<long long>(u) : 0;
    }

    // The denominator of an increment of k units, as a fraction of a degree (0 if units of a degree aren't whole)
    long long denominator(long long k) const
    {
        const auto u = per_degree();
        return u > 0 ? u / std::gcd(k, u) : 0;
    }

    // A division is the simpler fraction of a degree than an increment of k units (see above)
    bool simpler(const Division& d, long long k) const
    {
        const auto u = per_degree();
        const auto q = d.m / std::gcd(360LL, d.m);
        return u > 0 && q <= u / q && q < denominator(k);
    }

    // A whole number of units (of the angular precision), if x is one
    bool units(double x, long long& n) const
    {
        const auto u = x / eps_;
        const auto r = std::round(u);
        n = static_cast<long long>(r);
        return std::abs(u - r) <= 1e-6;
    }

    Tier tier_and_increment(bool is_given, long n)
    {
        const auto span = upper - lower + around_;

        if (long long l = 0, s = 0, g = 0; eps_ > 0. && span > 0. && units(lower, l) && units(span, s) &&
                                           (is_given ? units(given, g) && (n - 1) * g == s : s % (n - 1) == 0)) {
            const auto k = is_given ? g : s / (n - 1);
            if (const auto d = division(is_given, OUTWARDS); d.m == 0 || !simpler(d, k)) {
                const auto u = per_degree();
                increment = is_given ? given : u > 0 ? static_cast<double>(k) / static_cast<double>(u)
                                                     : calculated;
                return ON_THE_UNITS;
            }
        }

        if (longitude_ && eckit::types::is_approximately_equal(span + (is_given ? given : calculated), 360., 1.5 * eps_)) {
            increment = 360. / static_cast<double>(n);
            return PERIODIC;
        }

        if (calculated > 0.) {
            long long k = 0;
            const auto given_encodes = is_given && given > 0. && encodes(given) && units(given, k);
            if (const auto d = division(is_given, EXACTLY); d.m > 0 && (!given_encodes || simpler(d, k))) {
                increment = d.increment;
                return REGULAR_DIVISION;
            }

            if (given_encodes) {
                increment = given;
                return GIVEN;
            }
        }

        if (calculated > 0.) {
            if (const auto d = division(is_given, APPROXIMATELY); d.m > 0) {
                increment = d.increment;
                return REGULAR_DIVISION;
            }
        }

        // the bounds as encoded, of a regular division off its grid (so of the increment calculated, exactly)
        if (const auto m = std::round(360. / calculated); calculated > 0. && m >= 1. && regular(static_cast<long long>(m)) &&
                                                          eckit::types::is_approximately_equal(360. / m, calculated, 1e-12)) {
            increment = calculated;
            return CALCULATED;
        }

        // the bounds, each rounded either way, span the increments to twice the precision
        if (is_given && eckit::types::is_approximately_equal(given, calculated, std::max(1e-6, 2. * eps_ / intervals_))) {
            increment = given;
            return GIVEN;
        }

        increment = calculated;
        return is_given ? CALCULATED_NOT_AS_GIVEN : CALCULATED;
    }
};


ProcessingT<double>* grid_increment(bool longitude)
{
    return new ProcessingT<double>([=](const Message& h, double& value) {
        RegularLLRange range;
        if (!range.read(h, longitude)) {
            return false;
        }

        if (range.tier == RegularLLRange::CALCULATED_NOT_AS_GIVEN) {
            wrongly_encoded_grib(
                "GribToSpec: inconsistent increment: '" +
                std::string{ longitude ? "iDirectionIncrementInDegrees" : "jDirectionIncrementInDegrees" } +
                "'=" + std::to_string(range.given) + " ~= " + std::to_string(range.calculated) +
                " (calculated from the first/last grid points and '" + std::string{ longitude ? "Ni" : "Nj" } + "')");
        }

        value = range.increment;
        return true;
    });
}


ProcessingT<double>* bound_fix_for_regular_ll(bool longitude, bool upper)
{
    return new ProcessingT<double>([=](const Message& h, double& value) {
        RegularLLRange range;
        if (!range.read(h, longitude)) {
            return false;
        }

        value = upper ? range.upper : range.lower;
        return true;
    });
}


ProcessingT<std::vector<double>>* vector_double(std::initializer_list<std::string> keys)
{
    const std::vector<std::string> keys_(keys);
    return new ProcessingT<std::vector<double>>([=](const Message& h, std::vector<double>& values) {
        ASSERT(keys_.size());

        values.assign(keys_.size(), 0);
        size_t i = 0;
        for (const auto& key : keys_) {
            if (codes_is_defined(h, key.c_str()) == 0) {
                return false;
            }
            CHECK_CALL(h.get_double(key.c_str(), &values[i++]));
        }
        return true;
    });
}


ProcessingT<std::string>* order()
{
    return new ProcessingT<std::string>([](codes_handle* h, std::string& value) {
        if (auto gridType = get_string(h, "gridType"); gridType == "healpix") {
            value = get_string(h, "orderingConvention");
            return true;
        }

        // scanningMode
        static const std::string P{ "+" };
        static const std::string M{ "-" };

        const auto ip = get_bool(h, "iScansPositively");
        const auto jp = get_bool(h, "jScansPositively");
        const auto a = get_bool(h, "alternativeRowScanning");

        value = get_bool(h, "jPointsAreConsecutive") ? "j" + (jp ? P : M) + (!a ? "" : (jp ? M : P)) + "i" + (ip ? P : M)
                                                     : "i" + (ip ? P : M) + (!a ? "" : (ip ? M : P)) + "j" + (jp ? P : M);

        return true;
    });
}


ProcessingT<std::string>* packing()
{
    return new ProcessingT<std::string>([](codes_handle* h, std::string& value) {
        auto packingType = get_string(h, "packingType");
        for (const auto& prefix : std::vector<std::string>{ "grid_", "spectral_" }) {
            if (packingType.find(prefix) == 0) {
                value = packingType.substr(prefix.size());
                std::replace(value.begin(), value.end(), '_', '-');
                return true;
            }
        }

        return false;
    });
}


template <class T>
struct ConditionedProcessingT
{
    const std::string name;
    const std::unique_ptr<const T> processing;
    const std::unique_ptr<const Condition> condition;
    ConditionedProcessingT(const std::string& _name, const T* _processing, const Condition* _condition = nullptr) :
        name(_name), processing(_processing), condition(_condition) {}
};


template <class T>
using ProcessingList = std::initializer_list<ConditionedProcessingT<ProcessingT<T>>>;


template <typename T>
bool get_value(const std::string& name, const Message& h, T& value, const ProcessingList<T>& process)
{
    for (auto& p : process) {
        if (name == p.name) {
            if (!p.condition || p.condition->eval(h)) {
                ASSERT(p.processing);
                return p.processing->eval(h, value);
            }
        }
    }
    return false;
}


eckit::geo::util::recursive_mutex MUTEX;


class lock_type
{
    eckit::geo::util::lock_guard<eckit::geo::util::recursive_mutex> lock_guard_{ MUTEX };
};


template <typename T>
bool cache_get(const GribToSpec::cache_type& cache, const std::string& name, T& value)
{
    if (auto it = cache.find(name); it != cache.end()) {
        if (std::holds_alternative<T>(it->second)) {
            value = std::get<T>(it->second);
            return true;
        }
    }
    return false;
}


template <typename T>
void cache_set(GribToSpec::cache_type& cache, const std::string& name, const T& value)
{
    cache.insert_or_assign(name, eckit::spec::Custom::value_type{ std::in_place_type<T>, value });
}


using Custom = eckit::spec::Custom;


/// False easting/northing to millimetres
double millimetres(double value)
{
    return std::round(value * 1000.) / 1000.;
}


/// Projected grids: the projection (as PROJ) from (lon, lat), and the grid lengths [m]
struct Projected
{
    std::function<Custom*(codes_handle*)> projection;
    const char* dx;
    const char* dy;
};


const std::map<std::string, Projected>& projected()
{
    auto lcc = [](codes_handle* h) {
        return new Custom{ { "type", "lcc" },
                           { "lat_0", get_double(h, "LaDInDegrees") },
                           { "lat_1", get_double(h, "Latin1InDegrees") },
                           { "lat_2", get_double(h, "Latin2InDegrees") },
                           { "lon_0", get_double(h, "LoVInDegrees") } };
    };

    static const std::map<std::string, Projected> PROJECTED{
        { "albers",
          { [](codes_handle* h) {
               return new Custom{ { "type", "aea" },
                                  { "lat_0", get_double(h, "LaDInDegrees") },
                                  { "lat_1", get_double(h, "Latin1InDegrees") },
                                  { "lat_2", get_double(h, "Latin2InDegrees") },
                                  { "lon_0", get_double(h, "LoVInDegrees") } };
           },
            "DxInMetres", "DyInMetres" } },
        { "lambert", { lcc, "DxInMetres", "DyInMetres" } },
        { "lambert_lam", { lcc, "DxInMetres", "DyInMetres" } },
        { "mercator",
          { [](codes_handle* h) { return new Custom{ { "type", "merc" }, { "lat_ts", get_double(h, "LaDInDegrees") } }; },
            "DiInMetres", "DjInMetres" } },
        { "polar_stereographic",
          { [](codes_handle* h) {
               const auto south = (get_long(h, "projectionCentreFlag") & 128) != 0;

               // GRIB1 LaD is 60 for either pole
               auto lat_ts = get_double(h, "LaDInDegrees");
               if (south && get_long(h, "edition") == 1) {
                   lat_ts = -lat_ts;
               }

               return new Custom{ { "type", "stere" },
                                  { "lat_0", south ? -90. : 90. },
                                  { "lat_ts", lat_ts },
                                  { "lon_0", get_double(h, "orientationOfTheGridInDegrees") } };
           },
            "DxInMetres", "DyInMetres" } },
        { "lambert_azimuthal_equal_area",
          { [](codes_handle* h) {
               return new Custom{ { "type", "laea" },
                                  { "lat_0", get_double(h, "standardParallelInDegrees") },
                                  { "lon_0", get_double(h, "centralLongitudeInDegrees") } };
           },
            "xDirectionGridLengthInMetres", "yDirectionGridLengthInMetres" } },
    };

    return PROJECTED;
}


void set_figure(codes_handle* h, Custom& projection)
{
    if (std::string figure; get_figure(h, figure)) {
        projection.set("figure", figure);
    }
}


/// Scanning order (eckit::geo::order::Scan) of the grid lengths dx, dy (directions) and the scanning mode, empty if as
/// the directions (i then j, not alternating)
std::string scanning_order(const Message& h, double dx, double dy)
{
    const auto alternating = get_long(h, "alternativeRowScanning") != 0;
    const auto j_first = get_long(h, "jPointsAreConsecutive") != 0;
    if (!alternating && !j_first) {
        return {};
    }

    // the first (consecutive) index alternates direction
    auto sign = [](double d, bool alternate) { return std::string(d > 0 ? "+" : "-") + (alternate ? (d > 0 ? "-" : "+") : ""); };
    return j_first ? "j" + sign(dy, alternating) + "i" + sign(dx, false)
                   : "i" + sign(dx, alternating) + "j" + sign(dy, false);
}


/// The grid on the projection plane; the false easting/northing places the first grid point at (0, 0), to millimetres
Custom* make_projected_spec(const Message& h, const Projected& p)
{
    std::unique_ptr<Custom> projection(p.projection(h));
    set_figure(h, *projection);

    std::unique_ptr<const eckit::geo::Projection> to_xy(eckit::geo::ProjectionFactory::build(*projection));
    const auto first = std::get<eckit::geo::PointXY>(to_xy->fwd(eckit::geo::PointLonLat{
        get_double(h, "longitudeOfFirstGridPointInDegrees"), get_double(h, "latitudeOfFirstGridPointInDegrees") }));

    if (!std::isfinite(first.X()) || !std::isfinite(first.Y())) {
        throw eckit::geo::exception::ProjectionError("GribToSpec: first grid point is not projectable", Here());
    }

    const auto dx = get_long(h, "iScansNegatively") != 0 ? -get_double(h, p.dx) : get_double(h, p.dx);
    const auto dy = get_long(h, "jScansPositively") != 0 ? get_double(h, p.dy) : -get_double(h, p.dy);
    const auto nx = static_cast<double>(get_long(h, "Ni"));
    const auto ny = static_cast<double>(get_long(h, "Nj"));

    projection->set("reverse", true);

    auto* spec = new Custom{ { "x", std::vector<double>{ 0., (nx - 1.) * dx, dx } },
                             { "y", std::vector<double>{ 0., (ny - 1.) * dy, dy } },
                             { "false_xy", std::vector<double>{ millimetres(-first.X()), millimetres(-first.Y()) } } };
    spec->set("projection", projection.release());

    if (const auto order = scanning_order(h, dx, dy); !order.empty()) {
        spec->set("order", order);
    }

    return spec;
}


/// Space view (eckit::geo space_view): the satellite at Nr Earth (equatorial) radii from the centre, dx, dy the apparent
/// Earth diameters in grid lengths, Xp, Yp the sub-satellite point and Xo, Yo the first grid point, in grid lengths
/// along the scanning directions
Custom* make_space_view_spec(codes_handle* h)
{
    // (as the eccodes iterator, the apparent Earth diameters divide)
    if (!(get_double(h, "dx") > 0.) || !(get_double(h, "dy") > 0.)) {
        throw eckit::geo::exception::SpecError("GribToSpec: Keys dx and dy must be greater than zero", Here());
    }

    if (int err = 0; codes_is_missing(h, "Nr", &err) != 0) {
        throw eckit::geo::exception::SpecError("GribToSpec: Orthographic view (Nr missing) not supported", Here());
    }

    const auto Nr = get_double(h, "NrInRadiusOfEarthScaled");
    if (!(Nr > 0.)) {
        throw eckit::geo::exception::SpecError("GribToSpec: Key NrInRadiusOfEarthScaled must be greater than zero", Here());
    }

    if (!(Nr > 1.)) {
        throw eckit::geo::exception::SpecError(
            "GribToSpec: Key NrInRadiusOfEarthScaled must be greater than one (the satellite outside the Earth)", Here());
    }

    if (get_double(h, "latitudeOfSubSatellitePointInDegrees") != 0.) {
        throw eckit::geo::exception::SpecError(
            "GribToSpec: Key latitudeOfSubSatellitePointInDegrees must be 0 (satellite must be located in the equator "
            "plane)",
            Here());
    }

    // the grid as GRIB (eckit::geo space_view), the order as the scanning mode
    auto* spec = new Custom{ { "type", "space_view" },
                             { "nx", get_long(h, "Nx") },
                             { "ny", get_long(h, "Ny") },
                             { "dx", get_double(h, "dx") },
                             { "dy", get_double(h, "dy") },
                             { "xp", get_double(h, "XpInGridLengths") },
                             { "yp", get_double(h, "YpInGridLengths") },
                             { "xo", get_double(h, "Xo") },
                             { "yo", get_double(h, "Yo") },
                             { "nr", Nr },
                             { "lon_0", get_double(h, "longitudeOfSubSatellitePointInDegrees") } };
    set_figure(h, *spec);

    const auto i_positive = get_long(h, "iScansNegatively") == 0;
    const auto j_positive = get_long(h, "jScansPositively") != 0;
    auto order = scanning_order(h, i_positive ? 1. : -1., j_positive ? 1. : -1.);
    if (order.empty()) {
        order = std::string("i") + (i_positive ? "+" : "-") + "j" + (j_positive ? "+" : "-");
    }
    spec->set("order", order);

    return spec;
}


/// Transverse Mercator (template 3.12): the grid by the (x, y) of its first and last points, including the false
/// easting/northing (XR, YR), and the projection of origin at the reference point (LoR, LaR) with scale factor m. The
/// lengths are in centimetres (exact, to check the grid consistency).
Custom* make_transverse_mercator_spec(codes_handle* h)
{
    auto metres = [](long centimetres) { return static_cast<double>(centimetres) / 100.; };

    auto range = [h, metres](const char* first, const char* last, const char* increment, const char* n, bool negative) {
        const auto a = get_long(h, first);
        const auto b = get_long(h, last);
        const auto d = negative ? -get_long(h, increment) : get_long(h, increment);
        const auto count = get_long(h, n);

        if (d == 0 || count < 1 || a + (count - 1) * d != b) {
            wrongly_encoded_grib_error(std::string("GribToSpec: gridType=transverse_mercator, keys ") + first + ", " +
                                       last + ", " + increment + ", " + n + " and scanning mode are inconsistent");
        }

        return std::vector<double>{ metres(a), metres(b), metres(d) };
    };

    const auto x = range("X1", "X2", "Di", "Ni", get_long(h, "iScansNegatively") != 0);
    const auto y = range("Y1", "Y2", "Dj", "Nj", get_long(h, "jScansPositively") == 0);

    std::unique_ptr<Custom> projection(new Custom{ { "type", "tmerc" },
                                                   { "lat_0", get_double(h, "latitudeOfReferencePointInDegrees") },
                                                   { "lon_0", get_double(h, "longitudeOfReferencePointInDegrees") },
                                                   { "k_0", get_double(h, "scaleFactorAtReferencePoint") } });
    set_figure(h, *projection);
    projection->set("reverse", true);

    auto* spec = new Custom{ { "x", x },
                             { "y", y },
                             { "false_xy", std::vector<double>{ metres(get_long(h, "XR")), metres(get_long(h, "YR")) } } };
    spec->set("projection", projection.release());

    if (const auto order = scanning_order(h, x[2], y[2]); !order.empty()) {
        spec->set("order", order);
    }

    return spec;
}

}  // namespace


GribToSpec::GribToSpec(codes_handle* h, bool rotated) :
    handle_(h), rotated_(rotated)
{
    ASSERT(handle_ != nullptr);

    if (eckit_geo_use_grib_fixes(h)) {
        using fixes_type = std::map<std::string, const cache_type>;
        static const fixes_type FIXES{

            // gridName=N640, edition=2
            { "51ea7dcd62e71c9707157a2d15247593", { { "longitudeOfLastGridPointInDegrees", 359.859375 } } },

            // gridName=O2560, edition=1, experimentVersionNumber=h5xa/h5zi
            { "8a6f6c4cc9ad3f64546773b87566bc72", { { "latitudeOfFirstGridPointInDegrees", 89.973091 }, { "latitudeOfLastGridPointInDegrees", -89.973091 } } },

            // gridName=O640, edition=1, experimentVersionNumber=h5wk/h6en/hc9k
            { "f5dc74ec36353f4c83f7de3bf46e1aef", { { "latitudeOfFirstGridPointInDegrees", 89.892396 }, { "latitudeOfLastGridPointInDegrees", -89.892396 } } },

            // COPINT-1137: specific wrong dates/times (centre=ecmf)
            // gridName=N256, centre:i=98, edition=2, experimentVersionNumber=0080
            { "45ec9d2d5e7a14306a0d0f89ffc59fc7", { { "latitudeOfFirstGridPointInDegrees", 89.731149 }, { "latitudeOfLastGridPointInDegrees", -89.731149 } } },

            // gridType=regular_ll, edition=2, centre=egrr (Arakawa C-grid UM)
            { "026edb6c52792bc15957072536dbe7c2", { { "longitudeOfLastGridPointInDegrees", 359.0625 } } },                                                   // N96, T
            { "379bbee20b78c58b9e86e1377c14a3da", { { "longitudeOfLastGridPointInDegrees", 358.125 } } },                                                    // N96, U
            { "2e0f685a14d8ad3615dbc7252d5ebbb9", { { "longitudeOfLastGridPointInDegrees", 359.0625 } } },                                                   // N96, V
            { "fd45c3ec374370a77222de303aa00a23", { { "latitudeOfFirstGridPointInDegrees", -89.8125 }, { "latitudeOfLastGridPointInDegrees", 89.8125 } } },  // N320, T

            // gridType=lambert, centre=lfpw (AROME, MIR-474): the first grid point encoded is the bottom-left, the values are
            // from the top-left (jScansPositively=0, as encoded), so the first grid point is the top-left
            { "6ae0076681a2541abe053ab52fa60f30", { { "latitudeOfFirstGridPointInDegrees", 53.032778126846 }, { "longitudeOfFirstGridPointInDegrees", -11.748097150445 } } },  // edition=1, t, with vertical coordinates (pv)
            { "0b00a3731ad8fc6c1e56117856f30290", { { "latitudeOfFirstGridPointInDegrees", 53.032778126846 }, { "longitudeOfFirstGridPointInDegrees", -11.748097150445 } } },  // edition=1, t, without
            { "bd6c2a9aaf0a867a8bb518bac54e492d", { { "latitudeOfFirstGridPointInDegrees", 53.006934365860 }, { "longitudeOfFirstGridPointInDegrees", -11.778095604516 } } },  // edition=1, orography, with vertical coordinates (pv)
            { "7fd5f86fd008da485ab5c678f224513f", { { "latitudeOfFirstGridPointInDegrees", 53.006934365860 }, { "longitudeOfFirstGridPointInDegrees", -11.778095604516 } } },  // edition=1, orography, without
            { "5597b074a13affb1dbd02b1462272dd6", { { "latitudeOfFirstGridPointInDegrees", 51.556562629092 }, { "longitudeOfFirstGridPointInDegrees", -8.398972389112 } } },   // edition=2, skt
        };

        char buffer[34];
        auto size = sizeof(buffer);
        CHECK_CALL(codes_get_string(handle_, "md5GridSection", buffer, &size));

        const std::string md5GridSection(buffer);
        ASSERT(md5GridSection.size() == 32);

        if (const auto& fix = FIXES.find(md5GridSection); fix != FIXES.end()) {
            grib_context_log(nullptr, GRIB_LOG_WARNING, "GribToSpec: applying fix for md5GridSection=%s", md5GridSection.c_str());
            fixes_ = fix->second;
            cache_ = fixes_;
        }
    };

    if (std::string type; get("gridType", type)) {
        if (const auto& p = projected().find(type); p != projected().end()) {
            spec_.reset(make_projected_spec(Message(h, &fixes_), p->second));
            return;
        }

        if (type == "space_view") {
            spec_.reset(make_space_view_spec(h));
            return;
        }

        if (type == "transverse_mercator") {
            spec_.reset(make_transverse_mercator_spec(h));
            return;
        }

        // not representable (and not to default to the unprojected)
        if (type == "equatorial_azimuthal_equidistant") {
            throw eckit::geo::exception::ProjectionError("GribToSpec: gridType=" + type + " not supported", Here());
        }
    }

    std::string gridType;
    ASSERT(get("gridType", gridType));

    if (gridType == "healpix") {
        // ECC-2162
        double l = 0;
        ASSERT(get("longitudeOfFirstGridPointInDegrees", l));

        if (!eckit::types::is_approximately_equal(l, 45.)) {
            wrongly_encoded_grib("GribToSpec: gridType=" + gridType + ", longitudeOfFirstGridPointInDegrees should be 45.");
        }
    }

    // ECC-1642:
    // - Validate regular grid consistency
    // - Validate Ni*Nj == numberOfDataPoints for grids with both Ni and Nj

    long Ni = 0;
    long Nj = 0;
    long Nv = 0;
    int err = 0;

    if (
        !(codes_is_missing(handle_, "Ni", &err) != 0 && err == CODES_SUCCESS) &&  //
        !(codes_is_missing(handle_, "Nj", &err) != 0 && err == CODES_SUCCESS) &&  //
        codes_get_long(handle_, "Ni", &Ni) == CODES_SUCCESS &&                    //
        codes_get_long(handle_, "Nj", &Nj) == CODES_SUCCESS &&                    //
        codes_get_long(handle_, "numberOfDataPoints", &Nv) == CODES_SUCCESS) {
        if (Ni * Nj != Nv) {
            wrongly_encoded_grib_error(
                "GribToSpec: Ni*Nj!=numberOfDataPoints (" +
                std::to_string(Ni) + "*" + std::to_string(Nj) + "!=" +
                std::to_string(Nv) + ")");
        }
    }
}


bool GribToSpec::has(const std::string& name) const
{
    if (spec_) {
        return spec_->has(name);
    }

    lock_type lock;

    if (name == "figure") {
        std::string figure;
        return get_figure(handle_, figure);
    }

    if (name == "rotation") {
        // [lat, lon] of the south pole (as the MARS key)
        std::vector<double> rotation;
        return rotated_ && get(name, rotation);
    }

    const auto* key = get_key(name, handle_);
    if (key == nullptr || std::strlen(key) == 0) {
        return false;
    }

    if (cache_.find(key) != cache_.end() || codes_is_defined(handle_, key) != 0) {
        return true;
    }

    // a key computed from the message's (a fix, not a key of the message), if it computes
    double value = 0.;
    return std::strstr(key, "_fix_for_") != nullptr && get(name, value);
}


bool GribToSpec::get(const std::string& name, std::string& value) const
{
    if (spec_) {
        return spec_->get(name, value);
    }

    lock_type lock;

    if (name == "figure") {
        return get_figure(handle_, value);
    }

    const auto* key = get_key(name, handle_);

    ASSERT(key != nullptr);
    if (std::strlen(key) == 0) {
        return false;
    }

    if (cache_get(cache_, key, value)) {
        return true;
    }

    char buffer[10240];
    size_t size = sizeof(buffer);
    int err = codes_get_string(handle_, key, buffer, &size);

    if (err == CODES_NOT_FOUND) {
        static const ProcessingList<std::string> process{
            { "order", order() },
            { "packing", packing() },
        };

        return get_value(key, Message(handle_, &fixes_), value, process);
    }

    CHECK_ERROR(err, key);

    ASSERT(size < sizeof(buffer) - 1);

    if (std::strcmp(buffer, "MISSING") == 0) {
        return false;
    }

    value = buffer;
    cache_set(cache_, name, value);
    return true;
}


bool GribToSpec::get(const std::string& name, bool& value) const
{
    if (spec_) {
        return spec_->get(name, value);
    }

    lock_type lock;

    const auto* key = get_key(name, handle_);

    ASSERT(key != nullptr);
    if (std::strlen(key) == 0) {
        return false;
    }

    if (cache_get(cache_, key, value)) {
        return true;
    }

    // FIXME: make sure that 'temp' is not set if CODES_MISSING_LONG
    long temp = CODES_MISSING_LONG;
    int err = codes_get_long(handle_, key, &temp);
    if (err == CODES_NOT_FOUND || codes_is_missing(handle_, key, &err) != 0) {
        return false;
    }

    CHECK_ERROR(err, key);

    value = temp != 0;
    cache_set(cache_, name, value);
    return true;
}


bool GribToSpec::get(const std::string& name, int& value) const
{
    if (long v = 0; get(name, v)) {
        ASSERT(static_cast<long>(static_cast<int>(v)) == v);
        value = static_cast<int>(v);
        return true;
    }

    return false;
}


bool GribToSpec::get(const std::string& name, long& value) const
{
    if (spec_) {
        return spec_->get(name, value);
    }

    lock_type lock;

    const std::string key = get_key(name, handle_);
    if (key.empty()) {
        return false;
    }

    if (cache_get(cache_, key, value)) {
        return true;
    }

    // FIXME: make sure that 'value' is not set if CODES_MISSING_LONG
    int err = codes_get_long(handle_, key.c_str(), &value);
    if (err == CODES_NOT_FOUND || codes_is_missing(handle_, key.c_str(), &err) != 0) {
        static const ProcessingList<long> process{
            { "ni_fix_for_regular_gaussian_grids", ni_fix_for_regular_gaussian_grids() },
        };

        if (get_value(key, Message(handle_, &fixes_), value, process)) {
            cache_set(cache_, name, value);
            return true;
        }

        return false;
    }

    CHECK_ERROR(err, key.c_str());

    cache_set(cache_, name, value);
    return true;
}


bool GribToSpec::get(const std::string& /*name*/, long long& /*value*/) const
{
    return false;
}


bool GribToSpec::get(const std::string& name, std::size_t& value) const
{
    if (cache_get(cache_, name, value)) {
        return true;
    }

    if (long value_long = 0; get(name, value_long)) {
        value = eckit::into_unsigned<size_t>(value_long);
        cache_set(cache_, name, value);
        return true;
    }

    return false;
}


bool GribToSpec::get(const std::string& name, float& value) const
{
    if (cache_get(cache_, name, value)) {
        return true;
    }

    if (double v = 0; get(name, v)) {
        value = static_cast<float>(v);
        cache_set(cache_, name, value);
        return true;
    }

    return false;
}


bool GribToSpec::get(const std::string& name, double& value) const
{
    if (spec_) {
        return spec_->get(name, value);
    }

    lock_type lock;

    ASSERT(name != "grid");

    const auto* key = get_key(name, handle_);

    if (key == nullptr || std::strlen(key) == 0) {
        return false;
    }

    if (cache_get(cache_, key, value)) {
        return true;
    }

    // FIXME: make sure that 'value' is not set if CODES_MISSING_DOUBLE
    int err = codes_get_double(handle_, key, &value);
    if (err == CODES_NOT_FOUND || codes_is_missing(handle_, key, &err) != 0) {
        static const ProcessingList<double> process{
            { "angular_precision", angular_precision() },
            { "dlon", grid_increment(true), _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
            { "dlat", grid_increment(false), _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
            { "west_fix_for_regular_ll", bound_fix_for_regular_ll(true, false) },
            { "east_fix_for_regular_ll", bound_fix_for_regular_ll(true, true) },
            { "south_fix_for_regular_ll", bound_fix_for_regular_ll(false, false) },
            { "north_fix_for_regular_ll", bound_fix_for_regular_ll(false, true) },
            { "longitudeOfLastGridPointInDegrees_fix_for_global_reduced_grids",
              longitudeOfLastGridPointInDegrees_fix_for_global_reduced_grids() },
            { "iDirectionIncrementInDegrees_fix_for_periodic_regular_grids",
              iDirectionIncrementInDegrees_fix_for_periodic_regular_grids() },
            { "latitudeOfFirstGridPointInDegrees_fix_for_gaussian_grids",
              latitudeOfFirstGridPointInDegrees_fix_for_gaussian_grids() },
            { "latitudeOfLastGridPointInDegrees_fix_for_gaussian_grids",
              latitudeOfLastGridPointInDegrees_fix_for_gaussian_grids() },
            { "longitudeOfFirstGridPointInDegrees_fix_for_regular_gaussian_grids",
              longitude_fix_for_regular_gaussian_grids("longitudeOfFirstGridPointInDegrees") },
            { "longitudeOfLastGridPointInDegrees_fix_for_regular_gaussian_grids",
              longitude_fix_for_regular_gaussian_grids("longitudeOfLastGridPointInDegrees") },
        };

        if (get_value(key, Message(handle_, &fixes_), value, process)) {
            cache_set(cache_, name, value);
            return true;
        }

        return false;
    }

    CHECK_ERROR(err, key);

    cache_set(cache_, name, value);
    return true;
}


bool GribToSpec::get(const std::string& /*name*/, std::vector<int>& /*value*/) const
{
    return false;
}


bool GribToSpec::get(const std::string& name, std::vector<long>& value) const
{
    if (spec_) {
        return spec_->get(name, value);
    }

    lock_type lock;

    const auto* key = get_key(name, handle_);

    ASSERT(key != nullptr);
    if (std::strlen(key) == 0) {
        return false;
    }

    if (cache_get(cache_, key, value)) {
        return true;
    }

    size_t count = 0;
    CHECK_CALL(codes_get_size(handle_, key, &count));
    ASSERT(count > 0);

    size_t size = count;
    value.resize(size);
    CHECK_CALL(codes_get_long_array(handle_, key, value.data(), &size));
    ASSERT(count == size);

    // gridType=reduced_ll pl is (assumed) regional, otherwise assumed global
    if (name == "pl" && get_string("gridType") != "reduced_ll") {
        // a Gaussian row has points (as the legacy iterator, of the number of points)
        if (auto zero = std::find(value.begin(), value.end(), 0); zero != value.end()) {
            throw eckit::geo::exception::GridError(
                "Invalid pl array: entry at index=" + std::to_string(zero - value.begin()) + " is zero", Here());
        }

        pl_expand_to_global(value);
    }

    cache_set(cache_, name, value);
    return true;
}


bool GribToSpec::get(const std::string& /*name*/, std::vector<long long>& /*value*/) const
{
    return false;
}


bool GribToSpec::get(const std::string& /*name*/, std::vector<std::size_t>& /*value*/) const
{
    return false;
}


bool GribToSpec::get(const std::string& name, std::vector<float>& value) const
{
    if (cache_get(cache_, name, value)) {
        return true;
    }

    if (std::vector<double> v; get(name, v)) {
        value.clear();
        value.reserve(v.size());
        for (const auto& d : v) {
            value.push_back(static_cast<float>(d));
        }

        cache_set(cache_, name, value);
        return true;
    }

    return false;
}


bool GribToSpec::get(const std::string& name, std::vector<double>& value) const
{
    if (spec_) {
        return spec_->get(name, value);
    }

    lock_type lock;

    if (name == "rotation" && !rotated_) {
        return false;
    }

    const auto* key = get_key(name, handle_);

    // NOTE: MARS client sets 'grid=vector' (deprecated) which needs to be compared against GRIB gridName
    ASSERT(key != nullptr);
    if (std::strlen(key) == 0 || std::strncmp(key, "gridName", 8) == 0) {
        return false;
    }

    if (cache_get(cache_, key, value)) {
        return true;
    }

    static const ProcessingList<std::vector<double>> process{
        { "grid", vector_double({ "xDirectionGridLengthInMetres", "yDirectionGridLengthInMetres" }),
          is("gridType", "lambert_azimuthal_equal_area") },
        { "grid", vector_double({ "DxInMetres", "DyInMetres" }),
          _or(is("gridType", "lambert"), is("gridType", "polar_stereographic")) },
        { "grid", vector_double({ "DiInMetres", "DjInMetres" }), is("gridType", "mercator") },
        { "grid", vector_double({ "dx", "dy" }), is("gridType", "space_view") },
        { "rotation", vector_double({ "latitudeOfSouthernPoleInDegrees", "longitudeOfSouthernPoleInDegrees" }),
          _or(_or(_or(is("gridType", "rotated_ll"), is("gridType", "rotated_gg")), is("gridType", "rotated_sh")),
              is("gridType", "reduced_rotated_gg")) },
    };

    if (get_value(key, Message(handle_, &fixes_), value, process)) {
        cache_set(cache_, name, value);
        return true;
    }

    // FIXME make logic consistent for ::get(,*)
    if (codes_is_defined(handle_, key) == 0) {
        return false;
    }

    size_t count = 0;
    int err = codes_get_size(handle_, key, &count);
    CHECK_ERROR(err, key);

    ASSERT(count > 0);
    size_t size = count;

    value.resize(count);

    CHECK_CALL(codes_get_double_array(handle_, key, value.data(), &size));
    ASSERT(count == size);

    ASSERT(!value.empty());

    cache_set(cache_, name, value);
    return true;
}


bool GribToSpec::get(const std::string& /*name*/, std::vector<std::string>& /*value*/) const
{
    return false;
}


void GribToSpec::pl_expand_to_global(std::vector<long>& pl) const
{
    auto N = get_long("N");
    if (pl.size() == 2 * N) {
        return;
    }

    const auto lat1 = get_double("latitudeOfFirstGridPointInDegrees");
    const auto lat2 = get_double("latitudeOfLastGridPointInDegrees");

    const auto increasing = lat1 < lat2;
    const auto& lats(eckit::geo::util::gaussian_latitudes(N, increasing));
    const auto eps = gaussian_precision(handle_);

    auto approx = [=](double a, double b) { return increasing ? a + eps < b : a - eps > b; };
    const auto j = std::distance(lats.begin(), std::lower_bound(lats.begin(), lats.end(), lat1, approx));
    const auto lat2_expected = lats[j + pl.size() - 1];
    if (j + pl.size() > 2 * N || !eckit::types::is_approximately_equal<double>(lat2, lat2_expected, eps)) {
        wrongly_encoded_grib_error("GribToSpec: cropped 'pl' doesn't align to global latitudes: start=" + std::to_string(j) + " + #pl=" + std::to_string(pl.size()) + " <= #lats=" + std::to_string(lats.size()));
    }

    std::vector<long> pl_global(2 * N, 0);
    std::copy(pl.begin(), pl.end(), pl_global.begin() + j);
    pl.swap(pl_global);
}


const Spec& GribToSpec::spec(const std::string& name) const
{
    return spec_ ? spec_->spec(name) : Spec::spec(name);
}


void GribToSpec::json(eckit::JSON& j) const
{
    if (spec_) {
        spec_->json(j);
        return;
    }

    j.startObject();

    auto* kit = codes_keys_iterator_new(
        handle_, CODES_KEYS_ITERATOR_SKIP_DUPLICATES | CODES_KEYS_ITERATOR_SKIP_READ_ONLY, "geography");
    ASSERT(kit != nullptr);

    for (; codes_keys_iterator_next(kit) != 0;) {
        const auto* name = codes_keys_iterator_get_name(kit);

        int err = 0;
        bool is_missing = 0 != codes_is_missing(handle_, name, &err);
        CHECK_ERROR(err, name);

        if (is_missing) {
            j << name << "MISSING";
            continue;
        }

        size_t size = 0;
        CHECK_CALL(codes_get_size(handle_, name, &size));

        int type = 0;
        CHECK_CALL(codes_get_native_type(handle_, name, &type));

        if (size > 1) {
            if (type == CODES_TYPE_LONG) {
                std::vector<long> array(size);

                auto size_read = size;
                CHECK_CALL(codes_get_long_array(handle_, name, array.data(), &size_read));
                ASSERT(size == size_read);

                j << name;
                j.startList();
                for (const auto& value : array) {
                    j << value;
                }
                j.endList();
                continue;
            }

            if (type == CODES_TYPE_DOUBLE) {
                std::vector<double> array(size);

                auto size_read = size;
                CHECK_CALL(codes_get_double_array(handle_, name, array.data(), &size_read));
                ASSERT(size == size_read);

                j << name;
                j.startList();
                for (const auto& value : array) {
                    j << value;
                }
                j.endList();
                continue;
            }

            (j << name).startList().endList();
            continue;
        }

        if (type == CODES_TYPE_LONG) {
            long value = 0;
            CHECK_CALL(codes_get_long(handle_, name, &value));
            j << name << value;
            continue;
        }

        if (type == CODES_TYPE_DOUBLE) {
            double value = 0;
            CHECK_CALL(codes_get_double(handle_, name, &value));
            j << name << value;
            continue;
        }

        if (type == CODES_TYPE_STRING) {
            char value[1024] = {
                0,
            };
            size_t length = sizeof(value);
            CHECK_CALL(codes_get_string(handle_, name, value, &length));
            j << name << value;
            continue;
        }

        j << name
          << (type == CODES_TYPE_UNDEFINED ? "UNDEFINED"
              : type == CODES_TYPE_BYTES   ? "BYTES"
              : type == CODES_TYPE_SECTION ? "SECTION"
              : type == CODES_TYPE_LABEL   ? "LABEL"
              : type == CODES_TYPE_MISSING ? "MISSING"
                                           : "?");
    }

    codes_keys_iterator_delete(kit);
    j.endObject();
}


#undef CHECK_ERROR
#undef CHECK_CALL


}  // namespace eccodes::geo
