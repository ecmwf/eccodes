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
 * Repository: gribjump (https://github.com/ecmwf/gribjump)
 *
 * Replicates the direct ecCodes C API usage of the gribjump C++ library. gribjump
 * reads GRIB metadata through metkit/eckit handles, but these are thin wrappers of
 * the same public ecCodes calls, which we use directly here.
 *
 * Call sites replicated (paths relative to the repo root):
 *  - src/gribjump/info/InfoExtractor.cc:145
 *      codes_extract_offsets_malloc(c, path, PRODUCT_GRIB, &offsets, &n, 1)
 *    followed by free(offsets); on error (scanCorrupted) it keeps going with its own
 *    "GRIB" pattern search => we check err != 0 for a truncated file.
 *  - src/gribjump/info/JumpInfo.cc:29-118 (JumpInfo ctor from a handle/message)
 *      keys: editionNumber, packingType, binaryScaleFactor, decimalScaleFactor,
 *      bitsPerValue, referenceValue, offsetBeforeData, offsetAfterData,
 *      numberOfDataPoints, numberOfValues, totalLength, md5GridSection, bitmapPresent,
 *      offsetBeforeBitmap (edition 1) / offsetBSection6+6 (edition 2) when bitmapPresent,
 *      and the *optional* sphericalHarmonics ("has"/catch-missing => codes_is_defined).
 *  - src/gribjump/info/InfoFactory.cc + src/gribjump/jumper/Jumper.cc:136
 *      sequential codes_handle_new_from_file over a file; a new handle per offset,
 *      totalLength/message offset used to jump to the next message; fields on the same
 *      grid are recognised through md5GridSection.
 *  - src/gribjump/tools/EccodesExtract.cc:57-61
 *      handle->set("missingValue", 9999) then getDoubleArray("values")
 *      => missing points must decode to 9999.
 *  - src/gribjump/compression/compressors/SimplePacking.cc:114, Ccsds.cc:68
 *      gribjump repacks values locally from referenceValue, binaryScaleFactor,
 *      decimalScaleFactor, bitsPerValue (codes_power copied from ecCodes), so the
 *      simple-packing relation value = (R + X*2^E)*10^-D with integer X must hold
 *      for the values ecCodes decodes.
 *  - tests/regressions/GJ-85/test_extremes.cc:42-96
 *      codes_get_message_offset + codes_get_size("values") + codes_get_double_array
 *      on successive messages read from one open FILE*.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <string>
#include <vector>

#include "apps_test.h"

/* Read one key set the way JumpInfo.cc does */
struct JumpInfo
{
    long editionNumber = -1;
    char packingType[128] = { 0 };
    long binaryScaleFactor = 0;
    long decimalScaleFactor = 0;
    long bitsPerValue = 0;
    double referenceValue = 0;
    long offsetBeforeData = 0;
    long offsetAfterData = 0;
    long numberOfDataPoints = 0;
    long numberOfValues = 0;
    long totalLength = 0;
    char md5GridSection[64] = { 0 };
    long bitmapPresent = 0;
    long offsetBeforeBitmap = 0;
    long sphericalHarmonics = 0;
};

static int get_jump_info(codes_handle* h, JumpInfo& info)
{
    /* JumpInfo.cc:29 editionNumber_ = h.getLong("editionNumber") */
    CHECK(codes_get_long(h, "editionNumber", &info.editionNumber) == CODES_SUCCESS);
    /* JumpInfo.cc:30 packingType_ = h.getString("packingType") */
    {
        size_t len = sizeof(info.packingType);
        CHECK(codes_get_string(h, "packingType", info.packingType, &len) == CODES_SUCCESS);
    }
    /* JumpInfo.cc:39-46 the numeric keys used by the local repacker */
    CHECK(codes_get_long(h, "binaryScaleFactor", &info.binaryScaleFactor) == CODES_SUCCESS);
    CHECK(codes_get_long(h, "decimalScaleFactor", &info.decimalScaleFactor) == CODES_SUCCESS);
    CHECK(codes_get_long(h, "bitsPerValue", &info.bitsPerValue) == CODES_SUCCESS);
    CHECK(codes_get_double(h, "referenceValue", &info.referenceValue) == CODES_SUCCESS);
    CHECK(codes_get_long(h, "offsetBeforeData", &info.offsetBeforeData) == CODES_SUCCESS);
    CHECK(codes_get_long(h, "offsetAfterData", &info.offsetAfterData) == CODES_SUCCESS);
    CHECK(codes_get_long(h, "numberOfDataPoints", &info.numberOfDataPoints) == CODES_SUCCESS);
    CHECK(codes_get_long(h, "numberOfValues", &info.numberOfValues) == CODES_SUCCESS);
    CHECK(codes_get_long(h, "totalLength", &info.totalLength) == CODES_SUCCESS);
    /* JumpInfo.cc:47-48 md5GridSection_ = h.getString("md5GridSection") */
    {
        size_t len = sizeof(info.md5GridSection);
        CHECK(codes_get_string(h, "md5GridSection", info.md5GridSection, &len) == CODES_SUCCESS);
    }
    CHECK(codes_get_long(h, "bitmapPresent", &info.bitmapPresent) == CODES_SUCCESS);

    /* JumpInfo.cc:55-61: bitmap offset only when a bitmap is present;
       edition 1 -> offsetBeforeBitmap, edition 2 -> offsetBSection6 + 6 */
    if (info.bitmapPresent) {
        if (info.editionNumber == 1) {
            CHECK(codes_get_long(h, "offsetBeforeBitmap", &info.offsetBeforeBitmap) == CODES_SUCCESS);
        }
        else {
            long offsetBSection6 = 0;
            CHECK(codes_get_long(h, "offsetBSection6", &offsetBSection6) == CODES_SUCCESS);
            info.offsetBeforeBitmap = offsetBSection6 + 6;
        }
        CHECK(info.offsetBeforeBitmap > 0);
    }
    else {
        /* no bitmap: gribjump never asks for the bitmap offset */
        CHECK(codes_is_defined(h, "offsetBeforeBitmap") == 0);
    }

    /* JumpInfo.cc:104-111: sphericalHarmonics is optional (has()/caught exception) */
    if (codes_is_defined(h, "sphericalHarmonics")) {
        CHECK(codes_get_long(h, "sphericalHarmonics", &info.sphericalHarmonics) == CODES_SUCCESS);
    }
    else {
        info.sphericalHarmonics = 0;
    }
    return 0;
}

int main(int argc, char** argv)
{
    const char* data_dir = (argc > 1) ? argv[1] : ".";
    std::string dir = data_dir;
    char msg[1024];

    /* ---------------------------------------------------------------
     * Build the input: two GRIB2 messages on the same grid (values set
     * the way an FDB archive would hold them) plus one GRIB1 message,
     * in the current (scratch) directory.
     * --------------------------------------------------------------- */
    size_t n1 = 0; /* number of points of the edition 1 message, set below */

    /* gribjump's InfoFactory reads messages through ecCodes; the GRIB2 sample
     * provides a regular_ll lat/lon grid (16 x 31 = 496 points) */
    const size_t N2 = 496;
    double vals2[496];
    for (size_t i = 0; i < N2; i++)
        vals2[i] = 10.0 + 0.25 * (double)i;

    std::vector<unsigned char> m1, m2, m3;
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
        CHECK(h != NULL);
        CHECK(codes_set_long(h, "paramId", 130) == CODES_SUCCESS);
        size_t n = N2;
        CHECK(codes_set_double_array(h, "values", vals2, n) == CODES_SUCCESS);
        const void* b = NULL;
        size_t s = 0;
        CHECK(codes_get_message(h, &b, &s) == CODES_SUCCESS);
        m1.assign((unsigned char*)b, (unsigned char*)b + s);
        /* clone with another paramId, same grid => same md5GridSection (JumpInfo.cc:47) */
        codes_handle* h2 = codes_handle_clone(h);
        CHECK(h2 != NULL);
        CHECK(codes_set_long(h2, "paramId", 1) == CODES_SUCCESS);
        CHECK(codes_get_message(h2, &b, &s) == CODES_SUCCESS);
        m2.assign((unsigned char*)b, (unsigned char*)b + s);
        codes_handle_delete(h2);
        /* edition 1 message (gribjump supports both editions, JumpInfo.cc:31-35) */
        codes_handle* h1e = codes_grib_handle_new_from_samples(NULL, "GRIB1");
        CHECK(h1e != NULL);
        CHECK(codes_set_long(h1e, "paramId", 130) == CODES_SUCCESS);
        n1 = 0; /* the GRIB1 sample grid is 360 x 181 = 65160 points */
        CHECK(codes_get_size(h1e, "values", &n1) == CODES_SUCCESS);
        CHECK(n1 == 65160);
        std::vector<double> v1(n1);
        for (size_t i = 0; i < n1; i++)
            v1[i] = 10.0 + 0.25 * (double)i;
        CHECK(codes_set_double_array(h1e, "values", v1.data(), n1) == CODES_SUCCESS);
        CHECK(codes_get_message(h1e, &b, &s) == CODES_SUCCESS);
        m3.assign((unsigned char*)b, (unsigned char*)b + s);
        codes_handle_delete(h1e);
        codes_handle_delete(h);
    }

    FILE* f = fopen("gribjump_two.grib2", "wb");
    CHECK(f != NULL);
    CHECK(fwrite(m1.data(), 1, m1.size(), f) == m1.size());
    CHECK(fwrite(m2.data(), 1, m2.size(), f) == m2.size());
    CHECK(fclose(f) == 0);

    f = fopen("gribjump_one.grib1", "wb");
    CHECK(f != NULL);
    CHECK(fwrite(m3.data(), 1, m3.size(), f) == m3.size());
    CHECK(fclose(f) == 0);

    /* truncated copy: the last message starts with "GRIB" but has no "7777",
     * the corruption pattern described in scripts/corrupted_scan.sh */
    f = fopen("gribjump_trunc.grib2", "wb");
    CHECK(f != NULL);
    CHECK(fwrite(m1.data(), 1, m1.size(), f) == m1.size());
    CHECK(fwrite(m2.data(), 1, 60, f) == 60);
    CHECK(fclose(f) == 0);

    /* ---------------------------------------------------------------
     * InfoExtractor.cc:145 codes_extract_offsets_malloc(...)
     * --------------------------------------------------------------- */
    {
        off_t* offsets = NULL;
        int nmessages = 0;
        int err = codes_extract_offsets_malloc(NULL, "gribjump_two.grib2", PRODUCT_GRIB, &offsets, &nmessages, 1);
        CHECK(err == 0);
        /* Jumper.cc scans the file message by message using these offsets */
        CHECK(nmessages == 2);
        CHECK(offsets != NULL);
        CHECK(offsets[0] == 0);
        CHECK(offsets[1] == (off_t)m1.size());
        free(offsets);
    }
    { /* offsets of an edition 1 file (InfoExtractor is product agnostic) */
        off_t* offsets = NULL;
        int nmessages = 0;
        int err = codes_extract_offsets_malloc(NULL, "gribjump_one.grib1", PRODUCT_GRIB, &offsets, &nmessages, 1);
        CHECK(err == 0);
        CHECK(nmessages == 1);
        CHECK(offsets[0] == 0);
        free(offsets);
    }
    { /* corrupted file: ecCodes must report an error so that gribjump's
       * scanCorrupted fallback (InfoExtractor.cc:147-152) kicks in.
       * gribjump calls free(offsets) also in the error case. */
        off_t* offsets = NULL;
        int nmessages = 0;
        int err = codes_extract_offsets_malloc(NULL, "gribjump_trunc.grib2", PRODUCT_GRIB, &offsets, &nmessages, 1);
        CHECK(err != 0);
        free(offsets);
    }

    /* ---------------------------------------------------------------
     * Jumper / InfoFactory: sequential reads from one open FILE*,
     * JumpInfo keys, message offsets and values.
     * --------------------------------------------------------------- */
    {
        FILE* fp = fopen("gribjump_two.grib2", "rb");
        CHECK(fp != NULL);
        int error = 0;
        off_t expected_offset = 0;
        for (int i = 0; i < 2; i++) {
            codes_handle* h = codes_handle_new_from_file(NULL, fp, PRODUCT_GRIB, &error);
            CHECK(error == CODES_SUCCESS);
            CHECK(h != NULL);

            /* test_extremes.cc:64 codes_get_message_offset */
            off_t offset = -1;
            CHECK(codes_get_message_offset(h, &offset) == CODES_SUCCESS);
            CHECK(offset == expected_offset);

            JumpInfo info;
            CHECK(get_jump_info(h, info) == 0);
            /* JumpInfo.cc:31 gribjump only supports editions 1 and 2 */
            CHECK(info.editionNumber == 2);
            CHECK(std::string(info.packingType) == "grid_simple");
            CHECK(info.numberOfDataPoints == (long)N2);
            CHECK(info.numberOfValues == (long)N2);
            CHECK(info.totalLength == (i == 0 ? (long)m1.size() : (long)m2.size()));
            /* InfoFactory groups fields by grid: same grid => same md5GridSection */
            CHECK(strlen(info.md5GridSection) == 32);
            /* the message must lie inside [offsetBeforeData, offsetAfterData] */
            CHECK(info.offsetBeforeData > 0);
            CHECK(info.offsetAfterData > info.offsetBeforeData);
            CHECK(info.offsetAfterData <= info.totalLength);

            /* EccodesExtract.cc:57 handle->set("missingValue", 9999) before reading
             * the values; this file has no bitmap so nothing may decode to 9999 */
            CHECK(codes_set_double(h, "missingValue", 9999) == CODES_SUCCESS);

            /* test_extremes.cc:66-69 size of "values" then codes_get_double_array */
            size_t n = 0;
            CHECK(codes_get_size(h, "values", &n) == CODES_SUCCESS);
            CHECK(n == (size_t)info.numberOfValues);
            std::vector<double> v(n);
            CHECK(codes_get_double_array(h, "values", v.data(), &n) == CODES_SUCCESS);
            CHECK(n == (size_t)info.numberOfValues);
            for (size_t k = 0; k < n; k++) {
                /* the values gribjump extracts must be the ones it packed */
                CHECK(fabs(v[k] - vals2[k]) < 1e-9);
                /* SimplePacking.cc:114 re-derives values from R, E, D:
                 * X = (v * 10^D - R) / 2^E must be an integer for simple packing */
                double x = (v[k] * pow(10.0, (double)info.decimalScaleFactor) - info.referenceValue) /
                           pow(2.0, (double)info.binaryScaleFactor);
                CHECK(fabs(x - rint(x)) < 1e-6);
            }

            codes_handle_delete(h);
            expected_offset += (i == 0 ? (off_t)m1.size() : (off_t)m2.size());
        }
        /* after the last message ecCodes returns no handle; gribjump's
         * test_extremes.cc:96-99 accepts CODES_SUCCESS or CODES_END_OF_FILE */
        codes_handle* h = codes_handle_new_from_file(NULL, fp, PRODUCT_GRIB, &error);
        CHECK(h == NULL);
        CHECK(error == CODES_SUCCESS || error == CODES_END_OF_FILE);
        fclose(fp);
    }

    /* md5GridSection stability across the two clones and vs. a handle built from
     * the message in memory (InfoFactory/InfoExtractor build a JumpInfo per offset) */
    {
        JumpInfo a, b;
        FILE* fp2 = fopen("gribjump_two.grib2", "rb");
        CHECK(fp2 != NULL);
        int err1 = 0;
        codes_handle* ha = codes_handle_new_from_file(NULL, fp2, PRODUCT_GRIB, &err1);
        CHECK(err1 == CODES_SUCCESS);
        CHECK(ha != NULL);
        CHECK(get_jump_info(ha, a) == 0);
        codes_handle* hb = codes_handle_new_from_message(NULL, m2.data(), m2.size());
        CHECK(hb != NULL);
        CHECK(get_jump_info(hb, b) == 0);
        CHECK(strcmp(a.md5GridSection, b.md5GridSection) == 0);
        CHECK(a.bitmapPresent == 0 && b.bitmapPresent == 0);
        codes_handle_delete(ha);
        codes_handle_delete(hb);
        fclose(fp2);
    }

    /* edition 1: JumpInfo uses offsetBeforeBitmap for edition 1 only; without a
     * bitmap the key must not be defined (JumpInfo.cc:55-61) */
    {
        FILE* fp = fopen("gribjump_one.grib1", "rb");
        CHECK(fp != NULL);
        int error = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, fp, PRODUCT_GRIB, &error);
        CHECK(h != NULL);
        JumpInfo info;
        CHECK(get_jump_info(h, info) == 0);
        CHECK(info.editionNumber == 1);
        CHECK(info.totalLength == (long)m3.size());
        CHECK(info.numberOfValues == (long)n1);
        CHECK(info.sphericalHarmonics == 0); /* regular grid: key not defined */
        /* EccodesExtract reads the values; the packed/decoded round trip must
         * reproduce what gribjump's FDB field held (same formula as above) */
        size_t nv = 0;
        CHECK(codes_get_size(h, "values", &nv) == CODES_SUCCESS);
        CHECK(nv == n1);
        std::vector<double> ev(nv);
        CHECK(codes_get_double_array(h, "values", ev.data(), &nv) == CODES_SUCCESS);
        CHECK(fabs(ev[0] - 10.0) < 1e-9);
        CHECK(fabs(ev[100] - (10.0 + 0.25 * 100.0)) < 1e-9);
        CHECK(fabs(ev[nv - 1] - (10.0 + 0.25 * (double)(nv - 1))) < 1e-9);
        codes_handle_delete(h);
        fclose(fp);
    }

    /* ---------------------------------------------------------------
     * spectral fields: InfoFactory.cc uses packingType + the optional
     * sphericalHarmonics key to size the reduced harmonic grid.
     * --------------------------------------------------------------- */
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "sh_pl_grib2");
        CHECK(h != NULL);
        JumpInfo info;
        CHECK(get_jump_info(h, info) == 0);
        CHECK(info.editionNumber == 2);
        CHECK(std::string(info.packingType) == "spectral_complex");
        CHECK(codes_is_defined(h, "sphericalHarmonics") == 1);
        CHECK(info.sphericalHarmonics == 1);
        codes_handle_delete(h);
    }

    /* ---------------------------------------------------------------
     * missing values: EccodesExtract.cc sets missingValue=9999 before
     * getDoubleArray("values"); a bitmap field must decode its holes to
     * exactly that value (9999 is also ecCodes' default missing value).
     * --------------------------------------------------------------- */
    {
        snprintf(msg, sizeof(msg), "%s/gfs.c255.grib2", dir.c_str());
        FILE* fp = fopen(msg, "rb");
        CHECK(fp != NULL);
        int error = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, fp, PRODUCT_GRIB, &error);
        CHECK(h != NULL);
        long bitmapPresent = 0;
        CHECK(codes_get_long(h, "bitmapPresent", &bitmapPresent) == CODES_SUCCESS);
        CHECK(bitmapPresent == 1);
        CHECK(codes_set_double(h, "missingValue", 9999) == CODES_SUCCESS);
        size_t n = 0;
        CHECK(codes_get_size(h, "values", &n) == CODES_SUCCESS);
        std::vector<double> v(n);
        CHECK(codes_get_double_array(h, "values", v.data(), &n) == CODES_SUCCESS);
        size_t missing = 0;
        for (size_t k = 0; k < n; k++) {
            if (v[k] == 9999.0) missing++;
            /* gribjump masks on equality with the missing value it set */
            CHECK(v[k] == 9999.0 || v[k] > -1e6);
        }
        CHECK(missing > 0);
        /* gribjump:136 (Jumper.cc) notes constant fields with bitmaps are special:
         * the number of values must still be the full grid */
        long ndp = 0;
        CHECK(codes_get_long(h, "numberOfDataPoints", &ndp) == CODES_SUCCESS);
        CHECK((size_t)ndp == n);
        codes_handle_delete(h);
        fclose(fp);
    }

    CHECK(remove("gribjump_one.grib1") == 0);
    CHECK(remove("gribjump_trunc.grib2") == 0);
    CHECK(remove("gribjump_two.grib2") == 0);
    return 0;
}
