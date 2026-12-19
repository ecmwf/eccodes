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
 * Usage of ecCodes by https://github.com/ecmwf/anemoi-plugins-ecmwf (Python bindings), replicated
 * with the C API:
 *   - transform/src/anemoi/plugins/ecmwf/transform/spectral/backends/mir.py (_spectral_to_grib):
 *     sample "sh_pl_grib2"; pentagonalResolutionParameterJ/K/M, paramId, packingType
 *     "spectral_complex", JS/KS/MS, bitsPerValue 24, codes_set_values of the coefficients,
 *     codes_get_message: vorticity and divergence for MIR's vod2uv
 *   - transform/tests/conftest.py (make_grib_fieldlist): sample "reduced_gg_pl_32_grib2"
 *     (O32: 6114 points), paramId, dataDate, dataTime; clones with codes_set_values
 *   - inference/tests/dynamics/test_subtract_tendency.py (_write_grib_fields): shortName, date,
 *     level and typeOfLevel set on the sample, codes_set_values, codes_write
 *   - inference/tests/multio/integration/test_encoding.py (_read_headers, _decode_values):
 *     codes_get of header keys by native type (an undefined key is None), missingValue 1e30
 *     set before codes_get_values, bitsPerValue
 */

#include "apps_test.h"

// mir.py: spectral coefficients of a triangular truncation, packed with spectral_complex
static int test_spectral_to_grib()
{
    const long trunc = 21;
    const size_t n = (trunc + 1) * (trunc + 2);  // real and imaginary parts
    std::vector<double> coeffs(n);
    for (size_t i = 0; i < n; ++i)
        coeffs[i] = 1e-5 / (1 + i % 97);

    const long params[] = { 138, 155 };  // vorticity, divergence
    for (long param : params) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "sh_pl_grib2");
        CHECK(h != NULL);
        CHECK_ERR(codes_set_long(h, "pentagonalResolutionParameterJ", trunc));
        CHECK_ERR(codes_set_long(h, "pentagonalResolutionParameterK", trunc));
        CHECK_ERR(codes_set_long(h, "pentagonalResolutionParameterM", trunc));
        CHECK_ERR(codes_set_long(h, "paramId", param));
        size_t len = strlen("spectral_complex");
        CHECK_ERR(codes_set_string(h, "packingType", "spectral_complex", &len));
        CHECK_ERR(codes_set_long(h, "JS", trunc));
        CHECK_ERR(codes_set_long(h, "KS", trunc));
        CHECK_ERR(codes_set_long(h, "MS", trunc));
        CHECK_ERR(codes_set_long(h, "bitsPerValue", 24));
        CHECK_ERR(codes_set_double_array(h, "values", coeffs.data(), n));
        const void* msg = NULL;
        size_t size = 0;
        CHECK_ERR(codes_get_message(h, &msg, &size));

        // What MIR reads
        codes_handle* m = codes_handle_new_from_message_copy(NULL, msg, size);
        CHECK(m != NULL);
        long value = 0;
        CHECK_ERR(codes_get_long(m, "paramId", &value));
        CHECK_EQ(value, param);
        CHECK_ERR(codes_get_long(m, "J", &value));
        CHECK_EQ(value, trunc);
        char packing[64];
        len = sizeof(packing);
        CHECK_ERR(codes_get_string(m, "packingType", packing, &len));
        CHECK_STR(packing, "spectral_complex");
        std::vector<double> back(n);
        size_t nback = n;
        CHECK_ERR(codes_get_double_array(m, "values", back.data(), &nback));
        CHECK_EQ(nback, n);
        for (size_t i = 0; i < n; ++i)
            CHECK_CLOSE(back[i], coeffs[i], 1e-9);
        codes_handle_delete(m);
        codes_handle_delete(h);
    }
    return 0;
}

// conftest.py: fields of an octahedral grid, cloned from the sample
static int test_make_grib_fieldlist()
{
    codes_handle* sample = codes_grib_handle_new_from_samples(NULL, "reduced_gg_pl_32_grib2");
    CHECK(sample != NULL);
    CHECK_ERR(codes_set_long(sample, "paramId", 130));
    CHECK_ERR(codes_set_long(sample, "dataDate", 20240101));
    CHECK_ERR(codes_set_long(sample, "dataTime", 0));
    size_t npoints = 0;
    CHECK_ERR(codes_get_size(sample, "values", &npoints));
    CHECK_EQ(npoints, 6114);

    for (int i = 0; i < 3; ++i) {
        codes_handle* clone = codes_handle_clone(sample);
        CHECK(clone != NULL);
        std::vector<double> values(npoints, 300.0 + 10 * i);
        CHECK_ERR(codes_set_double_array(clone, "values", values.data(), npoints));
        long param = 0;
        double value = 0;
        CHECK_ERR(codes_get_long(clone, "paramId", &param));
        CHECK_EQ(param, 130);
        CHECK_ERR(codes_get_double(clone, "average", &value));
        CHECK_CLOSE(value, 300.0 + 10 * i, 1e-6);
        codes_handle_delete(clone);
    }
    codes_handle_delete(sample);
    return 0;
}

// codes_get of the Python bindings: the type of codes_get_native_type, None if undefined
static int check_header(codes_handle* h, const char* key, const char* expected)
{
    int type = 0;
    if (expected == NULL) {
        CHECK_ERR_IS(codes_get_native_type(h, key, &type), CODES_NOT_FOUND);
        return 0;
    }
    CHECK_ERR(codes_get_native_type(h, key, &type));
    char value[64];
    size_t len = sizeof(value);
    CHECK_ERR(codes_get_string(h, key, value, &len));
    CHECK_STR(value, expected);
    return 0;
}

// test_subtract_tendency.py writes the fields, test_encoding.py reads them
static int test_write_and_read()
{
    const struct
    {
        const char* shortName;
        long level;
        const char* typeOfLevel;
    } fields[] = {
        { "t", 500, "isobaricInhPa" }, { "u", 850, "isobaricInhPa" }, { "msl", 0, "surface" }
    };
    FILE* out = fopen("anemoi_plugins_ecmwf.grib", "wb");
    CHECK(out != NULL);
    for (auto& f : fields) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "reduced_gg_pl_32_grib2");
        CHECK(h != NULL);
        size_t len = strlen(f.shortName);
        CHECK_ERR(codes_set_string(h, "shortName", f.shortName, &len));
        CHECK_ERR(codes_set_long(h, "date", 20200101));
        if (f.level)
            CHECK_ERR(codes_set_long(h, "level", f.level));
        len = strlen(f.typeOfLevel);
        CHECK_ERR(codes_set_string(h, "typeOfLevel", f.typeOfLevel, &len));
        std::vector<double> values(6114);
        for (size_t k = 0; k < values.size(); ++k)
            values[k] = 250 + (k % 64) * 0.25;
        CHECK_ERR(codes_set_double_array(h, "values", values.data(), values.size()));
        RUN(apps_write_message(h, out));
        codes_handle_delete(h);
    }
    fclose(out);

    std::vector<codes_handle*> handles;
    RUN(apps_read_all("anemoi_plugins_ecmwf.grib", PRODUCT_GRIB, handles));
    CHECK_EQ(handles.size(), 3);
    // The surface level makes the mean sea level pressure set before it the surface pressure:
    // the parameter is defined by its level type
    RUN(check_header(handles[0], "shortName", "t"));
    RUN(check_header(handles[0], "level", "500"));
    RUN(check_header(handles[1], "shortName", "u"));
    RUN(check_header(handles[1], "typeOfLevel", "isobaricInhPa"));
    RUN(check_header(handles[2], "shortName", "sp"));
    RUN(check_header(handles[2], "typeOfLevel", "surface"));
    for (codes_handle* h : handles) {
        RUN(check_header(h, "date", "20200101"));
        RUN(check_header(h, "gridType", "reduced_gg"));
        RUN(check_header(h, "stepRange", "0"));
        RUN(check_header(h, "noSuchKey", NULL));
    }

    // _decode_values: missing points would be decoded as 1e30
    codes_handle* h = handles[0];
    CHECK_ERR(codes_set_double(h, "missingValue", 1.0e30));
    std::vector<double> values(6114);
    size_t n = values.size();
    CHECK_ERR(codes_get_double_array(h, "values", values.data(), &n));
    CHECK_EQ(n, 6114);
    for (size_t k = 0; k < n; ++k)
        CHECK_CLOSE(values[k], 250 + (k % 64) * 0.25, 0.01);
    long bits = 0;
    CHECK_ERR(codes_get_long(h, "bitsPerValue", &bits));
    CHECK(bits > 0);

    apps_delete_all(handles);
    CHECK(remove("anemoi_plugins_ecmwf.grib") == 0);
    return 0;
}

int main()
{
    RUN(test_spectral_to_grib());
    RUN(test_make_grib_fieldlist());
    RUN(test_write_and_read());
    return 0;
}
