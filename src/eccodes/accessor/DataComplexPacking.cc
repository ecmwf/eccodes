/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataComplexPacking.h"
#include "grib_ibmfloat.h"

#include <cfloat>
#include <cmath>
#include <vector>

namespace eccodes::accessor
{

void DataComplexPacking::init(const long v, grib_arguments* args)
{
    DataSimplePacking::init(v, args);

    GRIBEX_sh_bug_present_ = args->get_name(carg_++);
    ieee_floats_ = args->get_name(carg_++);
    laplacianOperatorIsSet_ = args->get_name(carg_++);
    laplacianOperator_ = args->get_name(carg_++);
    sub_j_ = args->get_name(carg_++);
    sub_k_ = args->get_name(carg_++);
    sub_m_ = args->get_name(carg_++);
    pen_j_ = args->get_name(carg_++);
    pen_k_ = args->get_name(carg_++);
    pen_m_ = args->get_name(carg_++);

    flags_ |= GRIB_ACCESSOR_FLAG_DATA;
}

int DataComplexPacking::value_count(long* count)
{
    int ret = GRIB_SUCCESS;
    grib_handle* gh = get_enclosing_handle();
    long pen_j = 0;
    long pen_k = 0;
    long pen_m = 0;
    *count = 0;

    if (length_ == 0)
        return 0;

    if ((ret = grib_get_long_internal(gh, pen_j_, &pen_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_k_, &pen_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_m_, &pen_m)) != GRIB_SUCCESS)
        return ret;

    if (pen_j != pen_k || pen_j != pen_m) {
        grib_context_log(context_, GRIB_LOG_ERROR, "Invalid pentagonal resolution parameters");
        grib_context_log(context_, GRIB_LOG_ERROR, "pen_j=%ld, pen_k=%ld, pen_m=%ld", pen_j, pen_k, pen_m);
        return GRIB_DECODING_ERROR;
    }
    *count = (pen_j + 1) * (pen_j + 2);

    return ret;
}

/*
 * Weighted least square fit of log(norm) over log(n(n+1)) for the rows ismin..ismax.
 * Returns the laplacian operator (minus the slope).
 * rowNorms: the largest absolute coefficient of each row
 * zeps:     norms below zeps are set to zeps (no log(0)) and get a negligible weight
 * norms, weights: work arrays of size ismax+1
 */
static double fit_laplacian_operator(const double* rowNorms, long ismin, long ismax, double zeps,
                                     double* norms, double* weights)
{
    long loop;
    double weightedSumOverX = 0.0, weightedSumOverY = 0.0, sumOfWeights = 0.0, x, y;
    double numerator = 0.0, denominator = 0.0, slope;

    /*
     * Setup the weights
     */
    const double range = (double)(ismax - ismin + 1);
    for (loop = ismin; loop <= ismax; loop++)
        weights[loop] = range / (double)(loop - ismin + 1);

    /*
     * Ensure the norms have a value which is not too small in case of
     * problems with math functions (e.g. LOG).
     */
    for (loop = ismin; loop <= ismax; loop++) {
        norms[loop] = std::max(rowNorms[loop], zeps);
        if (norms[loop] == zeps)
            weights[loop] = 100.0 * zeps;
    }

    /*
     * Do linear fit to find the slope
     */
    for (loop = ismin; loop <= ismax; loop++) {
        x = log((double)(loop * (loop + 1)));
        ECCODES_ASSERT(norms[loop] > 0);
        y = log(norms[loop]);
        weightedSumOverX = weightedSumOverX + x * weights[loop];
        weightedSumOverY = weightedSumOverY + y * weights[loop];
        sumOfWeights = sumOfWeights + weights[loop];
    }
    weightedSumOverX = weightedSumOverX / sumOfWeights;
    weightedSumOverY = weightedSumOverY / sumOfWeights;

    /*
     * Perform a least square fit for the equation
     */
    for (loop = ismin; loop <= ismax; loop++) {
        x = log((double)(loop * (loop + 1)));
        y = log(norms[loop]);
        numerator =
            numerator + weights[loop] * (y - weightedSumOverY) * (x - weightedSumOverX);
        denominator =
            denominator + weights[loop] * ((x - weightedSumOverX) * (x - weightedSumOverX));
    }
    slope = numerator / denominator;

    return -slope;
}

/*
 * ECC-2393: Natural logarithm of the largest scaled coefficient, max(norm(n) * (n(n+1))^p),
 * over the rows ismin..ismax with a non-zero norm. Returns -HUGE_VAL if all norms are zero.
 */
static double log_max_scaled_norm(const double* rowNorms, long ismin, long ismax, double p)
{
    double result = -HUGE_VAL;
    for (long loop = ismin; loop <= ismax; loop++) {
        if (rowNorms[loop] > 0)
            result = std::max(result, log(rowNorms[loop]) + p * log((double)(loop * (loop + 1))));
    }
    return result;
}

/*
 * ECC-2393: Largest laplacian operator for which no scaled coefficient of the rows
 * ismin..ismax exceeds exp(logLimit): norm(n) * (n(n+1))^p <= exp(logLimit) for all n
 */
static double max_laplacian_operator(const double* rowNorms, long ismin, long ismax, double logLimit)
{
    double result = HUGE_VAL;
    for (long loop = ismin; loop <= ismax; loop++) {
        if (rowNorms[loop] > 0)
            result = std::min(result, (logLimit - log(rowNorms[loop])) / log((double)(loop * (loop + 1))));
    }
    return result;
}

double calculate_pfactor(const grib_context* ctx, const double* spectralField, long fieldTruncation, long subsetTruncation)
{
    /*long n_vals = ((fieldTruncation+1)*(fieldTruncation+2));*/
    long loop, index, m, n = 0;
    double pFactor, zeps = 1.0e-15;
    long ismin = (subsetTruncation + 1), ismax = (fieldTruncation + 1);
    double *weights, *norms, *workNorms;

    /*
     * ECC-2393: Scaled coefficients above kOverflowLimit cannot be coded: the reference value
     * is a 32-bit float (IEEE in GRIB2, |x| <= FLT_MAX) and the binary scale factor is at most 127.
     * An operator limited because of an overflow keeps the scaled coefficients below
     * kMaxScaledNorm, which leaves a margin for the rounding of the coded operator.
     */
    constexpr double kOverflowLimit = FLT_MAX / 2;
    constexpr double kMaxScaledNorm = 1.0e30;

    /* Catch corner case. See GRIB-172 */
    if (ismax - ismin <= 1) {
        return 1; /* any value will do! we cannot do linear fit on a single point! */
    }

    weights = (double*)grib_context_malloc(ctx, (ismax + 1) * sizeof(double));
    workNorms = (double*)grib_context_malloc(ctx, (ismax + 1) * sizeof(double));

    /*
     * Compute norms
     * Handle values 2 at a time (real and imaginary parts).
     */
    norms = (double*)grib_context_malloc(ctx, (ismax + 1) * sizeof(double));
    for (loop = 0; loop < ismax + 1; loop++)
        norms[loop] = 0.0;

    /*
     * Form norms for the rows which contain part of the unscaled subset.
     */
    index = -2;
    for (m = 0; m < subsetTruncation; m++) {
        for (n = m; n <= fieldTruncation; n++) {
            index += 2;
            if (n >= subsetTruncation) {
                norms[n] = std::max(norms[n], fabs(spectralField[index]));
                norms[n] = std::max(norms[n], fabs(spectralField[index + 1]));
            }
        }
    }

    /*
     * Form norms for the rows which do not contain part of the unscaled subset.
     */
    for (m = subsetTruncation; m <= fieldTruncation; m++) {
        for (n = m; n <= fieldTruncation; n++) {
            index += 2;
            norms[n] = std::max(norms[n], fabs(spectralField[index]));
            norms[n] = std::max(norms[n], fabs(spectralField[index + 1]));
        }
    }

    /*
     * Catch corner case: fewer than two rows with non-negligible coefficients,
     * e.g. a field zero-padded to a higher truncation. The fit would then be driven
     * solely by the artificial zeps norms, giving a huge, meaningless operator
     * and an IEEE float overflow when scaling. Same fallback as GRIB-172.
     */
    long numValidNorms = 0;
    for (loop = ismin; loop <= ismax; loop++) {
        if (norms[loop] > zeps)
            numValidNorms++;
    }
    if (numValidNorms < 2) {
        grib_context_free(ctx, weights);
        grib_context_free(ctx, workNorms);
        grib_context_free(ctx, norms);
        return 1;
    }

    pFactor = fit_laplacian_operator(norms, ismin, ismax, zeps, workNorms, weights);

    /*
     * ECC-2393: For a very steep spectrum, most rows are below zeps and get a negligible
     * weight: the slope is then fitted on a few steep rows just above the sub-truncation.
     * Applied up to the full truncation, such an operator makes the scaled coefficients
     * overflow. Fit again on the real norms (only zero rows are ignored); if the scaled
     * coefficients would still be too large, use the largest operator that keeps them in range.
     */
    if (pFactor > 0 && log_max_scaled_norm(norms, ismin, ismax, pFactor) > log(kOverflowLimit)) {
        const double fitted = pFactor;
        pFactor = fit_laplacian_operator(norms, ismin, ismax, DBL_MIN, workNorms, weights);
        if (log_max_scaled_norm(norms, ismin, ismax, pFactor) > log(kMaxScaledNorm))
            pFactor = std::max(0.0, max_laplacian_operator(norms, ismin, ismax, log(kMaxScaledNorm)));
        grib_context_log(ctx, GRIB_LOG_DEBUG,
                         "calculate_pfactor: laplacian operator %g would make the scaled values overflow, using %g",
                         fitted, pFactor);
    }

    grib_context_free(ctx, weights);
    grib_context_free(ctx, workNorms);
    grib_context_free(ctx, norms);

    if (pFactor < -9999.9)
        pFactor = -9999.9;
    if (pFactor > 9999.9)
        pFactor = 9999.9;
    return pFactor;
}

int DataComplexPacking::pack_double(const double* val, size_t* len)
{
    if (use_new_spectral_complex())
        return pack_new(val, len);

    grib_handle* gh = get_enclosing_handle();

    size_t i = 0;
    int ret = GRIB_SUCCESS;
    long hcount = 0;
    long lcount = 0;
    long hpos = 0;
    long lup = 0;
    long mmax = 0;
    long n_vals = 0;
    // The factors and the packed data are freed on every return
    std::vector<double> scalsStore;
    double* scals = NULL;

    double s = 0;
    double d = 0;

    std::vector<unsigned char> bufStore;
    unsigned char* buf = NULL;

    size_t buflen = 0;
    size_t hsize = 0;
    size_t lsize = 0;

    unsigned char* hres = NULL;
    unsigned char* lres = NULL;

    long lpos = 0;
    long maxv = 0;

    long offsetdata = 0;
    long bits_per_value = 0;
    double reference_value = 0;
    long binary_scale_factor = 0;
    long decimal_scale_factor = 0;
    long optimize_scaling_factor = 0;
    long laplacianOperatorIsSet = 0;

    double laplacianOperator = 0;
    long sub_j = 0;
    long sub_k = 0;
    long sub_m = 0;
    long pen_j = 0;
    long pen_k = 0;
    long pen_m = 0;
    long GRIBEX_sh_bug_present = 0;
    long ieee_floats = 0;
    double min = 0;
    double max = 0;
    double current_val = 0;
    short mixmax_unset = 0;
    int bytes;
    double max_float = 0;  // Largest value the 32-bit format of the unpacked subset can hold

    encode_float_proc encode_float = NULL;

    if (*len == 0)
        return GRIB_NO_VALUES;

    if ((ret = grib_get_long_internal(gh, offsetdata_, &offsetdata)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, optimize_scaling_factor_, &optimize_scaling_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, GRIBEX_sh_bug_present_, &GRIBEX_sh_bug_present)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, ieee_floats_, &ieee_floats)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, laplacianOperatorIsSet_, &laplacianOperatorIsSet)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_double_internal(gh, laplacianOperator_, &laplacianOperator)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, sub_j_, &sub_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_k_, &sub_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_m_, &sub_m)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_j_, &pen_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_k_, &pen_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_m_, &pen_m)) != GRIB_SUCCESS)
        return ret;

    dirty_ = 1;

    switch (ieee_floats) {
        case 0:
            encode_float = grib_ibm_to_long;
            max_float = IbmTable::vmax;
            bytes = 4;
            break;
        case 1:
            encode_float = grib_ieee_to_long;
            max_float = IeeeTable<double>::vmax;
            bytes = 4;
            break;
        case 2:
            encode_float = grib_ieee64_to_long;
            bytes = 8;
            break;
        default:
            return GRIB_NOT_IMPLEMENTED;
    }

    if (sub_j != sub_k || sub_j != sub_m || pen_j != pen_k || pen_j != pen_m) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid pentagonal resolution parameters", accessor_type().c_str());
        return GRIB_ENCODING_ERROR;
    }
    // The unpacked subset (JS) must lie within the field truncation (J)
    if (sub_j > pen_j) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid subset truncation: JS=%ld is greater than J=%ld",
                         accessor_type().c_str(), sub_j, pen_j);
        return GRIB_ENCODING_ERROR;
    }

    n_vals = (pen_j + 1) * (pen_j + 2);

    // ECC-2137: Converting spectral_simple to spectral_complex
    // Note: in spectral_simple we have one less.
    // See definitions/grib2/templates/template.7.50.def
    //    transient numberOfPackedValues = numberOfValues - 1 : no_copy;
    if ((size_t)n_vals == *len + 1) {
        char convertingFrom[128] = { 0 };
        size_t slen = sizeof(convertingFrom);
        if (grib_get_string(gh, "convertingFrom", convertingFrom, &slen) == GRIB_SUCCESS &&
            STR_EQUAL(convertingFrom, "spectral_simple")) {
            *len += 1;  // adjust size
            grib_set_long(gh, "numberOfDataPoints", n_vals);
        }
    }

    if (*len != n_vals) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Wrong number of values, expected %ld - got %zu",
                         accessor_type().c_str(), n_vals, *len);
        return GRIB_INTERNAL_ERROR;
    }

    /* Data Quality checks */
    if (context_->grib_data_quality_checks) {
        /* First value is the field's average */
        double min_val = val[0];
        double max_val = min_val;
        if ((ret = grib_util_grib_data_quality_check(gh, min_val, max_val)) != GRIB_SUCCESS)
            return ret;
    }

    if (pen_j == sub_j) {
        double* values;
        d = codes_power<double>(decimal_scale_factor, 10);
        if (d) {
            values = (double*)grib_context_malloc_clear(context_, sizeof(double) * n_vals);
            for (i = 0; i < n_vals; i++)
                values[i] = val[i] * d;
        }
        else {
            values = (double*)val;
        }
        buflen = n_vals * bytes;
        bufStore.assign(buflen, 0);
        buf = bufStore.data();
        grib_ieee_encode_array(context_, values, n_vals, bytes, buf);
        if (d)
            grib_context_free(context_, values);

        // ECC-2328
        // Reset unused keys to default values
        if ((grib_set_long_internal(gh, decimal_scale_factor_, 0)) != GRIB_SUCCESS)
            return ret;
        if ((grib_set_long_internal(gh, binary_scale_factor_, 0)) != GRIB_SUCCESS)
            return ret;
        if ((grib_set_double_internal(gh, reference_value_, 0)) != GRIB_SUCCESS)
            return ret;
        if ((grib_set_double_internal(gh, laplacianOperator_, 0)) != GRIB_SUCCESS)
            return ret;

        grib_buffer_replace(this, buf, buflen, 1, 1);
        return 0;
    }

    if (!laplacianOperatorIsSet) {
        // Some fields use a fixed laplacian operator instead of a fitted one
        // See definitions/grib1/data.spectral_complex.def and definitions/grib2/templates/template.5.51.def
        if (grib_get_double(gh, "fixedLaplacianOperator", &laplacianOperator) != GRIB_SUCCESS)
            laplacianOperator = calculate_pfactor(context_, val, pen_j, sub_j);
        if ((ret = grib_set_double_internal(gh, laplacianOperator_, laplacianOperator)) != GRIB_SUCCESS)
            return ret;
        grib_get_double_internal(gh, laplacianOperator_, &laplacianOperator);
    }

    hsize = bytes * (sub_k + 1) * (sub_k + 2);
    lsize = ((n_vals - ((sub_k + 1) * (sub_k + 2))) * bits_per_value) / 8;

    buflen = hsize + lsize;

    // One more byte: the packed bits may end with a partial byte, which is written but not stored
    // (lsize and the length of the data are rounded down)
    bufStore.assign(buflen + 1, 0);
    buf = bufStore.data();
    hres = buf;
    lres = buf + hsize;

    maxv = pen_j + 1;

    lpos = 0;
    hpos = 0;

    scalsStore.assign(maxv, 0);
    scals = scalsStore.data();
    if (!scals)
        return GRIB_INTERNAL_ERROR;  // no degrees

    scals[0] = 0;
    for (i = 1; i < maxv; i++)
        scals[i] = ((double)pow(i * (i + 1), laplacianOperator));

    mmax = 0;
    maxv = pen_j + 1;
    i = 0;
    hcount = 0;
    sub_k = sub_j;

    while (maxv > 0) {
        lup = mmax;

        if (sub_k >= 0) {
            i += 2 * (sub_k + 1);
            lup += sub_k + 1;
            hcount += sub_k + 1;
            sub_k--;
        }

        for (lcount = hcount; lcount < maxv; lcount++) {
            current_val = ((val[i++]) * scals[lup]);
            if (mixmax_unset == 0) {
                max = current_val;
                min = current_val;
                mixmax_unset = 1;
            }

            if (current_val > max)
                max = current_val;
            if (current_val < min)
                min = current_val;

            current_val = ((val[i++]) * scals[lup]);
            if (current_val > max)
                max = current_val;
            if (current_val < min)
                min = current_val;

            lup++;
        }
        maxv--;
        hcount = 0;
        mmax++;
    }

    /*
     * ECC-2393: The scaled values must be codable: the reference value is a 32-bit float
     * (IBM in GRIB1, IEEE in GRIB2) and the range must fit with a binary scale factor <= 127.
     * Return an error instead of failing an assertion in the float or scaling functions.
     */
    {
        const double dd = optimize_scaling_factor ? 1.0 : codes_power<double>(+decimal_scale_factor, 10);
        // Half the largest float: the nearest smaller value of a negative minimum is further from zero
        const double refLimit = 0.5 * ((ieee_floats == 0) ? IbmTable::vmax : IeeeTable<double>::vmax);
        const double rangeLimit = std::ldexp(codes_power<double>(bits_per_value, 2) - 1, 127);
        if (!std::isfinite(min) || !std::isfinite(max) ||
            fabs(dd * min) > refLimit || fabs(dd * max) > refLimit ||
            (bits_per_value >= 1 && dd * (max - min) > rangeLimit)) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Scaled values out of range (min=%g, max=%g, laplacianOperator=%g)",
                             accessor_type().c_str(), dd * min, dd * max, laplacianOperator);
            return GRIB_OUT_OF_RANGE;
        }
    }

    if (optimize_scaling_factor) {
        ret = grib_optimize_decimal_factor(this, reference_value_,
                                           max, min, bits_per_value, 0, 1,
                                           &decimal_scale_factor,
                                           &binary_scale_factor,
                                           &reference_value);
        if (ret != GRIB_SUCCESS) {
            grib_context_log(gh->context, GRIB_LOG_ERROR,
                             "%s: Unable to find nearest_smaller_value of %g for %s", accessor_type().c_str(), min, reference_value_);
            return GRIB_INTERNAL_ERROR;
        }
        d = codes_power<double>(+decimal_scale_factor, 10);
    }
    else {
        d = codes_power<double>(+decimal_scale_factor, 10);
        if (grib_get_nearest_smaller_value(gh, reference_value_, d * min, &reference_value) != GRIB_SUCCESS) {
            grib_context_log(gh->context, GRIB_LOG_ERROR,
                             "%s: Unable to find nearest_smaller_value of %g for %s", accessor_type().c_str(), d * min, reference_value_);
            return GRIB_INTERNAL_ERROR;
        }
        binary_scale_factor = grib_get_binary_scale_fact(d * max, reference_value, bits_per_value, &ret);
        if (ret == GRIB_UNDERFLOW) {
            d = 0;
            binary_scale_factor = 0;
            reference_value = 0;
        }
        else {
            if (ret != GRIB_SUCCESS) {
                grib_context_log(context_, GRIB_LOG_ERROR, "%s: Cannot compute binary_scale_factor", accessor_type().c_str());
                return ret;
            }
        }
    }
    s = codes_power<double>(-binary_scale_factor, 2);

    i = 0;

    mmax = 0;
    maxv = pen_j + 1;
    hcount = 0;
    sub_k = sub_j;

    while (maxv > 0) {
        lup = mmax;

        if (sub_k >= 0) {
            for (hcount = 0; hcount < sub_k + 1; hcount++) {
                double hval[2];
                if (GRIBEX_sh_bug_present && hcount == sub_k) {
                    /* _test(val[i]*d*scals[lup],1); */
                    hval[0] = (val[i++] * d) * scals[lup];
                    /* _test(val[i]*d*scals[lup],1); */
                    hval[1] = (val[i++] * d) * scals[lup];
                }
                else {
                    /* _test(val[i]*d,0); */
                    hval[0] = val[i++];
                    /* _test(val[i]*d,0); */
                    hval[1] = val[i++];
                }
                for (const double hv : hval) {
                    // The 32-bit encoders assert on overflow. Written this way so NaN is rejected too
                    if (bytes == 4 && !(hv <= max_float && hv >= -max_float)) {
                        grib_context_log(context_, GRIB_LOG_ERROR,
                                         "%s: value out of range for the unpacked subset: %g (max=%g)",
                                         accessor_type().c_str(), hv, max_float);
                        return GRIB_ENCODING_ERROR;
                    }
                    grib_encode_unsigned_long(hres, encode_float(hv), &hpos, 8 * bytes);
                }
                lup++;
            }
            sub_k--;
        }

#if FAST_BIG_ENDIAN
        grib_encode_double_array_complex((maxv - hcount) * 2, &(val[i]), bits_per_value, reference_value, &(scals[lup]), d, s, lres, &lpos);
        i += (maxv - hcount) * 2;
#else
        if (bits_per_value % 8) {
            for (lcount = hcount; lcount < maxv; lcount++) {
                current_val = (((((val[i++] * d) * scals[lup]) - reference_value) * s) + 0.5);
                if (current_val < 0)
                    grib_context_log(context_, GRIB_LOG_ERROR,
                                     "%s: negative coput before packing (%g)", accessor_type().c_str(), current_val);
                grib_encode_unsigned_longb(lres, current_val, &lpos, bits_per_value);

                current_val = (((((val[i++] * d) * scals[lup]) - reference_value) * s) + 0.5);
                if (current_val < 0)
                    grib_context_log(context_, GRIB_LOG_ERROR,
                                     "%s: negative coput before packing (%g)", accessor_type().c_str(), current_val);
                grib_encode_unsigned_longb(lres, current_val, &lpos, bits_per_value);
                lup++;
            }
        }
        else {
            for (lcount = hcount; lcount < maxv; lcount++) {
                current_val = (((((val[i++] * d) * scals[lup]) - reference_value) * s) + 0.5);
                if (current_val < 0)
                    grib_context_log(context_, GRIB_LOG_ERROR,
                                     "%s: negative coput before packing (%g)", accessor_type().c_str(), current_val);
                grib_encode_unsigned_long(lres, current_val, &lpos, bits_per_value);

                current_val = (((((val[i++] * d) * scals[lup]) - reference_value) * s) + 0.5);
                if (current_val < 0)
                    grib_context_log(context_, GRIB_LOG_ERROR,
                                     "%s: negative coput before packing (%g)", accessor_type().c_str(), current_val);
                grib_encode_unsigned_long(lres, current_val, &lpos, bits_per_value);
                lup++;
            }
        }
#endif

        maxv--;
        hcount = 0;
        mmax++;
    }

    if (((hpos / 8) != hsize) && ((lpos / 8) != lsize)) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Mismatch in packing between high resolution and low resolution part", accessor_type().c_str());
        return GRIB_INTERNAL_ERROR;
    }

    buflen = ((hpos + lpos) / 8);

    if ((ret = grib_set_double_internal(gh, reference_value_, reference_value)) != GRIB_SUCCESS)
        return ret;
    {
        // Make sure we can decode it again
        double ref = 1e-100;
        grib_get_double_internal(gh, reference_value_, &ref);
        if (ref != reference_value) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: %s (ref=%.10e != reference_value=%.10e)",
                             accessor_type().c_str(), __func__, reference_value_, ref, reference_value);
            return GRIB_INTERNAL_ERROR;
        }
    }

    if ((ret = grib_set_long_internal(gh, binary_scale_factor_, binary_scale_factor)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_set_long_internal(gh, decimal_scale_factor_, decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;

    grib_buffer_replace(this, buf, buflen, 1, 1);

    return ret;
}

template <typename T>
int DataComplexPacking::unpack_real(T* val, size_t* len)
{
    static_assert(std::is_floating_point<T>::value, "Requires floating point numbers");
    grib_handle* gh = get_enclosing_handle();

    size_t i = 0;
    int ret = GRIB_SUCCESS;
    long hcount = 0;
    long lcount = 0;
    long hpos = 0;
    long lup = 0;
    long mmax = 0;
    long n_vals = 0;
    T* scals = NULL;
    T *pscals = NULL, *pval = NULL;

    T s = 0;
    T d = 0;
    T laplacianOperator = 0;
    unsigned char* buf = NULL;
    unsigned char* hres = NULL;
    unsigned char* lres = NULL;
    unsigned long packed_offset;
    long lpos = 0;

    long maxv = 0;
    long GRIBEX_sh_bug_present = 0;
    long ieee_floats = 0;

    long offsetdata = 0;
    long bits_per_value = 0;
    T reference_value = 0;
    long binary_scale_factor = 0;
    long decimal_scale_factor = 0;

    long sub_j = 0;
    long sub_k = 0;
    long sub_m = 0;
    long pen_j = 0;
    long pen_k = 0;
    long pen_m = 0;

    T operat = 0;
    int bytes;
    int err = 0;
    double tmp;

    decode_float_proc decode_float = NULL;

    err = value_count(&n_vals);
    if (err)
        return err;

    if (*len < n_vals) {
        *len = n_vals;
        return GRIB_ARRAY_TOO_SMALL;
    }

    if ((ret = grib_get_long_internal(gh, offsetdata_, &offsetdata)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return ret;

    /*
     * check we don't decode bpv > max(ulong) as it is
     * not currently supported by the algorithm
     */
    if (bits_per_value > (sizeof(long) * 8)) {
        return GRIB_INVALID_BPV;
    }

    if ((ret = grib_get_double_internal(gh, reference_value_, &tmp)) != GRIB_SUCCESS)
        return ret;
    reference_value = tmp;
    if ((ret = grib_get_long_internal(gh, binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(gh, GRIBEX_sh_bug_present_, &GRIBEX_sh_bug_present)) != GRIB_SUCCESS)
        return ret;

    /* ECC-774: don't use grib_get_long_internal */
    if ((ret = grib_get_long(gh, ieee_floats_, &ieee_floats)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_double_internal(gh, laplacianOperator_, &tmp)) != GRIB_SUCCESS)
        return ret;
    laplacianOperator = tmp;

    if ((ret = grib_get_long_internal(gh, sub_j_, &sub_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_k_, &sub_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_m_, &sub_m)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_j_, &pen_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_k_, &pen_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_m_, &pen_m)) != GRIB_SUCCESS)
        return ret;

    dirty_ = 0;

    switch (ieee_floats) {
        case 0:
            decode_float = grib_long_to_ibm;
            bytes = 4;
            break;
        case 1:
            decode_float = grib_long_to_ieee;
            bytes = 4;
            break;
        case 2:
            decode_float = grib_long_to_ieee64;
            bytes = 8;
            break;
        default:
            return GRIB_NOT_IMPLEMENTED;
    }

    if (sub_j != sub_k || sub_j != sub_m || pen_j != pen_k || pen_j != pen_m) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid pentagonal resolution parameters", accessor_type().c_str());
        return GRIB_DECODING_ERROR;
    }

    // J has 2 octets in GRIB1. In GRIB2 the 4-octet numberOfValues limits it to 16 bits too
    if (sub_j < 0 || sub_j > pen_j || pen_j > 0xFFFF) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid pentagonal resolution parameters (J=%ld, JS=%ld)",
                         accessor_type().c_str(), pen_j, sub_j);
        return GRIB_DECODING_ERROR;
    }

    // We decode (J+1)*(J+2) values whatever value_count() returned above
    // (e.g. numberOfValues in GRIB2, or 0 for an empty data section in GRIB1),
    // so check the size of the array before storing anything in it.
    // Note: Same as *len < (pen_j + 1) * (pen_j + 2) but that product can overflow
    if (*len / (pen_j + 2) < (size_t)(pen_j + 1)) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s::%s: Invalid values *len=%zu, J=%ld needs (J+1)*(J+2).",
                         accessor_type().c_str(), __func__, *len, pen_j);
        grib_context_log(context_, GRIB_LOG_ERROR, "Make sure your array is large enough.");
        return GRIB_ARRAY_TOO_SMALL;
    }
    n_vals = (pen_j + 1) * (pen_j + 2);

    // Check the data section holds all the coefficients implied by the truncation:
    // (JS+1)*(JS+2) unpacked ones, the rest packed with bits_per_value bits each
    {
        const size_t n_sub = (size_t)(sub_j + 1) * (sub_j + 2);
        const size_t hsize = bytes * n_sub;
        const size_t lbits = ((size_t)(pen_j + 1) * (pen_j + 2) - n_sub) * bits_per_value;
        const long dataSize = byte_count();
        // The encoder drops the last incomplete octet of the packed part (see lsize in pack_double),
        // so accept that one after the data section but never read beyond the message
        if (dataSize < 0 || hsize + lbits / 8 > (size_t)dataSize ||
            byte_offset() + hsize + (lbits + 7) / 8 > gh->buffer->ulength) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Data section size mismatch: "
                             "size of data=%ld, size required=%zu (J=%ld, JS=%ld, bits per value=%ld)",
                             accessor_type().c_str(), dataSize, hsize + (lbits + 7) / 8, pen_j, sub_j, bits_per_value);
            return GRIB_DECODING_ERROR;
        }
    }

    buf = gh->buffer->data;

    maxv = pen_j + 1;

    buf += byte_offset();
    hres = buf;
    lres = buf;

    // The keys may describe more data than the message contains (e.g. after the truncation was set,
    // before the values are): decode zeros for the missing bytes instead of reading past the message
    std::vector<unsigned char> padded;
    auto padTo = [&](size_t needed) {
        const size_t available = gh->buffer->ulength > (size_t)byte_offset() ? gh->buffer->ulength - byte_offset() : 0;
        if (available < needed) {
            padded.assign(needed, 0);
            if (available)
                memcpy(padded.data(), buf, available);
            buf = hres = lres = padded.data();
        }
    };

    if (pen_j == sub_j) {
        d = codes_power<T>(-decimal_scale_factor, 10);
        padTo((size_t)n_vals * bytes);

        grib_ieee_decode_array<T>(context_, buf, n_vals, bytes, val);
        if (d) {
            for (i = 0; i < n_vals; i++)
                val[i] *= d;
        }
        *len = n_vals;
        return 0;
    }

    packed_offset = byte_offset() + bytes * (sub_k + 1) * (sub_k + 2);
    lpos = 8 * (packed_offset - offsetdata);
    {
        const size_t unpacked = (size_t)((sub_k + 1) * (sub_k + 2));
        const size_t packed = (size_t)((pen_j + 1) * (pen_j + 2)) - unpacked;
        padTo(std::max(unpacked * bytes, (size_t)((lpos + (long)packed * bits_per_value + 7) / 8)));
    }

    s = codes_power<T>(binary_scale_factor, 2);
    d = codes_power<T>(-decimal_scale_factor, 10);

    scals = (T*)grib_context_malloc(context_, maxv * sizeof(T));
    if (!scals) return GRIB_OUT_OF_MEMORY;

    scals[0] = 0;
    for (i = 1; i < maxv; i++) {
        operat = pow(i * (i + 1), laplacianOperator);
        if (operat != 0)
            scals[i] = (1.0 / operat);
        else {
            grib_context_log(context_, GRIB_LOG_WARNING,
                             "%s: Problem with operator div by zero at index %d of %d", accessor_type().c_str(), i, maxv);
            scals[i] = 0;
        }
    }

    /*
    printf("UNPACKING LAPLACE=%.20f\n",laplacianOperator);
    printf("packed offset=%ld\n",packed_offset);
    for(i=0;i<maxv;i++)
        printf("scals[%d]=%g\n",i,scals[i]);*/

    i = 0;

    while (maxv > 0) {
        lup = mmax;
        if (sub_k >= 0) {
            for (hcount = 0; hcount < sub_k + 1; hcount++) {
                val[i++] = decode_float(grib_decode_unsigned_long(hres, &hpos, 8 * bytes));
                val[i++] = decode_float(grib_decode_unsigned_long(hres, &hpos, 8 * bytes));

                if (GRIBEX_sh_bug_present && hcount == sub_k) {
                    /*  bug in ecmwf data, last row (K+1)is scaled but should not */
                    val[i - 2] *= scals[lup];
                    val[i - 1] *= scals[lup];
                }
                lup++;
            }
            sub_k--;
        }

        pscals = scals + lup;
        pval = val + i;
#if FAST_BIG_ENDIAN
        grib_decode_double_array_complex(lres,
                                         &lpos, bits_per_value,
                                         reference_value, s, pscals, (maxv - hcount) * 2, pval);
        i += (maxv - hcount) * 2;
#else
        (void)pscals; /* suppress gcc warning */
        (void)pval;   /* suppress gcc warning */
        for (lcount = hcount; lcount < maxv; lcount++) {
            val[i++] = d * (T)((grib_decode_unsigned_long(lres, &lpos, bits_per_value) * s) + reference_value) * scals[lup];
            val[i++] = d * (T)((grib_decode_unsigned_long(lres, &lpos, bits_per_value) * s) + reference_value) * scals[lup];
            /* These values should always be zero, but as they are packed,
               it is necessary to force them back to zero */
            if (mmax == 0)
                val[i - 1] = 0;
            lup++;
        }
#endif

        maxv--;
        hcount = 0;
        mmax++;
    }

    *len = i;

    grib_context_free(context_, scals);

    return ret;
}

int DataComplexPacking::unpack_double(double* val, size_t* len)
{
    if (use_new_spectral_complex())
        return unpack_new(val, len);
    return unpack_real<double>(val, len);
}

int DataComplexPacking::unpack_double_element_set(const size_t* index_array, size_t len, double* val_array)
{
    long count = 0;
    int err = value_count(&count);
    if (err != GRIB_SUCCESS)
        return err;
    size_t size = count < 0 ? 0 : static_cast<size_t>(count);
    for (size_t i = 0; i < len; i++) {
        if (index_array[i] >= size) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s: Invalid index %zu (should be less than %zu)",
                             accessor_type().c_str(), __func__, index_array[i], size);
            return GRIB_INVALID_ARGUMENT;
        }
    }
    if (len == 0)
        return GRIB_SUCCESS;

    // The coefficients cannot be decoded one by one cheaply (the unpacked ones come first, the
    // packed ones have a factor per degree): unpack them all
    double* values = (double*)grib_context_malloc(context_, size * sizeof(double));
    if (!values)
        return GRIB_OUT_OF_MEMORY;
    err = unpack_double(values, &size);
    if (err == GRIB_SUCCESS) {
        for (size_t i = 0; i < len; i++) {
            if (index_array[i] >= size) {
                err = GRIB_INVALID_ARGUMENT;
                break;
            }
            val_array[i] = values[index_array[i]];
        }
    }
    grib_context_free(context_, values);
    return err;
}

int DataComplexPacking::unpack_double_element(size_t i, double* val)
{
    return unpack_double_element_set(&i, 1, val);
}

int DataComplexPacking::unpack_double_subarray(double* val, size_t start, size_t len)
{
    long count = 0;
    int err = value_count(&count);
    if (err != GRIB_SUCCESS)
        return err;
    size_t size = count < 0 ? 0 : static_cast<size_t>(count);
    if (start > size || len > size - start) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s: Invalid range: start %zu, length %zu (%zu values)",
                         accessor_type().c_str(), __func__, start, len, size);
        return GRIB_INVALID_ARGUMENT;
    }
    if (len == 0)
        return GRIB_SUCCESS;
    double* values = (double*)grib_context_malloc(context_, size * sizeof(double));
    if (!values)
        return GRIB_OUT_OF_MEMORY;
    err = unpack_double(values, &size);
    if (err == GRIB_SUCCESS) {
        if (start > size || len > size - start)
            err = GRIB_INVALID_ARGUMENT;
        else
            memcpy(val, values + start, len * sizeof(double));
    }
    grib_context_free(context_, values);
    return err;
}

int DataComplexPacking::unpack_float(float* val, size_t* len)
{
    // TODO(maee): See ECC-1579
    // Investigate why results are not bit-identical

    // return unpack<float>(a, val, len);

    if (use_new_spectral_complex())
        return unpack_new(val, len);  // the doubles converted, as below

    size_t size = *len;
    double* val8 = (double*)grib_context_malloc(context_, size * (sizeof(double)));
    if (!val8) return GRIB_OUT_OF_MEMORY;

    int err = unpack_real<double>(val8, len);
    if (err) {
        grib_context_free(context_, val8);
        return err;
    }

    for (size_t i = 0; i < *len; i++)
        val[i] = val8[i];
    grib_context_free(context_, val8);

    return GRIB_SUCCESS;
}

}  // namespace eccodes::accessor
