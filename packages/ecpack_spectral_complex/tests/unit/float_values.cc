// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Float coefficients: the laplacian operators, the parameters and the packed data must be those of
// the floats converted to double (bit-identical), for many truncations, sub-truncations, bits per
// value, scalings and formats. Unpacked floats must be the unpacked doubles converted to float.
// NaN and infinite floats are errors, as NaN and infinite doubles.

#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

bool sameParameters(const ecpack::spectral_complex::Parameters& a, const ecpack::spectral_complex::Parameters& b)
{
    return test::sameBits(a.scaling.referenceValue, b.scaling.referenceValue) && a.scaling.binaryScaleFactor == b.scaling.binaryScaleFactor &&
           a.scaling.decimalScaleFactor == b.scaling.decimalScaleFactor && a.scaling.bitsPerValue == b.scaling.bitsPerValue && a.zeroCodes == b.zeroCodes &&
           test::sameBits(a.laplacianOperator, b.laplacianOperator);
}

// The outcome of f(): 0 = returned, 1 = std::range_error, 2 = std::invalid_argument, 3 = another exception
template <typename F>
int outcome(F&& f)
{
    try {
        f();
        return 0;
    }
    catch (const std::range_error&) {
        return 1;
    }
    catch (const std::invalid_argument&) {
        return 2;
    }
    catch (...) {
        return 3;
    }
}

}  // namespace

int main()
{
    const int32_t truncations[] = { 1, 2, 5, 21, 63, 213 };
    const int32_t bitsOf[] = { 1, 8, 12, 16, 24, 32 };
    size_t fields = 0, packed = 0;
    uint64_t seed = 100;
    for (int32_t J : truncations) {
        for (int32_t JS : { 0, 1, J / 2, J - 1, J }) {
            if (JS < 0 || JS > J)
                continue;
            const ecpack::spectral_complex::Layout layout{ J, JS };
            std::vector<std::vector<double>> sources;
            sources.push_back(test::field(J, test::powerLaw(300.0, 2.5), seed++));
            sources.push_back(test::field(J, test::powerLaw(1e-20, 1.0), seed++));
            sources.push_back(test::field(J, test::flat(5.0), seed++));
            sources.push_back(test::field(J, test::steepNorm, seed++));
            sources.push_back(test::zeroPadded(J, J / 2, seed++));
            sources.push_back(std::vector<double>(ecpack::spectral_complex::valueCount(layout), 0.0));
            // The limits of the floats: the largest one and subnormal ones
            sources.push_back(test::field(J, test::flat(static_cast<double>(std::numeric_limits<float>::max())), seed++));
            sources.push_back(test::field(J, test::flat(1e-42), seed++));
            for (const std::vector<double>& source : sources) {
                // The floats, and the doubles they convert to
                const std::vector<float> f(source.begin(), source.end());
                const std::vector<double> d(f.begin(), f.end());
                fields++;

                // The fitted operator
                const double P = ecpack::spectral_complex::laplacianOperator(d, layout);
                ECPACK_CHECK(test::sameBits(P, ecpack::spectral_complex::laplacianOperator(f, layout)), "J=%d JS=%d: the fitted operator of the floats differs", J, JS);
                ECPACK_CHECK(test::sameBits(P, ecpack::spectral_complex::laplacianOperator(f.data(), f.size(), layout)), "J=%d JS=%d: pointer overload", J, JS);
                const double stored = std::trunc(P * 1000.0) / 1000.0;

                for (int32_t bits : bitsOf) {
                    for (int variant = 0; variant < 4; variant++) {
                        const ecpack::spectral_complex::ReferenceFormat ref = variant % 2 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
                        const ecpack::spectral_complex::UnpackedFormat format =
                            variant == 1 ? ecpack::spectral_complex::UnpackedFormat::IBM32 : (variant == 2 ? ecpack::spectral_complex::UnpackedFormat::IEEE64 : ecpack::spectral_complex::UnpackedFormat::IEEE32);
                        const ecpack::spectral_complex::Method method =
                            (variant == 3 ? ecpack::spectral_complex::Method::bestPrecision(bits) : ecpack::spectral_complex::Method::bits(bits, variant == 2 ? 2 : 0)).referenceFormat(ref);
                        const bool gribex = variant == 1;
                        const std::string what = "J=" + std::to_string(J) + " JS=" + std::to_string(JS) + " bits=" + std::to_string(bits) + " variant " +
                                                 std::to_string(variant);

                        // The optimal operator (not for every case: it takes longer than packing)
                        const bool withOptimal = J <= 63 && (bits == 8 || bits == 16);
                        for (ecpack::spectral_complex::OperatorCoding coding : { ecpack::spectral_complex::OperatorCoding::GRIB1, ecpack::spectral_complex::OperatorCoding::GRIB2 }) {
                            if (!withOptimal)
                                break;
                            ecpack::spectral_complex::CodedOperator od, of;
                            const int rd = outcome([&] { od = ecpack::spectral_complex::optimalLaplacianOperator(d, layout, method, coding); });
                            const int rf = outcome([&] { of = ecpack::spectral_complex::optimalLaplacianOperator(f, layout, method, coding); });
                            ECPACK_CHECK(rd == rf && od.units == of.units && test::sameBits(od.value, of.value), "%s: optimal operator %lld (%d), floats %lld (%d)",
                                         what.c_str(), static_cast<long long>(od.units), rd, static_cast<long long>(of.units), rf);
                        }

                        // The parameters and the packed data
                        ecpack::spectral_complex::Parameters pd, pf;
                        const int rd = outcome([&] { pd = ecpack::spectral_complex::parameters(d, layout, stored, method, format, gribex); });
                        const int rf = outcome([&] { pf = ecpack::spectral_complex::parameters(f, layout, stored, method, format, gribex); });
                        ECPACK_CHECK(rd == rf, "%s: parameters: outcome %d, floats %d", what.c_str(), rd, rf);
                        if (rd != 0)
                            continue;
                        ECPACK_CHECK(sameParameters(pd, pf), "%s: the parameters of the floats differ (E %d and %d)", what.c_str(), pd.scaling.binaryScaleFactor,
                                     pf.scaling.binaryScaleFactor);
                        std::vector<uint8_t> bd, bf;
                        const int qd = outcome([&] { bd = ecpack::spectral_complex::pack(d, pd); });
                        const int qf = outcome([&] { bf = ecpack::spectral_complex::pack(f, pf); });
                        ECPACK_CHECK(qd == qf, "%s: pack: outcome %d, floats %d", what.c_str(), qd, qf);
                        if (qd != 0)
                            continue;
                        ECPACK_CHECK(bd == bf, "%s: the packed data of the floats differ", what.c_str());
                        // The pointer overload
                        std::vector<uint8_t> out(ecpack::spectral_complex::packedSize(pf));
                        ecpack::spectral_complex::pack(f.data(), f.size(), pf, out.data(), out.size());
                        ECPACK_CHECK(out == bd, "%s: pack(const float*) differs", what.c_str());

                        // Unpacked floats: the unpacked doubles converted
                        const std::vector<double> ud = ecpack::spectral_complex::unpack<double>(bd, pd);
                        const std::vector<float> uf = ecpack::spectral_complex::unpack<float>(bd, pd);
                        ECPACK_CHECK(ud.size() == uf.size(), "%s: unpacked sizes", what.c_str());
                        for (size_t i = 0; i < ud.size(); i++) {
                            ECPACK_CHECK(test::sameBits(uf[i], static_cast<float>(ud[i])), "%s: unpacked float %zu is %.9g, the double %.17g", what.c_str(), i,
                                         static_cast<double>(uf[i]), ud[i]);
                        }
                        packed++;
                    }
                }
            }
        }
    }

    // NaN and infinite floats are errors; a wrong count is an invalid argument
    {
        const ecpack::spectral_complex::Layout layout{ 10, 3 };
        const std::vector<double> d = test::field(10, test::powerLaw(1.0, 2.0), 1);
        for (float special : { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() }) {
            std::vector<float> f(d.begin(), d.end());
            f.back() = special;
            ECPACK_CHECK(outcome([&] { ecpack::spectral_complex::parameters(f, layout, 1.0, ecpack::spectral_complex::Method::bits(16)); }) == 1, "parameters: a special float must be a range error");
            ECPACK_CHECK(outcome([&] { ecpack::spectral_complex::optimalLaplacianOperator(f, layout, ecpack::spectral_complex::Method::bits(16)); }) == 1,
                         "optimalLaplacianOperator: a special float must be a range error");
        }
        const std::vector<float> f(d.begin(), d.end());
        ECPACK_CHECK(outcome([&] { ecpack::spectral_complex::laplacianOperator(f.data(), f.size() - 2, layout); }) == 2, "laplacianOperator: wrong count");
        ECPACK_CHECK(outcome([&] { ecpack::spectral_complex::parameters(f.data(), f.size() - 2, layout, 1.0, ecpack::spectral_complex::Method::bits(16)); }) == 2, "parameters: wrong count");
        ECPACK_CHECK(outcome([&] { ecpack::spectral_complex::optimalLaplacianOperator(f.data(), f.size() - 2, layout, ecpack::spectral_complex::Method::bits(16)); }) == 2,
                     "optimalLaplacianOperator: wrong count");
    }

    std::printf("float_values: %zu fields, %zu packed and unpacked: floats as their doubles\n", fields, packed);
    return 0;
}
