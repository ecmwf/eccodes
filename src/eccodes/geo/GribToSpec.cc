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
#include <ostream>
#include <sstream>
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
        { "east", "longitudeOfLastGridPointInDegrees_fix_for_periodic_regular_grids",
          _and(_or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")), is("iScansNegatively", 0L)) },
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


// Longitudes around the globe are periodic, of the exact increment (360/Ni, see grid_increment), so the last longitude is
// of the first and that increment: the first/last longitudes as encoded (to the angular precision) don't span Ni - 1 exact
// increments (e.g. 0.042/359.958 of Ni=4320, of increment 0.083 as encoded)
ProcessingT<double>* longitudeOfLastGridPointInDegrees_fix_for_periodic_regular_grids()
{
    return new ProcessingT<double>([](codes_handle* h, double& Lon2) {
        CHECK_CALL(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &Lon2));

        double Lon1 = 0.;
        long Ni = 0;
        CHECK_CALL(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &Lon1));
        CHECK_CALL(codes_get_long(h, "Ni", &Ni));
        if (Ni < 2) {
            return true;
        }

        const auto span = eckit::geo::PointLonLat::normalise_angle_to_minimum(Lon2, Lon1) - Lon1;

        double inc = span / static_cast<double>(Ni - 1);
        if (long given = 0; codes_get_long(h, "iDirectionIncrementGiven", &given) == CODES_SUCCESS && given != 0 &&
                            codes_is_well_defined(h, "iDirectionIncrementInDegrees")) {
            CHECK_CALL(codes_get_double(h, "iDirectionIncrementInDegrees", &inc));
        }

        double eps = 0.;
        ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps));

        if (eckit::types::is_approximately_equal(span + inc, 360., 1.5 * eps)) {
            Lon2 = Lon1 + 360. * static_cast<double>(Ni - 1) / static_cast<double>(Ni);
        }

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


ProcessingT<double>* grid_increment(const char* inc_key, const char* incgiven_key,
                                    const char* x0_key, const char* x1_key, const char* n_key, const char* sign_key)
{
    return new ProcessingT<double>([=](const Message& h, double& value) {
        bool given = false;
        if (long incgiven = 0; codes_is_well_defined(h, inc_key) && (codes_get_long(h, incgiven_key, &incgiven) == CODES_SUCCESS) && (incgiven != 0)) {
            CHECK_CALL(h.get_double(inc_key, &value));
            given = value != CODES_MISSING_DOUBLE;
        }

        if (codes_is_well_defined(h, x0_key) && codes_is_well_defined(h, x1_key) && codes_is_well_defined(h, n_key) && codes_is_well_defined(h, sign_key)) {
            double x0 = 0.;
            CHECK_CALL(h.get_double(x0_key, &x0));

            double x1 = 0.;
            CHECK_CALL(h.get_double(x1_key, &x1));

            long n = 0;
            CHECK_CALL(codes_get_long(h, n_key, &n));

            if (n == 0) {
                throw eckit::geo::exception::GridError("GribToSpec: number of points is zero, invalid increment", Here());
            }

            // a single point, of the increment given (if any)
            if (n == 1) {
                value = given ? value : 0.;
                return true;
            }

            long sign = 0;
            CHECK_CALL(codes_get_long(h, sign_key, &sign));

            // For longitudes, adjust x1 to respect positive/negative increment
            if (STR_EQUAL(n_key, "Ni") && (sign == 0 ? x0 < x1 : x1 < x0)) {
                x1 += sign == 0 ? -360. : 360.;
            }

            auto value_calculated = (x1 - x0) / static_cast<double>(sign != 0 ? (n - 1) : (1 - n));

            double eps = 0.;
            ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps));

            // longitudes around the globe (to 3/2 the angular precision, of the first/last longitudes and the increment)
            // are periodic, so of the exact increment
            if (STR_EQUAL(n_key, "Ni")) {
                const auto inc = given ? value : value_calculated;
                if (eckit::types::is_approximately_equal(std::abs(x1 - x0 + inc), 360., 1.5 * eps)) {
                    value = 360. / static_cast<double>(n) * (inc < 0. ? -1. : 1.);
                    return true;
                }
            }

            // an increment of a division of the globe (360/m degrees) is exact (e.g. 1/3 degree, given as 0.333333): the
            // division nearest the increment calculated, if given (or calculated) to the angular precision, and its points
            // are within the first/last points (each rounded outwards) by twice the precision at most, so the grid is of
            // these points
            if (value_calculated != 0.) {
                const auto exact = 360. / std::round(360. / std::abs(value_calculated));
                const auto shortfall = (std::abs(value_calculated) - exact) * static_cast<double>(n - 1);
                if (eckit::types::is_approximately_equal(exact, std::abs(given ? value : value_calculated), std::max(eps, 1e-6)) &&
                    -1e-9 <= shortfall && shortfall <= 2. * std::max(eps, 1e-6)) {
                    value = std::copysign(exact, value_calculated);
                    return true;
                }
            }

            // an increment given is consistent with the first/last points (each rounded to the precision, either way) if
            // their span is within twice the precision
            if (given) {
                if (const auto tolerance = std::max(1e-6, 2. * eps / static_cast<double>(n - 1));
                    !eckit::types::is_approximately_equal(value, value_calculated, tolerance)) {
                    wrongly_encoded_grib(
                        "GribToSpec: inconsistent increment: '" + std::string{ inc_key } +
                        "'=" + std::to_string(value) + " ~= " + std::to_string(value_calculated) +
                        " (calculated from '" + std::string{ x0_key } + "'=" + std::to_string(x0) +
                        ", '" + std::string{ x1_key } + "'=" + std::to_string(x1) +
                        ", '" + std::string{ n_key } + "'=" + std::to_string(n) +
                        ", '" + std::string{ sign_key } + "'=" + std::to_string(sign) + ")");
                    value = value_calculated;
                }
            }
            else {
                value = value_calculated;
            }

            return true;
        }

        return false;
    });
}


// Bounds (first/last points) of regular lat/lon grids (and latitudes of reduced lat/lon grids), as of the grid: angles are
// rounded to the angular precision, so a grid offset by a fraction of a repeating fraction increment isn't encoded
// exactly (e.g. by half of 1/120 degree, 0.0041666... as 0.004166); the lower (west/south) bound is offset by the nearest
// fraction k/m of the increment (of the first m, of the divisors of 120, the powers of 2 to 64, and 240; fractions closer
// together than the precision aren't told apart, so aren't snapped to), and the upper (east/north) bound is the point
// nearest it, if within twice the precision (angles rounded either way, e.g. outwards); only of the increment as encoded,
// or of a division of the globe (e.g. 1/3 degree, given as 0.333333), as one calculated from the bounds is as imprecise as
// they are
ProcessingT<double>* bound_fix_for_regular_ll(bool longitude, bool upper)
{
    return new ProcessingT<double>([=](const Message& h, double& value) {
        static const std::unique_ptr<ProcessingT<double>> dlon(grid_increment("iDirectionIncrementInDegrees", "iDirectionIncrementGiven", "longitudeOfFirstGridPointInDegrees", "longitudeOfLastGridPointInDegrees", "Ni", "iScansPositively"));
        static const std::unique_ptr<ProcessingT<double>> dlat(grid_increment("jDirectionIncrementInDegrees", "jDirectionIncrementGiven", "latitudeOfFirstGridPointInDegrees", "latitudeOfLastGridPointInDegrees", "Nj", "jScansPositively"));
        static constexpr long DENOMINATORS[]{ 1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 16, 20, 24, 30, 32, 40, 60, 64, 120, 240 };

        double first = 0.;
        double last = 0.;
        long scan = 0;
        CHECK_CALL(h.get_double(longitude ? "longitudeOfFirstGridPointInDegrees" : "latitudeOfFirstGridPointInDegrees", &first));
        CHECK_CALL(h.get_double(longitude ? "longitudeOfLastGridPointInDegrees" : "latitudeOfLastGridPointInDegrees", &last));
        CHECK_CALL(h.get_long(longitude ? "iScansNegatively" : "jScansPositively", &scan));

        const auto first_is_lower = longitude ? scan == 0 : scan != 0;
        const auto lo = first_is_lower ? first : last;
        const auto hi = first_is_lower ? last : first;
        value = upper ? hi : lo;

        double eps = 0.;
        ASSERT(std::unique_ptr<ProcessingT<double>>(angular_precision())->eval(h, eps));

        double inc = 0.;
        if (!(eps > 0.) || !(longitude ? dlon : dlat)->eval(h, inc) || inc == 0.) {
            return true;
        }

        inc = std::abs(inc);
        if (!eckit::types::is_approximately_equal(std::round(360. / inc) * inc, 360., 1e-9)) {
            const auto* inc_key = longitude ? "iDirectionIncrementInDegrees" : "jDirectionIncrementInDegrees";
            long given = 0;
            double encoded = 0.;
            if (codes_get_long(h, longitude ? "iDirectionIncrementGiven" : "jDirectionIncrementGiven", &given) != CODES_SUCCESS ||
                given == 0 || !codes_is_well_defined(h, inc_key) || h.get_double(inc_key, &encoded) != CODES_SUCCESS ||
                inc != std::abs(encoded)) {
                return true;
            }
        }

        const auto tolerance = 2. * eps;

        auto lower = lo;
        const auto shift = lo - inc * std::floor(lo / inc);
        for (const auto m : DENOMINATORS) {
            if (inc / static_cast<double>(m) <= 2. * tolerance) {
                break;
            }
            if (const auto offset = std::round(shift / inc * static_cast<double>(m)) * inc / static_cast<double>(m);
                std::abs(offset - shift) <= tolerance) {
                lower = lo - shift + offset;
                break;
            }
        }

        auto bound = lower;
        if (upper) {
            const auto span = hi - lower + (longitude && hi < lower ? 360. : 0.);
            const auto diff = std::round(span / inc) * inc - span;
            bound = std::abs(diff) <= tolerance ? hi + diff : hi;
        }

        // as encoded if the same (to a small tolerance), latitudes within the poles
        if (!eckit::types::is_approximately_equal(bound, value, 1e-9)) {
            value = longitude ? bound : std::clamp(bound, -90., 90.);
        }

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
            { "dlon", grid_increment("iDirectionIncrementInDegrees", "iDirectionIncrementGiven", "longitudeOfFirstGridPointInDegrees", "longitudeOfLastGridPointInDegrees", "Ni", "iScansPositively"), _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
            { "dlat", grid_increment("jDirectionIncrementInDegrees", "jDirectionIncrementGiven", "latitudeOfFirstGridPointInDegrees", "latitudeOfLastGridPointInDegrees", "Nj", "jScansPositively"), _or(is("gridType", "regular_ll"), is("gridType", "rotated_ll")) },
            { "west_fix_for_regular_ll", bound_fix_for_regular_ll(true, false) },
            { "east_fix_for_regular_ll", bound_fix_for_regular_ll(true, true) },
            { "south_fix_for_regular_ll", bound_fix_for_regular_ll(false, false) },
            { "north_fix_for_regular_ll", bound_fix_for_regular_ll(false, true) },
            { "longitudeOfLastGridPointInDegrees_fix_for_global_reduced_grids",
              longitudeOfLastGridPointInDegrees_fix_for_global_reduced_grids() },
            { "iDirectionIncrementInDegrees_fix_for_periodic_regular_grids",
              iDirectionIncrementInDegrees_fix_for_periodic_regular_grids() },
            { "longitudeOfLastGridPointInDegrees_fix_for_periodic_regular_grids",
              longitudeOfLastGridPointInDegrees_fix_for_periodic_regular_grids() },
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
