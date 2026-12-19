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
 * Repository: https://github.com/ecmwf/mir (C++ library and tools for IFS data re-gridding;
 *             a large C++ user of the ecCodes C API for GRIB input/output and BUFR comparison)
 *
 * Replicates the call sites (paths relative to the repository root):
 *
 *   src/mir/input/MIRInput.cc:40
 *     codes_grib_handle_new_from_samples(nullptr, "GRIB2") -- the default base handle,
 *     name from LibMir::gribSampleName() (config "grib-sample", resource MIR_GRIB_SAMPLE)
 *   src/mir/input/GribInput.cc
 *     ConditionT<long/double/string>::eval() -- codes_get_long/double/string with
 *       CODES_NOT_FOUND -> condition false (get_key() mappings evaluated against gridType,
 *       scanningMode, isOctahedral); has() -> codes_is_defined; get(name,string) also
 *       treats the value "MISSING" as absent; get(name,vector<long/double>) ->
 *       codes_get_size + codes_get_long_array/codes_get_double_array with a
 *       size-vs-count consistency check; field() -- codes_get_size("values"),
 *       missingValuesPresent/missingValue/numberOfMissingValues, has("pl"), pl arrays
 *       containing zeros (has_pl_zeros, fix_pl_array_zeros: a wrongly encoded pl whose
 *       zero rows expand to missing values), the "east" mapping
 *       longitudeOfLastGridPointInDegrees_fix_for_global_reduced_grids (pl max/sum vs.
 *       values size), angular_precision() (basicAngleOfTheInitialProductionDomain,
 *       subdivisionsOfBasicAngle, codes_is_missing, angleSubdivisions); handle() --
 *       codes_get_long(h, "7777"); field() -- "isMessageValid", localDefinitionNumber == 4
 *       rejected when the key is present (GRIB_GET: CODES_NOT_FOUND tolerated for
 *       numberOfMissingValues), marsRequest() -- codes_keys_iterator_new(CODES_KEYS_ITERATOR_ALL_KEYS,
 *       "mars"), codes_keys_iterator_get_name/get_string, codes_get_size("freeFormData")
 *       with CODES_NOT_FOUND accepted; setAuxiliaryInformation() --
 *       codes_grib_handle_new_from_file + values reading
 *   src/mir/input/GribStreamInput.cc:88   wmo_read_any_from_stream with a read callback
 *     src/mir/input/GribAllFileInput.cc:30 wmo_read_any_from_file message loop
 *   src/mir/input/GribMemoryInput.cc:17    codes_check_message_header(PRODUCT_GRIB) +
 *                                          codes_handle_new_from_message
 *   src/mir/output/GribOutput.cc
 *     save() -- codes_set_codes_assertion_failed_proc, codes_grib_util_set_spec with
 *       codes_util_grid_spec/codes_util_packing_spec (the core encoding), CODES_WRONG_GRID
 *       error handling, edition conversion (codes_get_long("edition") < target ->
 *       codes_handle_clone + codes_set_long("edition", N) before set_spec), the 'filter'
 *       path (clone, "numberOfDataPoints" == values size, set_missing_values:
 *       codes_set_double("missingValue") + codes_set_long("bitmapPresent"),
 *       codes_set_double_array("values")); EncodedPacking -- codes_get_string("packingType"),
 *       codes_get_long("bitsPerValue"); set() and write() -- codes_get_message +
 *       codes_check_message_header/footer(PRODUCT_GRIB), messages appended to a file
 *       (GribFileOutput)
 *   src/mir/grib/Packing.cc
 *     packing types: simple -> grid_simple/spectral_simple, ccsds -> grid_ccsds (edition 2
 *     only), ieee -> grid_ieee/spectral_ieee with the "precision" extra for accuracy 32/64
 *     (extra_set("precision") or codes_set_long), second-order -> grid_second_order (after
 *     a simple packing, only when !isConstant), complex -> spectral_complex; the
 *     compressing-packing dance grid_ccsds -> grid_simple -> values -> grid_ccsds and the
 *     codes_set_long("setBitsPerValue") repack before changing the packing type
 *   src/mir/grib/OutputKeys.cc   metadata keys -> extra_settings (paramId here)
 *   src/mir/util/Grib.cc         grib_info/codes_util_*_spec initialisation, extra_set(),
 *                                grib_call + codes_get_error_message, grib_fill_scanning_mode
 *   src/mir/grib/BasicAngle.cc   GRIB1 coded basic angle keys
 *   src/mir/util/BoundingBox.cc:110  extra setting expandBoundingBox
 *   src/mir/repres/latlon/RegularLL.cc:63  CODES_UTIL_GRID_SPEC_REGULAR_LL
 *   src/mir/repres/gauss/reduced/Reduced.cc:265  CODES_UTIL_GRID_SPEC_REDUCED_GG (N, pl)
 *   src/mir/repres/sh/SphericalHarmonics.cc:63   CODES_UTIL_GRID_SPEC_SH (truncation,
 *                                  packing_type spectral_complex, computeLaplacianOperator,
 *                                  truncateLaplacian -- MIR-131)
 *   src/mir/util/Wind.cc:18      wind component ids (paramId % 1000 == 131/132/138/155)
 *   src/mir/param/GridSpecParametrisation.cc + etc/mir/grib-input.yaml
 *                                  keys of the user-defined fixes: centre, md5GridSection,
 *                                  gridName, edition, latitudeOfFirst/LastGridPointInDegrees
 *   src/tools/mir-get-data.cc:133  codes_grib_iterator_new/next/delete (CoordinatesFromGRIB)
 *   src/mir/compare/GribField.cc:992  keys iterator in the "mars" namespace, skipping
 *                                  keys starting with '_' and reading the rest as strings
 *   src/mir/compare/BufrField.cc:290  codes_handle_new_from_message on BUFR,
 *                                  unexpandedDescriptors, codes_set_long("unpack"),
 *                                  codes_bufr_keys_iterator_new/next/get_name/delete,
 *                                  codes_get_native_type + codes_get_type_name
 *   python/mir/src/mir/gridspec.py  codes_get_string("shortName") of every message in a file
 *
 * Aspects protected: GRIB1/GRIB2 encoding via grib_util_set_spec (regular lat/lon, reduced
 * Gaussian with pl -- including wrongly encoded zero rows --, spectral harmonics), bitmap and
 * missing values, edition conversion, packing switching and repacking, the IEEE "precision"
 * semantics, computed keys (gridType, gridName, isOctahedral, N, Ni, pentagonalResolution
 * ParameterJ, angleSubdivisions, md5GridSection), CODES_NOT_FOUND error handling, the "mars"
 * namespace keys iterator, geo iterator, message header/footer checks, BUFR unpacking.
 */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "apps_test.h"

// mir's GRIB_CALL (src/mir/util/Grib.cc): grib_call() throws with
// codes_get_error_message(); here the failure is reported with file:line

namespace
{

// mir's HandleDeleter (src/mir/util/Grib.h)
struct HandleDeleter
{
    void operator()(grib_handle* h) const { codes_handle_delete(h); }
};
using HandlePtr = std::unique_ptr<grib_handle, HandleDeleter>;

std::string get_string(grib_handle* h, const char* key, int* err = nullptr)
{
    // GribInput::get(name, std::string&) uses a 10240 byte buffer
    char buffer[10240];
    std::memset(buffer, 0, sizeof(buffer));
    size_t size = sizeof(buffer);
    int e = codes_get_string(h, key, buffer, &size);
    if (err)
        *err = e;
    if (e != CODES_SUCCESS)
        return "";
    return std::string(buffer);
}

long get_long(grib_handle* h, const char* key, int* err)
{
    long v = 0;
    *err = codes_get_long(h, key, &v);
    return v;
}

double get_double(grib_handle* h, const char* key, int* err)
{
    double v = 0;
    *err = codes_get_double(h, key, &v);
    return v;
}

// ConditionT<std::string>::eval: key absent -> CODES_NOT_FOUND -> condition false; any other
// error triggers GRIB_ERROR (throws in mir, aborts the test here)
bool condition_string(grib_handle* h, const char* key, const std::string& value)
{
    int err = 0;
    std::string v = get_string(h, key, &err);
    if (err == CODES_NOT_FOUND)
        return false;
    if (err != CODES_SUCCESS) {
        std::fprintf(stderr, "%s:%d: codes_get_string(%s) failed: %s (%d)\n", __FILE__, __LINE__, key,
                     codes_get_error_message(err), err);
        std::exit(1);
    }
    return value == v;
}

bool condition_long(grib_handle* h, const char* key, long value)
{
    int err = 0;
    long v = get_long(h, key, &err);
    if (err == CODES_NOT_FOUND)
        return false;
    if (err != CODES_SUCCESS) {
        std::fprintf(stderr, "%s:%d: codes_get_long(%s) failed: %s (%d)\n", __FILE__, __LINE__, key,
                     codes_get_error_message(err), err);
        std::exit(1);
    }
    return v == value;
}

// src/mir/grib/Packing.cc set_packing_type()
int set_packing_type(grib_handle* h, const std::string& type)
{
    auto len = type.length();
    return codes_set_string(h, "packingType", type.c_str(), &len);
}

int assertion_callback_count = 0;

// src/mir/output/GribOutput.cc eccodes_assertion()
void eccodes_assertion(const char* /*message*/)
{
    ++assertion_callback_count;
}

// src/mir/input/GribStreamInput.cc readcb: "ecCodes only interprets a -1 as EOF"
long readcb(void* data, void* buffer, long len)
{
    auto* f = reinterpret_cast<FILE*>(data);
    long l = static_cast<long>(std::fread(buffer, 1, static_cast<size_t>(len), f));
    return l == 0 ? -1 : l;
}

// src/mir/util/Grib.cc grib_info::extra_set(const char*, long)
void extra_set(codes_util_packing_spec& packing, const char* key, long value)
{
    auto j = static_cast<size_t>(packing.extra_settings_count++);
    auto& set = packing.extra_settings[j];
    set.name = key;
    set.type = CODES_TYPE_LONG;
    set.long_value = value;
    set.double_value = 0;
    set.string_value = nullptr;
    set.error = 0;
    set.has_value = 1;
}

// src/mir/input/GribInput.cc fix_pl_array_zeros: a wrongly encoded pl containing zeros
size_t fix_pl_array_zeros(std::vector<long>& pl)
{
    size_t new_entries = 0;
    for (auto p = pl.begin(); p != pl.end(); ++p) {
        if (*p == 0) {
            auto nz = std::find_if(p, pl.end(), [](long x) { return x != 0; });
            if (nz != pl.end()) {
                new_entries += static_cast<size_t>(*nz) * static_cast<size_t>(std::distance(p, nz));
                std::fill(p, nz, *nz);
            }
        }
    }
    for (auto p = pl.rbegin(); p != pl.rend(); ++p) {
        if (*p == 0) {
            auto nz = std::find_if(p, pl.rend(), [](long x) { return x != 0; });
            if (nz != pl.rend()) {
                new_entries += static_cast<size_t>(*nz) * static_cast<size_t>(std::distance(p, nz));
                std::fill(p, nz, *nz);
            }
        }
    }
    return new_entries;
}

std::vector<long> read_pl(grib_handle* h)
{
    // GribInput::get(name, std::vector<long>&): codes_get_size + codes_get_long_array
    size_t count = 0;
    if (codes_get_size(h, "pl", &count) != CODES_SUCCESS)
        return {};
    std::vector<long> pl(count);
    size_t size = count;
    if (codes_get_long_array(h, "pl", pl.data(), &size) != CODES_SUCCESS)
        return {};
    if (count != size)
        return {};  // GribInput: "inconsistent encoding of 'pl' size" throws
    return pl;
}

std::vector<double> read_values(grib_handle* h)
{
    // GribInput::field()
    size_t count = 0;
    if (codes_get_size(h, "values", &count) != CODES_SUCCESS)
        return {};
    std::vector<double> values(count);
    size_t size = count;
    if (codes_get_double_array(h, "values", values.data(), &size) != CODES_SUCCESS)
        return {};
    if (count != size)
        return {};  // GribInput: "inconsistent encoding of 'values' size" throws
    return values;
}

grib_handle* open_file(const std::string& path, int* err)
{
    // GribInput::setAuxiliaryInformation(): codes_grib_handle_new_from_file
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f)
        return nullptr;
    grib_handle* h = codes_grib_handle_new_from_file(nullptr, f, err);
    std::fclose(f);
    return h;
}

grib_handle* sample_handle(const char* name)
{
    return codes_grib_handle_new_from_samples(nullptr, name);
}

}  // namespace

// src/mir/input/MIRInput.cc gribHandle(), src/mir/input/GribInput.cc handle()/field()
static int test_base_sample()
{
    HandlePtr h(sample_handle("GRIB2"));  // LibMir::gribSampleName() default (MIR_GRIB_SAMPLE)
    CHECK(h != nullptr);

    int err = 0;
    CHECK(get_long(h.get(), "edition", &err) == 2 && err == CODES_SUCCESS);

    // GribInput::field(): isMessageValid must be 1
    CHECK(get_long(h.get(), "isMessageValid", &err) == 1 && err == CODES_SUCCESS);

    // GribInput::handle(): CHECK_ERR(codes_get_long(h, "7777", &value))
    CHECK(get_long(h.get(), "7777", &err) == 7777 && err == CODES_SUCCESS);

    // GribInput::field(): localDefinitionNumber == 4 ("ocean") is rejected if the key is
    // present; on the ecmwf sample GRIB2.tmpl it is not found -> no check
    long local_definition = get_long(h.get(), "localDefinitionNumber", &err);
    CHECK(err == CODES_NOT_FOUND || (err == CODES_SUCCESS && local_definition != 4));

    // the gridded condition: get_key maps "gridded" via grid types
    CHECK(condition_string(h.get(), "gridType", "regular_ll"));
    CHECK(get_long(h.get(), "Ni", &err) == 16 && err == CODES_SUCCESS);
    CHECK(get_long(h.get(), "Nj", &err) == 31 && err == CODES_SUCCESS);

    // GribInput's packing() ProcessingT: "packingType" without the "grid_" prefix
    CHECK(get_string(h.get(), "packingType") == "grid_simple");

    return 0;
}

// src/mir/input/GribInput.cc reading the grid types mir supports (gridded and spectral)
static int test_decode_input(const std::string& data_dir)
{
    int err = 0;

    // -- regular_ll surface GRIB2 --
    {
        HandlePtr h(open_file(data_dir + "/regular_latlon_surface.grib2", &err));
        CHECK(err == CODES_SUCCESS && h != nullptr);

        CHECK(condition_string(h.get(), "gridType", "regular_ll"));
        CHECK(get_long(h.get(), "Ni", &err) == 16 && err == CODES_SUCCESS);
        CHECK(get_long(h.get(), "Nj", &err) == 31 && err == CODES_SUCCESS);

        // get(name, std::vector<double>) "grid": iDirectionIncrementInDegrees,
        // jDirectionIncrementInDegrees
        CHECK(std::abs(get_double(h.get(), "iDirectionIncrementInDegrees", &err) - 2.0) < 1.e-9);
        CHECK(std::abs(get_double(h.get(), "jDirectionIncrementInDegrees", &err) - 2.0) < 1.e-9);

        // bounding box (the keys etc/mir/grib-input.yaml fixes override per md5GridSection)
        CHECK(get_double(h.get(), "latitudeOfFirstGridPointInDegrees", &err) == 60.0);
        CHECK(get_double(h.get(), "longitudeOfFirstGridPointInDegrees", &err) == 0.0);
        CHECK(get_double(h.get(), "latitudeOfLastGridPointInDegrees", &err) == 0.0);
        CHECK(get_double(h.get(), "longitudeOfLastGridPointInDegrees", &err) == 30.0);

        // field(): values, missingValuesPresent, missingValue; numberOfMissingValues is read
        // with GRIB_GET (codes_get_long, CODES_NOT_FOUND tolerated)
        std::vector<double> values = read_values(h.get());
        CHECK(values.size() == 16 * 31);
        CHECK(get_long(h.get(), "missingValuesPresent", &err) == 0 && err == CODES_SUCCESS);
        long number_of_missing = 0;
        err = codes_get_long(h.get(), "numberOfMissingValues", &number_of_missing);
        CHECK(err == CODES_NOT_FOUND || (err == CODES_SUCCESS && number_of_missing == 0));
        CHECK(get_double(h.get(), "missingValue", &err) == 9999.0 && err == CODES_SUCCESS);

        // has("pl") == (codes_is_defined(grib_, "pl") != 0)
        CHECK(codes_is_defined(h.get(), "pl") == 0);
        size_t pl_size = 0;
        CHECK(codes_get_size(h.get(), "pl", &pl_size) == CODES_NOT_FOUND);

        // mappings probed with keys absent from regular_ll: CODES_NOT_FOUND -> false, no throw
        CHECK(condition_long(h.get(), "Nside", 1L) == false);  // healpix only
        CHECK(condition_long(h.get(), "isOctahedral", 1L) == false);
        char buffer[256];
        size_t size = sizeof(buffer);
        CHECK(codes_get_string(h.get(), "uuidOfHGrid", buffer, &size) == CODES_NOT_FOUND);
        size = sizeof(buffer);
        CHECK(codes_get_string(h.get(), "orderingConvention", buffer, &size) == CODES_NOT_FOUND);

        // {"proj", "projTargetString"} -- the value is handed to PROJ by mir
        std::string proj = get_string(h.get(), "projTargetString", &err);
        CHECK(err == CODES_SUCCESS && proj.compare(0, 6, "+proj=") == 0);

        // the keys of the etc/mir/grib-input.yaml fixes
        CHECK(get_string(h.get(), "centre") == "ecmf");
        CHECK(get_string(h.get(), "md5GridSection") == "9382e7088482c0b3307342df25dcc3ea");

        // paramId and gridspec.py's shortName
        CHECK(get_long(h.get(), "paramId", &err) == 167 && err == CODES_SUCCESS);
        CHECK(get_string(h.get(), "shortName") == "2t");

        // angular_precision(): for GRIB2 basicAngle is defined but 0 (not "well_defined"),
        // the fallback is angleSubdivisions (1e6 in GRIB2)
        CHECK(get_long(h.get(), "basicAngleOfTheInitialProductionDomain", &err) == 0 &&
              err == CODES_SUCCESS);
        CHECK(codes_is_missing(h.get(), "basicAngleOfTheInitialProductionDomain", &err) == 0 &&
              err == CODES_SUCCESS);
        CHECK(get_long(h.get(), "angleSubdivisions", &err) == 1000000 && err == CODES_SUCCESS);

        // marsRequest(): codes_get_size("freeFormData") -> CODES_NOT_FOUND is OK
        size_t free_form = 0;
        CHECK(codes_get_size(h.get(), "freeFormData", &free_form) == CODES_NOT_FOUND);
    }

    // -- reduced_gg surface GRIB2: pl, gridName, N (inputs for repres::gauss::reduced) --
    {
        HandlePtr h(open_file(data_dir + "/reduced_gaussian_surface.grib2", &err));
        CHECK(err == CODES_SUCCESS && h != nullptr);
        CHECK(condition_string(h.get(), "gridType", "reduced_gg"));
        CHECK(codes_is_defined(h.get(), "pl") == 1);
        CHECK(get_long(h.get(), "N", &err) == 32 && err == CODES_SUCCESS);
        CHECK(get_string(h.get(), "gridName") == "N32");
        CHECK(condition_long(h.get(), "isOctahedral", 0L));  // {"reduced"} mapping

        std::vector<long> pl = read_pl(h.get());
        CHECK(pl.size() == 64);
        long pl_sum = 0, pl_max = 0;
        for (const auto& p : pl) {
            pl_sum += p;
            pl_max = std::max(pl_max, p);
        }
        size_t values_size = 0;
        CHECK(codes_get_size(h.get(), "values", &values_size) == CODES_SUCCESS);
        CHECK(static_cast<size_t>(pl_sum) == values_size);      // field(): sum of pl == values size
        CHECK(std::find(pl.begin(), pl.end(), 0) == pl.end());  // has_pl_zeros() false

        // the "east" fix: longitudeOfLastGridPointInDegrees < 360 here
        double lon2 = get_double(h.get(), "longitudeOfLastGridPointInDegrees", &err);
        CHECK(err == CODES_SUCCESS && lon2 > 357.0 && lon2 < 360.0);
        // the expected value of the fix is LONGITUDE_GLOBE*(plMax-1)/plMax
        double lon2_expected = 360.0 * static_cast<double>(pl_max - 1) / static_cast<double>(pl_max);
        CHECK(std::abs(lon2 - lon2_expected) < 1.e-3);
    }

    // -- regular_gg: {"regular", "N", is("gridType","regular_gg")} --
    {
        HandlePtr h(open_file(data_dir + "/regular_gaussian_surface.grib2", &err));
        CHECK(err == CODES_SUCCESS && h != nullptr);
        CHECK(condition_string(h.get(), "gridType", "regular_gg"));
        CHECK(get_string(h.get(), "gridName") == "F32");
        CHECK(get_long(h.get(), "N", &err) == 32 && err == CODES_SUCCESS);
        CHECK(get_long(h.get(), "Ni", &err) == 128 && err == CODES_SUCCESS);
        CHECK(std::abs(get_double(h.get(), "iDirectionIncrementInDegrees", &err) - 2.8125) < 1.e-9);
    }

    // -- octahedral GRIB1: {"octahedral", ..., is("isOctahedral", 1L)} --
    {
        HandlePtr h(open_file(data_dir + "/msl.octa.glob.grib1", &err));
        CHECK(err == CODES_SUCCESS && h != nullptr);
        CHECK(get_long(h.get(), "edition", &err) == 1 && err == CODES_SUCCESS);
        CHECK(condition_string(h.get(), "gridType", "reduced_gg"));
        CHECK(condition_long(h.get(), "isOctahedral", 1L));
        CHECK(get_string(h.get(), "gridName") == "O1280");
        std::vector<long> pl = read_pl(h.get());
        CHECK(pl.size() == 2560);
        long pl_max = 0;
        for (const auto& p : pl)
            pl_max = std::max(pl_max, p);
        CHECK(pl_max == 5136);  // decoded equatorial row of the O1280 file
        // GRIB1: basicAngle keys undefined -> angleSubdivisions (1e3 in GRIB1)
        CHECK(codes_is_defined(h.get(), "basicAngleOfTheInitialProductionDomain") == 0);
        CHECK(get_long(h.get(), "angleSubdivisions", &err) == 1000 && err == CODES_SUCCESS);
    }

    // -- spectral sh GRIB2: {"spectral", "pentagonalResolutionParameterJ"} --
    {
        HandlePtr h(open_file(data_dir + "/spherical_model_level.grib2", &err));
        CHECK(err == CODES_SUCCESS && h != nullptr);
        CHECK(condition_string(h.get(), "gridType", "sh"));
        CHECK(get_long(h.get(), "pentagonalResolutionParameterJ", &err) == 63 && err == CODES_SUCCESS);
        CHECK(get_long(h.get(), "numberOfDataPoints", &err) == 4160 && err == CODES_SUCCESS);
        CHECK(codes_is_defined(h.get(), "pl") == 0);
        std::vector<double> values = read_values(h.get());
        CHECK(values.size() == 4160);  // 2 * (J+1)(J+2)/2
        CHECK(get_string(h.get(), "packingType") == "spectral_complex");
    }

    // -- spectral sh GRIB1 --
    {
        HandlePtr h(open_file(data_dir + "/spherical_model_level.grib1", &err));
        CHECK(err == CODES_SUCCESS && h != nullptr);
        CHECK(condition_string(h.get(), "gridType", "sh"));
        CHECK(get_long(h.get(), "pentagonalResolutionParameterJ", &err) == 63 && err == CODES_SUCCESS);
        CHECK(get_string(h.get(), "packingType") == "spectral_complex");
    }

    return 0;
}

// src/mir/output/GribOutput.cc save(): codes_grib_util_set_spec and GribOutput::write()
static int test_set_spec_encode(HandlePtr& regular_ll, std::vector<double>& regular_values)
{
    // GribOutput::save() installs the assertion callback (throws in mir)
    codes_set_codes_assertion_failed_proc(&eccodes_assertion);

    int err_in = 0;

    // ---- gridded regular_ll: packing=simple accuracy=16 edition=2 ----
    {
        HandlePtr base(sample_handle("GRIB2"));  // mir clones the input handle
        CHECK(base != nullptr);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));

        // repres::latlon::RegularLL + util::BoundingBox + util::Increments
        grid.grid_type = CODES_UTIL_GRID_SPEC_REGULAR_LL;
        grid.Ni = 36;
        grid.Nj = 19;
        grid.iDirectionIncrementInDegrees = 10.;
        grid.jDirectionIncrementInDegrees = 10.;
        grid.longitudeOfFirstGridPointInDegrees = 0.;
        grid.longitudeOfLastGridPointInDegrees = 350.;
        grid.latitudeOfFirstGridPointInDegrees = 90.;
        grid.latitudeOfLastGridPointInDegrees = -90.;
        grid.bitmapPresent = 0L;
        grid.missingValue = 9999.;

        // grib::Packing::fill for packing=simple accuracy=16
        packing.packing = CODES_UTIL_PACKING_USE_PROVIDED;
        packing.packing_type = CODES_UTIL_PACKING_TYPE_GRID_SIMPLE;
        packing.accuracy = CODES_UTIL_ACCURACY_USE_PROVIDED_BITS_PER_VALUES;
        packing.bitsPerValue = 16;
        packing.editionNumber = 2;

        // grib::OutputKeys::fill -> extra paramId (a field metadata key);
        // util::grib_fill_scanning_mode("i+j-") -> extra scanningMode=0;
        // util::BoundingBox::fillGrib -> extra expandBoundingBox=1
        extra_set(packing, "paramId", 131);
        extra_set(packing, "scanningMode", 0L);
        extra_set(packing, "expandBoundingBox", 1L);

        regular_values.resize(36 * 19);
        for (size_t i = 0; i < regular_values.size(); ++i)
            regular_values[i] = static_cast<double>(i % 13);

        int err = 0;
        regular_ll.reset(codes_grib_util_set_spec(base.get(), &grid, &packing, 0, regular_values.data(),
                                                  regular_values.size(), &err));
        CHECK(err == CODES_SUCCESS);  // GribOutput::save handles CODES_WRONG_GRID separately
        CHECK(regular_ll != nullptr);

        CHECK(get_long(regular_ll.get(), "edition", &err_in) == 2 && err_in == CODES_SUCCESS);
        CHECK(condition_string(regular_ll.get(), "gridType", "regular_ll"));
        CHECK(get_long(regular_ll.get(), "Ni", &err_in) == 36 && err_in == CODES_SUCCESS);
        CHECK(get_long(regular_ll.get(), "Nj", &err_in) == 19 && err_in == CODES_SUCCESS);
        CHECK(get_string(regular_ll.get(), "packingType") == "grid_simple");
        CHECK(get_long(regular_ll.get(), "bitsPerValue", &err_in) == 16 && err_in == CODES_SUCCESS);
        CHECK(get_long(regular_ll.get(), "scanningMode", &err_in) == 0 && err_in == CODES_SUCCESS);
        // the OutputKeys extra paramId=131 is encoded; util::Wind component u: 131 % 1000 == 131
        CHECK(get_long(regular_ll.get(), "paramId", &err_in) == 131 && err_in == CODES_SUCCESS);
        CHECK(get_string(regular_ll.get(), "shortName") == "u");
        CHECK(get_long(regular_ll.get(), "missingValuesPresent", &err_in) == 0 && err_in == CODES_SUCCESS);
        CHECK(get_double(regular_ll.get(), "latitudeOfFirstGridPointInDegrees", &err_in) == 90.);
        CHECK(get_double(regular_ll.get(), "longitudeOfLastGridPointInDegrees", &err_in) == 350.);

        std::vector<double> values = read_values(regular_ll.get());
        CHECK(values.size() == regular_values.size());
        for (size_t i = 0; i < values.size(); ++i)
            CHECK(std::abs(values[i] - regular_values[i]) <= 0.001);

        // GribOutput::write(): message validity, get_message, header and footer checks
        CHECK(get_long(regular_ll.get(), "isMessageValid", &err_in) == 1 && err_in == CODES_SUCCESS);
        const void* message = nullptr;
        size_t size = 0;
        CHECK_ERR(codes_get_message(regular_ll.get(), &message, &size));
        CHECK(size > 0);
        CHECK(codes_check_message_header(message, size, PRODUCT_GRIB) == CODES_SUCCESS);
        CHECK(codes_check_message_footer(message, size, PRODUCT_GRIB) == CODES_SUCCESS);
    }

    // ---- reduced Gaussian N32 with the pl array of the sample (gauss::reduced::Reduced) ----
    {
        HandlePtr base(sample_handle("reduced_gg_pl_32_grib2"));
        CHECK(base != nullptr);

        std::vector<long> pl = read_pl(base.get());
        CHECK(pl.size() == 64);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));

        grid.grid_type = CODES_UTIL_GRID_SPEC_REDUCED_GG;
        grid.N = get_long(base.get(), "N", &err_in);
        grid.Nj = get_long(base.get(), "Nj", &err_in);
        grid.pl = pl.data();
        grid.pl_size = static_cast<long>(pl.size());
        grid.latitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "latitudeOfFirstGridPointInDegrees", &err_in);
        grid.longitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "longitudeOfFirstGridPointInDegrees", &err_in);
        grid.latitudeOfLastGridPointInDegrees =
            get_double(base.get(), "latitudeOfLastGridPointInDegrees", &err_in);
        grid.longitudeOfLastGridPointInDegrees =
            get_double(base.get(), "longitudeOfLastGridPointInDegrees", &err_in);

        packing.packing = CODES_UTIL_PACKING_USE_PROVIDED;
        packing.packing_type = CODES_UTIL_PACKING_TYPE_GRID_SIMPLE;
        packing.accuracy = CODES_UTIL_ACCURACY_USE_PROVIDED_BITS_PER_VALUES;
        packing.bitsPerValue = 16;
        packing.editionNumber = 2;
        extra_set(packing, "expandBoundingBox", 1L);

        long pl_sum = 0;
        for (const auto& p : pl)
            pl_sum += p;
        CHECK(pl_sum == 6114);

        std::vector<double> values(static_cast<size_t>(pl_sum));
        for (size_t i = 0; i < values.size(); ++i)
            values[i] = static_cast<double>(i % 13);

        int err = 0;
        HandlePtr reduced(codes_grib_util_set_spec(base.get(), &grid, &packing, 0, values.data(),
                                                   values.size(), &err));
        CHECK(err == CODES_SUCCESS);
        CHECK(reduced != nullptr);
        CHECK(condition_string(reduced.get(), "gridType", "reduced_gg"));
        CHECK(get_string(reduced.get(), "gridName") == "N32");
        std::vector<long> pl2 = read_pl(reduced.get());
        CHECK(pl2 == pl);
        std::vector<double> values2 = read_values(reduced.get());
        CHECK(static_cast<long>(values2.size()) == pl_sum);  // field(): sum(pl) == values size
        for (size_t i = 0; i < values2.size(); ++i)
            CHECK(std::abs(values2[i] - values[i]) <= 0.001);
    }

    // ---- a wrongly encoded pl containing zeros (field(): rows of zeros become missing) ----
    {
        HandlePtr base(sample_handle("reduced_gg_pl_32_grib2"));
        CHECK(base != nullptr);

        std::vector<long> pl = read_pl(base.get());
        CHECK(pl.size() == 64);
        std::vector<long> pl_zero = pl;
        pl_zero.front() = 0;
        pl_zero.back() = 0;
        const size_t missing = static_cast<size_t>(pl.front()) + static_cast<size_t>(pl.back());
        long pl_sum = 0;
        for (const auto& p : pl_zero)
            pl_sum += p;
        CHECK(static_cast<size_t>(pl_sum) == 6114 - missing);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));
        grid.grid_type = CODES_UTIL_GRID_SPEC_REDUCED_GG;
        grid.N = get_long(base.get(), "N", &err_in);
        grid.Nj = get_long(base.get(), "Nj", &err_in);
        grid.pl = pl_zero.data();
        grid.pl_size = static_cast<long>(pl_zero.size());
        grid.latitudeOfFirstGridPointInDegrees = get_double(base.get(), "latitudeOfFirstGridPointInDegrees", &err_in);
        grid.longitudeOfFirstGridPointInDegrees = get_double(base.get(), "longitudeOfFirstGridPointInDegrees", &err_in);
        grid.latitudeOfLastGridPointInDegrees = get_double(base.get(), "latitudeOfLastGridPointInDegrees", &err_in);
        grid.longitudeOfLastGridPointInDegrees = get_double(base.get(), "longitudeOfLastGridPointInDegrees", &err_in);
        packing.packing = CODES_UTIL_PACKING_USE_PROVIDED;
        packing.packing_type = CODES_UTIL_PACKING_TYPE_GRID_SIMPLE;
        packing.accuracy = CODES_UTIL_ACCURACY_USE_PROVIDED_BITS_PER_VALUES;
        packing.bitsPerValue = 16;
        packing.editionNumber = 2;

        std::vector<double> values(static_cast<size_t>(pl_sum));
        for (size_t i = 0; i < values.size(); ++i)
            values[i] = static_cast<double>(i % 13);

        int err = 0;
        HandlePtr reduced(codes_grib_util_set_spec(base.get(), &grid, &packing, 0, values.data(),
                                                   values.size(), &err));
        CHECK(err == CODES_SUCCESS);

        // the decoded pl array keeps the zeros and the values size is their sum
        std::vector<long> pl2 = read_pl(reduced.get());
        CHECK(pl2 == pl_zero);
        CHECK(std::find(pl2.rbegin(), pl2.rend(), 0) != pl2.rend());  // has_pl_zeros()
        std::vector<double> values2 = read_values(reduced.get());
        CHECK(values2.size() == values.size());

        // GribInput expands the values with missing values for the zero rows after fixing the
        // pl array: each zero row takes the size of its nearest non-zero neighbour
        std::vector<long> fixed = pl2;
        size_t new_entries = fix_pl_array_zeros(fixed);
        CHECK(fixed.front() == pl[1]);
        CHECK(fixed.back() == pl[pl.size() - 2]);
        CHECK(new_entries == static_cast<size_t>(pl[1] + pl[pl.size() - 2]));
        long fixed_sum = 0;
        for (const auto& p : fixed) {
            CHECK(p > 0);
            fixed_sum += p;
        }
        CHECK(values2.size() + new_entries == static_cast<size_t>(fixed_sum));
    }

    // ---- spectral sh T20, packing=complex with the laplacian (repres::sh) ----
    {
        HandlePtr base(sample_handle("sh_sfc_grib2"));
        CHECK(base != nullptr);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));

        grid.grid_type = CODES_UTIL_GRID_SPEC_SH;
        grid.truncation = 20;

        packing.packing = CODES_UTIL_PACKING_USE_PROVIDED;
        packing.packing_type = CODES_UTIL_PACKING_TYPE_SPECTRAL_COMPLEX;
        packing.editionNumber = 2;
        packing.computeLaplacianOperator = 1;  // MIR-131: repacking must happen
        packing.truncateLaplacian = 1;

        size_t n = 2 * ((20 + 1) * (20 + 2) / 2);
        std::vector<double> values(n);
        for (size_t i = 0; i < n; ++i)
            values[i] = static_cast<double>(i % 7) * 0.25 - 0.5;

        int err = 0;
        HandlePtr sh(codes_grib_util_set_spec(base.get(), &grid, &packing, 0, values.data(), values.size(), &err));
        CHECK(err == CODES_SUCCESS);
        CHECK(sh != nullptr);
        CHECK(condition_string(sh.get(), "gridType", "sh"));
        CHECK(get_long(sh.get(), "pentagonalResolutionParameterJ", &err_in) == 20 && err_in == CODES_SUCCESS);
        CHECK(get_long(sh.get(), "numberOfDataPoints", &err_in) == static_cast<long>(values.size()) &&
              err_in == CODES_SUCCESS);
        CHECK(get_string(sh.get(), "packingType") == "spectral_complex");
        std::vector<double> values2 = read_values(sh.get());
        CHECK(values2.size() == values.size());
        for (size_t i = 0; i < values2.size(); ++i)
            CHECK(std::abs(values2[i] - values[i]) <= 1.e-6);
    }

    // ---- packing=ieee with the "precision" extra (packing::IEEE; accuracy=32 -> 1) ----
    // GRIB2 with precision=1 truncates to single precision (mir's accuracy=32): the value
    // 1 + 2^-30 decodes as 1; with precision=2 (accuracy=64) it is preserved
    {
        HandlePtr base(sample_handle("regular_ll_pl_grib2"));
        CHECK(base != nullptr);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));
        grid.grid_type = CODES_UTIL_GRID_SPEC_REGULAR_LL;
        grid.Ni = get_long(base.get(), "Ni", &err_in);
        grid.Nj = get_long(base.get(), "Nj", &err_in);
        grid.iDirectionIncrementInDegrees = get_double(base.get(), "iDirectionIncrementInDegrees", &err_in);
        grid.jDirectionIncrementInDegrees = get_double(base.get(), "jDirectionIncrementInDegrees", &err_in);
        grid.longitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "longitudeOfFirstGridPointInDegrees", &err_in);
        grid.longitudeOfLastGridPointInDegrees =
            get_double(base.get(), "longitudeOfLastGridPointInDegrees", &err_in);
        grid.latitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "latitudeOfFirstGridPointInDegrees", &err_in);
        grid.latitudeOfLastGridPointInDegrees =
            get_double(base.get(), "latitudeOfLastGridPointInDegrees", &err_in);

        packing.packing = CODES_UTIL_PACKING_USE_PROVIDED;
        packing.packing_type = CODES_UTIL_PACKING_TYPE_IEEE;
        packing.editionNumber = 2;
        extra_set(packing, "precision", 1);

        size_t n = static_cast<size_t>(grid.Ni * grid.Nj);
        std::vector<double> values(n, 1.0);
        values[0] = 1.0 + std::pow(2.0, -30);  // not representable in single precision

        int err = 0;
        HandlePtr ieee(
            codes_grib_util_set_spec(base.get(), &grid, &packing, 0, values.data(), values.size(), &err));
        CHECK(err == CODES_SUCCESS);
        CHECK(ieee != nullptr);
        CHECK(get_string(ieee.get(), "packingType") == "grid_ieee");
        std::vector<double> values2 = read_values(ieee.get());
        CHECK(values2.size() == values.size());
        CHECK(values2[0] == 1.0);  // truncated to float32 by precision=1
    }

    // ---- the same discriminator via Packing::set: codes_set_long("precision", 2) ----
    {
        HandlePtr h(codes_handle_clone(regular_ll.get()));
        CHECK(h != nullptr);
        CHECK_ERR(set_packing_type(h.get(), "grid_ieee"));
        CHECK_ERR(codes_set_long(h.get(), "precision", 2));  // accuracy=64: keep double
        std::vector<double> values = regular_values;
        values[0] = 1.0 + std::pow(2.0, -30);
        CHECK_ERR(codes_set_double_array(h.get(), "values", values.data(), values.size()));
        CHECK(get_string(h.get(), "packingType") == "grid_ieee");
        std::vector<double> values2 = read_values(h.get());
        CHECK(values2.size() == values.size());
        CHECK(values2[0] == values[0]);  // full precision retained
    }

    // ---- packing=second-order from the simple packing (packing::SecondOrder::set) ----
    {
        HandlePtr second(codes_handle_clone(regular_ll.get()));
        CHECK(second != nullptr);
        // "from simple packing, unless constant (as codes_grib_util_set_spec)"
        CHECK(get_long(second.get(), "isConstant", &err_in) == 0 && err_in == CODES_SUCCESS);
        CHECK_ERR(set_packing_type(second.get(), "grid_second_order"));
        CHECK_ERR(codes_set_double_array(second.get(), "values", regular_values.data(), regular_values.size()));
        CHECK(get_string(second.get(), "packingType") == "grid_second_order");
        std::vector<double> values2 = read_values(second.get());
        CHECK(values2.size() == regular_values.size());
        for (size_t i = 0; i < values2.size(); ++i)
            CHECK(std::abs(values2[i] - regular_values[i]) <= 0.001);
    }

    // ---- edition conversion (GribOutput::save: clone, set edition, then set_spec) ----
    {
        HandlePtr base(sample_handle("regular_ll_pl_grib1"));
        CHECK(base != nullptr);
        CHECK(get_long(base.get(), "edition", &err_in) == 1 && err_in == CODES_SUCCESS);

        // "ecCodes sets the keys before converting to a higher edition": mir converts first
        HandlePtr converted(codes_handle_clone(base.get()));
        CHECK(converted != nullptr);
        CHECK_ERR(codes_set_long(converted.get(), "edition", 2));
        CHECK(get_long(converted.get(), "edition", &err_in) == 2 && err_in == CODES_SUCCESS);
        CHECK(get_long(base.get(), "edition", &err_in) == 1 && err_in == CODES_SUCCESS);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));
        grid.grid_type = CODES_UTIL_GRID_SPEC_REGULAR_LL;
        grid.Ni = 16;
        grid.Nj = 31;
        grid.iDirectionIncrementInDegrees = 22.5;
        grid.jDirectionIncrementInDegrees = 3.;
        grid.longitudeOfFirstGridPointInDegrees = 0.;
        grid.longitudeOfLastGridPointInDegrees = 337.5;
        grid.latitudeOfFirstGridPointInDegrees = 90.;
        grid.latitudeOfLastGridPointInDegrees = -90.;

        // grib-output.yaml: edition=1/2 -> grib-packing-gridded: simple
        packing.packing = CODES_UTIL_PACKING_USE_PROVIDED;
        packing.packing_type = CODES_UTIL_PACKING_TYPE_GRID_SIMPLE;
        packing.accuracy = CODES_UTIL_ACCURACY_USE_PROVIDED_BITS_PER_VALUES;
        packing.bitsPerValue = 16;
        packing.editionNumber = 2;

        std::vector<double> values(16 * 31);
        for (size_t i = 0; i < values.size(); ++i)
            values[i] = static_cast<double>(i % 7);

        int err = 0;
        HandlePtr result(codes_grib_util_set_spec(converted.get(), &grid, &packing, 0, values.data(),
                                                  values.size(), &err));
        CHECK(err == CODES_SUCCESS);
        CHECK(result != nullptr);
        CHECK(get_long(result.get(), "edition", &err_in) == 2 && err_in == CODES_SUCCESS);
        CHECK(condition_string(result.get(), "gridType", "regular_ll"));
        std::vector<double> values2 = read_values(result.get());
        CHECK(values2.size() == values.size());
        for (size_t i = 0; i < values2.size(); ++i)
            CHECK(std::abs(values2[i] - values[i]) <= 0.001);
    }

    // ---- bitmap/missing values through the spec (field.hasMissing()) ----
    {
        HandlePtr base(sample_handle("regular_ll_pl_grib2"));
        CHECK(base != nullptr);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));
        grid.grid_type = CODES_UTIL_GRID_SPEC_REGULAR_LL;
        grid.Ni = get_long(base.get(), "Ni", &err_in);
        grid.Nj = get_long(base.get(), "Nj", &err_in);
        grid.iDirectionIncrementInDegrees = get_double(base.get(), "iDirectionIncrementInDegrees", &err_in);
        grid.jDirectionIncrementInDegrees = get_double(base.get(), "jDirectionIncrementInDegrees", &err_in);
        grid.longitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "longitudeOfFirstGridPointInDegrees", &err_in);
        grid.longitudeOfLastGridPointInDegrees =
            get_double(base.get(), "longitudeOfLastGridPointInDegrees", &err_in);
        grid.latitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "latitudeOfFirstGridPointInDegrees", &err_in);
        grid.latitudeOfLastGridPointInDegrees =
            get_double(base.get(), "latitudeOfLastGridPointInDegrees", &err_in);
        grid.bitmapPresent = 1L;
        grid.missingValue = 9999.;  // GribOutput: info.grid.missingValue = field.missingValue()

        packing.packing = CODES_UTIL_PACKING_SAME_AS_INPUT;  // packing=av (archived value)
        packing.accuracy = CODES_UTIL_ACCURACY_USE_PROVIDED_BITS_PER_VALUES;
        packing.bitsPerValue = 16;
        packing.editionNumber = 2;

        size_t n = static_cast<size_t>(grid.Ni * grid.Nj);
        std::vector<double> values(n, 1.0);
        values[0] = 9999.;
        values[100] = 9999.;

        int err = 0;
        HandlePtr bitmap(
            codes_grib_util_set_spec(base.get(), &grid, &packing, 0, values.data(), values.size(), &err));
        CHECK(err == CODES_SUCCESS);
        CHECK(bitmap != nullptr);
        CHECK(get_long(bitmap.get(), "missingValuesPresent", &err_in) == 1 && err_in == CODES_SUCCESS);
        CHECK(get_long(bitmap.get(), "numberOfMissingValues", &err_in) == 2 && err_in == CODES_SUCCESS);
        CHECK(get_double(bitmap.get(), "missingValue", &err_in) == 9999. && err_in == CODES_SUCCESS);
        std::vector<double> values2 = read_values(bitmap.get());
        CHECK(values2.size() == n);
        CHECK(values2[0] == 9999. && values2[100] == 9999. && values2[1] == 1.0);
    }

    CHECK(assertion_callback_count == 0);  // no ecCodes assertion was triggered
    return 0;
}

// src/mir/grib/Packing.cc Packing::set() and the GribOutput::set()/'filter' paths
static int test_packing_set(HandlePtr& regular_ll, const std::vector<double>& regular_values)
{
    int e = 0;

    // EncodedPacking(h): codes_get_string("packingType") + codes_get_long("bitsPerValue")
    char buffer[64];
    size_t len = sizeof(buffer);
    CHECK_ERR(codes_get_string(regular_ll.get(), "packingType", buffer, &len));
    CHECK(std::strcmp(buffer, "grid_simple") == 0);
    CHECK(get_long(regular_ll.get(), "bitsPerValue", &e) == 16 && e == CODES_SUCCESS);

    // Packing::set: codes_set_long(h, "setBitsPerValue", bits) repacks the values
    {
        HandlePtr h(codes_handle_clone(regular_ll.get()));
        CHECK(h != nullptr);
        CHECK_ERR(codes_set_long(h.get(), "setBitsPerValue", 8));
        CHECK(get_long(h.get(), "bitsPerValue", &e) == 8 && e == CODES_SUCCESS);
        std::vector<double> values = read_values(h.get());
        CHECK(values.size() == regular_values.size());
        for (size_t i = 0; i < values.size(); ++i)
            CHECK(std::abs(values[i] - regular_values[i]) <= 0.1);
    }

    // GribOutput::save with the 'filter' parametrisation: clone the input handle, verify
    // numberOfDataPoints, set_missing_values, set the values, write the message
    {
        HandlePtr h(codes_handle_clone(regular_ll.get()));
        CHECK(h != nullptr);
        long n = get_long(h.get(), "numberOfDataPoints", &e);
        CHECK(e == CODES_SUCCESS && static_cast<size_t>(n) == regular_values.size());

        CHECK_ERR(codes_set_double(h.get(), "missingValue", 1234.5));
        CHECK_ERR(codes_set_long(h.get(), "bitmapPresent", 1));

        std::vector<double> values(static_cast<size_t>(n));
        size_t number_of_missing = 0;
        for (size_t i = 0; i < values.size(); ++i) {
            values[i] = (i % 10 == 0) ? 1234.5 : regular_values[i];
            if (i % 10 == 0)
                ++number_of_missing;
        }
        CHECK_ERR(codes_set_double_array(h.get(), "values", values.data(), values.size()));

        CHECK(get_long(h.get(), "missingValuesPresent", &e) == 1 && e == CODES_SUCCESS);
        CHECK(get_long(h.get(), "numberOfMissingValues", &e) == static_cast<long>(number_of_missing) &&
              e == CODES_SUCCESS);
        CHECK(get_double(h.get(), "missingValue", &e) == 1234.5 && e == CODES_SUCCESS);

        std::vector<double> values2 = read_values(h.get());
        CHECK(values2.size() == values.size());
        CHECK(values2[0] == 1234.5);  // missing values decode as the missingValue
        CHECK(values2[1] == regular_values[1]);

        // GribOutput::write(): get_message + header/footer checks (PRODUCT_GRIB)
        const void* message = nullptr;
        size_t size = 0;
        CHECK_ERR(codes_get_message(h.get(), &message, &size));
        CHECK(codes_check_message_header(message, size, PRODUCT_GRIB) == CODES_SUCCESS);
        CHECK(codes_check_message_footer(message, size, PRODUCT_GRIB) == CODES_SUCCESS);

        // GribMemoryInput: codes_check_message_header + codes_handle_new_from_message
        HandlePtr from_message(codes_handle_new_from_message(nullptr, message, size));
        CHECK(from_message != nullptr);
        CHECK(condition_string(from_message.get(), "gridType", "regular_ll"));
        CHECK(get_long(from_message.get(), "Ni", &e) == 36 && e == CODES_SUCCESS);

        // GribFileOutput appends the messages
        FILE* out = std::fopen("temp.mir_apps.grib", "ab");
        CHECK(out != nullptr);
        CHECK(std::fwrite(message, 1, size, out) == size);
        std::fclose(out);
    }

    // packing=ccsds (GRIB2 only, needs the AEC codec): codes_grib_util_set_spec and the
    // compressing dance of Packing::set (grid_ccsds -> grid_simple -> values -> grid_ccsds)
    if (ECCODES_APPS_HAVE_AEC) {
        HandlePtr base(sample_handle("GRIB2"));
        CHECK(base != nullptr);

        codes_util_grid_spec grid;
        codes_util_packing_spec packing;
        std::memset(&grid, 0, sizeof(grid));
        std::memset(&packing, 0, sizeof(packing));
        grid.grid_type = CODES_UTIL_GRID_SPEC_REGULAR_LL;
        grid.Ni = get_long(base.get(), "Ni", &e);
        grid.Nj = get_long(base.get(), "Nj", &e);
        grid.iDirectionIncrementInDegrees = get_double(base.get(), "iDirectionIncrementInDegrees", &e);
        grid.jDirectionIncrementInDegrees = get_double(base.get(), "jDirectionIncrementInDegrees", &e);
        grid.longitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "longitudeOfFirstGridPointInDegrees", &e);
        grid.longitudeOfLastGridPointInDegrees =
            get_double(base.get(), "longitudeOfLastGridPointInDegrees", &e);
        grid.latitudeOfFirstGridPointInDegrees =
            get_double(base.get(), "latitudeOfFirstGridPointInDegrees", &e);
        grid.latitudeOfLastGridPointInDegrees =
            get_double(base.get(), "latitudeOfLastGridPointInDegrees", &e);

        packing.packing = CODES_UTIL_PACKING_USE_PROVIDED;
        packing.packing_type = CODES_UTIL_PACKING_TYPE_CCSDS;  // default grib-packing-gridded
        packing.accuracy = CODES_UTIL_ACCURACY_USE_PROVIDED_BITS_PER_VALUES;
        packing.bitsPerValue = 16;
        packing.editionNumber = 2;  // packing::CCSDS requires edition 2

        size_t n = static_cast<size_t>(grid.Ni * grid.Nj);
        std::vector<double> values(n);
        for (size_t i = 0; i < n; ++i)
            values[i] = static_cast<double>(i % 13);

        int err = 0;
        HandlePtr ccsds(
            codes_grib_util_set_spec(base.get(), &grid, &packing, 0, values.data(), values.size(), &err));
        CHECK(err == CODES_SUCCESS);
        CHECK(ccsds != nullptr);
        CHECK(get_string(ccsds.get(), "packingType") == "grid_ccsds");
        std::vector<double> values2 = read_values(ccsds.get());
        CHECK(values2.size() == n);
        for (size_t i = 0; i < values2.size(); ++i)
            CHECK(std::abs(values2[i] - values[i]) <= 0.001);

        // Packing::set: "compressing packings encode the values as simply packed, so they are
        // set before (as ecCodes needs)", then the requested packing type is applied
        CHECK_ERR(set_packing_type(ccsds.get(), "grid_simple"));
        CHECK_ERR(codes_set_double_array(ccsds.get(), "values", values.data(), values.size()));
        CHECK_ERR(set_packing_type(ccsds.get(), "grid_ccsds"));
        CHECK(get_string(ccsds.get(), "packingType") == "grid_ccsds");
        std::vector<double> values3 = read_values(ccsds.get());
        CHECK(values3.size() == n);
        for (size_t i = 0; i < values3.size(); ++i)
            CHECK(std::abs(values3[i] - values[i]) <= 0.001);

        // append the message (GribFileOutput)
        const void* message = nullptr;
        size_t size = 0;
        CHECK_ERR(codes_get_message(ccsds.get(), &message, &size));
        FILE* out = std::fopen("temp.mir_apps.grib", "ab");
        CHECK(out != nullptr);
        CHECK(std::fwrite(message, 1, size, out) == size);
        std::fclose(out);
    }

    return 0;
}

// src/mir/input/GribAllFileInput.cc / GribStreamInput.cc reading the written messages back
static int test_stream_read(int expected_messages)
{
    const size_t buffer_size = 8 * 1024 * 1024;  // MIR_GRIB_INPUT_BUFFER_SIZE default 64MB, smaller here
    std::vector<unsigned char> buffer(buffer_size);

    // GribAllFileInput::read(): wmo_read_any_from_file loop
    FILE* f = std::fopen("temp.mir_apps.grib", "rb");
    CHECK(f != nullptr);
    int messages = 0;
    while (true) {
        size_t len = buffer_size;
        int err = wmo_read_any_from_file(f, buffer.data(), &len);
        if (err == CODES_END_OF_FILE)
            break;
        CHECK(err == CODES_SUCCESS);
        CHECK(codes_check_message_header(buffer.data(), len, PRODUCT_GRIB) == CODES_SUCCESS);
        CHECK(codes_check_message_footer(buffer.data(), len, PRODUCT_GRIB) == CODES_SUCCESS);
        HandlePtr h(codes_handle_new_from_message(nullptr, buffer.data(), len));
        CHECK(h != nullptr);
        int e = 0;
        CHECK(get_long(h.get(), "edition", &e) == 2 && e == CODES_SUCCESS);
        CHECK(condition_string(h.get(), "gridType", "regular_ll"));
        ++messages;
    }
    std::fclose(f);
    CHECK(messages == expected_messages);

    // GribStreamInput::next(): wmo_read_any_from_stream with the 0 -> -1 read callback
    f = std::fopen("temp.mir_apps.grib", "rb");
    CHECK(f != nullptr);
    size_t count = 0;
    while (true) {
        size_t len = buffer_size;
        int err = wmo_read_any_from_stream(f, &readcb, buffer.data(), &len);
        if (err == CODES_END_OF_FILE)
            break;
        CHECK(err == CODES_SUCCESS);
        HandlePtr h(codes_handle_new_from_message(nullptr, buffer.data(), len));
        CHECK(h != nullptr);
        ++count;
    }
    std::fclose(f);
    CHECK(count == static_cast<size_t>(expected_messages));

    std::remove("temp.mir_apps.grib");
    return 0;
}

// src/mir/input/GribInput.cc marsRequest() + src/mir/compare/GribField.cc request()
static int test_mars_keys(const std::string& data_dir)
{
    int err = 0;
    HandlePtr h(open_file(data_dir + "/regular_latlon_surface.grib2", &err));
    CHECK(err == CODES_SUCCESS && h != nullptr);

    // eckit resource gribToRequestNamespace, default "mars"
    codes_keys_iterator* keys = codes_keys_iterator_new(h.get(), CODES_KEYS_ITERATOR_ALL_KEYS, "mars");
    CHECK(keys != nullptr);

    size_t n = 0;
    std::string param, date, time_, levtype;
    while (codes_keys_iterator_next(keys) != 0) {
        const char* name = codes_keys_iterator_get_name(keys);
        CHECK(name != nullptr);

        char value[1024];  // mir's marsRequest/GribField buffer size
        size_t size = sizeof(value);
        CHECK_ERR(codes_keys_iterator_get_string(keys, value, &size));

        // GribField.cc skips keys starting with '_' (checked below: none appear)
        CHECK(name[0] != '_');

        const std::string v(value);
        if (std::strcmp(name, "param") == 0)
            param = v;
        else if (std::strcmp(name, "date") == 0)
            date = v;
        else if (std::strcmp(name, "time") == 0)
            time_ = v;
        else if (std::strcmp(name, "levtype") == 0)
            levtype = v;
        ++n;
    }
    codes_keys_iterator_delete(keys);

    CHECK(n >= 6);
    CHECK(param == "167");  // paramId of the field
    CHECK(date == "20080206");
    CHECK(time_ == "1200");
    CHECK(levtype == "sfc");
    return 0;
}

// src/tools/mir-get-data.cc CoordinatesFromGRIB
static int test_grib_iterator(const std::string& data_dir)
{
    int err = 0;
    HandlePtr h(open_file(data_dir + "/reduced_gaussian_surface.grib2", &err));
    CHECK(err == CODES_SUCCESS && h != nullptr);

    int e = 0;
    long Nl = get_long(h.get(), "numberOfDataPoints", &e);
    CHECK(e == CODES_SUCCESS && Nl > 0);

    e = 0;
    codes_iterator* it = codes_grib_iterator_new(h.get(), 0, &e);
    CHECK(e == CODES_SUCCESS && it != nullptr);

    long n = 0;
    double firstLat = 0.;
    double firstLon = 0.;
    double lastLat = 0.;
    double lastLon = 0.;
    double lat = 0.;
    double lon = 0.;
    double value = 0.;
    while (codes_grib_iterator_next(it, &lat, &lon, &value) != 0) {
        if (n == 0) {
            firstLat = lat;
            firstLon = lon;
        }
        lastLat = lat;
        lastLon = lon;
        ++n;
    }
    codes_grib_iterator_delete(it);
    CHECK(n == Nl);

    // the first point is the bbox's north-west corner (the Gaussian latitudes of the encoded
    // file are rounded to microseconds, the iterator computes them: tolerate 1e-6 degrees)
    double lat1 = get_double(h.get(), "latitudeOfFirstGridPointInDegrees", &e);
    double lon1 = get_double(h.get(), "longitudeOfFirstGridPointInDegrees", &e);
    double lat2 = get_double(h.get(), "latitudeOfLastGridPointInDegrees", &e);
    CHECK(std::abs(firstLat - lat1) < 1.e-6);
    CHECK(firstLon == lon1);
    CHECK(std::abs(lastLat - lat2) < 1.e-6);
    // the last point closes the last reduced row: evenly spaced, starting at lon1
    std::vector<long> pl = read_pl(h.get());
    CHECK(!pl.empty());
    double lastLon_expected = 360. * (pl.back() - 1) / pl.back();
    CHECK(std::abs(lastLon - lastLon_expected) < 1.e-9);
    return 0;
}

// src/mir/compare/BufrField.cc
static int test_bufr(const std::string& data_dir)
{
    // FieldComparator.cc: wmo_read_any_from_file + codes_check_message_header(PRODUCT_BUFR)
    FILE* f = std::fopen((data_dir + "/bufr/aaen_55.bufr").c_str(), "rb");
    CHECK(f != nullptr);
    std::vector<unsigned char> buffer(64 * 1024);
    size_t size = buffer.size();
    int err = wmo_read_any_from_file(f, buffer.data(), &size);
    std::fclose(f);
    CHECK(err == CODES_SUCCESS);
    CHECK(codes_check_message_header(buffer.data(), size, PRODUCT_BUFR) == CODES_SUCCESS);

    // BufrField::BufrField: codes_handle_new_from_message(nullptr, buffer, size)
    HandlePtr h(codes_handle_new_from_message(nullptr, buffer.data(), size));
    CHECK(h != nullptr);

    size_t n_descriptors = 0;
    CHECK_ERR(codes_get_size(h.get(), "unexpandedDescriptors", &n_descriptors));
    CHECK(n_descriptors > 0);
    std::vector<long> descriptors(n_descriptors);
    size_t n = n_descriptors;
    CHECK_ERR(codes_get_long_array(h.get(), "unexpandedDescriptors", descriptors.data(), &n));
    CHECK(n == n_descriptors);
    CHECK(descriptors[0] == 310008);  // the ECMWF AAEN template

    codes_bufr_keys_iterator* ks = codes_bufr_keys_iterator_new(h.get(), 0);
    CHECK(ks != nullptr);

    CHECK_ERR(codes_set_long(h.get(), "unpack", 1));

    size_t entries = 0;
    bool saw_descriptors = false;
    bool found_satellite = false;
    while (codes_bufr_keys_iterator_next(ks) != 0) {
        const char* name = codes_bufr_keys_iterator_get_name(ks);
        CHECK(name != nullptr);

        // BufrField skips these two keys by name
        if (std::strcmp(name, "unexpandedDescriptors") == 0)
            saw_descriptors = true;
        if (std::strcmp(name, "unexpandedDescriptors") == 0 || std::strcmp(name, "subsetNumber") == 0)
            continue;

        size_t count = 0;
        CHECK_ERR(codes_get_size(h.get(), name, &count));

        int t = 0;
        CHECK_ERR(codes_get_native_type(h.get(), name, &t));

        // the keys of the AAEN sequence are yielded with their path name
        if (std::strcmp(name, "#1#satelliteIdentifier") == 0) {
            CHECK(t == CODES_TYPE_LONG);
            CHECK(std::strcmp(codes_get_type_name(t), "long") == 0);  // used in the error message
            std::vector<long> l(count);
            size_t k = count;
            CHECK_ERR(codes_get_long_array(h.get(), name, l.data(), &k));
            CHECK(k == count);
            found_satellite = true;
        }
        else if (t == CODES_TYPE_LONG) {
            std::vector<long> l(count);
            size_t k = count;
            CHECK_ERR(codes_get_long_array(h.get(), name, l.data(), &k));
            CHECK(k == count);
        }
        else if (t == CODES_TYPE_DOUBLE) {
            std::vector<double> d(count);
            size_t k = count;
            CHECK_ERR(codes_get_double_array(h.get(), name, d.data(), &k));
            CHECK(k == count);
        }
        else if (t == CODES_TYPE_STRING) {
            char s[1024];
            size_t k = sizeof(s);
            CHECK_ERR(codes_get_string(h.get(), name, s, &k));
        }
        else {
            // BufrField: throw exception::SeriousBug("Unsupported BUFR type: " + type name)
            std::fprintf(stderr, "Unsupported BUFR type: %s\n", codes_get_type_name(t));
            codes_bufr_keys_iterator_delete(ks);
            return 1;
        }
        ++entries;
    }
    codes_bufr_keys_iterator_delete(ks);

    CHECK(saw_descriptors);
    CHECK(entries > 100);  // aaen_55.bufr expands to ~210 keys (212 yielded, 1 skipped)
    CHECK(found_satellite);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <data-dir>\n", argv[0]);
        return 1;
    }
    const std::string data_dir = argv[1];

    // the test runs with cwd = a scratch directory; remove stale files first
    std::remove("temp.mir_apps.grib");

    if (test_base_sample())
        return 1;
    if (test_decode_input(data_dir))
        return 1;

    // GribOutput::save() encodings; the regular_ll message is reused below
    HandlePtr regular_ll(nullptr);
    std::vector<double> regular_values;
    if (test_set_spec_encode(regular_ll, regular_values))
        return 1;
    CHECK(regular_ll != nullptr);

    if (test_packing_set(regular_ll, regular_values))
        return 1;

    // messages appended to temp.mir_apps.grib: the 'filter' one, plus the ccsds one (if AEC)
    const int expected_messages = ECCODES_APPS_HAVE_AEC ? 2 : 1;
    if (test_stream_read(expected_messages))
        return 1;

    if (test_mars_keys(data_dir))
        return 1;
    if (test_grib_iterator(data_dir))
        return 1;
    if (test_bufr(data_dir))
        return 1;

    std::fprintf(stderr, "mir.cc: all checks passed\n");
    return 0;
}
