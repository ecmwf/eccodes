// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack::spectral_complex::optimalLaplacianOperator with ecpack::spectral_complex::Method::bestPrecision took 0.2 s for a field of 6 values
// (found with the float test): with the best-precision scaling the steps 2^E / 10^D are very fine,
// and for a field with a single packed degree, whose continuous error does not depend on the
// operator, the search visited thousands of them. The result must come quickly, it must be coded,
// and it must not be worse than the operator for the same bits per value without the decimal
// scale factor.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

// log of the expected error of P up to a constant; HUGE_VAL if P cannot be coded
double expectedError(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, double P, const ecpack::spectral_complex::Method& method)
{
    ecpack::spectral_complex::Parameters p;
    try {
        p = ecpack::spectral_complex::parameters(v, layout, P, method, ecpack::spectral_complex::UnpackedFormat::IEEE64);
    }
    catch (const std::exception&) {
        return HUGE_VAL;
    }
    if (p.zeroCodes)
        return HUGE_VAL;
    // log(sum (2n + 1) (n(n + 1))^(-2P)) without overflow
    double top = -HUGE_VAL;
    for (int32_t n = layout.subTruncation + 1; n <= layout.truncation; n++)
        top = std::max(top, std::log(2.0 * n + 1) - 2 * P * std::log(static_cast<double>(n) * (n + 1)));
    double sum = 0;
    for (int32_t n = layout.subTruncation + 1; n <= layout.truncation; n++)
        sum += std::exp(std::log(2.0 * n + 1) - 2 * P * std::log(static_cast<double>(n) * (n + 1)) - top);
    return p.scaling.binaryScaleFactor * std::log(2.0) - p.scaling.decimalScaleFactor * std::log(10.0) + 0.5 * (top + std::log(sum));
}

double secondsSince(std::chrono::steady_clock::time_point start)
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

}  // namespace

int main()
{
    // The time of the operators with bestPrecision against the time of those without: the ratio
    // does not depend on the speed or the load of the machine (a time limit failed on a busy machine)
    double secondsBest = 0, secondsPlain = 0;
    size_t calls = 0;
    uint64_t seed = 1;
    // A single packed degree (J - JS = 1), two degrees, and many
    const ecpack::spectral_complex::Layout layouts[] = { { 1, 0 }, { 2, 1 }, { 5, 4 }, { 21, 20 }, { 63, 62 }, { 2, 0 }, { 5, 3 }, { 21, 5 } };
    for (const ecpack::spectral_complex::Layout& layout : layouts) {
        for (int kind = 0; kind < 4; kind++) {
            const std::vector<double> v = kind == 0 ? test::field(layout.truncation, test::powerLaw(300.0, 2.5), seed++)
                                        : kind == 1 ? test::field(layout.truncation, test::flat(5.0), seed++)
                                        : kind == 2 ? test::field(layout.truncation, test::steepNorm, seed++)
                                                    : test::field(layout.truncation, test::powerLaw(1e-20, 1.0), seed++);
            for (int32_t bits : { 8, 16, 24 }) {
                for (ecpack::spectral_complex::OperatorCoding coding : { ecpack::spectral_complex::OperatorCoding::GRIB1, ecpack::spectral_complex::OperatorCoding::GRIB2 }) {
                    const ecpack::spectral_complex::ReferenceFormat ref = coding == ecpack::spectral_complex::OperatorCoding::GRIB1 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
                    const ecpack::spectral_complex::Method best = ecpack::spectral_complex::Method::bestPrecision(bits).referenceFormat(ref);
                    const ecpack::spectral_complex::Method plain = ecpack::spectral_complex::Method::bits(bits).referenceFormat(ref);
                    auto start = std::chrono::steady_clock::now();
                    const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, best, coding);
                    secondsBest += secondsSince(start);
                    calls++;
                    const double e = expectedError(v, layout, op.value, best);
                    ECPACK_CHECK(e < HUGE_VAL, "J=%d JS=%d kind=%d bits=%d: the operator %g cannot be coded", layout.truncation, layout.subTruncation, kind, bits,
                                 op.value);
                    // Not worse than without the decimal scale factor
                    start = std::chrono::steady_clock::now();
                    const ecpack::spectral_complex::CodedOperator opPlain = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, plain, coding);
                    secondsPlain += secondsSince(start);
                    const double ePlain = expectedError(v, layout, opPlain.value, plain);
                    // (to 0.1 %: for a single packed degree all steps are as good, up to the resolution of the operator)
                    ECPACK_CHECK(e <= ePlain + 1e-3, "J=%d JS=%d kind=%d bits=%d: bestPrecision %g has the error %.12g, bits %g has %.12g", layout.truncation,
                                 layout.subTruncation, kind, bits, op.value, e, opPlain.value, ePlain);
                }
            }
        }
    }
    const double ratio = secondsBest / secondsPlain;
    std::printf("optimal_operator_best_precision: %zu operators in %.3f s, without bestPrecision %.3f s (%.1f times)\n", calls, secondsBest,
                secondsPlain, ratio);
    // Before the fix: about 110 times, after it about 15
    ECPACK_CHECK(ratio < 40, "%zu operators with bestPrecision took %.1f times the time without", calls, ratio);
    return 0;
}
