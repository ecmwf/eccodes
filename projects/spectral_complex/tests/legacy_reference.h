// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// A frozen copy of legacy ecCodes spectral complex packing, independent of ecCodes, as the reference
// of the tests: calculate_pfactor, DataComplexPacking::pack_double and unpack_real
// (src/eccodes/accessor/DataComplexPacking.cc, including GRIB-172, ECC-2381 and ECC-2393), grib_ieee_to_long,
// grib_long_to_ieee (src/eccodes/grib_ieeefloat.cc), grib_ibm_to_long, grib_long_to_ibm
// (src/eccodes/grib_ibmfloat.cc) and the bit coding of grib_encode_unsigned_long(b).
// The nearest smaller reference value and the binary scale factor come from simple_packing, whose
// tests compare them with frozen copies of ecCodes (tests/unit/utils_reference.cc of simple_packing).
// Do not "improve" this code: it must stay what legacy ecCodes does (except where legacy has
// undefined behaviour: NaN and codes out of range are errors here, see legacy_reference.cc).
// The definitions are in legacy_reference.cc, compiled with fixed floating-point options.

#pragma once

#include <cstdint>
#include <vector>

namespace legacy
{

// The unsigned long of legacy ecCodes (64 bits on the LP64 platforms where it runs): uint64_t, so that
// the reference is also right where long has 32 bits (Windows, LLP64)
using ulong = uint64_t;

// --- Errors (the GRIB error codes used here) ---
constexpr int SUCCESS = 0;
constexpr int INTERNAL_ERROR = -2;
constexpr int OUT_OF_RANGE = -65;
constexpr int ENCODING_ERROR = -14;
constexpr int FLOAT_OVERFLOW = -1000;     // legacy: assertion in grib_ieee_to_long / grib_ibm_to_long
constexpr int CODE_OUT_OF_RANGE = -1001;  // legacy: undefined conversion of a code < 0 or >= 2^64 (garbage)

// --- Float codes (grib_ieeefloat.cc, grib_ibmfloat.cc); false: overflow or NaN (legacy: assertion or UB) ---
bool grib_ieee_to_long(double x, ulong* result);
double grib_long_to_ieee(ulong x);
bool grib_ibm_to_long(double x, ulong* result);
double grib_long_to_ibm(ulong x);

// --- calculate_pfactor (with GRIB-172, ECC-2381 and ECC-2393) ---
double calculate_pfactor(const double* spectralField, long fieldTruncation, long subsetTruncation);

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
Packed pack_double(const double* val, long pen_j, long sub_j, double laplacianOperator, long bits_per_value, long decimal_scale_factor,
                   long ieee_floats, bool GRIBEX_sh_bug_present);

// --- unpack_real (instantiated for double and float) ---
template <typename T>
int unpack_real(const uint8_t* buf, long pen_j, long sub_j, double laplacianOperatorD, long bits_per_value, double reference_valueD,
                long binary_scale_factor, long decimal_scale_factor, long ieee_floats, bool GRIBEX_sh_bug_present, T* val);

}  // namespace legacy
