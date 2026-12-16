/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

// Spectral complex packing with the ecpack_spectral_complex library (packages/ecpack_spectral_complex), selected
// with ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1. The keys are handled as in the legacy code (DataComplexPacking.cc); the
// library packs and unpacks the coefficients, byte-identical to the legacy code.
// Doubles and floats (codes_set_float_array, codes_get_float_array) go to the library as they are:
// packed floats give the message of the floats converted to double, and unpacked floats are the
// unpacked doubles converted.
//
// ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR: how the laplacian operator is computed when packing (if the message does not
// keep its operator, e.g. in GRIBEX mode, and the field has no fixed operator, ECC-2366):
// - legacy (the default, also when unset or empty): the fit of legacy ecCodes (ecpack::spectral_complex::laplacianOperator),
//   byte-identical messages;
// - optimal: the operator with the smallest expected error of the packed coefficients among the
//   operators that the message can store (ecpack::spectral_complex::optimalLaplacianOperator, ECC-2393). It selects the
//   library (ECCODES_USE_ECPACK_SPECTRAL_COMPLEX is not needed).
// Another value: encoding fails (GRIB_INVALID_ARGUMENT), decoding is not affected. Read once per process.

#include "DataComplexPacking.h"

#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "ecpack/spectral_complex/optimal_operator.h"
#include "ecpack/spectral_complex.h"

namespace eccodes::accessor
{

namespace
{

// ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR (see above)
enum class OperatorSetting : std::uint8_t
{
    Legacy,
    Optimal,
    Invalid
};

OperatorSetting operator_setting()
{
    static const OperatorSetting setting = [] {
        const char* env = getenv("ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR");
        if (env == nullptr || env[0] == '\0' || strcmp(env, "legacy") == 0)
            return OperatorSetting::Legacy;
        if (strcmp(env, "optimal") == 0)
            return OperatorSetting::Optimal;
        return OperatorSetting::Invalid;
    }();
    return setting;
}

}  // namespace

bool DataComplexPacking::use_new_spectral_complex()
{
    static const bool useNew = [] {
        const char* env = getenv("ECCODES_USE_ECPACK_SPECTRAL_COMPLEX");
        return (env != nullptr && env[0] != '\0' && strcmp(env, "0") != 0) || operator_setting() != OperatorSetting::Legacy;
    }();
    return useNew;
}

// The unpacked format of the key ieee_floats: 0 IBM32 (GRIB1), 1 IEEE32, 2 IEEE64
static bool unpacked_format(long ieee_floats, ecpack::spectral_complex::UnpackedFormat* format)
{
    switch (ieee_floats) {
        case 0:
            *format = ecpack::spectral_complex::UnpackedFormat::IBM32;
            return true;
        case 1:
            *format = ecpack::spectral_complex::UnpackedFormat::IEEE32;
            return true;
        case 2:
            *format = ecpack::spectral_complex::UnpackedFormat::IEEE64;
            return true;
        default:
            return false;
    }
}

int DataComplexPacking::pack_float(const float* val, size_t* len)
{
    if (use_new_spectral_complex())
        return pack_new(val, len);
    return pack_float_as_double(val, len);  // the legacy code packs doubles
}

template <typename T>
int DataComplexPacking::pack_new(const T* val, size_t* len)
{
    grib_handle* gh = get_enclosing_handle();
    int ret = GRIB_SUCCESS;

    long bits_per_value = 0, decimal_scale_factor = 0, optimize_scaling_factor = 0;
    long GRIBEX_sh_bug_present = 0, ieee_floats = 0, laplacianOperatorIsSet = 0;
    long sub_j = 0, sub_k = 0, sub_m = 0, pen_j = 0, pen_k = 0, pen_m = 0;
    double laplacianOperator = 0;

    if (*len == 0)
        return GRIB_NO_VALUES;

    if ((ret = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, optimize_scaling_factor_, &optimize_scaling_factor)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, GRIBEX_sh_bug_present_, &GRIBEX_sh_bug_present)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, ieee_floats_, &ieee_floats)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, laplacianOperatorIsSet_, &laplacianOperatorIsSet)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_double_internal(gh, laplacianOperator_, &laplacianOperator)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_j_, &sub_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_k_, &sub_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_m_, &sub_m)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_j_, &pen_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_k_, &pen_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_m_, &pen_m)) != GRIB_SUCCESS)
        return ret;

    dirty_ = 1;

    ecpack::spectral_complex::UnpackedFormat format;
    if (!unpacked_format(ieee_floats, &format))
        return GRIB_NOT_IMPLEMENTED;

    // ECC-246: as the legacy code, more bits per value than an unsigned long can hold cannot be coded
    if (bits_per_value > 63 && pen_j != sub_j) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Cannot compute binary_scale_factor (%ld bits per value)", accessor_type().c_str(), bits_per_value);
        return GRIB_OUT_OF_RANGE;
    }

    if (operator_setting() == OperatorSetting::Invalid) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: invalid value '%s' of ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR (legacy or optimal)", accessor_type().c_str(),
                         getenv("ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR"));
        return GRIB_INVALID_ARGUMENT;
    }

    if (sub_j != sub_k || sub_j != sub_m || pen_j != pen_k || pen_j != pen_m) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid pentagonal resolution parameters", accessor_type().c_str());
        return GRIB_ENCODING_ERROR;
    }

    const long n_vals = (pen_j + 1) * (pen_j + 2);

    // ECC-2137: Converting spectral_simple to spectral_complex (one value less)
    if ((size_t)n_vals == *len + 1) {
        char convertingFrom[128] = { 0 };
        size_t slen = sizeof(convertingFrom);
        if (grib_get_string(gh, "convertingFrom", convertingFrom, &slen) == GRIB_SUCCESS &&
            STR_EQUAL(convertingFrom, "spectral_simple")) {
            *len += 1;
            grib_set_long(gh, "numberOfDataPoints", n_vals);
        }
    }

    if (*len != (size_t)n_vals) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Wrong number of values, expected %ld - got %zu",
                         accessor_type().c_str(), n_vals, *len);
        return GRIB_INTERNAL_ERROR;
    }

    // Data quality checks: the first value is the field's average
    if (context_->grib_data_quality_checks) {
        if ((ret = grib_util_grib_data_quality_check(gh, val[0], val[0])) != GRIB_SUCCESS)
            return ret;
    }

    ecpack::spectral_complex::Parameters p;
    p.layout = ecpack::spectral_complex::Layout{ static_cast<int32_t>(pen_j), static_cast<int32_t>(sub_j) };
    p.unpackedFormat = format;
    p.gribexShBug = GRIBEX_sh_bug_present != 0;

    std::vector<uint8_t> buf;
    try {
        if (pen_j == sub_j) {
            // Everything unpacked
            p.scaling.decimalScaleFactor = static_cast<int32_t>(decimal_scale_factor);
            p.scaling.bitsPerValue = static_cast<int32_t>(bits_per_value);
            buf.resize(ecpack::spectral_complex::packedSize(p));
            ecpack::spectral_complex::pack(val, *len, p, buf.data(), buf.size());

            // ECC-2328: reset unused keys to default values
            if ((ret = grib_set_long_internal(gh, decimal_scale_factor_, 0)) != GRIB_SUCCESS)
                return ret;
            if ((ret = grib_set_long_internal(gh, binary_scale_factor_, 0)) != GRIB_SUCCESS)
                return ret;
            if ((ret = grib_set_double_internal(gh, reference_value_, 0)) != GRIB_SUCCESS)
                return ret;
            if ((ret = grib_set_double_internal(gh, laplacianOperator_, 0)) != GRIB_SUCCESS)
                return ret;

            grib_buffer_replace(this, buf.data(), buf.size(), 1, 1);
            return GRIB_SUCCESS;
        }

        const ecpack::spectral_complex::ReferenceFormat ref = ieee_floats == 0 ? ecpack::spectral_complex::ReferenceFormat::IBM32 : ecpack::spectral_complex::ReferenceFormat::IEEE32;
        const ecpack::spectral_complex::Method method = (optimize_scaling_factor ? ecpack::spectral_complex::Method::bestPrecision(static_cast<int32_t>(bits_per_value))
                                                                                 : ecpack::spectral_complex::Method::bits(static_cast<int32_t>(bits_per_value),
                                                                                                                          static_cast<int32_t>(decimal_scale_factor)))
                                                            .referenceFormat(ref);

        if (!laplacianOperatorIsSet) {
            // Some fields use a fixed laplacian operator instead of a fitted one (ECC-2366)
            if (grib_get_double(gh, "fixedLaplacianOperator", &laplacianOperator) == GRIB_SUCCESS) {
                if ((ret = grib_set_double_internal(gh, laplacianOperator_, laplacianOperator)) != GRIB_SUCCESS)
                    return ret;
            }
            else if (operator_setting() == OperatorSetting::Optimal) {
                // ECC-2393: GRIB1 stores the operator in thousandths, GRIB2 in millionths
                long edition = 0;
                if ((ret = grib_get_long_internal(gh, "edition", &edition)) != GRIB_SUCCESS)
                    return ret;
                const ecpack::spectral_complex::OperatorCoding coding = edition == 1 ? ecpack::spectral_complex::OperatorCoding::GRIB1 : ecpack::spectral_complex::OperatorCoding::GRIB2;
                const ecpack::spectral_complex::CodedOperator op = ecpack::spectral_complex::optimalLaplacianOperator(val, *len, p.layout, method, coding);
                if ((ret = set_coded_operator(op.units, op.value, coding == ecpack::spectral_complex::OperatorCoding::GRIB1 ? 1000.0 : 1000000.0)) != GRIB_SUCCESS)
                    return ret;
            }
            else {
                laplacianOperator = ecpack::spectral_complex::laplacianOperator(val, *len, p.layout);
                if ((ret = grib_set_double_internal(gh, laplacianOperator_, laplacianOperator)) != GRIB_SUCCESS)
                    return ret;
            }
            grib_get_double_internal(gh, laplacianOperator_, &laplacianOperator);  // as the message stores it
        }

        p = ecpack::spectral_complex::parameters(val, *len, p.layout, laplacianOperator, method, format, p.gribexShBug);
        buf.resize(ecpack::spectral_complex::packedSize(p));
        ecpack::spectral_complex::pack(val, *len, p, buf.data(), buf.size());
    }
    catch (const std::range_error& e) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s", accessor_type().c_str(), e.what());
        return GRIB_OUT_OF_RANGE;
    }
    catch (const std::invalid_argument& e) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s", accessor_type().c_str(), e.what());
        return GRIB_ENCODING_ERROR;
    }
    catch (const std::exception& e) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: %s", accessor_type().c_str(), e.what());
        return GRIB_INTERNAL_ERROR;
    }

    // The legacy code stores whole bytes only: the bits of a partial last byte are dropped
    const size_t unpacked = ecpack::spectral_complex::unpackedCount(p.layout) * (format == ecpack::spectral_complex::UnpackedFormat::IEEE64 ? 8 : 4);
    const size_t buflen = unpacked + ecpack::spectral_complex::packedCount(p.layout) * static_cast<size_t>(bits_per_value) / 8;

    if ((ret = grib_set_double_internal(gh, reference_value_, p.scaling.referenceValue)) != GRIB_SUCCESS)
        return ret;
    {
        // Make sure we can decode it again
        double ref = 1e-100;
        grib_get_double_internal(gh, reference_value_, &ref);
        if (ref != p.scaling.referenceValue) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: %s (ref=%.10e != reference_value=%.10e)",
                             accessor_type().c_str(), __func__, reference_value_, ref, p.scaling.referenceValue);
            return GRIB_INTERNAL_ERROR;
        }
    }
    if ((ret = grib_set_long_internal(gh, binary_scale_factor_, p.scaling.binaryScaleFactor)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_set_long_internal(gh, decimal_scale_factor_, p.scaling.decimalScaleFactor)) != GRIB_SUCCESS)
        return ret;

    grib_buffer_replace(this, buf.data(), buflen, 1, 1);
    return GRIB_SUCCESS;
}

// Stores the optimal laplacian operator exactly (op.units): the key laplacianOperator rounds or, with
// truncateLaplacian=1, truncates the value to thousandths (GRIB1) or millionths (GRIB2); a value that
// is not exactly representable can then lose a unit
int DataComplexPacking::set_coded_operator(long long units, double value, double unitsPerOne)
{
    grib_handle* gh = get_enclosing_handle();
    double stored = 0;
    int ret = GRIB_SUCCESS;
    for (const double v : { value, (static_cast<double>(units) + (units < 0 ? -0.5 : 0.5)) / unitsPerOne }) {
        if ((ret = grib_set_double_internal(gh, laplacianOperator_, v)) != GRIB_SUCCESS)
            return ret;
        if ((ret = grib_get_double_internal(gh, laplacianOperator_, &stored)) != GRIB_SUCCESS)
            return ret;
        if (stored == value)
            return GRIB_SUCCESS;
    }
    grib_context_log(context_, GRIB_LOG_ERROR, "%s: the laplacian operator %.17g is stored as %.17g", accessor_type().c_str(), value, stored);
    return GRIB_INTERNAL_ERROR;
}

template <typename T>
int DataComplexPacking::unpack_new(T* val, size_t* len)
{
    grib_handle* gh = get_enclosing_handle();
    int ret = GRIB_SUCCESS;
    long n_vals = 0;

    long bits_per_value = 0, binary_scale_factor = 0, decimal_scale_factor = 0;
    long GRIBEX_sh_bug_present = 0, ieee_floats = 0;
    long sub_j = 0, sub_k = 0, sub_m = 0, pen_j = 0, pen_k = 0, pen_m = 0;
    double reference_value = 0, laplacianOperator = 0;

    if ((ret = value_count(&n_vals)) != GRIB_SUCCESS)
        return ret;
    if (*len < (size_t)n_vals) {
        *len = n_vals;
        return GRIB_ARRAY_TOO_SMALL;
    }

    if ((ret = grib_get_long_internal(gh, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_double_internal(gh, reference_value_, &reference_value)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, GRIBEX_sh_bug_present_, &GRIBEX_sh_bug_present)) != GRIB_SUCCESS)
        return ret;
    // ECC-774: don't use grib_get_long_internal
    if ((ret = grib_get_long(gh, ieee_floats_, &ieee_floats)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_double_internal(gh, laplacianOperator_, &laplacianOperator)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_j_, &sub_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_k_, &sub_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, sub_m_, &sub_m)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_j_, &pen_j)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_k_, &pen_k)) != GRIB_SUCCESS)
        return ret;
    if ((ret = grib_get_long_internal(gh, pen_m_, &pen_m)) != GRIB_SUCCESS)
        return ret;

    dirty_ = 0;

    ecpack::spectral_complex::UnpackedFormat format;
    if (!unpacked_format(ieee_floats, &format))
        return GRIB_NOT_IMPLEMENTED;

    if (sub_j != sub_k || sub_j != sub_m || pen_j != pen_k || pen_j != pen_m) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid pentagonal resolution parameters", accessor_type().c_str());
        return GRIB_DECODING_ERROR;
    }

    try {
        ecpack::spectral_complex::Parameters p;
        p.layout = ecpack::spectral_complex::Layout{ static_cast<int32_t>(pen_j), static_cast<int32_t>(sub_j) };
        p.laplacianOperator = laplacianOperator;
        p.scaling.referenceValue = reference_value;
        p.scaling.binaryScaleFactor = static_cast<int32_t>(binary_scale_factor);
        p.scaling.decimalScaleFactor = static_cast<int32_t>(decimal_scale_factor);
        p.scaling.bitsPerValue = static_cast<int32_t>(bits_per_value);
        p.unpackedFormat = format;
        p.gribexShBug = GRIBEX_sh_bug_present != 0;

        const size_t count = ecpack::spectral_complex::valueCount(p.layout);
        if (*len < count) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s::%s: Invalid values *len=%zu and count=%zu.",
                             accessor_type().c_str(), __func__, *len, count);
            return GRIB_ARRAY_TOO_SMALL;
        }
        // The packed data may end with a partial byte that the message does not contain (see
        // pack_new): the decoder may read into the following bytes of the message
        const unsigned char* data = gh->buffer->data + byte_offset();
        const size_t available = gh->buffer->ulength - byte_offset();
        const size_t needed = ecpack::spectral_complex::packedSize(p);
        if (available >= needed) {
            ecpack::spectral_complex::unpack(data, available, p, val, count);
        }
        else {
            // The keys describe more data than the message contains, e.g. after the truncation was
            // set but before the values are (converting a sample). The legacy code then reads past
            // the message and decodes garbage; decode zeros for the missing bytes instead.
            grib_context_log(context_, GRIB_LOG_DEBUG, "%s %s: %zu bytes of data, the keys describe %zu: missing bytes decoded as 0",
                             accessor_type().c_str(), __func__, available, needed);
            std::vector<uint8_t> padded(needed, 0);
            std::memcpy(padded.data(), data, available);
            ecpack::spectral_complex::unpack(padded.data(), padded.size(), p, val, count);
        }
        *len = count;
    }
    catch (const std::exception& e) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: %s", accessor_type().c_str(), __func__, e.what());
        return GRIB_DECODING_ERROR;
    }
    return GRIB_SUCCESS;
}

// The instantiations used by DataComplexPacking.cc
template int DataComplexPacking::pack_new<double>(const double*, size_t*);
template int DataComplexPacking::pack_new<float>(const float*, size_t*);
template int DataComplexPacking::unpack_new<double>(double*, size_t*);
template int DataComplexPacking::unpack_new<float>(float*, size_t*);

}  // namespace eccodes::accessor
