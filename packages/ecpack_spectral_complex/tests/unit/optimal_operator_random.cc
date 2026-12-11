// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack::spectral_complex::optimalLaplacianOperator on random fields of the families that the attack tests and mutation
// testing found the unit test optimal_operator.cc to miss:
// - few packed degrees with small n (the weights 2n + 1 matter), zero rows and two non-zero degrees
//   far apart: brute force over all GRIB1 operators;
// - extreme magnitudes, decimal scale factors and bits per value with GRIB2 operators, also with
//   bestPrecision: the result packs and unpacks to finite values within a step, and no sampled
//   operator has a smaller error;
// - NaN in any packed coefficient is an error.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

std::mt19937_64 gen(20261202);

double uniform()
{
    return static_cast<double>(gen() >> 11) * 0x1p-53;
}

int64_t range(int64_t lo, int64_t hi)
{
    return lo + static_cast<int64_t>(gen() % static_cast<uint64_t>(hi - lo + 1));
}

// A real field: random signs, |value| in (0, 1] * norm(n), zero imaginary parts for m = 0
std::vector<double> field(int32_t J, const std::function<double(int32_t)>& norm)
{
    std::vector<double> v;
    for (int32_t m = 0; m <= J; m++) {
        for (int32_t n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++) {
                const double x = (1.0 - uniform()) * norm(n) * ((gen() & 1) ? 1.0 : -1.0);
                v.push_back((m == 0 && k == 1) ? 0.0 : x);
            }
        }
    }
    return v;
}

// log of the expected error of P up to a constant; HUGE_VAL if P cannot be coded
double expectedError(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, double P, const ecpack::spectral_complex::Method& method)
{
    ecpack::spectral_complex::Parameters p;
    try {
        p = ecpack::spectral_complex::parameters(v, layout, P, method, ecpack::spectral_complex::UnpackedFormat::IEEE64);
    }
    catch (const std::range_error&) {
        return HUGE_VAL;
    }
    if (p.zeroCodes)
        return HUGE_VAL;
    // Different coefficients with the same scaled value (the products underflow) are not coded
    {
        const double d = std::pow(10.0, p.scaling.decimalScaleFactor);
        double ymin = HUGE_VAL, ymax = -HUGE_VAL, vmin = HUGE_VAL, vmax = -HUGE_VAL;
        size_t i = 0;
        for (int32_t m = 0; m <= layout.truncation; m++) {
            for (int32_t n = m; n <= layout.truncation; n++) {
                for (int k = 0; k < 2; k++, i++) {
                    if (n <= layout.subTruncation)
                        continue;
                    const double y = d * (v[i] * std::pow(static_cast<double>(n) * (n + 1), P));
                    ymin = std::min(ymin, y);
                    ymax = std::max(ymax, y);
                    vmin = std::min(vmin, v[i]);
                    vmax = std::max(vmax, v[i]);
                }
            }
        }
        if (vmax > vmin && !(ymax > ymin))
            return HUGE_VAL;
    }
    // log(sum (2n + 1) (n(n + 1))^(-2P)) without underflow
    double top = -HUGE_VAL;
    for (int32_t n = layout.subTruncation + 1; n <= layout.truncation; n++)
        top = std::max(top, std::log(2.0 * n + 1) - 2 * P * std::log(static_cast<double>(n) * (n + 1)));
    double sum = 0;
    for (int32_t n = layout.subTruncation + 1; n <= layout.truncation; n++)
        sum += std::exp(std::log(2.0 * n + 1) - 2 * P * std::log(static_cast<double>(n) * (n + 1)) - top);
    return p.scaling.binaryScaleFactor * std::log(2.0) - p.scaling.decimalScaleFactor * std::log(10.0) + 0.5 * (top + std::log(sum));
}

// The result packs, and every packed coefficient decodes within a step (also as a finite float if
// the coefficients are within the float range)
void checkCodes(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, const ecpack::spectral_complex::Method& method, const ecpack::spectral_complex::CodedOperator& op, const char* what)
{
    ecpack::spectral_complex::Parameters p;
    std::vector<uint8_t> packed;
    try {
        // The unpacked coefficients as IEEE64: they need not fit a float
        p = ecpack::spectral_complex::parameters(v, layout, op.value, method, ecpack::spectral_complex::UnpackedFormat::IEEE64);
        packed = ecpack::spectral_complex::pack(v, p);
    }
    catch (const std::exception& e) {
        ECPACK_CHECK(false, "%s: the operator %.17g cannot be coded: %s", what, op.value, e.what());
    }
    if (p.zeroCodes)
        return;  // too small for every operator
    const std::vector<double> d = ecpack::spectral_complex::unpack<double>(packed, p);
    const std::vector<float> f = ecpack::spectral_complex::unpack<float>(packed, p);
    double maxAbs = 0;
    for (double x : v)
        maxAbs = std::max(maxAbs, std::fabs(x));
    const double logStep = p.scaling.binaryScaleFactor * std::log(2.0) - p.scaling.decimalScaleFactor * std::log(10.0);
    size_t i = 0;
    for (int32_t m = 0; m <= layout.truncation; m++) {
        for (int32_t n = m; n <= layout.truncation; n++) {
            for (int k = 0; k < 2; k++, i++) {
                if (n <= layout.subTruncation || (m == 0 && k == 1))
                    continue;
                const double logFactor = op.value * std::log(static_cast<double>(n) * (n + 1));
                const double err = std::fabs(d[i] - v[i]);
                // A step, or the precision of the double arithmetic for many bits per value (2^-50 of
                // the reference value and the coded value), plus the rounding errors of 10^D (packing)
                // and 10^-D (unpacking), each computed with |D| multiplications or divisions as legacy
                // ecCodes does (D = 118: 4.7 and 7.8 ulps)
                const double relative = 1e-15 + 2.0 * std::abs(p.scaling.decimalScaleFactor) * 0x1p-53;
                const double logRounding = std::log(relative * (std::fabs(p.scaling.referenceValue) / std::pow(10.0, p.scaling.decimalScaleFactor) +
                                                                std::fabs(v[i]) * std::exp(logFactor)));
                ECPACK_CHECK(err == 0 || std::log(err) + logFactor <= std::max(logStep, logRounding) + 1e-3, "%s: operator %.17g, m=%d n=%d k=%d: value %.17g decoded %.17g (bits %d, E %d, D %d, R %.17g, %.3g steps)",
                             what, op.value, m, n, k, v[i], d[i], p.scaling.bitsPerValue, p.scaling.binaryScaleFactor, p.scaling.decimalScaleFactor,
                             p.scaling.referenceValue, std::exp(std::log(err) + logFactor - logStep));
                ECPACK_CHECK(maxAbs > 1e38 || std::isfinite(f[i]), "%s: operator %.17g, m=%d n=%d k=%d: the decoded float is not finite", what, op.value, m, n, k);
            }
        }
    }
}

}  // namespace

int main()
{
    // --- A field with 63 bits per value and a decimal scale factor of 118 (found with nvc++ 22.11 and 23.7,
    // whose libm generates slightly different random fields): 10^D and 10^-D are computed with |D|
    // roundings each, as legacy ecCodes, so the decoded values may differ by more than 1e-15 ---
    {
        const std::vector<double> v = { -0x1.dc5461595249dp-578, 0x0p+0, 0x1.4e395c4786ad9p-579, 0x0p+0, 0x1.6c6e8f6a03d28p-580, 0x1.4688b4680e459p-581 };
        ecpack::spectral_complex::CodedOperator op;
        op.units = 123627813;
        op.value = 123.627813;
        checkCodes(v, ecpack::spectral_complex::Layout{ 1, 0 }, ecpack::spectral_complex::Method::bestPrecision(63), op, "63 bits, D=118");
    }

    // --- Brute force over all GRIB1 operators ---
    size_t bruteForce = 0;
    for (int c = 0; c < 24; c++) {
        const int32_t J = static_cast<int32_t>(range(1, 6));
        const int32_t JS = c % 3 == 0 ? 0 : static_cast<int32_t>(range(0, J - 1));
        const int n1 = static_cast<int>(range(JS + 1, J)), n2 = static_cast<int>(range(JS + 1, J));
        const double q = -3 + 10 * uniform(), jump = std::pow(10.0, static_cast<double>(range(-20, 20)));
        std::function<double(int32_t)> norm;
        switch (c % 4) {
            case 0:
                norm = [=](int32_t n) { return std::pow(n + 1.0, -q); };
                break;
            case 1:
                norm = [=](int32_t n) { return n == n1 ? 1.0 : (n == n2 ? jump : 0.0); };
                break;  // two degrees
            case 2:
                norm = [=](int32_t n) { return n % 2 ? 0.0 : std::pow(n + 1.0, -q); };
                break;  // zero rows
            default:
                norm = [=](int32_t n) { return std::exp(-std::fabs(q) * n); };
                break;
        }
        const std::vector<double> v = field(J, norm);
        const ecpack::spectral_complex::Layout layout{ J, JS };
        static const int32_t bitsOf[] = { 1, 3, 8, 16, 24, 31 };
        const ecpack::spectral_complex::Method method = ecpack::spectral_complex::Method::bits(bitsOf[c % 6], c % 5 == 0 ? static_cast<int32_t>(range(-4, 4)) : 0)
                                                            .referenceFormat(c % 2 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32);
        const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, ecpack::spectral_complex::OperatorCoding::GRIB1);
        checkCodes(v, layout, method, op, "brute force");
        bool constant = true;
        size_t i = 0;
        for (int32_t m = 0; m <= J; m++) {
            for (int32_t n = m; n <= J; n++, i += 2)
                constant = constant && (n <= JS || (v[i] == 0 && v[i + 1] == 0));
        }
        if (constant) {
            ECPACK_CHECK(op.units == 0, "field %d: zero packed coefficients, operator %lld", c, static_cast<long long>(op.units));
            continue;
        }
        const double found = expectedError(v, layout, op.value, method);
        double best = HUGE_VAL;
        int64_t bestUnits = 0;
        for (int64_t k = -32766; k <= 32766; k++) {
            const double e = expectedError(v, layout, static_cast<double>(k) / 1000.0, method);
            if (e < best) {
                best = e;
                bestUnits = k;
            }
        }
        // All packed coefficients equal (e.g. two zero degrees): operator 0
        if (!(best < HUGE_VAL) || found == HUGE_VAL) {
            ECPACK_CHECK(op.units == 0, "field %d: operator %lld, but no operator has a finite error", c, static_cast<long long>(op.units));
            continue;
        }
        ECPACK_CHECK(found <= best + 1e-9, "field %d (J=%d JS=%d): operator %lld has the error %.12g, but %lld has %.12g", c, J, JS, static_cast<long long>(op.units),
                     found, static_cast<long long>(bestUnits), best);
        bruteForce++;
    }

    // --- GRIB2 operators, extreme fields: codes, and no sampled operator is better ---
    size_t sampled = 0;
    for (int c = 0; c < 400; c++) {
        const int32_t J = static_cast<int32_t>(range(1, 8));
        const int32_t JS = static_cast<int32_t>(range(0, J - 1));
        const double scale = std::pow(10.0, -300 + 600 * uniform()), q = -8 + 30 * uniform();
        const int kind = c % 3;
        const std::vector<double> v = field(J, [&](int32_t n) {
            if (kind == 0)
                return scale * std::pow(n + 1.0, -q);
            if (kind == 1)
                return scale * std::exp(-std::fabs(q) * n);
            return scale * std::pow(10.0, static_cast<double>(range(-200, 200)));
        });
        static const int32_t bitsOf[] = { 1, 2, 4, 8, 12, 16, 24, 32, 48, 63 };
        const int32_t bits = bitsOf[c % 10];
        const int32_t D = c % 4 == 0 ? static_cast<int32_t>(range(-300, 300)) : 0;
        const ecpack::spectral_complex::ReferenceFormat ref = (c / 2) % 2 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
        const ecpack::spectral_complex::Method method = c % 7 == 0 ? ecpack::spectral_complex::Method::bestPrecision(bits).referenceFormat(ref) : ecpack::spectral_complex::Method::bits(bits, D).referenceFormat(ref);
        const ecpack::spectral_complex::Layout layout{ J, JS };
        ecpack::spectral_complex::CodedOperator op;
        try {
            op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, ecpack::spectral_complex::OperatorCoding::GRIB2);
        }
        catch (const std::range_error&) {
            continue;  // checked by the attack tests: no operator can be coded
        }
        checkCodes(v, layout, method, op, "GRIB2");
        bool constant = true;
        size_t i = 0;
        for (int32_t m = 0; m <= J; m++) {
            for (int32_t n = m; n <= J; n++, i += 2)
                constant = constant && (n <= JS || (v[i] == 0 && v[i + 1] == 0));
        }
        if (constant) {
            ECPACK_CHECK(op.units == 0, "field %d: zero packed coefficients, operator %lld", c, static_cast<long long>(op.units));
            continue;
        }
        const double found = expectedError(v, layout, op.value, method);
        for (int t = 0; t < 300; t++) {
            const int64_t k = t < 100 ? op.units + range(-1000, 1000) : (t < 200 ? range(-2147483646, 2147483646) : range(-32766, 32766) * 1000);
            const double e = expectedError(v, layout, static_cast<double>(k) / 1e6, method);
            ECPACK_CHECK(!(e < found - 1e-9), "field %d (J=%d JS=%d bits=%d D=%d): operator %lld has the error %.12g, but %lld has %.12g", c, J, JS, bits, D,
                         static_cast<long long>(op.units), found, static_cast<long long>(k), e);
        }
        sampled++;
    }

    // --- NaN in any packed coefficient, also of m = 0 and in the imaginary part ---
    {
        const ecpack::spectral_complex::Layout layout{ 6, 2 };
        const std::vector<double> v = field(6, test::powerLaw(1.0, 2.0));
        size_t i = 0;
        for (int32_t m = 0; m <= 6; m++) {
            for (int32_t n = m; n <= 6; n++) {
                for (int k = 0; k < 2; k++, i++) {
                    if (n <= 2)
                        continue;
                    std::vector<double> w = v;
                    w[i] = std::nan("");
                    ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::optimalLaplacianOperator(w, layout, ecpack::spectral_complex::Method::bits(16)); }), "NaN at m=%d n=%d k=%d", m,
                                 n, k);
                }
            }
        }
    }

    std::printf("optimal_operator_random: %zu fields against brute force, %zu GRIB2 fields sampled\n", bruteForce, sampled);
    return 0;
}
