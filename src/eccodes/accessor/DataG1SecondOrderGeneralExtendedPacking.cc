/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "DataG1SecondOrderGeneralExtendedPacking.h"
#include <climits>
#include "grib_scaling.h"
#include <cmath>

namespace eccodes::accessor
{

#define MAX_NUMBER_OF_GROUPS 65534
#define EFDEBUG              0

static const unsigned long nbits[64] = {
    0x1, 0x2, 0x4, 0x8,
    0x10, 0x20, 0x40, 0x80,
    0x100, 0x200, 0x400, 0x800,
    0x1000, 0x2000, 0x4000, 0x8000,
    0x10000, 0x20000, 0x40000, 0x80000,
    0x100000, 0x200000, 0x400000, 0x800000,
    0x1000000, 0x2000000, 0x4000000, 0x8000000,
    0x10000000, 0x20000000, 0x40000000, 0x80000000,
    0x100000000, 0x200000000, 0x400000000, 0x800000000,
    0x1000000000, 0x2000000000, 0x4000000000, 0x8000000000,
    0x10000000000, 0x20000000000, 0x40000000000, 0x80000000000,
    0x100000000000, 0x200000000000, 0x400000000000, 0x800000000000,
    0x1000000000000, 0x2000000000000, 0x4000000000000, 0x8000000000000,
    0x10000000000000, 0x20000000000000, 0x40000000000000, 0x80000000000000,
    0x100000000000000, 0x200000000000000, 0x400000000000000, 0x800000000000000,
    0x1000000000000000, 0x2000000000000000, 0x4000000000000000, 0x8000000000000000
};

static int number_of_bits(grib_handle* h, unsigned long x, long* result)
{
    const unsigned long* n = nbits;
    const int count = sizeof(nbits) / sizeof(nbits[0]);
    *result = 0;
    while (x >= *n) {
        n++;
        (*result)++;
        if (*result >= count) {
            /*h->dump_content(stdout,"debug", ~0, NULL);*/
            grib_context_log(h->context, GRIB_LOG_ERROR,
                             "grib_accessor_data_g1second_order_general_extended_packing: Number out of range: %ld", x);
            return GRIB_ENCODING_ERROR;
        }
    }
    return GRIB_SUCCESS;
}

void DataG1SecondOrderGeneralExtendedPacking::init(const long v, grib_arguments* args)
{
    DataSimplePacking::init(v, args);

    half_byte_ = args->get_name(carg_++);
    packingType_ = args->get_name(carg_++);
    ieee_packing_ = args->get_name(carg_++);
    precision_ = args->get_name(carg_++);
    widthOfFirstOrderValues_ = args->get_name(carg_++);
    firstOrderValues_ = args->get_name(carg_++);
    N1_ = args->get_name(carg_++);
    N2_ = args->get_name(carg_++);
    numberOfGroups_ = args->get_name(carg_++);
    codedNumberOfGroups_ = args->get_name(carg_++);
    numberOfSecondOrderPackedValues_ = args->get_name(carg_++);
    extraValues_ = args->get_name(carg_++);
    groupWidths_ = args->get_name(carg_++);
    widthOfWidths_ = args->get_name(carg_++);
    groupLengths_ = args->get_name(carg_++);
    widthOfLengths_ = args->get_name(carg_++);
    NL_ = args->get_name(carg_++);
    SPD_ = args->get_name(carg_++);
    widthOfSPD_ = args->get_name(carg_++);
    orderOfSPD_ = args->get_name(carg_++);
    numberOfPoints_ = args->get_name(carg_++);
    dataFlag_ = args->get_name(carg_++);
    edition_ = 1;
    dirty_ = 1;
    dvalues_ = NULL;
    fvalues_ = NULL;
    double_dirty_ = float_dirty_ = 1;
    dsize_ = fsize_ = 0;
    flags_ |= GRIB_ACCESSOR_FLAG_DATA;
}

int DataG1SecondOrderGeneralExtendedPacking::value_count(long* count)
{
    long numberOfCodedValues = 0;
    long numberOfGroups = 0;
    size_t ngroups;
    long* groupLengths;
    long orderOfSPD = 0;
    long i;
    int err = 0;

    *count = 0;

    err = grib_get_long(get_enclosing_handle(), numberOfGroups_, &numberOfGroups);
    if (err)
        return err;
    if (numberOfGroups == 0)
        return 0;

    err = grib_get_long(get_enclosing_handle(), orderOfSPD_, &orderOfSPD);
    if (err)
        return err;

    groupLengths = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    ngroups = numberOfGroups;
    err = grib_get_long_array(get_enclosing_handle(), groupLengths_, groupLengths, &ngroups);
    if (err)
        return err;

    // The group lengths come from the message and can be up to 64 bits wide.
    // unpack() decodes groupLengths[i] values for each group into an array of 'count' elements,
    // so each length must be non-negative and the total must not overflow (also when multiplied by sizeof(double)).
    // Point counts are 4-octet fields, so a larger total cannot be valid either
    const long maxNumberOfCodedValues = (long)UINT32_MAX - orderOfSPD;
    for (i = 0; i < numberOfGroups; i++) {
        if (groupLengths[i] < 0 || groupLengths[i] > maxNumberOfCodedValues - numberOfCodedValues) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Invalid length %ld for group %ld (number of groups=%ld)",
                             accessor_type().c_str(), groupLengths[i], i, numberOfGroups);
            grib_context_free(context_, groupLengths);
            return GRIB_DECODING_ERROR;
        }
        numberOfCodedValues += groupLengths[i];
    }

    grib_context_free(context_, groupLengths);

    *count = numberOfCodedValues + orderOfSPD;

    return err;
}

int DataG1SecondOrderGeneralExtendedPacking::unpack_double_element(size_t idx, double* val)
{
    size_t size;
    double* values;
    int err = 0;

    /* GRIB-564: The index idx relates to codedValues NOT values! */
    err = grib_get_size(get_enclosing_handle(), "codedValues", &size);
    if (err)
        return err;
    if (idx >= size)
        return GRIB_INVALID_ARGUMENT;

    values = (double*)grib_context_malloc_clear(context_, size * sizeof(double));
    err = grib_get_double_array(get_enclosing_handle(), "codedValues", values, &size);
    if (err) {
        grib_context_free(context_, values);
        return err;
    }
    *val = values[idx];
    grib_context_free(context_, values);
    return GRIB_SUCCESS;
}

int DataG1SecondOrderGeneralExtendedPacking::unpack_double_element_set(const size_t* index_array, size_t len, double* val_array)
{
    size_t size = 0, i = 0;
    double* values;
    int err = 0;

    /* GRIB-564: The indexes in index_array relate to codedValues NOT values! */
    err = grib_get_size(get_enclosing_handle(), "codedValues", &size);
    if (err)
        return err;

    for (i = 0; i < len; i++) {
        if (index_array[i] >= size) return GRIB_INVALID_ARGUMENT;
    }

    values = (double*)grib_context_malloc_clear(context_, size * sizeof(double));
    err = grib_get_double_array(get_enclosing_handle(), "codedValues", values, &size);
    if (err) {
        grib_context_free(context_, values);
        return err;
    }
    for (i = 0; i < len; i++) {
        val_array[i] = values[index_array[i]];
    }
    grib_context_free(context_, values);
    return GRIB_SUCCESS;
}

int DataG1SecondOrderGeneralExtendedPacking::unpack(double* dvalues, float* fvalues, size_t* len)
{
    int ret = 0;
    long numberOfGroups, numberOfSecondOrderPackedValues;
    long* firstOrderValues = 0;
    long* X = 0;
    long pos = 0;
    grib_handle* handle = get_enclosing_handle();
    unsigned char* buf = handle->buffer->data;
    long i, n;
    double reference_value;
    long binary_scale_factor;
    long decimal_scale_factor;
    long j;
    // long count = 0;
    long *groupWidths = NULL, *groupLengths = NULL;
    long orderOfSPD = 0;
    long* SPD = 0;
    long numberOfValues = 0;
    long bias = 0;
    long y = 0, z = 0, w = 0;
    size_t k, ngroups;
    const long maxWidth = sizeof(long) * 8;
    ECCODES_ASSERT(!(dvalues && fvalues));

    if (dvalues) {
        if (!double_dirty_) {
            if (*len < dsize_) {
                return GRIB_ARRAY_TOO_SMALL;
            }
            for (k = 0; k < dsize_; k++)
                dvalues[k] = dvalues_[k];
            *len = dsize_;
            return GRIB_SUCCESS;
        }
    }

    if (fvalues) {
        if (!float_dirty_) {
            if (*len < fsize_) {
                return GRIB_ARRAY_TOO_SMALL;
            }
            for (k = 0; k < fsize_; k++)
                fvalues[k] = fvalues_[k];
            *len = fsize_;
            return GRIB_SUCCESS;
        }
    }

    buf += byte_offset();
    ret = value_count(&numberOfValues);

    if (ret)
        return ret;

    if (*len < (size_t)numberOfValues)
        return GRIB_ARRAY_TOO_SMALL;

    if ((ret = grib_get_long_internal(handle, numberOfGroups_, &numberOfGroups)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(handle, binary_scale_factor_, &binary_scale_factor)) != GRIB_SUCCESS)
        return ret;

    ngroups = numberOfGroups;
    groupWidths = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    ret = grib_get_long_array(handle, groupWidths_, groupWidths, &ngroups);
    if (ret != GRIB_SUCCESS)
        return ret;

    // The widths come from the message: check we don't decode more bits than
    // fit in a long as it is not supported by the algorithm
    for (i = 0; i < numberOfGroups; i++) {
        if (groupWidths[i] > maxWidth) {
            grib_context_log(context_, GRIB_LOG_ERROR, "%s: Invalid group width %ld (max=%ld)",
                             accessor_type().c_str(), groupWidths[i], maxWidth);
            grib_context_free(context_, groupWidths);
            double_dirty_ = float_dirty_ = 1;  // nothing decoded, so nothing cached
            return GRIB_INVALID_BPV;
        }
    }

    groupLengths = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    ret = grib_get_long_array(handle, groupLengths_, groupLengths, &ngroups);
    if (ret != GRIB_SUCCESS)
        return ret;

    firstOrderValues = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfGroups);
    ret = grib_get_long_array(handle, firstOrderValues_, firstOrderValues, &ngroups);
    if (ret != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(handle, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_double_internal(handle, reference_value_, &reference_value)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(handle, numberOfSecondOrderPackedValues_,
                                      &numberOfSecondOrderPackedValues)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(handle, orderOfSPD_, &orderOfSPD)) != GRIB_SUCCESS)
        return ret;

    // The first orderOfSPD values are the start values of the spatial differencing.
    // value_count() does not include them when there are no groups
    if (orderOfSPD < 0 || orderOfSPD > numberOfValues) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Invalid orderOfSPD=%ld (number of values=%ld, number of groups=%ld)",
                         accessor_type().c_str(), orderOfSPD, numberOfValues, numberOfGroups);
        grib_context_free(context_, groupWidths);
        grib_context_free(context_, groupLengths);
        grib_context_free(context_, firstOrderValues);
        return GRIB_DECODING_ERROR;
    }

    if (orderOfSPD) {
        size_t nSPD = orderOfSPD + 1;
        SPD = (long*)grib_context_malloc_clear(context_, sizeof(long) * nSPD);
        ret = grib_get_long_array(handle, SPD_, SPD, &nSPD);
        bias = SPD[orderOfSPD];
        if (ret != GRIB_SUCCESS)
            return ret;
    }

    // The group widths and lengths are read from the message. Check that the groups fit in the
    // array of values and that their second order values do not go beyond the data section
    {
        const long dataSize = byte_count();
        long bitsLeft = dataSize > 0 ? dataSize * 8 : 0;
        bool valid = (orderOfSPD >= 0 && orderOfSPD <= numberOfValues);
        n = orderOfSPD;
        for (i = 0; valid && i < numberOfGroups; i++) {
            if (groupLengths[i] < 0 || groupLengths[i] > numberOfValues - n ||
                groupWidths[i] < 0 || groupWidths[i] > max_nbits ||
                (groupWidths[i] > 0 && groupLengths[i] > bitsLeft / groupWidths[i])) {
                valid = false;
            }
            else {
                bitsLeft -= groupWidths[i] * groupLengths[i];
                n += groupLengths[i];
            }
        }
        if (!valid) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "%s: Group widths and lengths are inconsistent with the number of values (%ld) "
                             "or the size of the data section (%ld bytes)",
                             accessor_type().c_str(), numberOfValues, dataSize);
            grib_context_free(context_, groupWidths);
            grib_context_free(context_, groupLengths);
            grib_context_free(context_, firstOrderValues);
            if (orderOfSPD)
                grib_context_free(context_, SPD);
            return GRIB_DECODING_ERROR;
        }
    }

    X = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfValues);

    n = orderOfSPD;
    for (i = 0; i < numberOfGroups; i++) {
        if (groupWidths[i] > 0) {
            grib_decode_long_array(buf, &pos, groupWidths[i], groupLengths[i],
                                   &X[n]);
            for (j = 0; j < groupLengths[i]; j++) {
                X[n] += firstOrderValues[i];
                // count++;
                n++;
            }

            //             for (j=0;j<groupLengths[i];j++) {
            //                 X[n]=grib_decode_unsigned_long(buf,&pos,groupWidths[i]);
            //                 //printf("DXXXXX %ld %ld %ld %ld\n",n,X[n],groupWidths[i],groupLengths[i]);
            //                 X[n]+=firstOrderValues[i];
            //                 count++;
            //                 n++;
            //             }
        }
        else {
            for (j = 0; j < groupLengths[i]; j++) {
                X[n] = firstOrderValues[i];
                n++;
            }
        }
    }

    for (i = 0; i < orderOfSPD; i++) {
        X[i] = SPD[i];
    }

    switch (orderOfSPD) {
        case 1:
            y = X[0];
            for (i = 1; i < numberOfValues; i++) {
                y += X[i] + bias;
                X[i] = y;
            }

            break;
        case 2:
            y = X[1] - X[0];
            z = X[1];
            for (i = 2; i < numberOfValues; i++) {
                y += X[i] + bias;
                z += y;
                X[i] = z;
            }

            break;
        case 3:
            y = X[2] - X[1];
            z = y - (X[1] - X[0]);
            w = X[2];
            for (i = 3; i < numberOfValues; i++) {
                z += X[i] + bias;
                y += z;
                w += y;
                X[i] = w;
            }
            break;
    }

    if (dvalues) {  // double-precision
        if (dvalues_) {
            if (numberOfValues != dsize_) {
                grib_context_free(context_, dvalues_);
                dvalues_ = (double*)grib_context_malloc_clear(context_, sizeof(double) * numberOfValues);
            }
        }
        else {
            dvalues_ = (double*)grib_context_malloc_clear(context_, sizeof(double) * numberOfValues);
        }

        double s = codes_power<double>(binary_scale_factor, 2);
        double d = codes_power<double>(-decimal_scale_factor, 10);
        for (i = 0; i < numberOfValues; i++) {
            dvalues[i] = (double)(((X[i] * s) + reference_value) * d);
            dvalues_[i] = dvalues[i];
        }
        // Each cache has its own size and is only valid once it has been filled
        dsize_ = numberOfValues;
        double_dirty_ = 0;
    }
    else {
        // single-precision
        if (fvalues_) {
            if (numberOfValues != fsize_) {
                grib_context_free(context_, fvalues_);
                fvalues_ = (float*)grib_context_malloc_clear(context_, sizeof(float) * numberOfValues);
            }
        }
        else {
            fvalues_ = (float*)grib_context_malloc_clear(context_, sizeof(float) * numberOfValues);
        }

        float s = codes_power<float>(binary_scale_factor, 2);
        float d = codes_power<float>(-decimal_scale_factor, 10);
        for (i = 0; i < numberOfValues; i++) {
            fvalues[i] = (float)(((X[i] * s) + reference_value) * d);
            fvalues_[i] = fvalues[i];
        }
        fsize_ = numberOfValues;
        float_dirty_ = 0;
    }

    *len = numberOfValues;

    grib_context_free(context_, X);
    grib_context_free(context_, groupWidths);
    grib_context_free(context_, groupLengths);
    grib_context_free(context_, firstOrderValues);
    if (orderOfSPD)
        grib_context_free(context_, SPD);

    return ret;
}

int DataG1SecondOrderGeneralExtendedPacking::unpack_float(float* values, size_t* len)
{
    return unpack(NULL, values, len);
}

int DataG1SecondOrderGeneralExtendedPacking::unpack_double(double* values, size_t* len)
{
    return unpack(values, NULL, len);
}

/* Grouping of the values to be packed.

   A group of n values, whose range needs w bits, costs overhead + n * w bits, where overhead is the size of its
   width, length and first order value. The grouping with the smallest total size is searched in two steps:

   1. The values are gathered in blocks of a few values, and the best grouping of these blocks is found with dynamic
      programming: cost[i] is the size of the best grouping of the first i blocks, and the best last group is searched
      among those which end at block i.
      This search is stopped as soon as longer groups cannot be better. A group of width w which contains the last
      n blocks could be split before these n blocks, and its first part would need at most w bits per value. So the
      total size with this group is at least cost[i - n] + (size of n blocks with w bits per value), and this is
      compared with the best size found so far.

   2. The limits between groups are moved by less than a block, if this makes the two groups smaller.

   The blocks make the search much faster, and the second step recovers most of what they lose.
 */
static const long groupingBlockSize = 4;

static long bit_length(unsigned long x)
{
    long n = 0;
    for (long s = 32; s > 0; s /= 2) {
        if (x >> s) {
            n += s;
            x >>= s;
        }
    }
    return n + (long)x;
}

template <typename T>
struct SecondOrderGrouping
{
    const T* X;          /* values (all >= 0) */
    long numberOfValues;
    long bitsPerValue;   /* width of the largest value */
    /* Work arrays, with an element for each block + 1 */
    T* blockMin;
    T* blockMax;
    long* cost;
    int* length;         /* number of blocks of the last group in the best grouping of the first i blocks */
    /* Result: size in bits of the groups with their descriptors, and the widths of these descriptors */
    long size;
    long numberOfGroups;
    long widthOfWidths;
    long widthOfLengths;
    long widthOfFirstOrderValues;
};

template <typename T>
static void find_groups(SecondOrderGrouping<T>* g, long widthOfLengths, long* groupLengths)
{
    const long B              = groupingBlockSize;
    const long numberOfBlocks = (g->numberOfValues + B - 1) / B;
    const long maxLength      = ((1L << widthOfLengths) - 1) / B;
    const long overhead       = widthOfLengths + bit_length(g->bitsPerValue) + g->bitsPerValue;
    const T* blockMin         = g->blockMin;
    const T* blockMax         = g->blockMax;
    long* cost                = g->cost;
    long run                  = 0; /* number of blocks ending at the current one, and having all the same value */

    cost[0] = 0;
    for (long i = 1; i <= numberOfBlocks; i++) {
        const long limit = i < maxLength ? i : maxLength;
        T min            = blockMin[i - 1];
        T max            = blockMax[i - 1];
        long w           = bit_length(max - min);

        if (w > 0)
            run = 0;
        else
            run = (run > 0 && blockMin[i - 2] == min) ? run + 1 : 1;

        /* cost[] never decreases: among the groups with a zero width, the longest one is the best */
        long n          = run > 1 ? (run < limit ? run : limit) : 1;
        long best       = cost[i - n] + w * n * B; /* without the overhead */
        long bestLength = n;

        for (n++; n <= limit; n++) {
            if (blockMin[i - n] < min)
                min = blockMin[i - n];
            if (blockMax[i - n] > max)
                max = blockMax[i - n];
            if ((max - min) >> w)
                w = bit_length(max - min);
            const long c = cost[i - n] + w * n * B;
            if (c < best) {
                best       = c;
                bestLength = n;
            }
            else if (c >= best + overhead)
                break;
        }
        cost[i]      = best + overhead;
        g->length[i] = (int)bestLength;
    }

    long n = 0;
    for (long i = numberOfBlocks; i > 0; i -= g->length[i])
        n++;
    g->numberOfGroups = n;
    for (long i = numberOfBlocks; i > 0; i -= g->length[i])
        groupLengths[--n] = g->length[i] * B;
    groupLengths[g->numberOfGroups - 1] -= numberOfBlocks * B - g->numberOfValues;
}

/* Move the limits between groups by less than a block */
template <typename T>
static void adjust_groups(SecondOrderGrouping<T>* g, long widthOfLengths, long* groupLengths)
{
    const long maxLength = (1L << widthOfLengths) - 1;
    const long maxShift  = groupingBlockSize - 1;
    const T* x           = g->X; /* first value of the left group */
    long leftWidth[2 * groupingBlockSize];

    for (long i = 0; i + 1 < g->numberOfGroups; i++) {
        /* The limit is the number of values of the left group */
        const long limit = groupLengths[i];
        const long end   = limit + groupLengths[i + 1];
        long first = limit - maxShift, last = limit + maxShift;
        if (first < 1)
            first = 1;
        if (first < end - maxLength)
            first = end - maxLength;
        if (last > end - 1)
            last = end - 1;
        if (last > maxLength)
            last = maxLength;

        T min = x[0], max = x[0];
        for (long j = 1; j <= last; j++) {
            if (j >= first)
                leftWidth[j - first] = bit_length(max - min);
            if (x[j] < min)
                min = x[j];
            if (x[j] > max)
                max = x[j];
        }

        long best = -1, bestLimit = limit;
        min = max = x[end - 1];
        for (long j = end - 1; j >= first; j--) {
            if (x[j] < min)
                min = x[j];
            if (x[j] > max)
                max = x[j];
            if (j <= last) {
                const long size = leftWidth[j - first] * j + bit_length(max - min) * (end - j);
                if (best < 0 || size < best || (size == best && j == limit)) {
                    best      = size;
                    bestLimit = j;
                }
            }
        }
        groupLengths[i]     = bestLimit;
        groupLengths[i + 1] = end - bestLimit;
        x += bestLimit;
    }
}

/* Compute the widths and the first order values of the groups, and their size */
template <typename T>
static void describe_groups(SecondOrderGrouping<T>* g, const long* groupLengths, long* groupWidths, long* firstOrderValues)
{
    const T* x = g->X;
    long maxWidth = 0, maxLength = 0, maxFirstOrderValue = 0;

    g->size = 0;
    for (long i = 0; i < g->numberOfGroups; i++) {
        T min = x[0], max = x[0];
        for (long j = 1; j < groupLengths[i]; j++) {
            if (x[j] < min)
                min = x[j];
            if (x[j] > max)
                max = x[j];
        }
        x += groupLengths[i];

        groupWidths[i] = bit_length(max - min);
        /* to optimise the width of first order variable, use a value which may be smaller than the minimum */
        const long range    = (1L << groupWidths[i]) - 1;
        firstOrderValues[i] = max > range ? max - range : 0;

        g->size += groupLengths[i] * groupWidths[i];
        if (groupWidths[i] > maxWidth)
            maxWidth = groupWidths[i];
        if (groupLengths[i] > maxLength)
            maxLength = groupLengths[i];
        if (firstOrderValues[i] > maxFirstOrderValue)
            maxFirstOrderValue = firstOrderValues[i];
    }
    g->widthOfWidths           = bit_length(maxWidth);
    g->widthOfLengths          = bit_length(maxLength);
    g->widthOfFirstOrderValues = bit_length(maxFirstOrderValue);
    g->size += g->numberOfGroups * (g->widthOfWidths + g->widthOfLengths + g->widthOfFirstOrderValues);
}

template <typename T>
static void compute_groups(SecondOrderGrouping<T>* g, long widthOfLengths,
                           long* groupLengths, long* groupWidths, long* firstOrderValues)
{
    find_groups(g, widthOfLengths, groupLengths);
    adjust_groups(g, widthOfLengths, groupLengths);
    describe_groups(g, groupLengths, groupWidths, firstOrderValues);
}

template <typename T>
static void set_values(SecondOrderGrouping<T>* g, const T* X, long numberOfValues)
{
    const long B      = groupingBlockSize;
    g->X              = X;
    g->numberOfValues = numberOfValues;
    for (long i = 0, k = 0; i < numberOfValues; i += B, k++) {
        const long end = i + B < numberOfValues ? i + B : numberOfValues;
        T min = X[i], max = X[i];
        for (long j = i + 1; j < end; j++) {
            if (X[j] < min)
                min = X[j];
            if (X[j] > max)
                max = X[j];
        }
        g->blockMin[k] = min;
        g->blockMax[k] = max;
    }
}

/* Find the best width for the lengths, starting from widthOfLengths, and compute the groups with it */
template <typename T>
static long find_width_of_lengths(SecondOrderGrouping<T>* g, long widthOfLengths,
                                  long* groupLengths, long* groupWidths, long* firstOrderValues)
{
    const long minWidthOfLengths = 4, maxWidthOfLengths = 24;
    long lastWidthOfLengths = widthOfLengths;

    compute_groups(g, widthOfLengths, groupLengths, groupWidths, firstOrderValues);
    long bestSize = g->size;
    for (long step = -1; step <= 1; step += 2) {
        const long start = widthOfLengths;
        for (long w = start + step; w >= minWidthOfLengths && w <= maxWidthOfLengths; w += step) {
            compute_groups(g, w, groupLengths, groupWidths, firstOrderValues);
            lastWidthOfLengths = w;
            if (g->size >= bestSize)
                break;
            bestSize       = g->size;
            widthOfLengths = w;
        }
        if (widthOfLengths != start)
            break;
    }
    if (lastWidthOfLengths != widthOfLengths)
        compute_groups(g, widthOfLengths, groupLengths, groupWidths, firstOrderValues);
    return widthOfLengths;
}

/* Split the values into groups. The arrays groupLengths, groupWidths and firstOrderValues have at least numberOfValues
   elements */
template <typename T>
static int make_groups(grib_context* c, const long* values, long numberOfValues, long maxValue, SecondOrderGrouping<T>* g,
                       long* groupLengths, long* groupWidths, long* firstOrderValues)
{
    const long startWidthOfLengths = 6;
    const long numberOfPieces = 16, pieceSize = 1024, sampleSize = numberOfPieces * pieceSize;
    const size_t numberOfBlocks = numberOfValues / groupingBlockSize + 2;
    const bool useSample        = numberOfValues > 2 * sampleSize;
    int err   = GRIB_SUCCESS;
    T* X      = (T*)grib_context_malloc(c, sizeof(T) * numberOfValues);
    T* sample = useSample ? (T*)grib_context_malloc(c, sizeof(T) * sampleSize) : NULL;

    g->bitsPerValue = bit_length(maxValue);
    g->blockMin     = (T*)grib_context_malloc(c, sizeof(T) * numberOfBlocks);
    g->blockMax     = (T*)grib_context_malloc(c, sizeof(T) * numberOfBlocks);
    g->cost         = (long*)grib_context_malloc(c, sizeof(long) * numberOfBlocks);
    g->length       = (int*)grib_context_malloc(c, sizeof(int) * numberOfBlocks);
    if (!X || (useSample && !sample) || !g->blockMin || !g->blockMax || !g->cost || !g->length) {
        err = GRIB_OUT_OF_MEMORY;
        goto cleanup;
    }

    for (long i = 0; i < numberOfValues; i++)
        X[i] = (T)values[i];

    if (useSample) {
        /* Long field: search the width of the lengths with a few pieces of the field */
        for (long i = 0; i < numberOfPieces; i++)
            memcpy(sample + i * pieceSize, X + i * ((numberOfValues - pieceSize) / (numberOfPieces - 1)), sizeof(T) * pieceSize);
        set_values(g, sample, sampleSize);
        const long widthOfLengths = find_width_of_lengths(g, startWidthOfLengths, groupLengths, groupWidths, firstOrderValues);
        const double sampleBits   = (double)g->size / sampleSize;

        set_values(g, X, numberOfValues);
        compute_groups(g, widthOfLengths, groupLengths, groupWidths, firstOrderValues);
        const double bits = (double)g->size / numberOfValues;

        /* The pieces are not like the whole field (e.g. a field which is constant almost everywhere) */
        if (bits > 1.5 * sampleBits || sampleBits > 1.5 * bits)
            find_width_of_lengths(g, widthOfLengths, groupLengths, groupWidths, firstOrderValues);
    }
    else {
        set_values(g, X, numberOfValues);
        find_width_of_lengths(g, startWidthOfLengths, groupLengths, groupWidths, firstOrderValues);
    }

cleanup:
    grib_context_free(c, X);
    grib_context_free(c, sample);
    grib_context_free(c, g->blockMin);
    grib_context_free(c, g->blockMax);
    grib_context_free(c, g->cost);
    grib_context_free(c, g->length);
    return err;
}

static int compute_second_order_groups(grib_context* c, const long* X, long numberOfValues, long* numberOfGroups,
                                       long* groupLengths, long* groupWidths, long* firstOrderValues,
                                       long* widthOfWidths, long* widthOfLengths, long* widthOfFirstOrderValues)
{
    long maxValue = 0;
    int err       = GRIB_SUCCESS;

    for (long i = 0; i < numberOfValues; i++) {
        if (X[i] > maxValue)
            maxValue = X[i];
    }

    auto compute = [&](auto&& g) {
        err                      = make_groups(c, X, numberOfValues, maxValue, &g, groupLengths, groupWidths, firstOrderValues);
        *numberOfGroups          = g.numberOfGroups;
        *widthOfWidths           = g.widthOfWidths;
        *widthOfLengths          = g.widthOfLengths;
        *widthOfFirstOrderValues = g.widthOfFirstOrderValues;
    };
    /* 32-bit integers are faster */
    if (maxValue <= INT_MAX)
        compute(SecondOrderGrouping<int>{});
    else
        compute(SecondOrderGrouping<long>{});

    return err;
}

static int get_bits_per_value(grib_handle* h, const char* bits_per_value_str, long* bits_per_value)
{
    int err = 0;
    if ((err = grib_get_long_internal(h, bits_per_value_str, bits_per_value)) != GRIB_SUCCESS)
        return err;

    if (*bits_per_value == 0) {
        /* Probably grid_ieee input which is a special case. Note: we cannot check the packingType
         * because it has already been changed to second order!
         * We have to take precision=1 for IEEE which is 32bits
         */
        /* Note: on a 32bit system, the most significant bit is for signedness, so we have to drop one bit */
        if (sizeof(long) == 4) {
            *bits_per_value = 31;
        }
        else {
            *bits_per_value = 32;
        }
    }
    return err;
}

// For the old implementation of pack_double, see
//  src/deprecated/grib_accessor_data_g1second_order_general_extended_packing.pack_double.cc
// See ECC-441 and ECC-261
int DataG1SecondOrderGeneralExtendedPacking::pack_double(const double* val, size_t* len)
{
    int ret = 0;
    int grib2 = 0;
    long bits_per_value, orderOfSPD, binary_scale_factor;
    long numberOfValues;
    double max, min;
    double decimal, divisor;
    double reference_value;
    size_t size, sizebits;
    long half_byte;
    long* X;
    long* Xp;
    long i;
    long offsetBeforeData, offsetSection4;
    unsigned char* buffer = NULL;
    long widthOfWidths, NL, widthOfLengths, N1, N2, extraValues, codedNumberOfGroups, numberOfSecondOrderPackedValues;
    long pos;

    long numberOfGroups;
#if EFDEBUG
    long count;
#endif
    long bias = 0, maxSPD;
    long j, lengthOfSecondOrderValues;
    long *groupLengths, *groupWidths, *firstOrderValues;
    /* long groupLengths[MAX_NUMBER_OF_GROUPS],groupWidths[MAX_NUMBER_OF_GROUPS],firstOrderValues[MAX_NUMBER_OF_GROUPS]; */

    long widthOfSPD = 0, widthOfBias = 0;
    long widthOfFirstOrderValues;
    long dataHeadersLength, widthsLength, lengthsLength, firstOrderValuesLength;
    long decimal_scale_factor;
    grib_handle* handle = get_enclosing_handle();
    long optimize_scaling_factor = 0;

    numberOfValues = *len;

    if ((ret = grib_get_long_internal(handle, orderOfSPD_, &orderOfSPD)) != GRIB_SUCCESS)
        return ret;

    /* The order comes from the message. Only orders up to 3 can be encoded and
       there must be at least one value left after the first orderOfSPD ones */
    if (orderOfSPD < 0 || orderOfSPD > 3 || (orderOfSPD > 0 && orderOfSPD >= numberOfValues)) {
        grib_context_log(context_, GRIB_LOG_ERROR,
                         "%s: Cannot encode %ld values with orderOfSPD=%ld",
                         accessor_type().c_str(), numberOfValues, orderOfSPD);
        return GRIB_ENCODING_ERROR;
    }

    min = max = val[0];
    for (i = 1; i < numberOfValues; i++) {
        if (val[i] > max)
            max = val[i];
        else if (val[i] < min)
            min = val[i];
        else if (std::isnan(val[i])) {
            /* A NaN is neither the minimum nor the maximum so the check below would not see it */
            grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: Invalid data value: val[%ld]=%g",
                             accessor_type().c_str(), __func__, i, val[i]);
            return GRIB_ENCODING_ERROR;
        }
    }
    if ((ret = grib_check_data_values_minmax(handle, min, max)) != GRIB_SUCCESS) {
        return ret;
    }

    /* ECC-1219: packingType conversion from grid_ieee to grid_second_order */
    if ((ret = get_bits_per_value(handle, bits_per_value_, &bits_per_value)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(handle, orderOfSPD_, &orderOfSPD)) != GRIB_SUCCESS)
        return ret;

    /* The values are scaled to bits_per_value bits and their spatial differences need up to orderOfSPD more bits.
       These, and the range of a group (2^width-1), are computed as long: make sure they cannot overflow 64 bits */
    if (bits_per_value + orderOfSPD > 62) {
        grib_context_log(context_, GRIB_LOG_ERROR, "%s %s: %s=%ld is too large (%s=%ld)",
                         accessor_type().c_str(), __func__, bits_per_value_, bits_per_value, orderOfSPD_, orderOfSPD);
        return GRIB_INVALID_BPV;
    }

    if ((ret = grib_get_long_internal(handle, optimize_scaling_factor_, &optimize_scaling_factor)) != GRIB_SUCCESS)
        return ret;

    // ECC-1986: Make sure we set the dirty flags after calling get_bits_per_value
    double_dirty_ = float_dirty_ = 1;

    if (optimize_scaling_factor) {
        const int compat_gribex = handle->context->gribex_mode_on && edition_ == 1;
        const int compat_32bit = 1;
        if ((ret = grib_optimize_decimal_factor(this, reference_value_,
                                                max, min, bits_per_value,
                                                compat_gribex, compat_32bit,
                                                &decimal_scale_factor, &binary_scale_factor, &reference_value)) != GRIB_SUCCESS)
            return ret;

        decimal = codes_power<double>(decimal_scale_factor, 10);
        divisor = codes_power<double>(-binary_scale_factor, 2);
        /*min     = min * decimal;*/
        /*max     = max * decimal;*/

        if ((ret = grib_set_long_internal(handle, decimal_scale_factor_, decimal_scale_factor)) !=
            GRIB_SUCCESS)
            return ret;
    }
    else {
        /* For constant fields set decimal scale factor to 0 (See GRIB-165) */
        if (min == max) {
            grib_set_long_internal(handle, decimal_scale_factor_, 0);
        }

        if ((ret = grib_get_long_internal(handle, decimal_scale_factor_, &decimal_scale_factor)) != GRIB_SUCCESS)
            return ret;

        decimal = codes_power<double>(decimal_scale_factor, 10);
        min = min * decimal;
        max = max * decimal;

        if (grib_get_nearest_smaller_value(handle, reference_value_, min, &reference_value) != GRIB_SUCCESS) {
            grib_context_log(context_, GRIB_LOG_ERROR,
                             "Unable to find nearest_smaller_value of %g for %s", min, reference_value_);
            return GRIB_INTERNAL_ERROR;
        }
        binary_scale_factor = grib_get_binary_scale_fact(max, reference_value, bits_per_value, &ret);
        if (ret != GRIB_SUCCESS) return ret;

        divisor = codes_power<double>(-binary_scale_factor, 2);
    }

    if ((ret = grib_set_long_internal(handle, binary_scale_factor_, binary_scale_factor)) !=
        GRIB_SUCCESS)
        return ret;

    if ((ret = grib_set_double_internal(handle, reference_value_, reference_value)) !=
        GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(handle, offsetdata_, &offsetBeforeData)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(handle, offsetsection_, &offsetSection4)) != GRIB_SUCCESS)
        return ret;

    X = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfValues);
    for (i = 0; i < numberOfValues; i++) {
        X[i] = (((val[i] * decimal) - reference_value) * divisor) + 0.5;
    }

    groupLengths = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfValues);
    groupWidths = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfValues);
    firstOrderValues = (long*)grib_context_malloc_clear(context_, sizeof(long) * numberOfValues);

    /* spatial differencing */
    switch (orderOfSPD) {
        case 1:
            for (i = numberOfValues - 1; i > 0; i--) {
                X[i] -= X[i - 1];
            }
            break;
        case 2:
            for (i = numberOfValues - 1; i > 1; i--) {
                X[i] -= 2 * X[i - 1] - X[i - 2];
            }
            break;
        case 3:
            for (i = numberOfValues - 1; i > 2; i--) {
                X[i] -= 3 * (X[i - 1] - X[i - 2]) + X[i - 3];
            }
            break;
    }
    if (orderOfSPD) {
        ECCODES_ASSERT(orderOfSPD >= 0 && orderOfSPD < numberOfValues);
        bias = X[orderOfSPD];
        for (i = orderOfSPD + 1; i < numberOfValues; i++) {
            if (bias > X[i])
                bias = X[i];
        }
        for (i = orderOfSPD; i < numberOfValues; i++) {
            X[i] -= bias;
        }
        maxSPD = X[0];
        for (i = 1; i < orderOfSPD; i++) {
            if (maxSPD < X[i])
                maxSPD = X[i];
        }
        /* widthOfSPD=(long)ceil(log((double)(maxSPD+1))/log(2.0)); */
        if ((ret = number_of_bits(handle, maxSPD, &widthOfSPD)) != GRIB_SUCCESS)
            goto cleanup;
        if ((ret = number_of_bits(handle, labs(bias), &widthOfBias)) != GRIB_SUCCESS)
            goto cleanup;
        widthOfBias++;

        if (widthOfSPD < widthOfBias)
            widthOfSPD = widthOfBias;
    }
    /* end of spatial differencing */

    ret = compute_second_order_groups(context_, X + orderOfSPD, numberOfValues - orderOfSPD, &numberOfGroups,
                                      groupLengths, groupWidths, firstOrderValues,
                                      &widthOfWidths, &widthOfLengths, &widthOfFirstOrderValues);
    if (ret != GRIB_SUCCESS)
        goto cleanup;

    Xp = X + orderOfSPD;
    for (i = 0; i < numberOfGroups; i++) {
        for (j = 0; j < groupLengths[i]; j++) {
            *(Xp++) -= firstOrderValues[i];
        }
    }

    /* start writing to message */

    /* writing SPD */
    if (orderOfSPD) {
        if ((ret = grib_set_long_internal(handle, widthOfSPD_, widthOfSPD)) != GRIB_SUCCESS)
            return ret;
    }

    /* end writing SPD */
    if ((ret = grib_set_long_internal(handle, widthOfFirstOrderValues_, widthOfFirstOrderValues)) != GRIB_SUCCESS)
        return ret;

    dataHeadersLength = 25;
    if (orderOfSPD)
        dataHeadersLength += 1 + ((orderOfSPD + 1) * widthOfSPD + 7) / 8;
    widthsLength = (widthOfWidths * numberOfGroups + 7) / 8;
    lengthsLength = (widthOfLengths * numberOfGroups + 7) / 8;
    firstOrderValuesLength = (widthOfFirstOrderValues * numberOfGroups + 7) / 8;

    NL = widthsLength + dataHeadersLength + 1;
    N1 = NL + lengthsLength;
    N2 = N1 + firstOrderValuesLength;

    NL = NL > 65535 ? 65535 : NL;
    N2 = N2 > 65535 ? 65535 : N2;
    N1 = N1 > 65535 ? 65535 : N1;

    grib_set_long(handle, NL_, NL);
    grib_set_long(handle, N1_, N1);
    grib_set_long(handle, N2_, N2);

    if (numberOfGroups > 65535) {
        extraValues = numberOfGroups / 65536;
        codedNumberOfGroups = numberOfGroups % 65536;
    }
    else {
        extraValues = 0;
        codedNumberOfGroups = numberOfGroups;
    }

    /* if no extraValues key present it is a GRIB2*/
    grib2 = 0;
    if ((ret = grib_set_long(handle, extraValues_, extraValues)) != GRIB_SUCCESS) {
        codedNumberOfGroups = numberOfGroups;
        grib2 = 1;
    }

    if ((ret = grib_set_long_internal(handle, codedNumberOfGroups_, codedNumberOfGroups)) != GRIB_SUCCESS)
        return ret;

    numberOfSecondOrderPackedValues = numberOfValues - orderOfSPD;
    if (!grib2 && numberOfSecondOrderPackedValues > 65535)
        numberOfSecondOrderPackedValues = 65535;

    if ((ret = grib_set_long_internal(handle, numberOfSecondOrderPackedValues_, numberOfSecondOrderPackedValues)) != GRIB_SUCCESS)
        return ret;

    if (grib2) {
        if ((ret = grib_set_long_internal(handle, bits_per_value_, bits_per_value)) != GRIB_SUCCESS)
            return ret;
    }
    else {
        if ((ret = grib_set_long_internal(handle, bits_per_value_, 0)) != GRIB_SUCCESS)
            return ret;
    }

    if ((ret = grib_set_long_internal(handle, widthOfWidths_, widthOfWidths)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_set_long_internal(handle, widthOfLengths_, widthOfLengths)) != GRIB_SUCCESS)
        return ret;

    lengthOfSecondOrderValues = 0;
    for (i = 0; i < numberOfGroups; i++) {
        lengthOfSecondOrderValues += groupLengths[i] * groupWidths[i];
    }

    size = (lengthOfSecondOrderValues + 7) / 8;
    sizebits = lengthOfSecondOrderValues;

    /* padding section 4 to an even number of octets */
    size = ((size + offsetBeforeData - offsetSection4) % 2) ? size + 1 : size;
    half_byte = 8 * size - sizebits;
    if ((ret = grib_set_long_internal(handle, half_byte_, half_byte)) != GRIB_SUCCESS)
        return ret;

    buffer = (unsigned char*)grib_context_malloc_clear(context_, size);

    pos = 0;
    if (orderOfSPD) {
        long SPD[4] = { 0 };
        size_t nSPD = orderOfSPD + 1;
        ECCODES_ASSERT(orderOfSPD <= 3);
        for (i = 0; i < orderOfSPD; i++)
            SPD[i] = X[i];
        SPD[orderOfSPD] = bias;
        ret = grib_set_long_array_internal(handle, SPD_, SPD, nSPD);
        if (ret)
            return ret;
    }

    ret = grib_set_long_array_internal(handle, groupWidths_, groupWidths, (size_t)numberOfGroups);
    if (ret)
        return ret;

    ret = grib_set_long_array_internal(handle, groupLengths_, groupLengths, (size_t)numberOfGroups);
    if (ret)
        return ret;

    ret = grib_set_long_array_internal(handle, firstOrderValues_, firstOrderValues, (size_t)numberOfGroups);
    if (ret)
        return ret;

    Xp = X + orderOfSPD;
    pos = 0;
#if EFDEBUG
    count = 0;
#endif
    for (i = 0; i < numberOfGroups; i++) {
        if (groupWidths[i] > 0) {
            for (j = 0; j < groupLengths[i]; j++) {
#if EFDEBUG
                printf("CXXXXX %ld %ld %ld %ld\n", count, *Xp, groupWidths[i], groupLengths[i]);
                count++;
#endif
                grib_encode_unsigned_longb(buffer, *(Xp++), &pos, groupWidths[i]);
            }
        }
        else {
            Xp += groupLengths[i];
#if EFDEBUG
            count += groupLengths[i];
#endif
        }
    }

    /* ECC-259: Set correct number of values */
    ret = grib_set_long_internal(parent_->h, number_of_values_, *len);
    if (ret) return ret;

    ret = grib_buffer_replace(this, buffer, size, 1, 1);
    if (ret) return ret;

cleanup:
    grib_context_free(context_, buffer);
    grib_context_free(context_, X);
    grib_context_free(context_, groupLengths);
    grib_context_free(context_, groupWidths);
    grib_context_free(context_, firstOrderValues);

    return ret;
}

void DataG1SecondOrderGeneralExtendedPacking::destroy(grib_context* context)
{
    if (dvalues_ != NULL) {
        grib_context_free(context, dvalues_);
        dvalues_ = NULL;
    }
    if (fvalues_ != NULL) {
        grib_context_free(context, fvalues_);
        fvalues_ = NULL;
    }
    DataSimplePacking::destroy(context);
}

}  // namespace eccodes::accessor
