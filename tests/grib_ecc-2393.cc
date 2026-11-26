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
 * ECC-2393: Spectral complex packing aborts for fields with a very steep spectrum
 *
 * The test builds a T1279 field whose row norms follow the SPP random patterns
 * 213131-213160 of the issue (5.8e-2 at n=0 down to 1.2e-52 at n=1279; the tail
 * falls like (n(n+1))^-9.9). The spectrum is very steep just above the sub-truncation
 * (TS=20) and falls below 1e-15 from n=30. Before the fix, the laplacian operator was
 * fitted on these few steep rows only, the scaled coefficients of the tail overflowed
 * and packing aborted:
 *   GRIB1: assertion `scale <= last' in grib_scaling.cc
 *   GRIB2: assertion in grib_ieee_to_long (reference value out of range)
 */

#include "eccodes.h"

#undef NDEBUG
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static const long T = 1279;
static const long TS = 20;

/* Row norm of the test spectrum: log-log interpolation through the values of the issue */
static double row_norm(long n)
{
    static const double ns[] = { 1, 10, 21, 30, 100, 500, 1279 };
    static const double amps[] = { 5.8e-2, 4.3e-5, 1e-8, 1e-15, 9.1e-31, 1.4e-44, 1.2e-52 };
    const int npts = sizeof(ns) / sizeof(ns[0]);
    if (n < 1)
        return amps[0];
    for (int i = 0; i < npts - 1; i++) {
        if (n <= ns[i + 1]) {
            const double t = (log((double)n) - log(ns[i])) / (log(ns[i + 1]) - log(ns[i]));
            return exp(log(amps[i]) + t * (log(amps[i + 1]) - log(amps[i])));
        }
    }
    return amps[npts - 1];
}

/* Fill the coefficients in ecCodes order (m outer, n inner, real and imaginary parts).
   Every coefficient is non-zero, as in the fields of the issue, except the imaginary
   parts for m=0, which are zero for a real field (and decoded as zero). */
static void fill_spectrum(double* values, size_t len)
{
    size_t i = 0;
    unsigned long rnd = 12345;
    for (long m = 0; m <= T; m++) {
        for (long n = m; n <= T; n++) {
            for (int k = 0; k < 2; k++) {
                rnd = rnd * 1103515245UL + 12345UL;
                const double frac = 0.5 + 0.5 * (double)((rnd >> 16) & 0x7fff) / 32767.0; /* 0.5 .. 1 */
                const double sign = ((rnd >> 8) & 1) ? 1.0 : -1.0;
                assert(i < len);
                values[i++] = (m == 0 && k == 1) ? 0.0 : sign * frac * row_norm(n);
            }
        }
    }
    assert(i == len);
}

/* Setting J,K,M resizes the field only in GRIB1, so a GRIB2 field is converted from GRIB1 */
static codes_handle* new_field(long edition, double** values, size_t* len)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "sh_ml_grib1");
    assert(h);
    CODES_CHECK(codes_set_long(h, "J", T), 0);
    CODES_CHECK(codes_set_long(h, "K", T), 0);
    CODES_CHECK(codes_set_long(h, "M", T), 0);
    if (edition == 2)
        CODES_CHECK(codes_set_long(h, "edition", 2), 0);
    CODES_CHECK(codes_set_long(h, "bitsPerValue", 16), 0);

    size_t n = 0;
    CODES_CHECK(codes_get_size(h, "values", &n), 0);
    assert(n == (size_t)((T + 1) * (T + 2)));
    *values = (double*)malloc(n * sizeof(double));
    assert(*values);
    fill_spectrum(*values, n);
    *len = n;
    return h;
}

/* Check the decoded coefficients: the unpacked sub-truncation must be exact (float),
   and a packed coefficient of row n must be within one quantisation step of the
   packing, 2^E / (10^D * (n(n+1))^P) */
static void check_decoded(codes_handle* h, const double* expected, size_t len)
{
    double* decoded = (double*)malloc(len * sizeof(double));
    size_t dlen = len;
    long E = 0, D = 0;
    double P = 0;
    assert(decoded);
    CODES_CHECK(codes_get_double_array(h, "values", decoded, &dlen), 0);
    assert(dlen == len);
    CODES_CHECK(codes_get_long(h, "binaryScaleFactor", &E), 0);
    CODES_CHECK(codes_get_long(h, "decimalScaleFactor", &D), 0);
    CODES_CHECK(codes_get_double(h, "laplacianOperator", &P), 0);
    const double step = ldexp(1.0, (int)E) / pow(10.0, (double)D);

    /* The unpacked sub-truncation (m,n <= TS) is stored as floats */
    size_t i = 0;
    for (long m = 0; m <= T; m++) {
        for (long n = m; n <= T; n++) {
            for (int k = 0; k < 2; k++, i++) {
                if (n <= TS) {
                    const double err = fabs(decoded[i] - expected[i]);
                    assert(err <= 1e-6 * fabs(expected[i]));
                }
                else {
                    const double scale = pow((double)(n * (n + 1)), P);
                    const double err = fabs(decoded[i] - expected[i]) * scale;
                    if (!(err <= step)) {
                        printf("  m=%ld n=%ld: decoded=%g expected=%g scaled error=%g > step=%g (E=%ld D=%ld P=%g)\n",
                               m, n, decoded[i], expected[i], err, step, E, D, P);
                    }
                    assert(err <= step);
                }
            }
        }
    }
    free(decoded);
}

static void test_repack(long edition)
{
    double* values = NULL;
    size_t len = 0;
    double op = 0;
    printf("ECC-2393: GRIB%ld: set values of a steep spectrum\n", edition);

    codes_handle* h = new_field(edition, &values, &len);
    int err = codes_set_double_array(h, "values", values, len);
    printf("  codes_set_double_array: %s\n", codes_get_error_message(err));
    assert(err == CODES_SUCCESS);
    CODES_CHECK(codes_get_double(h, "laplacianOperator", &op), 0);
    printf("  laplacianOperator=%g\n", op);
    assert(op > 0 && op < 9999);
    check_decoded(h, values, len);

    /* Re-pack the decoded values (2nd case of the issue) */
    {
        double* decoded = (double*)malloc(len * sizeof(double));
        size_t dlen = len;
        assert(decoded);
        CODES_CHECK(codes_get_double_array(h, "values", decoded, &dlen), 0);
        err = codes_set_double_array(h, "values", decoded, dlen);
        printf("  re-pack: %s\n", codes_get_error_message(err));
        assert(err == CODES_SUCCESS);
        free(decoded);
    }

    /* Convert the edition (1st case of the issue: grib_set -s edition=2) */
    {
        if (edition == 1) {
            /* The conversion re-packs the decoded GRIB1 values: compare with them */
            size_t dlen = len;
            CODES_CHECK(codes_get_double_array(h, "values", values, &dlen), 0);
            assert(dlen == len);
            err = codes_set_long(h, "edition", 2);
            printf("  edition=2: %s\n", codes_get_error_message(err));
            assert(err == CODES_SUCCESS);
            CODES_CHECK(codes_get_double(h, "laplacianOperator", &op), 0);
            printf("  laplacianOperator=%g\n", op);
            assert(op > 0 && op < 9999);
            check_decoded(h, values, len);
        }
    }

    codes_handle_delete(h);
    free(values);
}

/* With an operator given by the user that cannot be represented, packing must fail
   with an error code instead of aborting */
static void test_operator_out_of_range(long edition)
{
    double* values = NULL;
    size_t len = 0;
    printf("ECC-2393: GRIB%ld: user operator out of range\n", edition);

    codes_handle* h = new_field(edition, &values, &len);
    CODES_CHECK(codes_set_long(h, "computeLaplacianOperator", 0), 0);
    CODES_CHECK(codes_set_double(h, "laplacianOperator", 30.0), 0);
    int err = codes_set_double_array(h, "values", values, len);
    printf("  codes_set_double_array: %s\n", codes_get_error_message(err));
    assert(err != CODES_SUCCESS);

    codes_handle_delete(h);
    free(values);
}

int main(int argc, char** argv)
{
    /* Optional argument: run only one case (1..4) */
    const long only = argc > 1 ? strtol(argv[1], NULL, 10) : 0;
    (void)setvbuf(stdout, NULL, _IONBF, 0);
    if (!only || only == 1) test_repack(1);
    if (!only || only == 2) test_repack(2);
    if (!only || only == 3) test_operator_out_of_range(1);
    if (!only || only == 4) test_operator_out_of_range(2);
    printf("ECC-2393: all tests passed\n");
    return 0;
}
