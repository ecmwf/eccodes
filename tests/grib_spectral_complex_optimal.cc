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
 * Spectral complex packing with the laplacian operator of ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR (legacy or optimal):
 *   grib_spectral_complex_optimal file...
 * 1. Every message of the files is packed again with several bits per value, the best-precision
 *    scaling and in the other edition: every packed coefficient must be decoded within one
 *    quantisation step, 2^E / (10^D * (n(n+1))^P), and the operator must be on the lattice of the
 *    edition (thousandths in GRIB1, millionths in GRIB2).
 * 2. Synthetic T639 fields that were never packed (random coefficients with a power-law spectrum):
 *    prints "synthetic <edition> <bits> <P> <rms>", the RMS error of the packed coefficients. The
 *    test script compares the errors of the two operators.
 */

#include <cmath>
#include "eccodes.h"

#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace
{

long get_long(codes_handle* h, const char* key)
{
    long v = 0;
    CODES_CHECK(codes_get_long(h, key, &v), 0);
    return v;
}

std::vector<double> get_values(codes_handle* h)
{
    size_t n = 0;
    CODES_CHECK(codes_get_size(h, "values", &n), 0);
    std::vector<double> v(n);
    CODES_CHECK(codes_get_double_array(h, "values", v.data(), &n), 0);
    return v;
}

/* Checks the decoded coefficients against the values that were set; returns the RMS error of the
   packed coefficients */
double check_decoded(codes_handle* h, const std::vector<double>& expected, const char* what)
{
    const std::vector<double> decoded = get_values(h);
    assert(decoded.size() == expected.size());
    const long J = get_long(h, "J"), JS = get_long(h, "subSetJ"), E = get_long(h, "binaryScaleFactor"), D = get_long(h, "decimalScaleFactor");
    const long edition = get_long(h, "edition");
    double P = 0;
    CODES_CHECK(codes_get_double(h, "laplacianOperator", &P), 0);

    /* The operator is stored in thousandths (GRIB1) or millionths (GRIB2) */
    const double unitsPerOne = edition == 1 ? 1000.0 : 1000000.0;
    if (JS < J && P != round(P * unitsPerOne) / unitsPerOne) {
        printf("%s: the laplacian operator %.17g is not a multiple of 1/%g\n", what, P, unitsPerOne);
        exit(1);
    }

    const double step = ldexp(1.0, (int)E) / pow(10.0, (double)D);
    double sum = 0;
    size_t count = 0, i = 0;
    for (long m = 0; m <= J; m++) {
        for (long n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++, i++) {
                const double err = fabs(decoded[i] - expected[i]);
                if (n == JS)
                    continue; /* GRIBEX bug: stored scaled, decoded without the decimal scaling (as legacy ecCodes) */
                if (n < JS) {
                    /* Unpacked: stored as floats */
                    if (!(err <= 1e-6 * fabs(expected[i]))) {
                        printf("%s: unpacked m=%ld n=%ld k=%d: decoded %.17g, expected %.17g\n", what, m, n, k, decoded[i], expected[i]);
                        exit(1);
                    }
                    continue;
                }
                if (m == 0 && k == 1)
                    continue; /* the imaginary part of m = 0 is decoded as zero */
                const double scale = pow((double)(n * (n + 1)), P);
                /* One step, and the precision of the double arithmetic */
                if (!(err * scale <= step * (1 + 1e-9) + 1e-14 * fabs(expected[i]) * scale)) {
                    printf("%s: m=%ld n=%ld k=%d: decoded %.17g, expected %.17g, scaled error %g > step %g (E=%ld D=%ld P=%.17g)\n", what, m, n, k,
                           decoded[i], expected[i], err * scale, step, E, D, P);
                    exit(1);
                }
                sum += err * err;
                count++;
            }
        }
    }
    return count ? sqrt(sum / (double)count) : 0.0;
}

/* Packs the values of h again with a setting and checks the result */
void repack(codes_handle* h, const char* file, int msg, const char* key, long value)
{
    char what[512];
    snprintf(what, sizeof(what), "%s message %d %s=%ld", file, msg, key, value);
    codes_handle* c = codes_handle_clone(h);
    assert(c);
    const std::vector<double> values = get_values(c);
    int err = codes_set_long(c, key, value);
    if (err) {
        printf("%s: %s\n", what, codes_get_error_message(err));
        exit(1);
    }
    if (strcmp(key, "edition") == 0) {
        /* The conversion packs the decoded values again: check against them */
        check_decoded(c, values, what);
    }
    else {
        err = codes_set_double_array(c, "values", values.data(), values.size());
        if (err) {
            printf("%s: codes_set_double_array: %s\n", what, codes_get_error_message(err));
            exit(1);
        }
        check_decoded(c, values, what);
    }
    codes_handle_delete(c);
}

/* A field that was never packed: coefficients with random signs and amplitudes, |c| <= (n+1)^-2.5
   (a real field: zero imaginary parts of m = 0) */
std::vector<double> synthetic_field(long J, unsigned long seed)
{
    std::vector<double> v;
    uint64_t rnd = seed;
    for (long m = 0; m <= J; m++) {
        for (long n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++) {
                rnd = rnd * 6364136223846793005ULL + 1442695040888963407ULL;
                const double u = (double)(rnd >> 11) * 0x1p-53;
                v.push_back((m == 0 && k == 1) ? 0.0 : (2 * u - 1) * pow(n + 1.0, -2.5));
            }
        }
    }
    return v;
}

void synthetic(long edition, long bits)
{
    const long J = 639;
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "sh_ml_grib1");
    assert(h);
    CODES_CHECK(codes_set_long(h, "J", J), 0);
    CODES_CHECK(codes_set_long(h, "K", J), 0);
    CODES_CHECK(codes_set_long(h, "M", J), 0);
    if (edition == 2)
        CODES_CHECK(codes_set_long(h, "edition", 2), 0);
    CODES_CHECK(codes_set_long(h, "bitsPerValue", bits), 0);
    const std::vector<double> values = synthetic_field(J, 2393 + edition * 100 + bits);
    size_t n = 0;
    CODES_CHECK(codes_get_size(h, "values", &n), 0);
    assert(n == values.size());
    CODES_CHECK(codes_set_double_array(h, "values", values.data(), values.size()), 0);
    char what[128];
    snprintf(what, sizeof(what), "synthetic GRIB%ld %ld bits", edition, bits);
    const double rms = check_decoded(h, values, what);
    double P = 0;
    CODES_CHECK(codes_get_double(h, "laplacianOperator", &P), 0);
    printf("synthetic %ld %ld %.6f %.17g\n", edition, bits, P, rms);
    codes_handle_delete(h);
}

}  // namespace

int main(int argc, char** argv)
{
    for (int a = 1; a < argc; a++) {
        FILE* in = fopen(argv[a], "rb");
        assert(in);
        int err = 0, msg = 0;
        codes_handle* h = NULL;
        while ((h = codes_handle_new_from_file(NULL, in, PRODUCT_GRIB, &err)) != NULL) {
            msg++;
            char packing[64] = { 0 };
            size_t len = sizeof(packing);
            CODES_CHECK(codes_get_string(h, "packingType", packing, &len), 0);
            if (strcmp(packing, "spectral_complex") == 0) {
                for (long bits : { 8, 12, 16, 24 })
                    repack(h, argv[a], msg, "bitsPerValue", bits);
                repack(h, argv[a], msg, "optimizeScaleFactor", 1);
                repack(h, argv[a], msg, "edition", get_long(h, "edition") == 1 ? 2 : 1);
            }
            codes_handle_delete(h);
        }
        fclose(in);
        printf("%s: %d messages\n", argv[a], msg);
    }
    for (long edition : { 1, 2 })
        for (long bits : { 12, 16 })
            synthetic(edition, bits);
    return 0;
}
