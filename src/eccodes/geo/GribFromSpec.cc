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


#include "eccodes/geo/GribFromSpec.h"

#include <algorithm>
#include <memory>
#include <cmath>
#include <cstring>

#include "eckit/geo/Exceptions.h"
#include "eckit/geo/Figure.h"
#include "eckit/geo/Grid.h"
#include "eckit/geo/PointLonLat.h"
#include "eckit/geo/PointXY.h"
#include "eckit/geo/Projection.h"
#include "eckit/geo/Range.h"
#include "eckit/spec/Spec.h"
#include "eckit/geo/area/BoundingBox.h"
#include "eckit/geo/figure/Earth.h"
#include "eckit/geo/figure/Sun.h"
#include "eckit/geo/grid/reduced/HEALPix.h"
#include "eckit/geo/grid/reduced/ReducedLonLat.h"
#include "eckit/geo/grid/reduced/ReducedGaussian.h"
#include "eckit/geo/grid/regular/RegularGaussian.h"
#include "eckit/geo/grid/regular/SpaceView.h"
#include "eckit/geo/order/RegularScan.h"
#include "eckit/geo/grid/SphericalHarmonics.h"
#include "eckit/geo/projection/Rotation.h"
#include "eckit/geo/util/mutex.h"
#include "eckit/types/FloatCompare.h"

#include "eccodes/Spec.h"
#include "eccodes/geo/eckit.h"

#include "grib_api_internal.h"

namespace eccodes::geo
{


namespace
{


eckit::geo::util::recursive_mutex MUTEX;


class lock_type
{
    eckit::geo::util::lock_guard<eckit::geo::util::recursive_mutex> lock_guard_{ MUTEX };
};


using ::eckit::geo::Point;
using ::eckit::geo::PointLonLat;
using ::eckit::geo::PointXY;
using ::eckit::types::is_approximately_equal;


static inline double normalise_longitude(const double& lon, const double& minimum)
{
    return PointLonLat::normalise_angle_to_minimum(lon, minimum);
}


struct BoundingBox
{
    BoundingBox(double _north, double _west, double _south, double _east) :
        north(_north), west(_west), south(_south), east(_east) {}

    explicit BoundingBox(const ::eckit::geo::area::BoundingBox& bbox) :
        BoundingBox(bbox.north(), bbox.west(), bbox.south(), bbox.east()) {}

    explicit BoundingBox(PointLonLat first, PointLonLat last) :
        BoundingBox(first.lat(), first.lon(), last.lat(), last.lon()) {}

    static BoundingBox make_from_points_minmax(const Grid& grid)
    {
        const auto points = grid.to_points();
        ASSERT(!points.empty());

        auto n = std::get<PointLonLat>(points.front()).lat();
        auto w = std::get<PointLonLat>(points.front()).lon();
        auto s = n;
        auto e = w;

        for (const auto& point : points) {
            const auto& p = std::get<PointLonLat>(point);

            if (n < p.lat()) {
                n = p.lat();
            }
            else if (s > p.lat()) {
                s = p.lat();
            }

            if (w > p.lon()) {
                w = p.lon();
            }
            else if (e < p.lon()) {
                e = p.lon();
            }
        }

        return { n, w, s, e };
    }

    void fillGrib(grib_info& info) const
    {
        // Warning: scanning mode not considered
        info.grid.latitudeOfFirstGridPointInDegrees = north;
        info.grid.longitudeOfFirstGridPointInDegrees = west;
        info.grid.latitudeOfLastGridPointInDegrees = south;
        info.grid.longitudeOfLastGridPointInDegrees = east;

        info.extra_set("expandBoundingBox", 1L);
    }

    const double north;
    const double west;
    const double south;
    const double east;
};


struct Rotation
{
    Rotation(double south_pole_lat, double south_pole_lon, double south_pole_angle) :
        south_pole_lat_(south_pole_lat), south_pole_lon_(south_pole_lon), south_pole_angle_(south_pole_angle) {}

    explicit Rotation(const ::eckit::geo::projection::Rotation& r) :
        Rotation(r.south_pole().lat(),
                 r.south_pole().lon(),
                 r.angle()) {}

    void fillGrib(grib_info& info) const
    {
        info.grid.latitudeOfSouthernPoleInDegrees = south_pole_lat_;
        info.grid.longitudeOfSouthernPoleInDegrees = south_pole_lon_;
        info.grid.angleOfRotationInDegrees = south_pole_angle_;
    }

private:
    const double south_pole_lat_;
    const double south_pole_lon_;
    const double south_pole_angle_;
};


// The scanning mode of a grid's order: all of its flags, as the message can have those of another grid. Alternating
// rows are GRIB2 only (GRIB1 has the flag, read-only 0), so that flag is set if alternating or to unset it.
class ScanningMode
{
public:
    explicit ScanningMode(const std::string& order) :
        scan_(order) {}

    void fillGrib(grib_info& info, const codes_handle* h) const
    {
        info.grid.iScansNegatively = iScansNegatively();
        info.grid.jScansPositively = jScansPositively();
        info.extra_set("jPointsAreConsecutive", jPointsAreConsecutive());
        if (long alternating = 0; scan_.is_scan_alternating() ||
                                  (codes_get_long(h, "alternativeRowScanning", &alternating) == CODES_SUCCESS && alternating != 0)) {
            info.extra_set("alternativeRowScanning", alternativeRowScanning());
        }
    }

    void set(codes_handle* h) const
    {
        CHECK_CALL(codes_set_long(h, "iScansNegatively", iScansNegatively()));
        CHECK_CALL(codes_set_long(h, "jScansPositively", jScansPositively()));
        CHECK_CALL(codes_set_long(h, "jPointsAreConsecutive", jPointsAreConsecutive()));
        CHECK_CALL(codes_set_long(h, "alternativeRowScanning", alternativeRowScanning()));
    }

private:
    long iScansNegatively() const { return scan_.is_scan_i_positive() ? 0L : 1L; }
    long jScansPositively() const { return scan_.is_scan_j_positive() ? 1L : 0L; }
    long jPointsAreConsecutive() const { return scan_.is_scan_i_then_j() ? 0L : 1L; }
    long alternativeRowScanning() const { return scan_.is_scan_alternating() ? 1L : 0L; }

    const ::eckit::geo::order::RegularScan scan_;
};


// Code table 3.2: only codes 1, 3 and 7 need the figure size, the others (below) define it
class Shape
{
public:
    explicit Shape(const ::eckit::geo::Figure& figure) :
        figure_(figure) {}

    static long table_32_code(const ::eckit::geo::Figure& figure)
    {
        static const struct
        {
            long code;
            double a;
            double b;
        } CODES[]{
            { 0, ::eckit::geo::figure::DatumGRIB1::a, ::eckit::geo::figure::DatumGRIB1::b },
            { 2, ::eckit::geo::figure::DatumIau1965::a, ::eckit::geo::figure::DatumIau1965::b },
            { 4, ::eckit::geo::figure::DatumGrs80::a, ::eckit::geo::figure::DatumGrs80::b },
            { 5, ::eckit::geo::figure::DatumWgs84::a, ::eckit::geo::figure::DatumWgs84::b },
            { 6, ::eckit::geo::figure::DatumIFS::a, ::eckit::geo::figure::DatumIFS::b },
            { 8, ::eckit::geo::figure::DatumWgs84Sphere::a, ::eckit::geo::figure::DatumWgs84Sphere::b },
            { 11, ::eckit::geo::figure::DatumSun::a, ::eckit::geo::figure::DatumSun::b },
        };

        for (const auto& [code, a, b] : CODES) {
            if (is_approximately_equal(figure.a(), a) && is_approximately_equal(figure.b(), b)) {
                return code;
            }
        }

        return figure.spherical() ? 1 : 7;
    }

    // GRIB2 only
    void fillGrib(grib_info& info) const
    {
        static const std::string SHAPE{ "shapeOfTheEarth" };
        static const auto* A = "earthMajorAxis";
        static const auto* B = "earthMinorAxis";

        // check if shape is already set/provided
        for (long j = 0; j < info.packing.extra_settings_count; ++j) {
            if (const auto& set = info.packing.extra_settings[j];
                set.name == SHAPE && set.type == CODES_TYPE_LONG) {
                return;
            }
        }

        const auto code = table_32_code(figure_);
        info.extra_set(SHAPE.c_str(), code);

        switch (code) {
            case 1:
                info.extra_set("radius", figure_.R());
                break;
            case 3:
                info.extra_set(A, figure_.a() / 1000.);
                info.extra_set(B, figure_.b() / 1000.);
                break;
            case 7:
                info.extra_set(A, figure_.a());
                info.extra_set(B, figure_.b());
                break;
            default:
                break;
        }
    }

private:
    // -- Members

    const ::eckit::geo::Figure& figure_;
};


void set_grid_type_regular_ll(grib_info& info, const codes_handle* h, const Grid& grid, const BasicAngle& basic_angle)
{
    const auto rotated = grid.projection().type() == "rotation";
    info.grid.grid_type = rotated ? CODES_UTIL_GRID_SPEC_ROTATED_LL : CODES_UTIL_GRID_SPEC_REGULAR_LL;

    const auto& g =
        dynamic_cast<const ::eckit::geo::grid::Regular&>(grid);

    ScanningMode(g.order()).fillGrib(info, h);

    // ECC-2318: a single column (dx=0) or row (dy=0) is of the default direction
    if (is_approximately_equal(g.dx(), 0.)) {
        info.grid.iScansNegatively = 0L;
    }
    if (is_approximately_equal(g.dy(), 0.)) {
        info.grid.jScansPositively = 0L;
    }

    ASSERT((g.dx() < 0) == (info.grid.iScansNegatively == 1L));
    ASSERT((0 < g.dy()) == (info.grid.jScansPositively == 1L));

    info.grid.iDirectionIncrementInDegrees = std::abs(g.dx());  // west-east
    info.grid.jDirectionIncrementInDegrees = std::abs(g.dy());  // south-north

    info.grid.Ni = static_cast<long>(g.nx());
    info.grid.Nj = static_cast<long>(g.ny());

    // first/last grid points are in the grid's own (unrotated) frame, as encoded
    const auto& x = g.x().values();
    const auto& y = g.y().values();
    BoundingBox bbox(PointLonLat{ x.front(), y.front() }, PointLonLat{ x.back(), y.back() });
    bbox.fillGrib(info);

    if (rotated) {
        Rotation rotation(dynamic_cast<const ::eckit::geo::projection::Rotation&>(grid.projection()));
        rotation.fillGrib(info);
    }

    if (basic_angle.num != 0) {
        ASSERT(basic_angle.num > 0);
        ASSERT(basic_angle.den > 0);

        BasicAngle basic(basic_angle.num, basic_angle.den);
        basic.fillGrib(info);
    }
}


void set_grid_type_regular_gg(grib_info& info, const codes_handle* h, const Grid& grid)
{
    const auto rotated = grid.projection().type() == "rotation";
    info.grid.grid_type = rotated ? CODES_UTIL_GRID_SPEC_ROTATED_GG : CODES_UTIL_GRID_SPEC_REGULAR_GG;

    const auto& g =
        dynamic_cast<const ::eckit::geo::grid::regular::RegularGaussian&>(grid);

    // the increment of the ni longitudes around the globe (4N by default)
    const auto ni = g.ni() != 0 ? g.ni() : 4 * g.N();
    info.grid.N = static_cast<long>(g.N());
    info.grid.iDirectionIncrementInDegrees = 360. / static_cast<double>(ni);

    ScanningMode(g.order()).fillGrib(info, h);

    info.grid.Ni = static_cast<long>(g.nx());
    info.grid.Nj = static_cast<long>(g.ny());

    // first/last grid points are in the grid's own (unrotated) frame, as encoded
    const auto& x = g.x().values();
    const auto& y = g.y().values();
    BoundingBox bbox(PointLonLat{ x.front(), y.front() }, PointLonLat{ x.back(), y.back() });
    bbox.fillGrib(info);

    if (rotated) {
        Rotation rotation(dynamic_cast<const ::eckit::geo::projection::Rotation&>(grid.projection()));
        rotation.fillGrib(info);
    }
}


void set_grid_type_reduced_ll(grib_info& info, const Grid& grid)
{
    info.grid.grid_type = CODES_UTIL_GRID_SPEC_REDUCED_LL;

    const auto& g =
        dynamic_cast<const ::eckit::geo::grid::reduced::ReducedLonLat&>(grid);

    info.grid.pl = g.pl().data();
    info.grid.pl_size = static_cast<long>(g.pl().size());
    info.grid.Nj = static_cast<long>(g.ny());

    const auto& pl = g.pl();
    ASSERT(!pl.empty());

    auto max_pl = *std::max_element(pl.begin(), pl.end());
    ASSERT(max_pl >= 2);

    const auto& bbox = g.boundingBox();
    const auto east = bbox.periodic() ? bbox.west() + 360. - 360. / static_cast<double>(max_pl) : bbox.east();

    BoundingBox(bbox.north(), bbox.west(), bbox.south(), east).fillGrib(info);
}


void set_grid_type_reduced_gg(grib_info& info, const Grid& grid)
{
    const auto rotated = grid.projection().type() == "rotation";
    info.grid.grid_type = rotated ? CODES_UTIL_GRID_SPEC_REDUCED_ROTATED_GG : CODES_UTIL_GRID_SPEC_REDUCED_GG;

    const auto& g =
        dynamic_cast<const ::eckit::geo::grid::reduced::ReducedGaussian&>(grid);

    // the rows with points (a sub-area has fewer), of their pl (number of points of the whole parallel)
    size_t first = 0;
    size_t last = g.latitudes().size();
    while (first < last && g.longitudes(first).empty()) {
        ++first;
    }
    while (last > first && g.longitudes(last - 1).empty()) {
        --last;
    }
    ASSERT(first < last);

    info.grid.pl = g.pl().data() + first;
    info.grid.pl_size = static_cast<long>(last - first);
    info.grid.N = static_cast<long>(g.N());
    info.grid.Nj = static_cast<long>(last - first);

    if (rotated) {
        // first/last grid points are in the grid's own (unrotated) frame, as encoded
        auto west = g.longitudes(first).front();
        auto east = g.longitudes(first).back();
        for (size_t j = first + 1; j < last; ++j) {
            if (const auto& lons = g.longitudes(j); !lons.empty()) {
                west = std::min(west, lons.front());
                east = std::max(east, lons.back());
            }
        }
        BoundingBox(g.latitudes()[first], west, g.latitudes()[last - 1], east).fillGrib(info);

        Rotation rotation(dynamic_cast<const ::eckit::geo::projection::Rotation&>(grid.projection()));
        rotation.fillGrib(info);
    }
    else {
        BoundingBox::make_from_points_minmax(g).fillGrib(info);
    }
}


void set_grid_type_unstructured(grib_info& info, const Grid& grid)
{
    info.grid.grid_type = CODES_UTIL_GRID_SPEC_UNSTRUCTURED;

    // the grid by its uid: of a list of points, the uid eckit::geo caches its coordinates under (written to its cache
    // if writable, so other processes find them by uid too)
    info.extra_set("uuidOfHGrid", grid.uid().c_str());

    // and by its type and arrangement (FESOM, ORCA), or its number of grid (ICON)
    if (const auto type = grid.type(); type == "FESOM" || type == "ORCA") {
        info.extra_set("unstructuredGridType", grid.name().c_str());
        info.extra_set("unstructuredGridSubtype", grid.arrangement().c_str());
    }
    else if (type == "ICON") {
        // keys not static in the if init-statements: icpc 2023 (EDG) shares function-local statics of the same name
        const auto& catalog = grid.catalog();
        const char* const keys[][2]{
            { "icon_number_of_grid_used", "numberOfGridUsed" },
            { "icon_number_of_grid_in_reference", "numberOfGridInReference" },
        };
        for (const auto& [catalog_key, grib_key] : keys) {
            if (catalog.has(catalog_key)) {
                info.extra_set(grib_key, static_cast<long>(catalog.get_unsigned(catalog_key)));
            }
        }
    }
}


void set_grid_type_healpix(grib_info& info, const Grid& grid)
{
    info.grid.grid_type = GRIB_UTIL_GRID_SPEC_HEALPIX;

    const auto& g(dynamic_cast<const ::eckit::geo::grid::reduced::HEALPix&>(grid));

    info.grid.N = static_cast<long>(g.Nside());
    info.grid.longitudeOfFirstGridPointInDegrees = 45.;

    info.extra_set("orderingConvention", g.order().c_str());
}


void set_grid_type_spherical_harmonics(grib_info& info, const Grid& grid)
{
    info.grid.grid_type = CODES_UTIL_GRID_SPEC_SH;

    const auto& g(dynamic_cast<const ::eckit::geo::grid::SphericalHarmonics&>(grid));

    info.grid.truncation = static_cast<long>(g.truncation());

    // MIR-131: repacking must happen, so computeLaplacianOperator is set
    info.packing.packing_type = CODES_UTIL_PACKING_TYPE_SPECTRAL_COMPLEX;
    info.packing.computeLaplacianOperator = 1;
    info.packing.truncateLaplacian = 1;
    // info.packing.laplacianOperator = 0;
}


// GRIB1 cannot encode LaD, GRIB2 negative longitudes
double grib_longitude(double lon, long edition)
{
    return edition == 2 ? normalise_longitude(lon, 0) : lon;
}


void set_projected(grib_info& info, const codes_handle* h, const ::eckit::geo::grid::Regular& grid, long edition)
{
    const auto first = std::get<PointLonLat>(grid.first_point());

    info.grid.latitudeOfFirstGridPointInDegrees = first.lat();
    info.grid.longitudeOfFirstGridPointInDegrees = grib_longitude(first.lon(), edition);

    info.grid.Ni = static_cast<long>(grid.nx());
    info.grid.Nj = static_cast<long>(grid.ny());

    // the scanning directions are in the scanning mode, not in the increments
    info.extra_set("DxInMetres", std::abs(grid.dx()));
    info.extra_set("DyInMetres", std::abs(grid.dy()));

    ScanningMode(grid.order()).fillGrib(info, h);

    // GRIB1 figures (see encoding_edition), GRIB2 as other grids
    if (edition == 1) {
        info.extra_set("earthIsOblate", grid.figure() == ::eckit::geo::figure::EarthIau1965{} ? 1L : 0L);
    }
}


void set_grid_type_lambert_azimuthal_equal_area(grib_info& info, const codes_handle* h, const Grid& grid, long edition)
{
    info.grid.grid_type = CODES_UTIL_GRID_SPEC_LAMBERT_AZIMUTHAL_EQUAL_AREA;

    const auto& projection = grid.projection().spec();
    info.extra_set("standardParallelInDegrees", projection.get_double("lat_0", 0.));
    info.extra_set("centralLongitudeInDegrees", grib_longitude(projection.get_double("lon_0", 0.), edition));

    set_projected(info, h, dynamic_cast<const ::eckit::geo::grid::Regular&>(grid), edition);
}


void set_grid_type_grid_type_lambert(grib_info& info, const codes_handle* h, const Grid& grid, long edition)
{
    info.grid.grid_type = CODES_UTIL_GRID_SPEC_LAMBERT_CONFORMAL;

    // the projection is not rotated
    info.grid.latitudeOfSouthernPoleInDegrees = -90.;
    info.grid.longitudeOfSouthernPoleInDegrees = 0.;

    const auto& projection = grid.projection().spec();
    const auto lat_1 = projection.get_double("lat_1");

    // the projection centre, south pole or north pole (not bipolar), as the message can have another's
    info.extra_set("projectionCentreFlag", lat_1 < 0. ? 128L : 0L);
    info.extra_set("Latin1InDegrees", lat_1);
    info.extra_set("Latin2InDegrees", projection.get_double("lat_2", lat_1));
    info.extra_set("LoVInDegrees", grib_longitude(projection.get_double("lon_0", 0.), edition));
    if (edition == 2) {
        info.extra_set("LaDInDegrees", projection.get_double("lat_0", 0.));
    }

    set_projected(info, h, dynamic_cast<const ::eckit::geo::grid::Regular&>(grid), edition);
}


void set_grid_type_polar_stereographic(grib_info& info, const codes_handle* h, const Grid& grid, long edition)
{
    info.grid.grid_type = CODES_UTIL_GRID_SPEC_POLAR_STEREOGRAPHIC;

    const auto& projection = grid.projection().spec();
    const auto lat_0 = projection.get_double("lat_0");

    info.extra_set("orientationOfTheGridInDegrees", grib_longitude(projection.get_double("lon_0", 0.), edition));
    info.extra_set("southPoleOnProjectionPlane", lat_0 < 0. ? 1L : 0L);
    if (edition == 2) {
        info.extra_set("LaDInDegrees", projection.get_double("lat_ts", lat_0));
    }

    set_projected(info, h, dynamic_cast<const ::eckit::geo::grid::Regular&>(grid), edition);
}


// GRIB2 templates without a grib_util grid type, set directly: mercator (3.10), transverse_mercator (3.12), albers
// (3.31) and space_view (3.90)
bool is_set_by_template(const Grid& grid)
{
    const auto p = grid.projection().type();
    return (grid.type() == "regular_xy" && (p == "merc" || p == "tmerc" || p == "aea")) || grid.type() == "space_view";
}


// The values of another grid don't belong to this one (even if as many), so they are a constant field (without bitmap)
// as many as the points, for the caller to replace; the packing stays the caller's, so bitsPerValue is kept: a constant
// field has none (the caller's values would then get the default), so simple packing produces a "large" constant field,
// and a packing without (e.g. CCSDS, whose constant field has no data to repack) gets it back; a change of packing type
// (e.g. second-order to simple) is the caller's to set again
void set_constant_values(codes_handle* h, size_t n)
{
    if (codes_is_defined(h, "bitmapPresent") != 0) {
        CHECK_ERROR(codes_set_long(h, "bitmapPresent", 0), "bitmapPresent");
    }

    long bitsPerValue = 0;
    if (codes_is_defined(h, "bitsPerValue") != 0) {
        CHECK_ERROR(codes_get_long(h, "bitsPerValue", &bitsPerValue), "bitsPerValue");
    }

    long large = 0;
    const bool has_large = bitsPerValue > 0 && codes_is_defined(h, "produceLargeConstantFields") != 0 &&
                           codes_get_long(h, "produceLargeConstantFields", &large) == CODES_SUCCESS;
    if (has_large) {
        CHECK_ERROR(codes_set_long(h, "produceLargeConstantFields", 1), "produceLargeConstantFields");
    }

    const std::vector<double> values(n, 0.);
    CHECK_ERROR(codes_set_double_array(h, "values", values.data(), values.size()), "values");

    if (has_large) {
        CHECK_ERROR(codes_set_long(h, "produceLargeConstantFields", large), "produceLargeConstantFields");
    }

    if (long now = 0; bitsPerValue > 0 && codes_get_long(h, "bitsPerValue", &now) == CODES_SUCCESS && now == 0) {
        CHECK_ERROR(codes_set_long(h, "bitsPerValue", bitsPerValue), "bitsPerValue");
    }
}


void set_figure_and_values(codes_handle* h, const Grid& grid)
{
    auto set_long = [h](const char* key, long value) { CHECK_ERROR(codes_set_long(h, key, value), key); };
    auto set_double = [h](const char* key, double value) { CHECK_ERROR(codes_set_double(h, key, value), key); };

    // the figure, as other grids
    grib_info info;
    Shape(grid.projection().figure()).fillGrib(info);
    for (long j = 0; j < info.packing.extra_settings_count; ++j) {
        const auto& set = info.packing.extra_settings[j];
        set.type == CODES_TYPE_LONG ? set_long(set.name, set.long_value) : set_double(set.name, set.double_value);
    }

    // values (as many as points)
    const auto n = static_cast<long>(grid.size());
    set_long("numberOfDataPoints", n);
    set_long("numberOfValues", n);

    set_constant_values(h, grid.size());
}


void set_space_view(codes_handle* h, const Grid& grid)
{
    auto set_long = [h](const char* key, long value) { CHECK_ERROR(codes_set_long(h, key, value), key); };

    // as GribToSpec: the grid parameters as GRIB, the scanning mode as the order
    const auto& p = dynamic_cast<const ::eckit::geo::grid::regular::SpaceView&>(grid).parameters();
    set_long("edition", 2);
    set_long("gridDefinitionTemplateNumber", 90);

    set_long("Nx", static_cast<long>(p.nx));
    set_long("Ny", static_cast<long>(p.ny));
    set_long("latitudeOfSubSatellitePoint", 0);
    set_long("longitudeOfSubSatellitePoint", std::lround(normalise_longitude(p.lon_0, -180.) * 1e6));
    set_long("dx", std::lround(p.dx));
    set_long("dy", std::lround(p.dy));
    set_long("Xp", std::lround(p.xp * 1e3));
    set_long("Yp", std::lround(p.yp * 1e3));
    set_long("Xo", std::lround(p.xo));
    set_long("Yo", std::lround(p.yo));
    set_long("orientationOfTheGrid", 0);
    set_long("Nr", std::lround(p.nr * 1e6));

    ScanningMode(grid.order()).set(h);

    set_figure_and_values(h, grid);
}


void set_by_template(codes_handle* h, const Grid& grid)
{
    ASSERT(is_set_by_template(grid));

    if (grid.type() == "space_view") {
        set_space_view(h, grid);
        return;
    }

    auto set_long = [h](const char* key, long value) { CHECK_ERROR(codes_set_long(h, key, value), key); };
    auto set_double = [h](const char* key, double value) { CHECK_ERROR(codes_set_double(h, key, value), key); };
    auto centimetres = [](double metres) { return std::lround(metres * 100.); };

    const auto& g = dynamic_cast<const ::eckit::geo::grid::Regular&>(grid);
    const auto& spec = grid.spec();
    const auto& projection = spec.spec("projection");
    const auto x = spec.get_double_vector("x");
    const auto y = spec.get_double_vector("y");
    const auto false_xy = spec.get_double_vector("false_xy", { 0., 0. });
    ASSERT(x.size() == 3 && y.size() == 3 && false_xy.size() == 2);

    const auto type = grid.projection().type();
    const auto tmerc = type == "tmerc";

    set_long("edition", 2);
    set_long("gridDefinitionTemplateNumber", type == "merc" ? 10 : tmerc ? 12
                                                                         : 31);

    if (type == "merc") {
        // as GribToSpec: the first point, and the latitude of true scale; the last point and the grid lengths [mm]
        auto microdegrees = [](double degrees) { return std::lround(degrees * 1e6); };
        const auto first = std::get<PointLonLat>(grid.first_point());
        const auto last = std::get<PointLonLat>(grid.last_point());

        set_long("Ni", static_cast<long>(g.nx()));
        set_long("Nj", static_cast<long>(g.ny()));
        set_long("latitudeOfFirstGridPoint", microdegrees(first.lat()));
        set_long("longitudeOfFirstGridPoint", microdegrees(normalise_longitude(first.lon(), 0)));
        set_long("latitudeOfLastGridPoint", microdegrees(last.lat()));
        set_long("longitudeOfLastGridPoint", microdegrees(normalise_longitude(last.lon(), 0)));
        set_long("LaD", microdegrees(projection.get_double("lat_ts", 0.)));
        set_long("orientationOfTheGrid", 0);
        set_long("Di", std::lround(std::abs(x[2]) * 1e3));
        set_long("Dj", std::lround(std::abs(y[2]) * 1e3));
    }
    else if (tmerc) {
        // as GribToSpec: grid coordinates and false easting/northing [cm], reference point [microdegree]
        set_long("Ni", static_cast<long>(g.nx()));
        set_long("Nj", static_cast<long>(g.ny()));
        set_long("latitudeOfReferencePoint", std::lround(projection.get_double("lat_0", 0.) * 1e6));
        set_long("longitudeOfReferencePoint", std::lround(projection.get_double("lon_0", 0.) * 1e6));
        set_double("scaleFactorAtReferencePoint", projection.get_double("k_0", 1.));
        set_long("XR", centimetres(false_xy[0]));
        set_long("YR", centimetres(false_xy[1]));
        set_long("X1", centimetres(x[0]));
        set_long("X2", centimetres(x[1]));
        set_long("Di", centimetres(std::abs(x[2])));
        set_long("Y1", centimetres(y[0]));
        set_long("Y2", centimetres(y[1]));
        set_long("Dj", centimetres(std::abs(y[2])));
    }
    else {
        // as GribToSpec: the first point, and the projection
        const auto first = std::get<PointLonLat>(grid.first_point());
        const auto lat_1 = projection.get_double("lat_1");

        set_long("Nx", static_cast<long>(g.nx()));
        set_long("Ny", static_cast<long>(g.ny()));
        set_double("latitudeOfFirstGridPointInDegrees", first.lat());
        set_double("longitudeOfFirstGridPointInDegrees", normalise_longitude(first.lon(), 0));
        set_double("LaDInDegrees", projection.get_double("lat_0"));
        set_double("LoVInDegrees", normalise_longitude(projection.get_double("lon_0"), 0));
        set_double("Latin1InDegrees", lat_1);
        set_double("Latin2InDegrees", projection.get_double("lat_2", lat_1));
        set_double("DxInMetres", std::abs(x[2]));
        set_double("DyInMetres", std::abs(y[2]));
    }

    ScanningMode(grid.order()).set(h);

    set_figure_and_values(h, grid);
}


struct grib_handle_unique_ptr : std::unique_ptr<grib_handle, decltype(&codes_handle_delete)>
{
    explicit grib_handle_unique_ptr(element_type* ptr) :
        unique_ptr(ptr, &codes_handle_delete) { ASSERT(ptr != nullptr); }
};


}  // namespace


// HEALPix and unstructured grids, of GRIB2 only (encoded from the generic GRIB2 sample)
bool is_generic(const std::string& type)
{
    return type == "HEALPix" || type == "unstructured_ll" || type == "FESOM" || type == "ICON" || type == "ORCA";
}


// The edition encoding a grid: the message's, unless GRIB1 cannot encode the grid type, or the figure of a projected
// grid (GRIB1 encodes two figures only, by earthIsOblate)
long encoding_edition(const Grid& grid, long edition)
{
    if (edition != 1) {
        return edition;
    }

    if (const auto g = grid.type(); is_generic(g)) {
        return 2;
    }
    else if (g == "regular_xy") {
        const auto& figure = grid.figure();
        const auto grib1 = figure == ::eckit::geo::figure::EarthGrib1{} || figure == ::eckit::geo::figure::EarthIau1965{};
        return grid.projection().type() == "laea" || !grib1 ? 2 : 1;
    }

    return 1;
}


codes_handle* GribFromSpec::set(const codes_handle* h, const Spec& spec, const std::map<std::string, long>& extra, const BasicAngle& basic_angle)
{
    // Protect ecCodes and set error callback handling (throws)
    lock_type lock;
    codes_set_codes_assertion_failed_proc(&codes_assertion);

    // ensure eckit is initialized
    eckit_main_init();

    // ensure handle is provided
    ASSERT(h != nullptr);

    // Check grid properties
    //
    // TODO:
    // - none => longlat
    // - rotation => ob_tran
    // - polar-stereographic => stere
    std::unique_ptr<const Grid> grid(::eckit::geo::GridFactory::build(spec));
    ASSERT(grid);

    if (is_set_by_template(*grid)) {
        auto* result = const_cast<codes_handle*>(h);
        set_by_template(result, *grid);

        for (const auto& kv : extra) {
            CHECK_ERROR(codes_set_long(result, kv.first.c_str(), kv.second), kv.first.c_str());
        }

        return result;
    }

    grib_info info;

    // converted first, so the keys (the figure too) are of that edition, as by a sample of it
    long edition = 0;
    CHECK_CALL(codes_get_long(h, "edition", &edition));
    if (const auto e = encoding_edition(*grid, edition); e != edition) {
        CHECK_CALL(codes_set_long(const_cast<codes_handle*>(h), "edition", e));
        edition = e;
    }
    const bool has_figure = codes_is_defined(h, "shapeOfTheEarth") != 0;

    char packingType[64] = { 0 };
    size_t packingTypeLength = sizeof(packingType);
    const bool spectral = codes_get_string(h, "packingType", packingType, &packingTypeLength) == CODES_SUCCESS &&
                          std::strncmp(packingType, "spectral_", 9) == 0;

    if (const auto g = grid->type(), p = grid->projection().type(); g == "regular_ll") {
        set_grid_type_regular_ll(info, h, *grid, basic_angle);
    }
    else if (g == "regular_xy" && p == "laea") {
        set_grid_type_lambert_azimuthal_equal_area(info, h, *grid, edition);
    }
    else if (g == "regular_xy" && p == "lcc") {
        set_grid_type_grid_type_lambert(info, h, *grid, edition);
    }
    else if (g == "regular_xy" && p == "stere") {
        set_grid_type_polar_stereographic(info, h, *grid, edition);
    }
    else if (g == "reduced_ll") {
        set_grid_type_reduced_ll(info, *grid);
    }
    else if (g == "regular_gg") {
        set_grid_type_regular_gg(info, h, *grid);
    }
    else if (g == "reduced_gg") {
        set_grid_type_reduced_gg(info, *grid);
    }
    else if (g == "HEALPix") {
        set_grid_type_healpix(info, *grid);
    }
    else if (g == "unstructured_ll" || g == "FESOM" || g == "ICON" || g == "ORCA") {
        set_grid_type_unstructured(info, *grid);
    }
    else if (g == "sh") {
        // in place, the spectral data representation is of a spectral message only (not converted from gridded data)
        if (!spectral) {
            throw ::eckit::UserError("GribFromSpec: spherical harmonics are set on a message of spectral data only");
        }
        set_grid_type_spherical_harmonics(info, *grid);
    }
    else {
        throw ::eckit::SeriousBug("GribFromSpec: unknown grid type: '" + g + "'");
    }

    // Extra settings incl.:
    // - paramId
    // - uvRelativeToGrid (in codes_util_grid_spec as well)
    for (const auto& [key, value] : extra) {
        info.extra_set(key.c_str(), value);
    }

    // the figure, as from a sample of the grid type: the grid's, but the default stands for none so the message keeps its
    // own, and a message without one (e.g. spectral) gets the sample's (the default, but the generic sample's of HEALPix
    // and unstructured grids)
    if (const auto g = grid->type();
        edition == 2 && g != "sh" && (!grid->figure().is_default() || (!has_figure && !is_generic(g)))) {
        Shape(grid->figure()).fillGrib(info);
    }

    // Ensure values size (edition >= 2)
    if (edition >= 2) {
        if (info.grid.grid_type == CODES_UTIL_GRID_SPEC_SH) {
            // For spherical harmonics, numberOfDataPoints is the number of real
            // coefficients: (T+1)*(T+2). Each complex coefficient has a real and
            // imaginary part. We compute this from the truncation rather than
            // relying on grid->size() which may return the complex coefficient count.
            const long T = info.grid.truncation;
            const long numberOfRealCoeffs = (T + 1) * (T + 2);
            info.extra_set("numberOfDataPoints", numberOfRealCoeffs);
            info.extra_set("numberOfValues", numberOfRealCoeffs);
        }
        else {
            info.extra_set("numberOfDataPoints", static_cast<long>(grid->size()));
        }
    }

    auto* result = const_cast<codes_handle*>(h);
    if (auto err = grib_set_from_grid_spec(result, &info.grid, &info.packing); err != CODES_SUCCESS) {
        grib_context_log(h->context, GRIB_LOG_ERROR, "GribFromSpec::set: %s", grib_get_error_message(err));
        return nullptr;
    }

    // spherical harmonics: the real coefficients (two per complex coefficient)
    const auto T = info.grid.truncation;
    set_constant_values(result, info.grid.grid_type == CODES_UTIL_GRID_SPEC_SH ? static_cast<size_t>((T + 1) * (T + 2)) : grid->size());

    return result;
}


}  // namespace eccodes::geo
