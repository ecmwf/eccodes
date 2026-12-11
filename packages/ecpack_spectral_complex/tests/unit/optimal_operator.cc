// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack::spectral_complex::optimalLaplacianOperator (ECC-2393): the operator with the smallest expected error.
// - Against brute force: for small random fields, the expected error of every operator that GRIB1
//   can store (65533 of them) is computed with ecpack::spectral_complex::parameters; none is smaller than the result
//   (fields of one sign: the result can be coded).
// - The result can always be coded (ecpack::spectral_complex::parameters does not throw, no underflow), also for GRIB2
//   and with bestPrecision.
// - Special fields: no packed coefficients, all zero, constant, one packed degree, NaN.
// - The steep spectrum of ECC-2393: a smaller error than with the fitted operator.

#include <cmath>
#include <cstdio>
#include <functional>
#include <random>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

// Uniform in [0, 1), the same on every platform
double uniform(std::mt19937_64& gen)
{
    return static_cast<double>(gen() >> 11) * 0x1p-53;
}

// Coefficients with a random sign (sign = 0; else all positive or all negative) and absolute values
// in (0, 1] * norm(n); the imaginary part of m = 0 is zero (a real field) unless sign is not 0
std::vector<double> randomField(int32_t J, const std::function<double(int32_t)>& norm, std::mt19937_64& gen, int sign)
{
    std::vector<double> v;
    for (int32_t m = 0; m <= J; m++) {
        for (int32_t n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++) {
                double x = (1.0 - uniform(gen)) * norm(n);
                if (sign == 0 && (gen() & 1))
                    x = -x;
                if (sign < 0)
                    x = -x;
                if (sign == 0 && m == 0 && k == 1)
                    x = 0;
                v.push_back(x);
            }
        }
    }
    return v;
}

// log of the expected error of the operator P, up to a constant: log(2^E) + log(sum (2n + 1) (n(n+1))^(-2P)) / 2.
// HUGE_VAL if P cannot be coded.
double expectedError(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, double P, const ecpack::spectral_complex::Method& method)
{
    ecpack::spectral_complex::Parameters p;
    try {
        p = ecpack::spectral_complex::parameters(v, layout, P, method);
    }
    catch (const std::range_error&) {
        return HUGE_VAL;
    }
    if (p.zeroCodes)
        return HUGE_VAL;
    double sum = 0;
    for (int32_t n = layout.subTruncation + 1; n <= layout.truncation; n++) {
        const double s = std::pow(static_cast<double>(n) * (n + 1), P);
        if (!(s >= 2.2250738585072014e-308 && s <= 1.0 / 2.2250738585072014e-308))
            return HUGE_VAL;  // the factor or its inverse is not a normal number
        sum += (2.0 * n + 1) / (s * s);
    }
    return p.scaling.binaryScaleFactor * std::log(2.0) + 0.5 * std::log(sum);
}

// All packed coefficients are equal: coded exactly with P = 0 (the expected error does not apply)
bool packedConstant(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout)
{
    bool first = true, constant = true;
    double value = 0;
    size_t i = 0;
    for (int32_t m = 0; m <= layout.truncation; m++) {
        for (int32_t n = m; n <= layout.truncation; n++) {
            for (int k = 0; k < 2; k++, i++) {
                if (n <= layout.subTruncation)
                    continue;
                if (first)
                    value = v[i];
                first = false;
                constant = constant && v[i] == value;
            }
        }
    }
    return constant;
}

void checkCodable(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, const ecpack::spectral_complex::Method& method, ecpack::spectral_complex::OperatorCoding coding, const char* what)
{
    const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, coding);
    const double unitsPerOne = coding == ecpack::spectral_complex::OperatorCoding::GRIB1 ? 1000.0 : 1000000.0;
    ECPACK_CHECK(test::sameBits(op.value, static_cast<double>(op.units) / unitsPerOne), "%s: value %.17g, units %lld", what, op.value,
                 static_cast<long long>(op.units));
    try {
        const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, op.value, method);
        ECPACK_CHECK(!p.zeroCodes, "%s: underflow with the operator %.17g", what, op.value);
        const std::vector<double> d = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p);
        for (double x : d)
            ECPACK_CHECK(std::isfinite(x), "%s: a decoded value is not finite (operator %.17g)", what, op.value);
    }
    catch (const std::exception& e) {
        ECPACK_CHECK(false, "%s: the operator %.17g cannot be coded: %s", what, op.value, e.what());
    }
}

// The RMS error of the packed coefficients
double rmse(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, double P, const ecpack::spectral_complex::Method& method)
{
    const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, P, method);
    const std::vector<double> d = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p);
    double sum = 0;
    size_t i = 0, count = 0;
    for (int32_t m = 0; m <= layout.truncation; m++) {
        for (int32_t n = m; n <= layout.truncation; n++) {
            for (int k = 0; k < 2; k++, i++) {
                if (n > layout.subTruncation) {
                    sum += (d[i] - v[i]) * (d[i] - v[i]);
                    count++;
                }
            }
        }
    }
    return std::sqrt(sum / static_cast<double>(count));
}

}  // namespace

int main()
{
    std::mt19937_64 gen(2393);
    const ecpack::spectral_complex::Method ibm16 = ecpack::spectral_complex::Method::bits(16).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IBM32);

    // --- Against brute force over all GRIB1 operators ---
    size_t bruteForce = 0;
    for (int c = 0; c < 36; c++) {
        const int32_t J = 2 + static_cast<int32_t>(uniform(gen) * 13);
        const int32_t JS = static_cast<int32_t>(uniform(gen) * J);
        const double exponent = -3 + 11 * uniform(gen);
        const double scale = std::pow(10.0, -20 + 40 * uniform(gen));
        const int kind = c % 4, sign = (c / 4) % 3 - 1;
        std::function<double(int32_t)> norm;
        if (kind == 0)
            norm = [=](int32_t n) { return scale * std::pow(n + 1.0, -exponent); };
        else if (kind == 1)
            norm = [=](int32_t n) { return scale * std::exp(-0.02 * std::fabs(exponent) * n * (n + 1.0)); };
        else if (kind == 2)
            norm = [=](int32_t n) { return n % 3 ? 0.0 : scale * std::pow(n + 1.0, -exponent); };  // rows of zeros
        else
            norm = [=](int32_t n) { return scale * std::exp(-n / (1 + std::fabs(exponent))); };
        const std::vector<double> v = randomField(J, norm, gen, sign);
        static const int32_t bitsOf[] = { 1, 8, 12, 16, 24, 32 };
        const int32_t bits = bitsOf[c % 6];
        const ecpack::spectral_complex::Layout layout{ J, JS };
        const ecpack::spectral_complex::Method method = ecpack::spectral_complex::Method::bits(bits).referenceFormat(c % 2 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32);

        const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, ecpack::spectral_complex::OperatorCoding::GRIB1);
        const double found = expectedError(v, layout, op.value, method);
        ECPACK_CHECK(found < HUGE_VAL, "field %d (J=%d JS=%d bits=%d): the operator %g cannot be coded", c, J, JS, bits, op.value);
        if (packedConstant(v, layout)) {
            ECPACK_CHECK(op.units == 0, "field %d: constant packed coefficients, operator %g", c, op.value);
            continue;
        }
        double best = HUGE_VAL;
        int64_t bestUnits = 0;
        for (int64_t k = -32766; k <= 32766; k++) {
            const double e = expectedError(v, layout, static_cast<double>(k) / 1000.0, method);
            if (e < best) {
                best = e;
                bestUnits = k;
            }
        }
        if (sign != 0)
            continue;  // all positive or all negative: the result can be coded, the minimum is not guaranteed
        ECPACK_CHECK(found <= best + 1e-9, "field %d (J=%d JS=%d bits=%d kind=%d sign=%d): operator %lld with error %.12g, but %lld has %.12g", c, J, JS, bits,
                     kind, sign, static_cast<long long>(op.units), found, static_cast<long long>(bestUnits), best);
        bruteForce++;
    }

    // --- The result can be coded: GRIB1 and GRIB2, both reference formats, bits and bestPrecision ---
    size_t codable = 0;
    for (int c = 0; c < 200; c++) {
        const int32_t J = 1 + static_cast<int32_t>(uniform(gen) * 60);
        const int32_t JS = static_cast<int32_t>(uniform(gen) * (J + 1));  // also JS = J
        const double exponent = -4 + 16 * uniform(gen);
        const double scale = std::pow(10.0, -45 + 80 * uniform(gen));
        const std::vector<double> v = randomField(J, [=](int32_t n) { return scale * std::pow(n + 1.0, -exponent); }, gen, c % 3 - 1);
        const int32_t bits = 1 + static_cast<int32_t>(uniform(gen) * 32);
        const ecpack::spectral_complex::ReferenceFormat ref = c % 2 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
        const ecpack::spectral_complex::OperatorCoding coding = (c / 2) % 2 ? ecpack::spectral_complex::OperatorCoding::GRIB1 : ecpack::spectral_complex::OperatorCoding::GRIB2;
        checkCodable(v, ecpack::spectral_complex::Layout{ J, JS }, ecpack::spectral_complex::Method::bits(bits).referenceFormat(ref), coding, "bits");
        checkCodable(v, ecpack::spectral_complex::Layout{ J, JS }, ecpack::spectral_complex::Method::bits(bits, c % 7 - 3).referenceFormat(ref), coding, "bits and decimal scale factor");
        checkCodable(v, ecpack::spectral_complex::Layout{ J, JS }, ecpack::spectral_complex::Method::bestPrecision(bits).referenceFormat(ref), coding, "bestPrecision");
        codable += 3;
    }

    // --- Special fields ---
    {
        const ecpack::spectral_complex::Layout layout{ 10, 3 };
        const size_t count = ecpack::spectral_complex::valueCount(layout);
        // No packed coefficients
        ECPACK_CHECK(ecpack::spectral_complex::optimalLaplacianOperator(std::vector<double>(ecpack::spectral_complex::valueCount(ecpack::spectral_complex::Layout{ 5, 5 }), 1.5), ecpack::spectral_complex::Layout{ 5, 5 }, ibm16).units == 0, "JS = J");
        // All zero, and constant: coded exactly with P = 0
        ECPACK_CHECK(ecpack::spectral_complex::optimalLaplacianOperator(std::vector<double>(count, 0.0), layout, ibm16).units == 0, "all zero");
        ECPACK_CHECK(ecpack::spectral_complex::optimalLaplacianOperator(std::vector<double>(count, 0.25), layout, ibm16).units == 0, "constant");
        checkCodable(std::vector<double>(count, 0.1), layout, ibm16, ecpack::spectral_complex::OperatorCoding::GRIB1, "constant 0.1");
        // The unpacked coefficients do not matter
        std::vector<double> v = randomField(10, test::powerLaw(1.0, 2.0), gen, 0);
        const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ibm16);
        v[0] = 1e30;   // m = 0, n = 0
        v[7] = -1e30;  // m = 0, n = 3
        ECPACK_CHECK(ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ibm16).units == op.units, "the unpacked coefficients changed the operator");
        // One packed degree (GRIB-172)
        checkCodable(randomField(10, test::powerLaw(1.0, 2.0), gen, 0), ecpack::spectral_complex::Layout{ 10, 9 }, ibm16, ecpack::spectral_complex::OperatorCoding::GRIB2, "one packed degree");
        checkCodable(randomField(1, test::flat(3.0), gen, 0), ecpack::spectral_complex::Layout{ 1, 0 }, ibm16, ecpack::spectral_complex::OperatorCoding::GRIB1, "J = 1");
        // NaN and infinity in a packed coefficient: an error; in an unpacked one: not the operator's business
        v = randomField(10, test::powerLaw(1.0, 2.0), gen, 0);
        v[count - 1] = std::nan("");
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ibm16); }), "NaN must be an error");
        v[count - 1] = HUGE_VAL;
        ECPACK_CHECK(test::throws<std::range_error>([&] { ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ibm16); }), "infinity must be an error");
        // Invalid arguments
        v[count - 1] = 1;
        ECPACK_CHECK(test::throws<std::invalid_argument>([&] { ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ecpack::spectral_complex::Method::bits(0)); }), "0 bits");
        ECPACK_CHECK(test::throws<std::invalid_argument>([&] { ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ecpack::spectral_complex::Method::bits(64)); }), "64 bits");
        ECPACK_CHECK(test::throws<std::invalid_argument>([&] { ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ecpack::spectral_complex::Method::bits(16, 40000)); }), "decimal scale factor");
        ECPACK_CHECK(test::throws<std::invalid_argument>([&] { ecpack::spectral_complex::optimalLaplacianOperator(v.data(), count - 2, layout, ibm16); }), "wrong count");
        ECPACK_CHECK(test::throws<std::invalid_argument>([&] { ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ecpack::spectral_complex::Method::bits(16, 400)); }),
                     "10^400 is not a number");
    }

    // --- ECC-2393: the steep spectrum (T1279, sub-truncation 20, 16 bits) ---
    {
        const int32_t J = 1279;
        const ecpack::spectral_complex::Layout layout{ J, 20 };
        const std::vector<double> v = randomField(J, test::steepNorm, gen, 0);
        for (ecpack::spectral_complex::OperatorCoding coding : { ecpack::spectral_complex::OperatorCoding::GRIB1, ecpack::spectral_complex::OperatorCoding::GRIB2 }) {
            const ecpack::spectral_complex::Method method = ecpack::spectral_complex::Method::bits(16).referenceFormat(coding == ecpack::spectral_complex::OperatorCoding::GRIB1 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32);
            const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, coding);
            ECPACK_CHECK(op.value > 5 && op.value < 30, "operator %g", op.value);
            const double fitted = std::trunc(ecpack::spectral_complex::laplacianOperator(v, layout) * 1000.0) / 1000.0;
            const double eOptimal = rmse(v, layout, op.value, method), eFitted = rmse(v, layout, fitted, method);
            ECPACK_CHECK(eOptimal < eFitted, "operator %g: error %g, fitted operator %g: error %g", op.value, eOptimal, fitted, eFitted);
            std::printf("optimal_operator: steep spectrum, %s: operator %g with error %.3g, fitted operator %g with error %.3g\n",
                        coding == ecpack::spectral_complex::OperatorCoding::GRIB1 ? "GRIB1" : "GRIB2", op.value, eOptimal, fitted, eFitted);
        }
    }

    std::printf("optimal_operator: %zu fields against brute force, %zu results coded\n", bruteForce, codable);
    return 0;
}
