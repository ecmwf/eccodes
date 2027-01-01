/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

/* Reading and writing of big-endian bit streams, several bytes at a time */

namespace eccodes::bits
{

inline uint64_t load_be64(const unsigned char* p)
{
#if defined(__GNUC__) && defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint64_t w;
    memcpy(&w, p, 8);
    return __builtin_bswap64(w);
#else
    uint64_t w = 0;
    for (int i = 0; i < 8; i++)
        w = (w << 8) | p[i];
    return w;
#endif
}

inline void store_be32(unsigned char* p, uint32_t w)
{
#if defined(__GNUC__) && defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    w = __builtin_bswap32(w);
    memcpy(p, &w, 4);
#else
    p[0] = (unsigned char)(w >> 24);
    p[1] = (unsigned char)(w >> 16);
    p[2] = (unsigned char)(w >> 8);
    p[3] = (unsigned char)w;
#endif
}

/* Appends values of at most 32 bits. Bits before the start and after the end are kept,
 * and no byte outside of the stream is accessed */
class Writer
{
public:
    Writer(unsigned char* p, long bitp) :
        p_(p + bitp / 8), count_((int)(bitp & 7))
    {
        if (count_ > 0) word_ = *p_ >> (8 - count_);
    }

    /* v < 2^nbits */
    void put(uint32_t v, int nbits)
    {
        word_ = (word_ << nbits) | v;
        count_ += nbits;
        if (count_ >= 32) {
            count_ -= 32;
            store_be32(p_, (uint32_t)(word_ >> count_));
            p_ += 4;
        }
    }

    void flush()
    {
        while (count_ >= 8) {
            count_ -= 8;
            *p_++ = (unsigned char)(word_ >> count_);
        }
        if (count_ > 0) {
            const int rest = 8 - count_;
            *p_ = (unsigned char)((word_ << rest) | (*p_ & ((1u << rest) - 1)));
            count_ = 0;
        }
    }

private:
    unsigned char* p_;
    uint64_t word_ = 0;
    int count_; /* number of bits of word_ not written yet */
};

/* A value is read from the 8 bytes which start with its first bit: 57 bits at most */
constexpr long max_bits_word = 57;

inline uint64_t get(const unsigned char* p, long bitp, int nbits)
{
    return (load_be64(p + (bitp >> 3)) << (bitp & 7)) >> (64 - nbits);
}

/* How many of n values of nbits bits (1 to max_bits_word) can be read with get()
 * without any access after the last byte of these values */
inline size_t readable(long bitp, long nbits, size_t n)
{
    const long last = ((bitp + (long)n * nbits + 7) / 8 - 8) * 8 + 7 - bitp;
    if (last < 0) return 0;
    const size_t count = (size_t)(last / nbits) + 1;
    return count < n ? count : n;
}

}  // namespace eccodes::bits
