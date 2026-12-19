/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

/*
 * Repository: metkit (https://github.com/ecmwf/metkit)
 *
 * metkit is a C++ library that wraps the ecCodes C API. Replicated files and the
 * aspects of ecCodes they depend on (paths relative to the repo root):
 *
 *  - src/metkit/codes/api/CodesAPI.cc (ConcreteCodesHandle):
 *      codes_get_long/double/string, codes_get_long_array/double_array/string_array,
 *      codes_get_bytes, codes_get_size, codes_get_length, codes_get_native_type,
 *      codes_set_long/double/string, codes_set_missing, codes_is_missing,
 *      codes_is_defined, codes_handle_clone, codes_get_message,
 *      codes_get_message_copy, codes_handle_new_from_message(_copy),
 *      codes_grib_handle_new_from_samples, codes_grib_handle_new_from_file,
 *      codes_bufr_handle_new_from_file, codes_get_error_message,
 *      GRIB_WRONG_LENGTH / GRIB_NOT_FOUND error-code handling (throwOnError)
 *      KeysIterator: codes_keys_iterator_new (namespace "mars"),
 *      codes_keys_iterator_next/get_name/get_long/get_double/get_string/get_bytes,
 *      CODES_KEYS_ITERATOR_ALL_KEYS flags.
 *  - src/metkit/codes/GRIBDecoder.cc (getMetadata): iterates the "mars" namespace,
 *      skips keys whose name starts with '_' and non-scalar keys (size != 1),
 *      special-cases "levelist" (get as double, integral -> long).
 *  - src/metkit/codes/BUFRDecoder.cc (getMetadata): handle from message, h->set("unpack",1)
 *      (codes_set_string), skip "subsetNumber" and non-scalar keys.
 *  - src/metkit/codes/CodesSplitter.cc / CodesAPI.cc codesHandleFromStream:
 *      codes_handle_new_from_stream with a read callback; GRIB_WRONG_LENGTH for a
 *      truncated GRIB message (CodesSplitter::next catches CodesWrongLength).
 *  - src/metkit/pointdb/GribFieldInfo.cc (GribFieldInfo::read): reads binaryScaleFactor,
 *      decimalScaleFactor, bitsPerValue, referenceValue, offsetBeforeData,
 *      numberOfDataPoints, numberOfValues, sphericalHarmonics, bitmapPresent,
 *      offsetBeforeBitmap (only if bitmapPresent), md5GridSection (geography hash).
 *  - src/metkit/codes/api/GeoIterator.h: codes_grib_iterator_new/next/delete,
 *      lat/lon of every grid point.
 *
 * Data: ${data_dir}/gen_bitmap.grib (GRIB1, bitmapPresent=1: numberOfValues=4,
 * numberOfDataPoints=5969, bitsPerValue=4, binaryScaleFactor=-2, referenceValue=2.51552,
 * offsetBeforeData=833, offsetBeforeBitmap=74, md5GridSection=f98343a5...6e54) and
 * ${data_dir}/bufr/207003.bufr (edition 3, 2 subsets, typical date 2012-11-02 00h,
 * lat 4.96669/5.05004, lon 24.5414/24.3926). Samples regular_ll_pl_grib2 (mars
 * namespace date=20070323 time=1200 step=0 levelist=1000 levtype=pl param=130).
 * Not replicated: codes_set_force_float_array (mars2grib resize paths) and the
 * commented-out "skipExtraKeyAttributes" performance hint in BUFRDecoder.cc.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

/* memcmp-free byte comparison: keeps the binary free of ld.so memcmp
   redirections so valgrind can run on hosts without libc debuginfo. */
static int bytes_equal(const void* a, const void* b, size_t n)
{
    const unsigned char* x = (const unsigned char*)a;
    const unsigned char* y = (const unsigned char*)b;
    size_t i;
    for (i = 0; i < n; ++i)
        if (x[i] != y[i])
            return 0;
    return 1;
}

/* Read a whole file into a malloc'ed buffer (metkit reads files/streams of messages). */
static unsigned char* read_file(const char* path, size_t* plen)
{
    FILE* f = fopen(path, "rb");
    size_t cap = 1 << 16, len = 0;
    unsigned char* buf;
    if (!f)
        return NULL;
    buf = (unsigned char*)malloc(cap);
    for (;;) {
        size_t n;
        if (len == cap) {
            cap *= 2;
            buf = (unsigned char*)realloc(buf, cap);
        }
        n = fread(buf + len, 1, cap - len, f);
        if (n == 0)
            break;
        len += n;
    }
    fclose(f);
    *plen = len;
    return buf;
}

/* Context passed to the read callback of codes_handle_new_from_stream
   (replicates CodesAPI.cc codesHandleFromStream readCallBack). */
typedef struct stream_ctx_s
{
    const unsigned char* buf;
    size_t size;   /* bytes actually available */
    size_t offset; /* current read position */
} stream_ctx;

static long stream_read(void* data, void* buffer, long len)
{
    stream_ctx* ctx = (stream_ctx*)data;
    long avail;
    if (len <= 0)
        return 0;
    avail = (long)(ctx->size - ctx->offset);
    if (avail <= 0)
        return 0;
    if (len > avail)
        len = avail;
    memcpy(buffer, ctx->buf + ctx->offset, (size_t)len);
    ctx->offset += (size_t)len;
    return len;
}

int main(int argc, char** argv)
{
    const char* datadir = (argc > 1) ? argv[1] : ".";
    char path[4096];
    (void)snprintf(path, sizeof(path), "%s/gen_bitmap.grib", datadir);

    /* metkit prints/uses the ecCodes version (LibEccodes.cc: codes_get_api_version,
       codes_get_package_name, codes_get_build_date). */
    CHECK(strlen(codes_get_package_name()) > 0);
    CHECK(strlen(codes_get_build_date()) > 0);

    /* ---- GribFieldInfo::read on a bitmap field (pointdb/GribFieldInfo.cc) ---- */
    {
        size_t flen = 0;
        unsigned char* fbuf;
        codes_handle* h;
        long bitmapPresent, offsetBeforeBitmap = -1;
        long binaryScaleFactor, decimalScaleFactor, bitsPerValue, offsetBeforeData;
        long numberOfDataPoints, numberOfValues, sphericalHarmonics;
        double referenceValue;
        char md5[64];
        size_t md5len = sizeof(md5);

        /* CodesAPI.cc codesHandleFromFile/codesHandleFromMessageCopy:
           read bytes, create handle from the message copy. */
        fbuf = read_file(path, &flen);
        CHECK(fbuf != NULL && flen > 0);
        h = codes_handle_new_from_message_copy(NULL, fbuf, flen);
        CHECK(h != NULL);
        free(fbuf);

        CHECK_EQ(codes_get_long(h, "bitmapPresent", &bitmapPresent), 0);
        CHECK_EQ(bitmapPresent, 1);
        /* These keys exist in every GRIB1/GRIB2 message; GribFieldInfo always reads them. */
        CHECK_EQ(codes_get_long(h, "binaryScaleFactor", &binaryScaleFactor), 0);
        CHECK_EQ(codes_get_long(h, "decimalScaleFactor", &decimalScaleFactor), 0);
        CHECK_EQ(codes_get_long(h, "bitsPerValue", &bitsPerValue), 0);
        CHECK_EQ(codes_get_double(h, "referenceValue", &referenceValue), 0);
        CHECK_EQ(codes_get_long(h, "offsetBeforeData", &offsetBeforeData), 0);
        CHECK_EQ(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints), 0);
        CHECK_EQ(codes_get_long(h, "numberOfValues", &numberOfValues), 0);
        CHECK_EQ(codes_get_long(h, "sphericalHarmonics", &sphericalHarmonics), 0);
        CHECK_EQ(binaryScaleFactor, -2);
        CHECK_EQ(decimalScaleFactor, 0);
        CHECK_EQ(bitsPerValue, 4);
        CHECK_CLOSE(referenceValue, 2.51552, 1e-5);
        CHECK_EQ(offsetBeforeData, 833);
        CHECK_EQ(numberOfDataPoints, 5969);
        CHECK_EQ(numberOfValues, 4);
        CHECK_EQ(sphericalHarmonics, 0);
        /* GribFieldInfo reads offsetBeforeBitmap only when bitmapPresent != 0. */
        CHECK_EQ(codes_get_long(h, "offsetBeforeBitmap", &offsetBeforeBitmap), 0);
        CHECK_EQ(offsetBeforeBitmap, 74);
        /* geographyHash_ = h.getString("md5GridSection") */
        CHECK_EQ(codes_get_string(h, "md5GridSection", md5, &md5len), 0);
        CHECK(strcmp(md5, "f98343a5a0cfa39f49910b45119b6e54") == 0);
        codes_handle_delete(h);
    }

    /* ---- GRIB sample: CodesAPI.cc codesHandleFromSample(Product::GRIB) ---- */
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_pl_grib2");
        codes_handle* clone;
        size_t vsize = 0, datalen = 0;
        const void* data = NULL;
        long step, paramId, Ni, numberOfDataPoints;
        double latFirst;
        char sval[64];
        size_t slen = sizeof(sval);
        int ktype, err = 0, err2 = 0;
        double gval = 0; /* grid point value (unused by GeoIterator.h) */
        CHECK(h != NULL);

        /* ConcreteCodesHandle::get()/type(): codes_get_native_type picks the getter. */
        CHECK_EQ(codes_get_native_type(h, "Ni", &ktype), 0);
        CHECK_EQ(ktype, CODES_TYPE_LONG);
        CHECK_EQ(codes_get_native_type(h, "latitudeOfFirstGridPointInDegrees", &ktype), 0);
        CHECK_EQ(ktype, CODES_TYPE_DOUBLE);
        CHECK_EQ(codes_get_native_type(h, "gridType", &ktype), 0);
        CHECK_EQ(ktype, CODES_TYPE_STRING);
        CHECK_EQ(codes_get_long(h, "Ni", &Ni), 0);
        CHECK(Ni > 0);
        CHECK_EQ(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &latFirst), 0);
        CHECK(latFirst >= 0.0 && latFirst <= 90.0);
        CHECK_EQ(codes_get_string(h, "gridType", sval, &slen), 0);
        CHECK(strcmp(sval, "regular_ll") == 0);
        CHECK_EQ(codes_get_long(h, "paramId", &paramId), 0);
        CHECK_EQ(paramId, 130);
        /* size("values") == numberOfDataPoints (GRIBDecoder skips non-scalar keys) */
        CHECK_EQ(codes_get_size(h, "values", &vsize), 0);
        CHECK_EQ(codes_get_long(h, "numberOfDataPoints", &numberOfDataPoints), 0);
        CHECK_EQ(vsize, numberOfDataPoints);

        /* GRIBDecoder::getMetadata: iterate namespace "mars", skip '_'-keys,
           skip keys with size != 1, read values via the keys iterator. */
        {
            codes_keys_iterator* ki = codes_keys_iterator_new(h, 0, "mars");
            long seen_date = 0, seen_time = 0, seen_step = 0, seen_levelist = 0;
            long seen_levtype = 0, seen_param = 0, nkeys = 0, nprefixed = 0;
            CHECK(ki != NULL);
            while (codes_keys_iterator_next(ki)) {
                const char* name = codes_keys_iterator_get_name(ki);
                size_t ksize = 0;
                char val[64];
                size_t vlen = sizeof(val);
                ++nkeys;
                if (name[0] == '_') { /* GRIBDecoder: skip silly underscores */
                    ++nprefixed;
                    continue;
                }
                CHECK_EQ(codes_get_size(h, name, &ksize), 0);
                if (ksize != 1)
                    continue; /* GRIBDecoder skips non-scalar keys */
                CHECK_EQ(codes_keys_iterator_get_string(ki, val, &vlen), 0);
                if (strcmp(name, "date") == 0) {
                    CHECK(strcmp(val, "20070323") == 0);
                    seen_date = 1;
                }
                else if (strcmp(name, "time") == 0) {
                    CHECK(strcmp(val, "1200") == 0);
                    seen_time = 1;
                }
                else if (strcmp(name, "step") == 0) {
                    CHECK(strcmp(val, "0") == 0);
                    seen_step = 1;
                }
                else if (strcmp(name, "levtype") == 0) {
                    CHECK(strcmp(val, "pl") == 0);
                    seen_levtype = 1;
                }
                else if (strcmp(name, "param") == 0) {
                    CHECK(strcmp(val, "130") == 0);
                    seen_param = 1;
                }
                else if (strcmp(name, "levelist") == 0) {
                    /* GRIBDecoder: levelist read as double, integral -> long.
                       KeyIterator.cc passes a size (must be non-NULL). */
                    double dlev;
                    size_t dsize = 1;
                    CHECK_EQ(codes_keys_iterator_get_double(ki, &dlev, &dsize), 0);
                    CHECK_CLOSE(dlev, 1000.0, 1e-9);
                    seen_levelist = 1;
                }
            }
            codes_keys_iterator_delete(ki);
            CHECK_EQ(seen_date, 1);
            CHECK_EQ(seen_time, 1);
            CHECK_EQ(seen_step, 1);
            CHECK_EQ(seen_levtype, 1);
            CHECK_EQ(seen_param, 1);
            CHECK_EQ(seen_levelist, 1);
            CHECK_EQ(nprefixed, 0); /* no '_' keys in the mars namespace */
            CHECK(nkeys >= 6);
        }

        /* ---- GeoIterator.h: codes_grib_iterator_new over all grid points ---- */
        {
            codes_iterator* gi = codes_grib_iterator_new(h, 0, &err);
            CHECK_EQ(err, 0);
            long npts = 0;
            double lat, lon, latFirst2 = 999, lonFirst2 = 999, latLast = 999, lonLast = 999;
            double latLo, latHi, lonLo, lonHi;
            CHECK(gi != NULL);
            while (codes_grib_iterator_next(gi, &lat, &lon, &gval)) {
                if (npts == 0) {
                    latFirst2 = lat;
                    lonFirst2 = lon;
                }
                latLast = lat;
                lonLast = lon;
                CHECK(lat >= -90.0 && lat <= 90.0); /* GeoIterator lat/lon bounds */
                CHECK(lon >= -180.0 && lon <= 360.0);
                ++npts;
            }
            CHECK_EQ(codes_grib_iterator_delete(gi), 0);
            CHECK_EQ(npts, numberOfDataPoints); /* iterator covers the whole grid */
            CHECK_EQ(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &latLo), 0);
            CHECK_EQ(codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &lonLo), 0);
            CHECK_EQ(codes_get_double(h, "latitudeOfLastGridPointInDegrees", &latHi), 0);
            CHECK_EQ(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &lonHi), 0);
            CHECK_CLOSE(latFirst2, latLo, 1e-6);
            CHECK_CLOSE(lonFirst2, lonLo, 1e-6);
            CHECK_CLOSE(latLast, latHi, 1e-6);
            CHECK_CLOSE(lonLast, lonHi, 1e-6);
        }

        /* ---- clone: CodesAPI.cc ConcreteCodesHandle::clone -> codes_handle_clone;
           handles are independent (set on clone must not affect the original) ---- */
        {
            char md5a[64], md5b[64];
            size_t len1 = sizeof(md5a), len2 = sizeof(md5b);
            long step2;
            clone = codes_handle_clone(h);
            CHECK(clone != NULL);
            CHECK_EQ(codes_get_string(h, "md5GridSection", md5a, &len1), 0);
            CHECK_EQ(codes_get_string(clone, "md5GridSection", md5b, &len2), 0);
            CHECK_EQ(len1, len2);
            CHECK(bytes_equal(md5a, md5b, len1));
            CHECK_EQ(codes_set_long(clone, "step", 12), 0);
            CHECK_EQ(codes_get_long(clone, "step", &step2), 0);
            CHECK_EQ(step2, 12);
            CHECK_EQ(codes_get_long(h, "step", &step), 0);
            CHECK_EQ(step, 0); /* original untouched */
            /* mars2grib dictionary setMissing (e.g. removeNumber.h: "number",
               probabilityEncoding.h: "scaleFactorOfLowerLimit") -> codes_set_missing
               + codes_is_missing. Those keys need EPS/probability templates, so the
               optional earth-shape key of this sample stands in for the mechanism. */
            CHECK_EQ(codes_set_missing(clone, "scaleFactorOfRadiusOfSphericalEarth"), 0);
            CHECK_EQ(codes_is_missing(clone, "scaleFactorOfRadiusOfSphericalEarth", &err2), 1);
            codes_handle_delete(clone);
        }

        /* ---- ConcreteCodesHandle::set(key, long/double/string) ---- */
        CHECK_EQ(codes_set_long(h, "step", 24), 0);
        CHECK_EQ(codes_get_long(h, "step", &step), 0);
        CHECK_EQ(step, 24);
        CHECK_EQ(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 33.5), 0);
        CHECK_EQ(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &latFirst), 0);
        CHECK_CLOSE(latFirst, 33.5, 1e-12);
        {
            size_t ilen = strlen("instant");
            CHECK_EQ(codes_set_string(h, "stepType", "instant", &ilen), 0);
        }
        CHECK_EQ(codes_get_string(h, "stepType", sval, &slen), 0);
        CHECK(strcmp(sval, "instant") == 0);

        /* ---- roundtrip: CodesAPI.cc messageData()/copyInto() + codesHandleFromFile ---- */
        CHECK_EQ(codes_get_message(h, &data, &datalen), 0);
        CHECK(datalen > 0);
        {
            unsigned char* copybuf = (unsigned char*)malloc(datalen);
            size_t copysize = datalen;
            FILE* f;
            codes_handle* reread;
            long step3, levelist3;
            CHECK(copybuf != NULL);
            /* ConcreteCodesHandle::copyInto -> codes_get_message_copy */
            CHECK_EQ(codes_get_message_copy(h, copybuf, &copysize), 0);
            CHECK_EQ(copysize, datalen);
            CHECK(bytes_equal(copybuf, data, datalen));
            /* write raw message (metkit writes messages into files/requests) */
            f = fopen("metkit_tmp.grib", "wb");
            CHECK(f != NULL);
            CHECK_EQ((long)fwrite(data, 1, datalen, f), (long)datalen);
            fclose(f);
            /* codesHandleFromFile(Product::GRIB) -> codes_grib_handle_new_from_file */
            f = fopen("metkit_tmp.grib", "rb");
            CHECK(f != NULL);
            reread = codes_grib_handle_new_from_file(NULL, f, &err);
            CHECK_EQ(err, 0);
            CHECK(reread != NULL);
            CHECK_EQ(codes_get_long(reread, "step", &step3), 0);
            CHECK_EQ(step3, 24);
            CHECK_EQ(codes_get_long(reread, "levelist", &levelist3), 0);
            CHECK_EQ(levelist3, 1000);
            codes_handle_delete(reread);
            fclose(f);
            CHECK(remove("metkit_tmp.grib") == 0);
            free(copybuf);
        }

        /* ---- error handling: CodesAPI.cc throwOnError / has() / error messages ---- */
        {
            long v;
            const char* msg;
            int e = 0;
            /* metkit checks existence with codes_is_defined before getting */
            CHECK_EQ(codes_is_defined(h, "step"), 1);
            CHECK_EQ(codes_is_defined(h, "metkitNoKey"), 0);
            /* getting an undefined key must fail with GRIB_NOT_FOUND (-10) */
            CHECK_EQ(codes_get_long(h, "metkitNoKey", &v), GRIB_NOT_FOUND);
            msg = codes_get_error_message(GRIB_NOT_FOUND);
            CHECK(msg != NULL && strstr(msg, "ot found") != NULL);
            /* CodesSplitter maps GRIB_WRONG_LENGTH (-23) to CodesWrongLength */
            msg = codes_get_error_message(GRIB_WRONG_LENGTH);
            CHECK(msg != NULL && strlen(msg) > 0);
            (void)e;
        }

        /* ---- BUFRDecoder::getMetadata: handle from message, unpack, lat/lon ---- */
        {
            size_t blen = 0;
            unsigned char* bbuf;
            codes_handle* bh;
            long nsubsets, tyear, tmonth, tday, thour;
            size_t lsize = 0, ysize = 0, ilen = 0;
            double latv[8] = { 0 }, lonv[8] = { 0 };
            long yearv[8] = { 0 };
            CHECK(snprintf(path, sizeof(path), "%s/bufr/207003.bufr", datadir) > 0);
            bbuf = read_file(path, &blen);
            CHECK(bbuf != NULL && blen > 0);
            /* BUFRDecoder uses codesHandleFromMessage: codes_handle_new_from_message
               auto-detects BUFR (CodesSplitter::match accepts "BUFR" magic). */
            bh = codes_handle_new_from_message(NULL, bbuf, blen);
            CHECK(bh != NULL);
            /* NOTE: codes_handle_new_from_message does NOT copy the buffer (unlike
               _copy); the buffer must stay alive for the handle's lifetime - metkit
               keeps the eckit message alive too. Freed after codes_handle_delete. */
            /* header scalars are read before unpacking */
            CHECK_EQ(codes_get_long(bh, "numberOfSubsets", &nsubsets), 0);
            CHECK_EQ(nsubsets, 2);
            CHECK_EQ(codes_get_long(bh, "typicalYear", &tyear), 0);
            CHECK_EQ(codes_get_long(bh, "typicalMonth", &tmonth), 0);
            CHECK_EQ(codes_get_long(bh, "typicalDay", &tday), 0);
            CHECK_EQ(codes_get_long(bh, "typicalHour", &thour), 0);
            CHECK_EQ(tyear, 2012);
            CHECK_EQ(tmonth, 11);
            CHECK_EQ(tday, 2);
            CHECK_EQ(thour, 0);
            /* h->set("unpack", 1) is CodesAPI.cc set(key, string) -> codes_set_string */
            ilen = strlen("1");
            CHECK_EQ(codes_set_string(bh, "unpack", "1", &ilen), 0);
            /* data values are arrays of numberOfSubsets entries */
            CHECK_EQ(codes_get_size(bh, "latitude", &lsize), 0);
            CHECK_EQ(lsize, nsubsets);
            CHECK_EQ(codes_get_double_array(bh, "latitude", latv, &lsize), 0);
            CHECK_EQ(codes_get_double_array(bh, "longitude", lonv, &lsize), 0);
            CHECK_CLOSE(latv[0], 4.96669, 1e-4);
            CHECK_CLOSE(latv[1], 5.05004, 1e-4);
            CHECK_CLOSE(lonv[0], 24.5414, 1e-4);
            CHECK_CLOSE(lonv[1], 24.3926, 1e-4);
            /* Constant data values collapse to size 1 (BUFR convention); metkit
               gathers size==1 keys as scalars. */
            CHECK_EQ(codes_get_size(bh, "year", &ysize), 0);
            CHECK(ysize == 1 || ysize == 2);
            CHECK_EQ(codes_get_long_array(bh, "year", yearv, &ysize), 0);
            CHECK_EQ(yearv[0], 2012);
            if (ysize == 2)
                CHECK_EQ(yearv[1], 2012);
            codes_handle_delete(bh);
            free(bbuf);
        }

        /* ---- CodesSplitter: codes_handle_new_from_stream with read callback ---- */
        {
            stream_ctx ctx;
            codes_handle* sh;
            int serr = 0;
            size_t flen = 0;
            unsigned char* fbuf;
            CHECK(snprintf(path, sizeof(path), "%s/gen_bitmap.grib", datadir) > 0);
            fbuf = read_file(path, &flen);
            CHECK(fbuf != NULL && flen > 0);
            /* full message through the stream: succeeds */
            ctx.buf = fbuf;
            ctx.size = flen;
            ctx.offset = 0;
            sh = codes_handle_new_from_stream(NULL, &ctx, stream_read, &serr);
            CHECK_EQ(serr, 0);
            CHECK(sh != NULL);
            codes_handle_delete(sh);
            /* truncated stream: callback short-reads at EOF -> GRIB_IO_PROBLEM */
            ctx.size = flen - 10;
            ctx.offset = 0;
            sh = codes_handle_new_from_stream(NULL, &ctx, stream_read, &serr);
            CHECK_EQ(serr, GRIB_IO_PROBLEM);
            if (sh)
                codes_handle_delete(sh);
            /* declared length satisfiable but final "7777" missing ->
               GRIB_WRONG_LENGTH (-23): CodesSplitter::next catches this as
               CodesWrongLength and skips 4 bytes to resync. */
            {
                unsigned char* bad = (unsigned char*)malloc(flen);
                CHECK(bad != NULL);
                memcpy(bad, fbuf, flen);
                bad[flen - 4] = 'X';
                bad[flen - 3] = 'X';
                bad[flen - 2] = 'X';
                bad[flen - 1] = 'X';
                ctx.buf = bad;
                ctx.size = flen;
                ctx.offset = 0;
                sh = codes_handle_new_from_stream(NULL, &ctx, stream_read, &serr);
                CHECK_EQ(serr, GRIB_WRONG_LENGTH);
                if (sh)
                    codes_handle_delete(sh);
                free(bad);
            }
            free(fbuf);
        }

        codes_handle_delete(h);
    }

    return 0;
}
