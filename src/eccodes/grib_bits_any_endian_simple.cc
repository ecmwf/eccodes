/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

/***************************************************************************
 *   Enrico Fucile  - 19.06.2007                                           *
 ***************************************************************************/

#include "grib_bits_any_endian_simple.h"
#include "grib_bit_stream.h"

/**
 * decode an array of n_vals values from a octet-stream
 *
 * @param p input bitstream, for technical reasons put into octets
 * @param bitp current position in the bitstream
 * @param bitsPerValue number of bits needed to build a number (e.g. 8=byte, 16=short, 32=int, but also other sizes allowed)
 * @param n_vals number of values to decode
 * @param val output, values encoded as 32/64bit numbers
 */
int grib_decode_long_array(const unsigned char* p, long* bitp, long bitsPerValue,
                           size_t n_vals, long* val)
{
    if (bitsPerValue >= 1 && bitsPerValue <= eccodes::bits::max_bits_word) {
        const int nbits = (int)bitsPerValue;
        const size_t n_words = eccodes::bits::readable(*bitp, bitsPerValue, n_vals);
        for (size_t j = 0; j < n_words; j++)
            val[j] = (long)eccodes::bits::get(p, *bitp + (long)j * bitsPerValue, nbits);

        /* The last values: no byte is read after them */
        if (n_words < n_vals) {
            const long pos = *bitp + (long)n_words * bitsPerValue;
            const unsigned char* q = p + pos / 8;
            int count = 8 - (int)(pos & 7); /* number of bits of word not used yet */
            uint64_t word = *q++;
            const uint64_t mask = ((uint64_t)1 << nbits) - 1;
            for (size_t j = n_words; j < n_vals; j++) {
                while (count < nbits) {
                    word = (word << 8) | *q++;
                    count += 8;
                }
                count -= nbits;
                val[j] = (long)((word >> count) & mask);
            }
        }
        *bitp += (long)n_vals * bitsPerValue;
        return 0;
    }

    unsigned long mask = BIT_MASK1(bitsPerValue);

    /* pi: position of bitp in p[]. >>3 == /8 */
    long pi = *bitp / 8;
    size_t i;
    /* number of useful bits in current byte */
    int usefulBitsInByte = 8 - (*bitp & 7);
    for (i = 0; i < n_vals; i++) {
        /* read at least enough bits (byte by byte) from input */
        long bitsToRead = bitsPerValue;
        long ret = 0;
        while (bitsToRead > 0) {
            ret <<= 8;
            /*   ret += p[pi];         */
            /*   ECCODES_ASSERT( (ret & p[pi]) == 0 ); */
            ret = ret | p[pi];
            pi++;
            bitsToRead -= usefulBitsInByte;
            usefulBitsInByte = 8;
        }
        *bitp += bitsPerValue;
        /*fprintf(stderr, "%d %d %d %d %d\n", bitsPerValue, *bitp, pi, ret, bitsToRead);*/
        /* bitsToRead might now be negative (too many bits read) */
        /* remove those which are too much */
        ret >>= -1 * bitsToRead;
        /* remove leading bits (from previous value) */
        ret &= mask;
        val[i] = ret;

        usefulBitsInByte = -1 * bitsToRead; /* prepare for next round */
        if (usefulBitsInByte > 0) {
            pi--; /* reread the current byte */
        }
        else {
            usefulBitsInByte = 8; /* start with next full byte */
        }
    }
    return 0;
}

/**
 * decode an array of n_vals values from an octet-bitstream to double-representation
 *
 * @param p input bitstream, for technical reasons put into octets
 * @param bitp current position in the bitstream
 * @param bitsPerValue number of bits needed to build a number (e.g. 8=byte, 16=short, 32=int, but also other sizes allowed)
 * @param n_vals number of values to decode
 * @param val output, values encoded as 32/64bit numbers
 */
// int grib_decode_double_array(const unsigned char* p, long* bitp, long bitsPerValue,
//                              double reference_value, double s, double d,
//                              size_t n_vals, double* val)
//{
//     long i               = 0;
//     unsigned long lvalue = 0;
//     double x;

// #if OLD_REF_CODE
//     [> slow reference code <]
//     int j=0;
//     for(i=0;i < n_vals;i++) {
//         lvalue=0;
//         for(j=0; j< bitsPerValue;j++){
//             lvalue <<= 1;
//             if(grib_get_bit( p, *bitp)) lvalue += 1;
//             *bitp += 1;
//         }
//         x=((lvalue*s)+reference_value)*d;
//         val[i] = (double)x;
//     }
// #endif
//     if (bitsPerValue % 8 == 0) {
//         [> See ECC-386 <]
//         int bc;
//         int l    = bitsPerValue / 8;
//         size_t o = 0;

//        for (i = 0; i < n_vals; i++) {
//            lvalue = 0;
//            lvalue <<= 8;
//            lvalue |= p[o++];

//            for (bc = 1; bc < l; bc++) {
//                lvalue <<= 8;
//                lvalue |= p[o++];
//            }
//            x      = ((lvalue * s) + reference_value) * d;
//            val[i] = (double)x;
//            [>  *bitp += bitsPerValue * n_vals; <]
//        }
//    }
//    else {
//        unsigned long mask = BIT_MASK1(bitsPerValue);

//        [> pi: position of bitp in p[]. >>3 == /8 <]
//        long pi = *bitp / 8;
//        [> some bits might of the current byte at pi might be used <]
//        [> by the previous number usefulBitsInByte gives remaining unused bits <]
//        [> number of useful bits in current byte <]
//        int usefulBitsInByte = 8 - (*bitp & 7);
//        for (i = 0; i < n_vals; i++) {
//            [> value read as long <]
//            long bitsToRead = 0;
//            lvalue          = 0;
//            bitsToRead      = bitsPerValue;
//            [> read one byte after the other to lvalue until >= bitsPerValue are read <]
//            while (bitsToRead > 0) {
//                lvalue <<= 8;
//                lvalue += p[pi];
//                pi++;
//                bitsToRead -= usefulBitsInByte;
//                usefulBitsInByte = 8;
//            }
//            *bitp += bitsPerValue;
//            [> bitsToRead is now <= 0, remove the last bits <]
//            lvalue >>= -1 * bitsToRead;
//            [> set leading bits to 0 - removing bits used for previous number <]
//            lvalue &= mask;

//            usefulBitsInByte = -1 * bitsToRead; [> prepare for next round <]
//            if (usefulBitsInByte > 0) {
//                pi--; [> reread the current byte <]
//            }
//            else {
//                usefulBitsInByte = 8; [> start with next full byte <]
//            }
//            [> scaling and move value to output <]
//            x      = ((lvalue * s) + reference_value) * d;
//            val[i] = (double)x;
//        }
//    }
//    return 0;
//}

int grib_decode_double_array_complex(const unsigned char* /*p*/, long* /*bitp*/, long /*nbits*/, double /*reference_value*/, double /*s*/, double* /*d*/, size_t /*size*/, double* /*val*/)
{
    return GRIB_NOT_IMPLEMENTED;
}

#if 0
int grib_encode_long_array(size_t n_vals, const long* val, long bits_per_value, unsigned char* p, long* off)
{
    size_t i                   = 0;
    unsigned long unsigned_val = 0;
    unsigned char* encoded     = p;
    if (bits_per_value % 8) {
        for (i = 0; i < n_vals; i++) {
            unsigned_val = val[i];
            grib_encode_unsigned_longb(encoded, unsigned_val, off, bits_per_value);
        }
    }
    else {
        for (i = 0; i < n_vals; i++) {
            int blen     = 0;
            blen         = bits_per_value;
            unsigned_val = val[i];
            while (blen >= 8) {
                blen -= 8;
                *encoded = (unsigned_val >> blen);
                encoded++;
                *off += 8;
            }
        }
    }
    return GRIB_SUCCESS;
}
#endif

/* One value at a time: for any number of bits per value, and for values out of range */
static int encode_double_array_values(size_t n_vals, const double* val, long bits_per_value, double reference_value, double d, double divisor, unsigned char* p, long* off)
{
    size_t i = 0;
    unsigned long unsigned_val = 0;
    unsigned char* encoded = p;
    double x;
    if (bits_per_value % 8) {
        for (i = 0; i < n_vals; i++) {
            x = (((val[i] * d) - reference_value) * divisor) + 0.5;
            unsigned_val = (unsigned long)x;
            grib_encode_unsigned_longb(encoded, unsigned_val, off, bits_per_value);
        }
    }
    else {
        for (i = 0; i < n_vals; i++) {
            int blen = 0;
            blen = bits_per_value;
            x = ((((val[i] * d) - reference_value) * divisor) + 0.5);
            unsigned_val = (unsigned long)x;
            while (blen >= 8) {
                blen -= 8;
                *encoded = (unsigned_val >> blen);
                encoded++;
                *off += 8;
            }
        }
    }
    return GRIB_SUCCESS;
}

int grib_encode_double_array(size_t n_vals, const double* val, long bits_per_value, double reference_value, double d, double divisor, unsigned char* p, long* off)
{
    if (bits_per_value < 1 || bits_per_value > 31 || n_vals == 0)
        return encode_double_array_values(n_vals, val, bits_per_value, reference_value, d, divisor, p, off);

    constexpr size_t block = 256;
    int codes[block];
    const int nbits = (int)bits_per_value;
    const double limit = (double)(1UL << nbits);

    /* Whole bytes are always written from the start of p */
    const long start = bits_per_value % 8 ? *off : 0;
    eccodes::bits::Writer writer(p, start);

    for (size_t i = 0; i < n_vals; i += block) {
        const size_t n = n_vals - i < block ? n_vals - i : block;
        int out_of_range = 0;
        /* int instead of long: the compiler can vectorise this loop */
        for (size_t j = 0; j < n; j++) {
            const double x = (((val[i + j] * d) - reference_value) * divisor) + 0.5;
            const bool valid = x > -1 && x < limit; /* false for NaN */
            out_of_range |= !valid;
            codes[j] = valid ? (int)x : 0;
        }
        if (out_of_range) {
            /* Same results and messages as with one value at a time */
            writer.flush();
            long pos = start + (long)i * bits_per_value;
            unsigned char* q = bits_per_value % 8 ? p : p + pos / 8;
            encode_double_array_values(n_vals - i, val + i, bits_per_value, reference_value, d, divisor, q, &pos);
            *off += (long)n_vals * bits_per_value;
            return GRIB_SUCCESS;
        }
        for (size_t j = 0; j < n; j++)
            writer.put((uint32_t)codes[j], nbits);
    }
    writer.flush();
    *off += (long)n_vals * bits_per_value;
    return GRIB_SUCCESS;
}

int grib_encode_double_array_complex(size_t /*n_vals*/, double* /*val*/, long /*nbits*/, double /*reference_value*/,
                                     double* /*scal*/, double /*d*/, double /*divisor*/, unsigned char* /*p*/, long* /*bitp*/)
{
    return GRIB_NOT_IMPLEMENTED;
}
