// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// The laplacian operator, as legacy ecCodes computes it (calculate_pfactor in
// src/eccodes/accessor/DataComplexPacking.cc, including GRIB-172, ECC-2381 and ECC-2393). The arithmetic is
// the same, in the same order, so that the operator is bit-identical.

#include "ecpack/spectral_complex/detail/Operator.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <vector>

namespace ecpack::spectral_complex::detail
{
namespace
{

// Weighted least squares fit of log(norm) over log(n(n+1)) for the rows ismin..ismax: the operator
// (minus the slope). Norms below zeps are set to zeps and get a negligible weight.
double fit(const std::vector<double>& rowNorms, int64_t ismin, int64_t ismax, double zeps, std::vector<double>& norms,
           std::vector<double>& weights)
{
    double weightedSumOverX = 0.0, weightedSumOverY = 0.0, sumOfWeights = 0.0, x, y;
    double numerator = 0.0, denominator = 0.0;

    const double range = static_cast<double>(ismax - ismin + 1);
    for (int64_t loop = ismin; loop <= ismax; loop++)
        weights[loop] = range / static_cast<double>(loop - ismin + 1);

    // Norms that are not too small for log()
    for (int64_t loop = ismin; loop <= ismax; loop++) {
        norms[loop] = std::max(rowNorms[loop], zeps);
        if (norms[loop] == zeps)
            weights[loop] = 100.0 * zeps;
    }

    for (int64_t loop = ismin; loop <= ismax; loop++) {
        x = std::log(static_cast<double>(loop * (loop + 1)));
        y = std::log(norms[loop]);
        weightedSumOverX = weightedSumOverX + x * weights[loop];
        weightedSumOverY = weightedSumOverY + y * weights[loop];
        sumOfWeights = sumOfWeights + weights[loop];
    }
    weightedSumOverX = weightedSumOverX / sumOfWeights;
    weightedSumOverY = weightedSumOverY / sumOfWeights;

    for (int64_t loop = ismin; loop <= ismax; loop++) {
        x = std::log(static_cast<double>(loop * (loop + 1)));
        y = std::log(norms[loop]);
        numerator = numerator + weights[loop] * (y - weightedSumOverY) * (x - weightedSumOverX);
        denominator = denominator + weights[loop] * ((x - weightedSumOverX) * (x - weightedSumOverX));
    }
    const double slope = numerator / denominator;
    return -slope;
}

// ECC-2393: log of the largest scaled coefficient, max(norm(n) * (n(n+1))^p), over the rows with a
// non-zero norm (-HUGE_VAL if all norms are zero)
double logMaxScaledNorm(const std::vector<double>& rowNorms, int64_t ismin, int64_t ismax, double p)
{
    double result = -HUGE_VAL;
    for (int64_t loop = ismin; loop <= ismax; loop++) {
        if (rowNorms[loop] > 0)
            result = std::max(result, std::log(rowNorms[loop]) + p * std::log(static_cast<double>(loop * (loop + 1))));
    }
    return result;
}

// ECC-2393: the largest operator for which no scaled coefficient exceeds exp(logLimit)
double maxOperator(const std::vector<double>& rowNorms, int64_t ismin, int64_t ismax, double logLimit)
{
    double result = HUGE_VAL;
    for (int64_t loop = ismin; loop <= ismax; loop++) {
        if (rowNorms[loop] > 0)
            result = std::min(result, (logLimit - std::log(rowNorms[loop])) / std::log(static_cast<double>(loop * (loop + 1))));
    }
    return result;
}

// For double or float coefficients (floats are converted to double: the arithmetic is the same)
template <typename Value>
double laplacianOperatorOf(const Value* values, int32_t truncation, int32_t subTruncation)
{
    const double zeps = 1.0e-15;
    const int64_t ismin = static_cast<int64_t>(subTruncation) + 1;
    const int64_t ismax = static_cast<int64_t>(truncation) + 1;

    // ECC-2393: scaled coefficients above overflowLimit cannot be coded (32-bit float reference
    // value, binary scale factor at most 127); a limited operator keeps them below maxScaledNorm
    constexpr double overflowLimit = FLT_MAX / 2;
    constexpr double maxScaledNorm = 1.0e30;

    // GRIB-172: a linear fit needs at least two points
    if (ismax - ismin <= 1)
        return 1;

    std::vector<double> weights(static_cast<size_t>(ismax + 1));
    std::vector<double> workNorms(static_cast<size_t>(ismax + 1));
    std::vector<double> norms(static_cast<size_t>(ismax + 1), 0.0);

    // Norms of the rows which contain part of the unpacked sub-truncation (only n >= JS counts)
    int64_t index = -2;
    for (int64_t m = 0; m < subTruncation; m++) {
        for (int64_t n = m; n <= truncation; n++) {
            index += 2;
            if (n >= subTruncation) {
                norms[n] = std::max(norms[n], std::fabs(static_cast<double>(values[index])));
                norms[n] = std::max(norms[n], std::fabs(static_cast<double>(values[index + 1])));
            }
        }
    }
    // Norms of the other rows
    for (int64_t m = subTruncation; m <= truncation; m++) {
        for (int64_t n = m; n <= truncation; n++) {
            index += 2;
            norms[n] = std::max(norms[n], std::fabs(static_cast<double>(values[index])));
            norms[n] = std::max(norms[n], std::fabs(static_cast<double>(values[index + 1])));
        }
    }

    // ECC-2381: fewer than two rows above zeps, e.g. a field zero-padded to a higher truncation. A
    // fit would be driven by the artificial zeps norms of the other rows: 1, as for GRIB-172
    int64_t validNorms = 0;
    for (int64_t loop = ismin; loop <= ismax; loop++) {
        if (norms[loop] > zeps)
            validNorms++;
    }
    if (validNorms < 2)
        return 1;

    double p = fit(norms, ismin, ismax, zeps, workNorms, weights);

    // ECC-2393: refit on the real norms, else limit the operator
    if (p > 0 && logMaxScaledNorm(norms, ismin, ismax, p) > std::log(overflowLimit)) {
        p = fit(norms, ismin, ismax, DBL_MIN, workNorms, weights);
        if (logMaxScaledNorm(norms, ismin, ismax, p) > std::log(maxScaledNorm))
            p = std::max(0.0, maxOperator(norms, ismin, ismax, std::log(maxScaledNorm)));
    }

    if (p < -9999.9)
        p = -9999.9;
    if (p > 9999.9)
        p = 9999.9;
    return p;
}

}  // namespace

double laplacianOperator(const double* values, int32_t truncation, int32_t subTruncation)
{
    return laplacianOperatorOf(values, truncation, subTruncation);
}

double laplacianOperator(const float* values, int32_t truncation, int32_t subTruncation)
{
    return laplacianOperatorOf(values, truncation, subTruncation);
}

}  // namespace ecpack::spectral_complex::detail
