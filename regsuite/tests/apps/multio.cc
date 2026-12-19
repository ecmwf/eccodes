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
 * Usage of ecCodes by https://github.com/ecmwf/multio (C++):
 *   - src/multio/tools/multio-hammer.cc:725-797 and multio-encode-ocean.cc: a template read with
 *     codes_handle_new_from_file; expver and class set as strings, number, step, typeOfLevel,
 *     level and paramId set for every field, codes_get_message of each encoded field
 *   - src/multio/tools/multio-legacy.cc: codes_get_message of a field read from a file, every
 *     key of the "mars" namespace read with codes_get_string and handed to the FDB
 *   - src/multio/tools/multio-generate-grib-template.cc: templates made from samples:
 *     reduced Gaussian (N, pl, corners, values, then longitudeOfLastGridPointInDegrees again)
 *     and spherical harmonics (grib2LocalSectionPresent, J/K/M, zero coefficients)
 *   - src/multio/action/encode/Encode.cc (handleCodesError): codes_get_error_message
 */

#include <map>

#include "apps_test.h"

// multio-hammer: the fields of a model run, encoded from one template
static int test_hammer(const char* data_dir)
{
    const std::string path = std::string(data_dir) + "/regular_latlon_surface.grib2";
    FILE* in = fopen(path.c_str(), "rb");
    CHECK(in != NULL);
    int err = 0;
    codes_handle* h = codes_handle_new_from_file(NULL, in, PRODUCT_GRIB, &err);
    fclose(in);
    CHECK_ERR(err);
    CHECK(h != NULL);

    CHECK_ERR(codes_set_long(h, "setLocalDefinition", 1));
    CHECK_ERR(apps_set_string(h, "expver", "xxxx"));
    CHECK_ERR(apps_set_string(h, "class", "rd"));
    // The template of an ensemble member
    CHECK_ERR(apps_set_string(h, "type", "pf"));
    CHECK_ERR(codes_set_long(h, "productDefinitionTemplateNumber", 1));
    CHECK_ERR(codes_set_long(h, "number", 3));

    FILE* out = fopen("multio.grib", "wb");
    CHECK(out != NULL);
    const long steps[] = { 0, 6 }, levels[] = { 500, 850 }, params[] = { 130, 131 };
    for (long step : steps) {
        CHECK_ERR(codes_set_long(h, "step", step));
        CHECK_ERR(apps_set_string(h, "typeOfLevel", "isobaricInhPa"));
        for (long level : levels) {
            CHECK_ERR(codes_set_long(h, "level", level));
            for (long param : params) {
                CHECK_ERR(codes_set_long(h, "paramId", param));
                RUN(apps_write_message(h, out));
            }
        }
    }
    fclose(out);
    codes_handle_delete(h);
    return 0;
}

// multio-legacy: the MARS metadata of each field, as strings
static int test_legacy()
{
    std::vector<codes_handle*> fields;
    RUN(apps_read_all("multio.grib", PRODUCT_GRIB, fields));
    CHECK_EQ(fields.size(), 8);
    for (size_t i = 0; i < fields.size(); ++i) {
        const void* buffer = NULL;
        size_t size = 0;
        CHECK_ERR(codes_get_message(fields[i], &buffer, &size));
        CHECK(size > 0);

        std::map<std::string, std::string> mars;
        codes_keys_iterator* it = codes_keys_iterator_new(fields[i], 0, "mars");
        CHECK(it != NULL);
        while (codes_keys_iterator_next(it)) {
            const char* name = codes_keys_iterator_get_name(it);
            char value[1024];
            size_t len = sizeof(value);
            CHECK_ERR(codes_get_string(fields[i], name, value, &len));
            mars[name] = value;
        }
        codes_keys_iterator_delete(it);
        CHECK_STR(mars["class"], "rd");
        CHECK_STR(mars["expver"], "xxxx");
        CHECK_STR(mars["levtype"], "pl");
        CHECK_STR(mars["number"], "3");
        CHECK_STR(mars["step"], i < 4 ? "0" : "6");
        CHECK_STR(mars["levelist"], (i / 2) % 2 ? "850" : "500");
        CHECK_STR(mars["param"], i % 2 ? "131" : "130");
    }
    apps_delete_all(fields);
    CHECK(remove("multio.grib") == 0);
    return 0;
}

// multio-generate-grib-template: a reduced Gaussian and a spherical harmonics template
static int test_generate_templates()
{
    codes_handle* gg = codes_grib_handle_new_from_samples(NULL, "reduced_gg_pl_grib2");
    CHECK(gg != NULL);
    const long N = 32;
    std::vector<long> pl(2 * N);
    size_t npoints = 0;
    for (long i = 0; i < 2 * N; ++i) {
        pl[i] = 20 + 4 * (i < N ? i : 2 * N - 1 - i);  // octahedral
        npoints += pl[i];
    }
    CHECK_ERR(codes_set_long(gg, "N", N));
    CHECK_ERR(codes_set_long_array(gg, "pl", pl.data(), pl.size()));
    CHECK_ERR(codes_set_double(gg, "latitudeOfFirstGridPointInDegrees", 87.8638));
    CHECK_ERR(codes_set_double(gg, "longitudeOfFirstGridPointInDegrees", 0));
    CHECK_ERR(codes_set_double(gg, "latitudeOfLastGridPointInDegrees", -87.8638));
    CHECK_ERR(codes_set_double(gg, "longitudeOfLastGridPointInDegrees", 0));
    std::vector<double> values(npoints, 0.0);
    CHECK_ERR(codes_set_double_array(gg, "values", values.data(), values.size()));
    CHECK_ERR(codes_set_double(gg, "longitudeOfLastGridPointInDegrees", 360.0 - 360.0 / 20));
    long n = 0;
    CHECK_ERR(codes_get_long(gg, "numberOfDataPoints", &n));
    CHECK_EQ(n, npoints);
    CHECK_ERR(codes_get_long(gg, "isOctahedral", &n));
    CHECK_EQ(n, 1);
    codes_handle_delete(gg);

    codes_handle* sh = codes_grib_handle_new_from_samples(NULL, "sh_ml_grib2");
    CHECK(sh != NULL);
    CHECK_ERR(codes_set_long(sh, "grib2LocalSectionPresent", 1));
    const long truncation = 79;
    CHECK_ERR(codes_set_long(sh, "J", truncation));
    CHECK_ERR(codes_set_long(sh, "K", truncation));
    CHECK_ERR(codes_set_long(sh, "M", truncation));
    std::vector<double> coefficients((truncation + 1) * (truncation + 2), 0.0);
    CHECK_ERR(codes_set_double_array(sh, "values", coefficients.data(), coefficients.size()));
    size_t size = 0;
    CHECK_ERR(codes_get_size(sh, "values", &size));
    CHECK_EQ(size, coefficients.size());
    codes_handle_delete(sh);
    return 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);  // data directory
    RUN(test_hammer(argv[1]));
    RUN(test_legacy());
    RUN(test_generate_templates());
    // Encode.cc: the text of an ecCodes error in the exceptions of multio
    CHECK(strlen(codes_get_error_message(CODES_NOT_FOUND)) > 0);
    return 0;
}
