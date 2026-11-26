// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A frozen copy of legacy ecCodes spectral complex packing, independent of ecCodes, as the reference
// of the tests: calculate_pfactor, DataComplexPacking::pack_double and unpack_real
// (src/eccodes/accessor/DataComplexPacking.cc, including GRIB-172 and ECC-2393), grib_ieee_to_long,
// grib_long_to_ieee (src/eccodes/grib_ieeefloat.cc), grib_ibm_to_long, grib_long_to_ibm
// (src/eccodes/grib_ibmfloat.cc) and the bit coding of grib_encode_unsigned_long(b).
// The nearest smaller reference value and the binary scale factor come from simple_packing, whose
// tests compare them with frozen copies of ecCodes (tests/unit/utils_reference.cc of simple_packing).
// Do not "improve" this code: it must stay what legacy ecCodes does.

#pragma once

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "simple_packing/detail/Utils.h"  // nearest_smaller_value, get_binary_scale_factor

namespace legacy
{

// --- Errors (the GRIB error codes used here) ---
constexpr int SUCCESS = 0;
constexpr int INTERNAL_ERROR = -2;
constexpr int OUT_OF_RANGE = -65;
constexpr int ENCODING_ERROR = -14;
constexpr int FLOAT_OVERFLOW = -1000;  // legacy: assertion in grib_ieee_to_long / grib_ibm_to_long

template <typename T>
constexpr T codes_power(long s, long n)
{
    T divisor = 1.0;
    if (s == 0)
        return 1.0;
    if (s == 1)
        return n;
    while (s < 0) {
        divisor /= n;
        s++;
    }
    while (s > 0) {
        divisor *= n;
        s--;
    }
    return divisor;
}

// --- Float tables (grib_ieeefloat.h, grib_ibmfloat.h) ---
struct IeeeTable
{
    double e[255] = {};
    double v[255] = {};
    double vmin = 0, vmax = 0;
    IeeeTable()
    {
        for (int i = 1; i < 255; ++i) {
            e[i] = codes_power<double>(i - 150, 2);
            v[i] = e[i] * 0x800000;
        }
        vmin = e[1] * 0x800000;
        vmax = e[254] * 0xffffff;
    }
};
struct IbmTable
{
    double e[128] = {};
    double v[128] = {};
    double vmin = 0, vmax = 0;
    IbmTable()
    {
        for (int i = 0; i < 128; ++i) {
            e[i] = codes_power<double>(i - 70, 16);
            v[i] = e[i] * 0x100000;
        }
        vmin = e[0] * 0x100000;
        vmax = e[127] * 0xffffff;
    }
};
inline const IeeeTable& ieee_table()
{
    static const IeeeTable t;
    return t;
}
inline const IbmTable& ibm_table()
{
    static const IbmTable t;
    return t;
}

inline void binary_search(const double xx[], const unsigned long n, double x, unsigned long* j)
{
    unsigned long ju, jm, jl;
    jl = 0;
    ju = n;
    while (ju - jl > 1) {
        jm = (ju + jl) >> 1;
        if (x >= xx[jm])
            jl = jm;
        else
            ju = jm;
    }
    *j = jl;
}

// Returns false on overflow (legacy: assertion)
inline bool grib_ieee_to_long(double x, unsigned long* result)
{
    unsigned long s = 0;
    unsigned long mmax = 0xffffff;
    unsigned long mmin = 0x800000;
    unsigned long m = 0;
    unsigned long e = 0;
    double rmmax = mmax + 0.5;
    if (x < 0) {
        s = 1;
        x = -x;
    }
    if (x < ieee_table().vmin) {
        *result = (s << 31);
        return true;
    }
    if (x > ieee_table().vmax)
        return false;
    binary_search(ieee_table().v, 254, x, &e);
    x /= ieee_table().e[e];
    while (x < mmin) {
        x *= 2;
        e--;
    }
    while (x > rmmax) {
        x /= 2;
        e++;
    }
    m = x + 0.5;
    if (m > mmax) {
        e++;
        m = 0x800000;
    }
    *result = (s << 31) | (e << 23) | (m & 0x7fffff);
    return true;
}

inline double grib_long_to_ieee(unsigned long x)
{
    unsigned long s = x & 0x80000000;
    unsigned long c = (x & 0x7f800000) >> 23;
    unsigned long m = (x & 0x007fffff);
    double val;
    if (c == 0 && m == 0)
        return 0;
    if (c == 255) {
        if (m != 0)
            return std::nan("");
        return s ? -HUGE_VAL : HUGE_VAL;
    }
    if (c == 0) {
        m |= 0x800000;
        c = 1;
    }
    else
        m |= 0x800000;
    val = m * ieee_table().e[c];
    if (s)
        val = -val;
    return val;
}

inline bool grib_ibm_to_long(double x, unsigned long* result)
{
    unsigned long s = 0;
    unsigned long mmax = 0xffffff;
    unsigned long mmin = 0x800000;
    unsigned long m = 0;
    unsigned long e = 0;
    double rmmax = mmax + 0.5;
    if (x < 0) {
        s = 1;
        x = -x;
    }
    if (x < ibm_table().vmin) {
        *result = (s << 31);
        return true;
    }
    if (x > ibm_table().vmax)
        return false;
    binary_search(ibm_table().v, 127, x, &e);
    x /= ibm_table().e[e];
    while (x < mmin) {
        x *= 16;
        e--;
    }
    while (x > rmmax) {
        x /= 16;
        e++;
    }
    m = x + 0.5;
    if (m > mmax) {
        e++;
        m = 0x800000;
    }
    *result = (s << 31) | (e << 24) | m;
    return true;
}

inline double grib_long_to_ibm(unsigned long x)
{
    unsigned long s = x & 0x80000000;
    unsigned long c = (x & 0x7f000000) >> 24;
    unsigned long m = (x & 0x00ffffff);
    double val = m;
    if (c == 0 && m <= 1)
        return 0;
    val *= ibm_table().e[c];
    if (s)
        val = -val;
    return val;
}

// --- Bits (grib_encode_unsigned_long / grib_decode_unsigned_long: big-endian bit order) ---
inline void encode_bits(std::vector<uint8_t>& buf, unsigned long value, long* pos, long nb)
{
    for (long b = nb - 1; b >= 0; --b) {
        const unsigned long bit = (value >> b) & 1u;
        const long p = (*pos)++;
        if (bit)
            buf[static_cast<size_t>(p / 8)] |= static_cast<uint8_t>(0x80u >> (p % 8));
    }
}

inline unsigned long decode_bits(const uint8_t* buf, long* pos, long nb)
{
    unsigned long value = 0;
    for (long b = 0; b < nb; ++b) {
        const long p = (*pos)++;
        value = (value << 1) | ((buf[p / 8] >> (7 - p % 8)) & 1u);
    }
    return value;
}

// --- calculate_pfactor (with GRIB-172 and ECC-2393) ---
inline double fit_laplacian_operator(const double* rowNorms, long ismin, long ismax, double zeps, double* norms, double* weights)
{
    long loop;
    double weightedSumOverX = 0.0, weightedSumOverY = 0.0, sumOfWeights = 0.0, x, y;
    double numerator = 0.0, denominator = 0.0, slope;
    const double range = (double)(ismax - ismin + 1);
    for (loop = ismin; loop <= ismax; loop++)
        weights[loop] = range / (double)(loop - ismin + 1);
    for (loop = ismin; loop <= ismax; loop++) {
        norms[loop] = std::max(rowNorms[loop], zeps);
        if (norms[loop] == zeps)
            weights[loop] = 100.0 * zeps;
    }
    for (loop = ismin; loop <= ismax; loop++) {
        x = log((double)(loop * (loop + 1)));
        y = log(norms[loop]);
        weightedSumOverX = weightedSumOverX + x * weights[loop];
        weightedSumOverY = weightedSumOverY + y * weights[loop];
        sumOfWeights = sumOfWeights + weights[loop];
    }
    weightedSumOverX = weightedSumOverX / sumOfWeights;
    weightedSumOverY = weightedSumOverY / sumOfWeights;
    for (loop = ismin; loop <= ismax; loop++) {
        x = log((double)(loop * (loop + 1)));
        y = log(norms[loop]);
        numerator = numerator + weights[loop] * (y - weightedSumOverY) * (x - weightedSumOverX);
        denominator = denominator + weights[loop] * ((x - weightedSumOverX) * (x - weightedSumOverX));
    }
    slope = numerator / denominator;
    return -slope;
}

inline double log_max_scaled_norm(const double* rowNorms, long ismin, long ismax, double p)
{
    double result = -HUGE_VAL;
    for (long loop = ismin; loop <= ismax; loop++) {
        if (rowNorms[loop] > 0)
            result = std::max(result, log(rowNorms[loop]) + p * log((double)(loop * (loop + 1))));
    }
    return result;
}

inline double max_laplacian_operator(const double* rowNorms, long ismin, long ismax, double logLimit)
{
    double result = HUGE_VAL;
    for (long loop = ismin; loop <= ismax; loop++) {
        if (rowNorms[loop] > 0)
            result = std::min(result, (logLimit - log(rowNorms[loop])) / log((double)(loop * (loop + 1))));
    }
    return result;
}

inline double calculate_pfactor(const double* spectralField, long fieldTruncation, long subsetTruncation)
{
    long index, m, n = 0;  // legacy also declares loop, which is unused after its loops moved to the fit
    double pFactor, zeps = 1.0e-15;
    long ismin = (subsetTruncation + 1), ismax = (fieldTruncation + 1);
    constexpr double kOverflowLimit = FLT_MAX / 2;
    constexpr double kMaxScaledNorm = 1.0e30;
    if (ismax - ismin <= 1)
        return 1;
    std::vector<double> weights(ismax + 1), workNorms(ismax + 1), norms(ismax + 1, 0.0);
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
    for (m = subsetTruncation; m <= fieldTruncation; m++) {
        for (n = m; n <= fieldTruncation; n++) {
            index += 2;
            norms[n] = std::max(norms[n], fabs(spectralField[index]));
            norms[n] = std::max(norms[n], fabs(spectralField[index + 1]));
        }
    }
    pFactor = fit_laplacian_operator(norms.data(), ismin, ismax, zeps, workNorms.data(), weights.data());
    if (pFactor > 0 && log_max_scaled_norm(norms.data(), ismin, ismax, pFactor) > log(kOverflowLimit)) {
        pFactor = fit_laplacian_operator(norms.data(), ismin, ismax, DBL_MIN, workNorms.data(), weights.data());
        if (log_max_scaled_norm(norms.data(), ismin, ismax, pFactor) > log(kMaxScaledNorm))
            pFactor = std::max(0.0, max_laplacian_operator(norms.data(), ismin, ismax, log(kMaxScaledNorm)));
    }
    if (pFactor < -9999.9)
        pFactor = -9999.9;
    if (pFactor > 9999.9)
        pFactor = 9999.9;
    return pFactor;
}

// --- pack_double (the plain scaling path: optimize_scaling_factor = 0) ---
struct Packed
{
    int err = SUCCESS;
    std::vector<uint8_t> buf;  // (hpos + lpos) / 8 bytes, as legacy ecCodes stores them
    double reference_value = 0;
    long binary_scale_factor = 0;
    long decimal_scale_factor = 0;
};

// ieee_floats: 0 IBM32, 1 IEEE32, 2 IEEE64; GRIB1 (IBM reference) iff ieee_floats == 0, as in ecCodes
inline Packed pack_double(const double* val, long pen_j, long sub_j, double laplacianOperator, long bits_per_value, long decimal_scale_factor,
                          long ieee_floats, bool GRIBEX_sh_bug_present)
{
    Packed out;
    out.decimal_scale_factor = decimal_scale_factor;
    const int bytes = ieee_floats == 2 ? 8 : 4;
    const long n_vals = (pen_j + 1) * (pen_j + 2);
    long sub_k = sub_j;
    double d = 0, s = 0;
    auto encode_float = [&](double x, unsigned long* r) -> bool {
        if (ieee_floats == 0)
            return grib_ibm_to_long(x, r);
        if (ieee_floats == 1)
            return grib_ieee_to_long(x, r);
        std::memcpy(r, &x, 8);
        return true;
    };

    if (pen_j == sub_j) {
        d = codes_power<double>(decimal_scale_factor, 10);
        out.buf.assign(static_cast<size_t>(n_vals * bytes), 0);
        for (long i = 0; i < n_vals; i++) {
            const double v = val[i] * d;
            if (bytes == 4) {
                const float f = (float)v;
                uint32_t b;
                std::memcpy(&b, &f, 4);
                long pos = 32 * i;
                encode_bits(out.buf, b, &pos, 32);
            }
            else {
                uint64_t b;
                std::memcpy(&b, &v, 8);
                long pos = 64 * i;
                encode_bits(out.buf, b, &pos, 64);
            }
        }
        out.reference_value = 0;
        out.binary_scale_factor = 0;
        out.decimal_scale_factor = 0;  // ECC-2328: reset
        return out;
    }

    const long hsize = bytes * (sub_k + 1) * (sub_k + 2);
    const long lsize = ((n_vals - ((sub_k + 1) * (sub_k + 2))) * bits_per_value) / 8;
    std::vector<uint8_t> buf(static_cast<size_t>(hsize + lsize + 16), 0);  // room for the partial last byte
    std::vector<double> scals(pen_j + 1);
    scals[0] = 0;
    for (size_t i = 1; i < (size_t)(pen_j + 1); i++)
        scals[i] = ((double)pow(i * (i + 1), laplacianOperator));

    double min = 0, max = 0, current_val = 0;
    short mixmax_unset = 0;
    long mmax = 0, maxv = pen_j + 1, i = 0, hcount = 0, lcount = 0, lup = 0;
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

    {  // ECC-2393
        const double dd = codes_power<double>(+decimal_scale_factor, 10);
        const double refLimit = 0.5 * ((ieee_floats == 0) ? ibm_table().vmax : ieee_table().vmax);
        const double rangeLimit = std::ldexp(codes_power<double>(bits_per_value, 2) - 1, 127);
        if (!std::isfinite(min) || !std::isfinite(max) || fabs(dd * min) > refLimit || fabs(dd * max) > refLimit ||
            (bits_per_value >= 1 && dd * (max - min) > rangeLimit)) {
            out.err = OUT_OF_RANGE;
            return out;
        }
    }

    double reference_value = 0;
    long binary_scale_factor = 0;
    d = codes_power<double>(+decimal_scale_factor, 10);
    const auto ref = sp::detail::nearest_smaller_value(d * min, ieee_floats == 0 ? sp::detail::FloatType::IBM32 : sp::detail::FloatType::IEEE32);
    if (!ref) {
        out.err = INTERNAL_ERROR;
        return out;
    }
    reference_value = *ref;
    if (bits_per_value < 1) {
        out.err = ENCODING_ERROR;
        return out;
    }
    const auto e = sp::detail::get_binary_scale_factor(d * max, reference_value, bits_per_value);
    if (!e) {  // GRIB_UNDERFLOW
        d = 0;
        binary_scale_factor = 0;
        reference_value = 0;
    }
    else {
        binary_scale_factor = *e;
    }
    s = codes_power<double>(-binary_scale_factor, 2);

    long hpos = 0, lpos = 0;
    std::vector<uint8_t> hres(static_cast<size_t>(hsize) + 16, 0);
    std::vector<uint8_t> lres(static_cast<size_t>(lsize) + 16, 0);
    mmax = 0;
    maxv = pen_j + 1;
    i = 0;
    hcount = 0;
    sub_k = sub_j;
    while (maxv > 0) {
        lup = mmax;
        if (sub_k >= 0) {
            for (hcount = 0; hcount < sub_k + 1; hcount++) {
                unsigned long code = 0;
                for (int k = 0; k < 2; k++) {
                    const double x = (GRIBEX_sh_bug_present && hcount == sub_k) ? (val[i++] * d) * scals[lup] : val[i++];
                    if (!encode_float(x, &code)) {
                        out.err = FLOAT_OVERFLOW;
                        return out;
                    }
                    encode_bits(hres, code, &hpos, 8 * bytes);
                }
                lup++;
            }
            sub_k--;
        }
        for (lcount = hcount; lcount < maxv; lcount++) {
            current_val = (((((val[i++] * d) * scals[lup]) - reference_value) * s) + 0.5);
            encode_bits(lres, (unsigned long)current_val, &lpos, bits_per_value);
            current_val = (((((val[i++] * d) * scals[lup]) - reference_value) * s) + 0.5);
            encode_bits(lres, (unsigned long)current_val, &lpos, bits_per_value);
            lup++;
        }
        maxv--;
        hcount = 0;
        mmax++;
    }
    out.buf.assign(hres.begin(), hres.begin() + hsize);
    out.buf.insert(out.buf.end(), lres.begin(), lres.begin() + (lpos + 7) / 8);  // with the partial last byte
    out.reference_value = reference_value;
    out.binary_scale_factor = binary_scale_factor;
    return out;
}

// --- unpack_real ---
template <typename T>
int unpack_real(const uint8_t* buf, long pen_j, long sub_j, double laplacianOperatorD, long bits_per_value, double reference_valueD,
                long binary_scale_factor, long decimal_scale_factor, long ieee_floats, bool GRIBEX_sh_bug_present, T* val)
{
    const int bytes = ieee_floats == 2 ? 8 : 4;
    auto decode_float = [&](unsigned long x) -> double {
        if (ieee_floats == 0)
            return grib_long_to_ibm(x);
        if (ieee_floats == 1)
            return grib_long_to_ieee(x);
        double v;
        std::memcpy(&v, &x, 8);
        return v;
    };
    long sub_k = sub_j;
    const T reference_value = reference_valueD;
    const T laplacianOperator = laplacianOperatorD;
    if (pen_j == sub_j) {
        const long n_vals = (pen_j + 1) * (pen_j + 2);
        const T d = codes_power<T>(-decimal_scale_factor, 10);
        for (long i = 0; i < n_vals; i++) {
            long pos = 8 * bytes * i;
            if (bytes == 4) {
                const uint32_t b = (uint32_t)decode_bits(buf, &pos, 32);
                float f;
                std::memcpy(&f, &b, 4);
                val[i] = (T)f;
            }
            else {
                const uint64_t b = decode_bits(buf, &pos, 64);
                double x;
                std::memcpy(&x, &b, 8);
                val[i] = (T)x;
            }
        }
        if (d) {
            for (long i = 0; i < n_vals; i++)
                val[i] *= d;
        }
        return SUCCESS;
    }
    const long packed_offset = bytes * (sub_k + 1) * (sub_k + 2);
    long lpos = 8 * packed_offset;
    long hpos = 0;
    const T s = codes_power<T>(binary_scale_factor, 2);
    const T d = codes_power<T>(-decimal_scale_factor, 10);
    long maxv = pen_j + 1;
    std::vector<T> scals(maxv);
    scals[0] = 0;
    for (size_t i = 1; i < (size_t)maxv; i++) {
        T operat = pow(i * (i + 1), laplacianOperator);
        if (operat != 0)
            scals[i] = (1.0 / operat);
        else
            scals[i] = 0;
    }
    size_t i = 0;
    long mmax = 0, hcount = 0, lcount = 0, lup = 0;
    while (maxv > 0) {
        lup = mmax;
        if (sub_k >= 0) {
            for (hcount = 0; hcount < sub_k + 1; hcount++) {
                val[i++] = decode_float(decode_bits(buf, &hpos, 8 * bytes));
                val[i++] = decode_float(decode_bits(buf, &hpos, 8 * bytes));
                if (GRIBEX_sh_bug_present && hcount == sub_k) {
                    val[i - 2] *= scals[lup];
                    val[i - 1] *= scals[lup];
                }
                lup++;
            }
            sub_k--;
        }
        for (lcount = hcount; lcount < maxv; lcount++) {
            val[i++] = d * (T)((decode_bits(buf, &lpos, bits_per_value) * s) + reference_value) * scals[lup];
            val[i++] = d * (T)((decode_bits(buf, &lpos, bits_per_value) * s) + reference_value) * scals[lup];
            if (mmax == 0)
                val[i - 1] = 0;
            lup++;
        }
        maxv--;
        hcount = 0;
        mmax++;
    }
    return SUCCESS;
}

}  // namespace legacy
