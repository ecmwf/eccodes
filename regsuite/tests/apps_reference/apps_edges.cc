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
 * apps_edges
 *
 * Prints what ecCodes encodes and decodes for edge cases of the fields the ECMWF applications
 * write (the models, MIR, multio, earthkit and the post-processing): every packing type of their
 * templates, with fields that are smooth, constant, with missing values, with a large or a tiny
 * range, negative, or integers, and several bits per value. The fields are computed from integers
 * with one division or addition, so that they are the same with every compiler and library; the
 * output is compared with a reference to see changes of the encoded messages and of the decoded
 * values, also in a single bit.
 *
 * One line per case: the packing, the field, the bits per value, then the error of the encoding or
 * the length and hash of the message, the number and hash of the decoded values (doubles), the
 * number of missing values, the bits per value of the message, and the largest difference
 * between the decoded values and the field.
 */

#include <inttypes.h>

#include "../apps/apps_test.h"

static const double MISSING = 9999;

// The value of a field at point i of n
static double field(const std::string& pattern, long i, long n)
{
    const long t = i * 100000 / n;  // 0 ... 99999
    if (pattern == "smooth")
        return 250.0 + (double)(t * (100000 - t)) / 5e7;  // a parabola from 250 to 300
    if (pattern == "constant")
        return 273.15;
    if (pattern == "missing")
        return i % 7 == 3 ? MISSING : 1000.0 + (double)(i % 101) / 2;
    if (pattern == "large_range")
        return (double)((i - n / 2) * 30000);
    if (pattern == "tiny_range")
        return (double)(1000000 + i % 101) / 1e12;
    if (pattern == "negative")
        return -(double)(1000 + i % 2000) / 1e6;
    return (double)(i % 13);  // integers
}

// The keys in the order that works for all packings: with the bitmap before the packing type, the
// change of the packing type fails (the new bitmap of a sample is shorter than the grid)
static int encode(codes_handle* h, const char* packing, const std::string& pattern, long bits, const std::vector<double>& v)
{
    int err = apps_set_string(h, "packingType", packing);
    if (!err && pattern == "missing") {
        err = codes_set_double(h, "missingValue", MISSING);
        if (!err)
            err = codes_set_long(h, "bitmapPresent", 1);
    }
    if (!err && bits > 0)
        err = codes_set_long(h, "bitsPerValue", bits);
    return err ? err : codes_set_double_array(h, "values", v.data(), v.size());
}

static void run_case(const char* sample, const char* packing, const std::string& pattern, long bits)
{
    printf("%s %s %s bits=%ld:", sample, packing, pattern.c_str(), bits);
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, sample);
    size_t n = 0;
    int err = h ? codes_get_size(h, "values", &n) : CODES_INTERNAL_ERROR;
    std::vector<double> v(n);
    for (size_t i = 0; i < n; ++i)
        v[i] = field(pattern, i, n);
    // Spherical harmonics: the coefficients of the zonal wavenumber 0 come first and are real
    long truncation = -1;
    if (!err && codes_get_long(h, "J", &truncation) == 0)
        for (long k = 0; k <= truncation; ++k)
            v[2 * k + 1] = 0;
    const void* msg = nullptr;
    size_t len = 0;
    if (!err)
        err = encode(h, packing, pattern, bits, v);
    if (!err)
        err = codes_get_message(h, &msg, &len);
    if (err) {
        printf(" <%s>\n", codes_get_error_message(err));
        if (h)
            codes_handle_delete(h);
        return;
    }
    printf(" message=%zu %016" PRIx64, len, apps_hash(msg, len));

    // What a reader of the message gets
    codes_handle* r = codes_handle_new_from_message_copy(NULL, msg, len);
    size_t nd = 0;
    long missing = 0, bits_read = -1;
    err = r ? codes_get_size(r, "values", &nd) : CODES_INTERNAL_ERROR;
    std::vector<double> d(nd);
    if (!err)
        err = codes_get_double_array(r, "values", d.data(), &nd);
    if (!err && pattern == "missing")
        err = codes_get_long(r, "numberOfMissing", &missing);
    if (!err)
        err = codes_get_long(r, "bitsPerValue", &bits_read);
    if (err)
        printf(" decode <%s>\n", codes_get_error_message(err));
    else {
        double worst = nd == n ? 0 : INFINITY;
        for (size_t i = 0; i < nd && i < n; ++i)
            worst = fmax(worst, fabs(d[i] - v[i]));
        printf(" values=%zu %016" PRIx64 " missing=%ld bitsPerValue=%ld error=%.17g\n", nd,
               apps_hash(d.data(), nd * sizeof(double)), missing, bits_read, worst);
    }
    if (r)
        codes_handle_delete(r);
    codes_handle_delete(h);
}

int main()
{
    const char* patterns[] = { "smooth", "constant", "missing", "large_range", "tiny_range", "negative", "integers" };

    // Grid-point packings (the outputs of the models, of MIR and of the post-processing) on a
    // reduced Gaussian grid: GRIB2, then GRIB1 (the IFS, MARS and the older applications)
    std::vector<const char*> grib2 = { "grid_simple", "grid_complex", "grid_complex_spatial_differencing",
                                       "grid_second_order", "grid_ieee" };
    if (ECCODES_APPS_HAVE_AEC)
        grib2.push_back("grid_ccsds");
    if (ECCODES_APPS_HAVE_JPEG)
        grib2.push_back("grid_jpeg");
    const std::vector<const char*> grib1 = { "grid_simple", "grid_second_order", "grid_ieee" };
    for (const bool edition2 : { true, false })
        for (const char* packing : edition2 ? grib2 : grib1)
            for (const char* pattern : patterns)
                for (const long bits : { 0, 1, 8, 12, 16, 24, 32 })
                    if (bits == 0 || strcmp(packing, "grid_ieee") != 0)  // no bits per value for IEEE
                        run_case(edition2 ? "reduced_gg_pl_32_grib2" : "reduced_gg_pl_32_grib1", packing, pattern, bits);

    // Spherical harmonics (the IFS, MIR)
    for (const char* sample : { "sh_ml_grib2", "sh_ml_grib1" })
        for (const char* packing : { "spectral_complex", "spectral_simple" })
            for (const char* pattern : { "smooth", "constant", "negative" })
                for (const long bits : { 0, 12, 16, 24 })
                    run_case(sample, packing, pattern, bits);
    return 0;
}
