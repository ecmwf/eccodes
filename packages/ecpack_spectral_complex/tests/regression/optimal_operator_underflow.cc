// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// ecpack::spectral_complex::optimalLaplacianOperator threw "cannot be coded with any laplacian operator" for fields whose
// packed coefficients are too small for any binary scale factor >= -127 with every operator that the
// message can store (found by the attack tests; GRIB1 stores operators up to 32.766 only). ecpack::spectral_complex::parameters codes such a field: all codes are zero
// (zeroCodes), as legacy ecCodes. Now the operator is 0 for them. An operator that avoids the underflow
// is still preferred when there is one.

#include <cmath>
#include <cstdio>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

// Packed coefficients +-amplitude * (1 + n / 100), zero imaginary parts for m = 0
std::vector<double> field(int32_t J, double amplitude)
{
    std::vector<double> v;
    for (int32_t m = 0; m <= J; m++) {
        for (int32_t n = m; n <= J; n++) {
            for (int k = 0; k < 2; k++)
                v.push_back((m == 0 && k == 1) ? 0.0 : amplitude * (1 + n / 100.0) * ((m + n + k) % 3 == 0 ? -1.0 : 1.0));
        }
    }
    return v;
}

}  // namespace

int main()
{
    const ecpack::spectral_complex::Layout layout{ 10, 3 };
    for (ecpack::spectral_complex::OperatorCoding coding : { ecpack::spectral_complex::OperatorCoding::GRIB1, ecpack::spectral_complex::OperatorCoding::GRIB2 }) {
        for (ecpack::spectral_complex::ReferenceFormat ref : { ecpack::spectral_complex::ReferenceFormat::IEEE32, ecpack::spectral_complex::ReferenceFormat::IBM32 }) {
            const ecpack::spectral_complex::Method method = ecpack::spectral_complex::Method::bits(16).referenceFormat(ref);
            // Too small for every operator that GRIB1 can store (P <= 32.766)
            for (double amplitude : { 1e-120, 1e-300, 4.9e-324 }) {
                const std::vector<double> v = field(10, amplitude);
                ecpack::spectral_complex::CodedOperator op;
                op.units = -1;
                ECPACK_CHECK(!test::throws<std::exception>([&] { op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, coding); }),
                             "amplitude %g: the operator must not throw", amplitude);
                const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, op.value, method);
                if (coding == ecpack::spectral_complex::OperatorCoding::GRIB1) {
                    ECPACK_CHECK(op.units == 0 && op.value == 0, "amplitude %g: operator %g, expected 0", amplitude, op.value);
                    ECPACK_CHECK(p.zeroCodes, "amplitude %g: an underflow was expected", amplitude);
                }
                else {
                    // GRIB2 has operators that are large enough
                    ECPACK_CHECK(!p.zeroCodes && op.value > 32.766, "amplitude %g: operator %g with an underflow", amplitude, op.value);
                }
                for (double x : ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(v, p), p))
                    ECPACK_CHECK(std::isfinite(x), "amplitude %g: a decoded value is not finite", amplitude);
            }
            // Small, but an operator without underflow exists: it is used
            const std::vector<double> v = field(10, 1e-45);
            const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, coding);
            const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(v, layout, op.value, method);
            ECPACK_CHECK(!p.zeroCodes && op.value > 0, "amplitude 1e-45: operator %g with an underflow", op.value);
        }
    }
    std::printf("optimal_operator_underflow: fields too small to be coded get the operator 0\n");
    return 0;
}
