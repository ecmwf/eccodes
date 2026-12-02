// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Operators with which the scaled coefficients fit the reference value, but packing or unpacking
// overflows (found by the attack tests, GRIB2 operators with |P| > 100):
// - sc::pack multiplies by 10^D first, then by the factor (as legacy ecCodes): v * 10^D can overflow
//   although v * factor * 10^D fits; sc::pack then failed;
// - sc::unpack divides (code * 2^E + R) by the factor of each degree: for a degree with a small
//   factor this overflows to infinity although the coefficient is small.
// sc::parameters must reject such operators (std::range_error), and sc::optimalLaplacianOperator
// must not return them.

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include "spectral_complex/optimal_operator.h"
#include "spectral_complex/spectral_complex.h"
#include "test_fields.h"

namespace
{

// The result of sc::optimalLaplacianOperator, if there is one, packs and unpacks to finite values
void checkOptimal(const std::vector<double>& v, const sc::Layout& layout, const sc::Method& method, const char* what)
{
    sc::CodedOperator op;
    try {
        op = sc::optimalLaplacianOperator(v, layout, method, sc::OperatorCoding::GRIB2);
    }
    catch (const std::range_error&) {
        return;  // no operator can be coded: allowed
    }
    try {
        const sc::Parameters p = sc::parameters(v, layout, op.value, method);
        for (double x : sc::unpack<double>(sc::pack(v, p), p))
            SC_CHECK(std::isfinite(x), "%s: the optimal operator %.17g decodes a value that is not finite", what, op.value);
    }
    catch (const std::exception& e) {
        SC_CHECK(false, "%s: the optimal operator %.17g cannot be coded: %s", what, op.value, e.what());
    }
}

}  // namespace

int main()
{
    // --- v * 10^D overflows ---
    {
        const sc::Layout layout{ 1, 0 };
        std::vector<double> v(sc::valueCount(layout), 0.0);
        v.back() = 1.798e265;
        const sc::Method method = sc::Method::bits(16, 80);
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, -1020.911351, method); }), "v * 10^D overflows: the operator must be an error");
        checkOptimal(v, layout, method, "v * 10^D");
    }

    // --- The decoded values of a degree with a small factor overflow ---
    {
        const sc::Layout layout{ 5, 3 };
        std::vector<double> v;
        for (int32_t m = 0; m <= 5; m++) {
            for (int32_t n = m; n <= 5; n++) {
                for (int k = 0; k < 2; k++)
                    v.push_back((m == 0 && k == 1) ? 0.0 : (n == 4 ? -1e295 : 1e-300));
            }
        }
        for (const sc::Method& method : { sc::Method::bits(1), sc::Method::bits(16), sc::Method::bestPrecision(16) }) {
            SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, -197.454425, method); }), "decoding overflows: the operator must be an error");
            checkOptimal(v, layout, method, "decoding");
        }
        // Milder: the field can be coded, but not with every operator
        for (double& x : v) {
            if (x == -1e295)
                x = -1e100;
        }
        SC_CHECK(test::throws<std::range_error>([&] { sc::parameters(v, layout, -300.0, sc::Method::bits(16)); }), "decoding overflows: the operator must be an error");
        checkOptimal(v, layout, sc::Method::bits(16), "decoding, mild");
        const sc::CodedOperator op = sc::optimalLaplacianOperator(v, layout, sc::Method::bits(16), sc::OperatorCoding::GRIB2);
        std::printf("decodable_values: mild field, operator %g\n", op.value);
    }

    // --- A coefficient at the largest double: unpacking rounds it up to infinity ---
    {
        const sc::Layout layout{ 17, 16 };
        std::vector<double> v(sc::valueCount(layout), 0.0);
        v.back() = DBL_MAX;
        checkOptimal(v, layout, sc::Method::bits(63, -100), "DBL_MAX");
        checkOptimal(v, layout, sc::Method::bits(16), "DBL_MAX, 16 bits");
    }

    std::printf("decodable_values: operators that overflow when packing or unpacking are errors\n");
    return 0;
}
