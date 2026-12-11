// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// usage: ecpack_spectral_complex_bench [--runs N]
//
// An overview of the speed of ecpack_spectral_complex: the laplacian operators (ecpack::spectral_complex::laplacianOperator, the
// fit of legacy ecCodes, and ecpack::spectral_complex::optimalLaplacianOperator for GRIB2), packing (ecpack::spectral_complex::parameters with
// Method::bits and ecpack::spectral_complex::pack) and unpacking to doubles and floats, for
// synthetic fields T639, T1279 and T2047 (sub-truncation 20, power-law spectrum) with 12, 16 and 24
// bits per value. For comparison, the frozen copy of the legacy code (tests/legacy_reference.h, which
// codes bit by bit like legacy ecCodes for widths that are not 8, 16, ... bits). Times: the fastest of
// N runs (default 5), warm caches. MiB/s counts the doubles or floats (8 or 4 bytes per value).
// Exit status 1 if the library and the legacy copy disagree.

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "legacy_reference.h"
#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

using Clock = std::chrono::steady_clock;

double best(int runs, const std::function<void()>& f)
{
    double t = 1e30;
    for (int r = 0; r < runs; r++) {
        const auto t0 = Clock::now();
        f();
        t = std::min(t, std::chrono::duration<double>(Clock::now() - t0).count());
    }
    return t;
}

void row(const char* what, int32_t J, int32_t bpv, size_t values, size_t bytesPerValue, double seconds)
{
    std::printf("| %s | T%d | %d | %.0f | %.0f |\n", what, J, bpv, static_cast<double>(values * bytesPerValue) / seconds / 1048576.0,
                static_cast<double>(values) / seconds / 1e6);
}

}  // namespace

int main(int argc, char** argv)
{
    int runs = 5;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--runs") == 0 && i + 1 < argc)
            runs = std::atoi(argv[++i]);
    }
    std::printf("ecpack_spectral_complex %s, fastest of %d runs\n\n", ecpack::spectral_complex::version(), runs);
    std::printf("| Operation | Truncation | Bits per value | MiB/s | Mvalues/s |\n|:---|:---|---:|---:|---:|\n");
    int failures = 0;
    for (int32_t J : { 639, 1279, 2047 }) {
        const ecpack::spectral_complex::Layout layout{ J, 20 };
        const std::vector<double> v = test::field(J, test::powerLaw(1e3, 3.0), static_cast<uint64_t>(J));
        const size_t n = v.size();
        double P = 0;
        row("laplacianOperator", J, 0, n, 8, best(runs, [&] { P = ecpack::spectral_complex::laplacianOperator(v, layout); }));
        P = std::trunc(P * 1e6) / 1e6;  // as GRIB2 stores it
        for (int32_t bpv : { 12, 16, 24 }) {
            row("optimalLaplacianOperator", J, bpv, n, 8, best(runs, [&] { ecpack::spectral_complex::optimalLaplacianOperator(v, layout, ecpack::spectral_complex::Method::bits(bpv)); }));
            ecpack::spectral_complex::Parameters p;
            std::vector<uint8_t> packed(ecpack::spectral_complex::packedSize(ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(bpv))));
            row("pack (parameters + pack)", J, bpv, n, 8, best(runs, [&] {
                    p = ecpack::spectral_complex::parameters(v, layout, P, ecpack::spectral_complex::Method::bits(bpv));
                    ecpack::spectral_complex::pack(v.data(), n, p, packed.data(), packed.size());
                }));
            std::vector<double> d(n);
            std::vector<float> f(n);
            row("unpack double", J, bpv, n, 8, best(runs, [&] { ecpack::spectral_complex::unpack(packed.data(), packed.size(), p, d.data(), n); }));
            row("unpack float", J, bpv, n, 4, best(runs, [&] { ecpack::spectral_complex::unpack(packed.data(), packed.size(), p, f.data(), n); }));

            // The frozen legacy copy, once (it is slow): the same data, its speed for comparison
            legacy::Packed expected;
            const double tl = best(1, [&] { expected = legacy::pack_double(v.data(), J, 20, P, bpv, 0, 1, false); });
            row("legacy copy: pack", J, bpv, n, 8, tl);
            std::vector<double> ld(n);
            std::vector<uint8_t> padded(packed);
            padded.resize(packed.size() + 16, 0);
            const double tu = best(1, [&] {
                legacy::unpack_real<double>(padded.data(), J, 20, P, bpv, p.scaling.referenceValue, p.scaling.binaryScaleFactor, 0, 1, false, ld.data());
            });
            row("legacy copy: unpack double", J, bpv, n, 8, tu);
            if (expected.buf != packed || std::memcmp(ld.data(), d.data(), n * sizeof(double)) != 0) {
                std::fprintf(stderr, "FAIL: T%d %d bits: the library and the legacy copy disagree\n", J, bpv);
                failures++;
            }
        }
    }
    return failures ? 1 : 0;
}
