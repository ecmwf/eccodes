// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// Found by the second round of attack tests, near the limits of the floats (coefficients up to 1e37,
// decimal scale factors): the operators that can be packed and unpacked do not form an interval, a
// step whose largest operator overflows when unpacked can be followed by a step that does not.
// - The search stopped at such a step: an operator with a larger error than the minimum.
// - Zero packed coefficients with a step beyond the float range (D = -40) are coded exactly, but no
//   operator was accepted: the function threw.
// - Only a narrow range of operators far from the minimum of the continuous error can be unpacked:
//   the function threw.

#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"
#include "test_fields.h"

namespace
{

const std::vector<double> limitsGrib1A = {
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x1.7fb8332220438p+121,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x1.741dee64b8c57p+122,
    0x1.09905017729dep+122,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x1.070cdfdbc9383p+118,
    0x1.c33af6002f2dap+119,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x1.8ae2b8dfb743dp+120,
    0x1.08a408da4362fp+119,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x1.2da41b55329d6p+121,
    -0x1.e5fabd5fb3665p+120,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x1.21bb8515284d9p+119,
    -0x1.1b84d881af1a7p+121,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x1.2abfd04cba1d1p+122,
    0x1.0f2c9d71d2aacp+122,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
    -0x0p+0,
    -0x0p+0,
    -0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x0p+0,
    0x0p+0,
};

const std::vector<double> limitsGrib1B = {
    -0x1.769709144e243p+117,
    -0x1.955cf6e402cf2p+121,
    0x1.3dcf462a4c958p+121,
    0x1.8d8398404dc56p+122,
    -0x1.ec6629900605p+121,
    -0x1.5181b55824f8ap+121,
    -0x1.89b5429909d2fp+121,
    -0x1.3a0643deae0d6p+122,
    -0x1.52fc1650ff4e7p+122,
    -0x1.41f5bcf408be9p+121,
    0x1.6461ade889ac6p+120,
    0x1.73bfe784ae02cp+121,
    -0x1.560bcc2855604p+123,
    0x1.968743947c6edp+121,
    -0x1.468c214314926p+124,
    0x1.71f7ccc7a9e1p+125,
    -0x1.31662718925b8p+124,
    0x1.854f3712fa15cp+124,
    0x1.18bd8a7435e88p+124,
    0x1.38171ac80c7b4p+123,
    -0x1.62591c0969d86p+122,
    0x1.41d0a1952a1a5p+126,
    0x1.f20da06fc69e6p+121,
    0x1.05e7e48ebfe1p+126,
    0x1.f7db1cfcaa3bap+121,
    -0x1.0d16855102f5fp+120,
    -0x1.8fd168d33436ap+120,
    -0x1.89c301ec1342cp+122,
    -0x1.b1f8e2ef58de2p+122,
    0x1.45a9e9f1f4bbap+120,
    -0x1.963e6426d309p+121,
    0x1.6cf87b1199cb6p+121,
    0x1.98f44d01461b1p+122,
    -0x1.f20ab9ac88964p+118,
    0x1.579f701aa6133p+123,
    0x1.1c360ab029f52p+125,
    -0x1.841512eaca9ep+124,
    0x1.1f5fd842e6614p+124,
    0x1.39c7cee552847p+125,
    -0x1.06b7d13faf47ap+125,
    -0x1.5f847b2011de8p+126,
    0x1.30c506ba779bap+120,
    0x1.ed290762fcac9p+123,
    -0x1.e63c468289a7bp+124,
    -0x1.ea133054f59dcp+124,
    0x1.107beacc1188ap+123,
    0x1.f8a14d274314p+122,
    0x1.fa81fbfe41985p+121,
    -0x1.7a44faa643b6p+118,
    0x1.c76ac69460126p+118,
    0x1.919465c0d480dp+120,
    -0x1.1c83031b2ee59p+121,
    -0x1.601cac73d02a1p+120,
    0x1.e304ce68339cbp+120,
    0x1.070c4f6c10b02p+125,
    -0x1.2598b026e5277p+123,
    0x1.1420377635ef8p+125,
    -0x1.5dacdec7e691dp+124,
    0x1.3303d853b42b8p+123,
    0x1.05d56cea049d4p+125,
    -0x1.39518d0d1b9c2p+123,
    0x1.7dbae26506ad6p+125,
    0x1.9519c89d531dfp+123,
    -0x1.2e980c4a9820ap+125,
    -0x1.092afa51b329p+125,
    -0x1.127dbc9dd269ep+126,
    -0x1.73f0362755726p+121,
    -0x1.c8b73ffdfe81cp+120,
    0x1.6a64254a6b0bbp+121,
    0x1.f61c876508f22p+120,
    -0x1.eba1a31aef3c6p+120,
    0x1.869235968e86dp+121,
    -0x1.e581d562b1655p+125,
    0x1.9464f0708a271p+124,
    0x1.5a29982783b04p+122,
    0x1.3cded9551602p+120,
    0x1.01faa92c02d3ep+124,
    0x1.506ee32cee994p+125,
    -0x1.00ce9a8b4f72fp+125,
    0x1.d410f578392b4p+123,
    -0x1.ee9285fdeea17p+124,
    0x1.6f68993eb6d1fp+125,
    0x1.35c930d48ee55p+126,
    -0x1.62da0863a43efp+125,
    -0x1.3ab3f1b30d183p+119,
    0x1.880fdbe2f16d1p+120,
    -0x1.746e40f9e76b2p+120,
    0x1.0229ac4e6a84p+122,
    0x1.c3999bebe4616p+125,
    -0x1.bc34d48b26c3ep+121,
    0x1.e2061f31cd23bp+124,
    -0x1.465d25229f5p+126,
    -0x1.e779f37c9f3dp+124,
    -0x1.efeb9cadb7247p+120,
    -0x1.0291dc294b6d2p+126,
    0x1.a34d6a18ce323p+123,
    -0x1.67bda45512a01p+124,
    0x1.32e64477bfbfp+125,
    0x1.b9d777acb8a62p+124,
    0x1.ab5ca43cdd3edp+125,
    0x1.284a263d6f3dp+122,
    0x1.6b57645d0c298p+120,
    -0x1.c7cc13d7458cep+125,
    0x1.3a16ef13b7e58p+123,
    -0x1.259d0e7419e7fp+120,
    -0x1.4b744ebbfe02cp+124,
    0x1.1a93d90e7e416p+124,
    -0x1.e471e965a0ee7p+124,
    0x1.1ee28127b5743p+125,
    0x1.e6fd26cbc32aap+123,
    -0x1.3a94ad9d9ab3dp+124,
    0x1.33066fbe4b8e1p+123,
    -0x1.545a09848204dp+126,
    0x1.207777c950ee1p+125,
    -0x1.078a7cc0cd4efp+125,
    -0x1.0f08d2660f7f4p+123,
    -0x1.ff8f2260aacc1p+125,
    -0x1.bf2822391cfa5p+125,
    -0x1.dd7d0f49ded46p+124,
    0x1.184fc7b925343p+125,
    -0x1.e76fca7414b6ep+124,
    0x1.fd275fc34ef6bp+124,
    0x1.7c7bbf1c3e17bp+124,
    -0x1.a8132ef18b429p+125,
    0x1.6d7926f966731p+124,
    0x1.02afb7efa68aep+125,
    -0x1.6eaae07d5bb3cp+124,
    0x1.902285c995a8p+125,
    0x1.df86458445f99p+124,
    0x1.2f466c0cc4109p+123,
    0x1.31815f80aa36ap+125,
    0x1.4c176247b23cap+124,
    -0x1.15d6bcb149fcbp+121,
    -0x1.82eef8d9c6a45p+124,
    0x1.823882cdaf2a1p+125,
    -0x1.2478d6e8c4f63p+126,
    0x1.cac8c69139263p+125,
    -0x1.78f4b048ce6a5p+123,
    -0x1.0300471d9ca49p+125,
    -0x1.4dc01c0d6c769p+126,
    0x1.ac37d9ad14e4bp+124,
    -0x1.1e2fd77d67f25p+126,
    -0x1.48d332608f9ecp+122,
    -0x1.4e74ed4355d49p+124,
    -0x1.8753af7d48782p+123,
    0x1.200a345f0a631p+124,
    -0x1.eaacd0b00de4bp+124,
    0x1.eca6e18bee4a5p+123,
    0x1.71a5f13b820ecp+126,
    -0x1.27eaccd4a4098p+123,
    -0x1.1dd1803684738p+122,
    0x1.8fa57f84fc107p+123,
    0x1.95af808e8e02fp+125,
    0x1.bb43539a3095ep+123,
    0x1.47c687b52c197p+125,
    -0x1.a8c41476b4e07p+125,
};

const std::vector<double> zeroPacked = {
    0x0p+0,
    0x0p+0,
    0x0p+0,
    -0x1.5eb489e4d5059p+459,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
    0x0p+0,
};

const std::vector<double> narrowWindow = { -0x1p+26, -0x1.34ap+10, -0x1.34ap+10, -0x1.cp+2, -0x1.cp+4, -0x1.cp+6, 0x0p+0, 0x0p+0, -0x1.cp+6, -0x1.cp+6, -0x1.cp+6, -0x1.cp+6 };

const std::vector<double> zeroDegrees = { -0x0p+0, -0x0p+0, -0x0p+0, -0x0p+0, -0x0p+0, 0x0p+0, -0x0p+0, -0x0p+0, -0x0p+0, -0x0p+0, 0x0p+0, 0x0p+0, 0x1.1765566f7025ep-2, 0x1.05b95b2b47dc7p-5, 0x0p+0, -0x0p+0, 0x0p+0, 0x0p+0, -0x0p+0, -0x0p+0, 0x0p+0, 0x0p+0, 0x0p+0, -0x0p+0, -0x1.84a797693adafp-3, 0x1.92ede1e56c9a1p-4, 0x0p+0, -0x0p+0, -0x0p+0, -0x0p+0, 0x0p+0, 0x0p+0, 0x0p+0, 0x0p+0, -0x1.16ac4acb3e0d7p-2, 0x1.540c66a057d73p-2, 0x0p+0, 0x0p+0, -0x0p+0, 0x0p+0, -0x0p+0, 0x0p+0, 0x1.bbf349041787fp-2, 0x1.8de15030727ccp-2, 0x0p+0, 0x0p+0, 0x0p+0, 0x0p+0, 0x1.720355c423457p-2, 0x1.a49dcd824758dp-1, -0x0p+0, 0x0p+0, 0x1.4a8fd226b6e42p-4, -0x1.752e0ab648325p-1, 0x1.f475b6ec041b7p-4, 0x1.9e1598f8cda5bp-5 };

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
    double sum = 0;
    for (int32_t n = layout.subTruncation + 1; n <= layout.truncation; n++)
        sum += (2.0 * n + 1) * std::exp(-2 * P * std::log(static_cast<double>(n) * (n + 1)));
    return p.scaling.binaryScaleFactor * std::log(2.0) - p.scaling.decimalScaleFactor * std::log(10.0) + 0.5 * std::log(sum);
}

void checkMinimum(const std::vector<double>& v, const ecpack::spectral_complex::Layout& layout, const ecpack::spectral_complex::Method& method, const char* what)
{
    ecpack::spectral_complex::CodedOperator op;
    try {
        op = ecpack::spectral_complex::optimalLaplacianOperator(v, layout, method, ecpack::spectral_complex::OperatorCoding::GRIB1);
    }
    catch (const std::exception& e) {
        ECPACK_CHECK(false, "%s: %s", what, e.what());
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
    ECPACK_CHECK(found <= best + 1e-9, "%s: operator %lld has the error %.12g, but %lld has %.12g", what, static_cast<long long>(op.units), found,
                 static_cast<long long>(bestUnits), best);
}

}  // namespace

int main()
{
    checkMinimum(limitsGrib1A, ecpack::spectral_complex::Layout{ 10, 1 }, ecpack::spectral_complex::Method::bits(2, 7).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IBM32), "limitsGrib1A");
    checkMinimum(limitsGrib1B, ecpack::spectral_complex::Layout{ 11, 3 }, ecpack::spectral_complex::Method::bits(3, -1).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IBM32), "limitsGrib1B");
    {
        const ecpack::spectral_complex::Layout layout{ 8, 4 };
        const ecpack::spectral_complex::Method method = ecpack::spectral_complex::Method::bits(16, -40).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IBM32);
        ecpack::spectral_complex::CodedOperator op;
        op.units = -1;
        ECPACK_CHECK(!test::throws<std::exception>([&] { op = ecpack::spectral_complex::optimalLaplacianOperator(zeroPacked, layout, method, ecpack::spectral_complex::OperatorCoding::GRIB1); }),
                     "zero packed coefficients: the operator must not throw");
        ECPACK_CHECK(op.units == 0, "zero packed coefficients: operator %lld", static_cast<long long>(op.units));
        const ecpack::spectral_complex::Parameters p = ecpack::spectral_complex::parameters(zeroPacked, layout, op.value, method, ecpack::spectral_complex::UnpackedFormat::IEEE64);
        const std::vector<double> d = ecpack::spectral_complex::unpack<double>(ecpack::spectral_complex::pack(zeroPacked, p), p);
        for (size_t i = 0; i < d.size(); i++)
            ECPACK_CHECK(d[i] == zeroPacked[i], "zero packed coefficients: value %zu decoded %g", i, d[i]);
    }
    // Only the largest GRIB1 operators (about 30.6 to 32.766) can be unpacked within the float range:
    // the function threw
    checkMinimum(narrowWindow, ecpack::spectral_complex::Layout{ 2, 1 }, ecpack::spectral_complex::Method::bits(1, -100), "narrowWindow");
    // Rows of zeros and a few non-zero degrees (found by mutation testing: a wrong extreme of the
    // rows with zeros was not detected by the other tests)
    checkMinimum(zeroDegrees, ecpack::spectral_complex::Layout{ 6, 3 }, ecpack::spectral_complex::Method::bits(12).referenceFormat(ecpack::spectral_complex::ReferenceFormat::IBM32), "zeroDegrees");
    std::printf("operator_limits: the minimum near the limits of the floats\n");
    return 0;
}
