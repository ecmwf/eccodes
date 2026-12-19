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
 * Repository: ecmwf/fdb (ECMWF Field DataBase)
 *
 * Replicates the direct ecCodes C API usage of fdb:
 *
 *  - src/fdb5/tools/fdb-hammer.cc, FDBHammer::executeWrite():
 *      "codes_handle* handle = codes_handle_new_from_file(nullptr, fin, PRODUCT_GRIB, &err);"
 *      "CODES_CHECK(codes_set_string(handle, "expver", config_.request.expver.c_str(), &size), 0);"
 *      "CODES_CHECK(codes_set_string(handle, "class", config_.request.class_.c_str(), &size), 0);"
 *      "CODES_CHECK(codes_get_long(handle, "offsetBeforeData" / "offsetAfterData" / "numberOfValues", ...), 0);"
 *      per field: codes_set_long(handle, "step"/"level"/"paramId", ...)  ("number" only when
 *      configured for ensembles, i.e. config_.iteration.hasEnsembles -- not replicated here),
 *      then with randomiseData: "codes_set_double_array(handle, "values", random_values.data(), ...)"
 *      followed by re-reading the offsets ("If using CCSDS, the size of the data may have
 *      been adjusted..."), then "codes_get_message(handle, &buffer, &messageSize)" and the
 *      message is handed to the archiver (HammerVerifier stores the data section bytes and
 *      compares them exactly on read-back); finally "codes_handle_delete(handle);".
 *
 *  - src/fdb5/io/SingleGribMungePartFileHandle.cc, read(): reads one GRIB message from
 *      an FDB data file, rewrites the "substitute" (remap) keys in place and hands the
 *      re-encoded message to the caller:
 *      "codes_handle* handle = codes_handle_new_from_message(0, readBuffer, length_);"
 *      "CODES_CHECK(codes_set_string(handle, kv.first.c_str(), kv.second.c_str(), &valueSize), 0);" (valueSize = strlen)
 *      "CODES_CHECK(codes_get_message(handle, &messageBuffer, &messageSize), 0);" then memcpy(messageSize)
 *      "codes_handle_delete(handle);"
 *
 * Depends on: ECMWF local keys (expver/class) being settable on ECMWF GRIB messages.
 * fdb templates are ECMWF GRIBs carrying the local section, so the template used here is
 * ${data_dir}/reduced_gaussian_pressure_level.grib2 (levtype=pl, param=t -- the same shape
 * as fdb's own test data); the generic samples have no local section, where expver/class
 * are absent. Note: hammer randomises values with std::mt19937 seeded from
 * std::random_device; a fixed-seed LCG is used here for determinism.
 ***************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

/* Fixed-seed LCG replacing std::mt19937(std::random_device) of fdb-hammer */
static unsigned long long lcg_state_ = 0;
static void lcg_seed(unsigned long long seed)
{
    lcg_state_ = seed;
}
static double lcg_next(void)
{
    lcg_state_ = lcg_state_ * 6364136223846793005ULL + 1442695040888963407ULL;
    return 250.0 + (double)((lcg_state_ >> 33) & 0xFFFFFF) * (25.0 / (double)0xFFFFFF);
}

/* Replicates FDBHammer::executeWrite() from src/fdb5/tools/fdb-hammer.cc */
static int hammer_test(const char* template_path)
{
    const long steps[] = { 0, 12 };
    const long levels[] = { 1000, 850 };
    const long params[] = { 130, 129 }; /* t and z: the classic fdb fields */
    const int nsteps = 2, nlevels = 2, nparams = 2;
    const int nmsgs = nsteps * nlevels * nparams;

    unsigned char* datasec[nmsgs]; /* stored data-section bytes (HammerVerifier) */
    long msgoffsets[nmsgs];
    size_t datalen[nmsgs], msgsize[nmsgs];
    int i = 0;
    FILE* fin;
    FILE* fout;
    int err = 0;
    codes_handle* h;
    size_t len;

    fin = fopen(template_path, "rb");
    CHECK(fin != NULL);
    /* fdb-hammer.cc: codes_handle_new_from_file(nullptr, fin, PRODUCT_GRIB, &err) */
    h = codes_handle_new_from_file(NULL, fin, PRODUCT_GRIB, &err);
    CHECK(h != NULL);
    CHECK(err == CODES_SUCCESS);
    fclose(fin);

    /* fdb-hammer.cc: codes_set_string(handle, "expver"/"class", ..., &size) */
    len = strlen("xxxx");
    CHECK_ERR(codes_set_string(h, "expver", "xxxx", &len));
    len = strlen("rd");
    CHECK_ERR(codes_set_string(h, "class", "rd", &len));
    {
        char buf[32];
        size_t blen = sizeof(buf);
        CHECK_ERR(codes_get_string(h, "expver", buf, &blen));
        CHECK(strcmp(buf, "xxxx") == 0);
        blen = sizeof(buf);
        CHECK_ERR(codes_get_string(h, "class", buf, &blen));
        CHECK(strcmp(buf, "rd") == 0);
    }

    {
        long numberOfValues = 0, offsetBeforeData = 0, offsetAfterData = 0;
        size_t values_size = 0;
        /* fdb-hammer.cc: codes_get_long(handle, "numberOfValues"/"offsetBeforeData"/"offsetAfterData") */
        CHECK_ERR(codes_get_long(h, "numberOfValues", &numberOfValues));
        CHECK(numberOfValues > 0);
        CHECK_ERR(codes_get_size(h, "values", &values_size));
        CHECK((long)values_size == numberOfValues);
        CHECK_ERR(codes_get_long(h, "offsetBeforeData", &offsetBeforeData));
        CHECK_ERR(codes_get_long(h, "offsetAfterData", &offsetAfterData));
        CHECK(offsetBeforeData > 0 && offsetAfterData > offsetBeforeData);
    }

    fout = fopen("temp_fdb_hammer.grib", "wb");
    CHECK(fout != NULL);

    for (int s = 0; s < nsteps; s++) {
        for (int l = 0; l < nlevels; l++) {
            for (int p = 0; p < nparams; p++) {
                long numberOfValues = 0, offsetBeforeData = 0, offsetAfterData = 0;
                double* values;
                const void* messageBuffer = NULL;
                size_t messageSize = 0;

                /* fdb-hammer.cc: codes_set_long(handle, "step"/"level"/"paramId", ...) */
                CHECK_ERR(codes_set_long(h, "step", steps[s]));
                CHECK_ERR(codes_set_long(h, "level", levels[l]));
                CHECK_ERR(codes_set_long(h, "paramId", params[p]));

                /* randomiseData: fill with deterministic pseudo-random values */
                CHECK_ERR(codes_get_long(h, "numberOfValues", &numberOfValues));
                values = (double*)malloc((size_t)numberOfValues * sizeof(double));
                CHECK(values != NULL);
                lcg_seed(0xFDB00ULL + (unsigned long long)i);
                for (long k = 0; k < numberOfValues; k++)
                    values[k] = lcg_next();
                /* fdb-hammer.cc: codes_set_double_array(handle, "values", ...) */
                CHECK_ERR(codes_set_double_array(h, "values", values, (size_t)numberOfValues));
                free(values);

                /* "If using CCSDS, the size of the data may have been adjusted..." -> re-read offsets */
                CHECK_ERR(codes_get_long(h, "offsetBeforeData", &offsetBeforeData));
                CHECK_ERR(codes_get_long(h, "offsetAfterData", &offsetAfterData));
                CHECK(offsetBeforeData > 0 && offsetAfterData > offsetBeforeData);

                /* fdb-hammer.cc: codes_get_message(handle, &buffer, &messageSize) then archive */
                CHECK_ERR(codes_get_message(h, &messageBuffer, &messageSize));
                CHECK(messageBuffer != NULL);
                CHECK((long)messageSize >= offsetAfterData);
                /* store the data-section bytes for exact read-back comparison (HammerVerifier) */
                datasec[i] = (unsigned char*)malloc((size_t)(offsetAfterData - offsetBeforeData));
                CHECK(datasec[i] != NULL);
                memcpy(datasec[i], (const char*)messageBuffer + offsetBeforeData,
                       (size_t)(offsetAfterData - offsetBeforeData));
                datalen[i] = (size_t)(offsetAfterData - offsetBeforeData);
                msgoffsets[i] = offsetBeforeData;
                msgsize[i] = messageSize;
                fwrite(messageBuffer, 1, messageSize, fout);

                /* the keys set for this field must read back on the live handle */
                {
                    long v = 0;
                    CHECK_ERR(codes_get_long(h, "step", &v));
                    CHECK(v == steps[s]);
                    CHECK_ERR(codes_get_long(h, "level", &v));
                    CHECK(v == levels[l]);
                    CHECK_ERR(codes_get_long(h, "paramId", &v));
                    CHECK(v == params[p]);
                }
                i++;
            }
        }
    }
    fclose(fout);
    CHECK(i == nmsgs);
    CHECK_ERR(codes_handle_delete(h));

    /* Read-back: the archived messages are read again and the data sections are
     * compared exactly, replicating HammerVerifier::storeVerificationData/verify */
    fin = fopen("temp_fdb_hammer.grib", "rb");
    CHECK(fin != NULL);
    i = 0;
    for (;;) {
        codes_handle* m = codes_handle_new_from_file(NULL, fin, PRODUCT_GRIB, &err);
        if (!m)
            break;
        CHECK(err == CODES_SUCCESS);
        {
            int s = i / (nlevels * nparams);
            int l = (i / nparams) % nlevels;
            int p = i % nparams;
            long v = 0, offsetBeforeData = 0, offsetAfterData = 0;
            const void* messageBuffer = NULL;
            size_t messageSize = 0;
            CHECK_ERR(codes_get_long(m, "step", &v));
            CHECK(v == steps[s]);
            CHECK_ERR(codes_get_long(m, "level", &v));
            CHECK(v == levels[l]);
            CHECK_ERR(codes_get_long(m, "paramId", &v));
            CHECK(v == params[p]);
            if (i == 0) {
                char buf[32];
                size_t blen = sizeof(buf);
                CHECK_ERR(codes_get_string(m, "expver", buf, &blen));
                CHECK(strcmp(buf, "xxxx") == 0);
                blen = sizeof(buf);
                CHECK_ERR(codes_get_string(m, "class", buf, &blen));
                CHECK(strcmp(buf, "rd") == 0);
            }
            CHECK_ERR(codes_get_long(m, "offsetBeforeData", &offsetBeforeData));
            CHECK_ERR(codes_get_long(m, "offsetAfterData", &offsetAfterData));
            CHECK(offsetBeforeData == msgoffsets[i]);
            CHECK((size_t)(offsetAfterData - offsetBeforeData) == datalen[i]);
            CHECK_ERR(codes_get_message(m, &messageBuffer, &messageSize));
            CHECK(messageSize == msgsize[i]);
            CHECK(memcmp((const char*)messageBuffer + offsetBeforeData, datasec[i], datalen[i]) == 0);
        }
        codes_handle_delete(m);
        free(datasec[i]);
        i++;
    }
    fclose(fin);
    CHECK(i == nmsgs);
    /* decoded values of the first message must match the generated values within
     * the grid_simple packing tolerance (16 bits over a 25 K range) */
    {
        FILE* f2 = fopen("temp_fdb_hammer.grib", "rb");
        codes_handle* m;
        double* decoded;
        size_t dsize = 0;
        double maxdiff = 0;
        CHECK(f2 != NULL);
        m = codes_handle_new_from_file(NULL, f2, PRODUCT_GRIB, &err);
        CHECK(m != NULL);
        CHECK(err == CODES_SUCCESS);
        fclose(f2);
        CHECK_ERR(codes_get_size(m, "values", &dsize));
        decoded = (double*)malloc(dsize * sizeof(double));
        CHECK(decoded != NULL);
        CHECK_ERR(codes_get_double_array(m, "values", decoded, &dsize));
        lcg_seed(0xFDB00ULL);
        for (size_t k = 0; k < dsize; k++) {
            double d = decoded[k] - lcg_next();
            if (d < 0)
                d = -d;
            if (d > maxdiff)
                maxdiff = d;
        }
        CHECK(maxdiff <= 0.01);
        free(decoded);
        codes_handle_delete(m);
    }
    CHECK(remove("temp_fdb_hammer.grib") == 0);
    return 0;
}

#if ECCODES_APPS_HAVE_AEC
/* fdb-hammer.cc: "If using CCSDS, the size of the data may have been adjusted..." --
   the offsets must be re-read after the values are rewritten */
static int ccsds_test(const char* template_path)
{
    FILE* fin = fopen(template_path, "rb");
    codes_handle* h;
    int err = 0;
    size_t len;
    long numberOfValues = 0, offsetBeforeData = 0, offsetAfterData = 0;
    double *values, *decoded;
    size_t dsize = 0;
    double maxdiff = 0;
    const void* messageBuffer = NULL;
    size_t messageSize = 0;

    CHECK(fin != NULL);
    h = codes_handle_new_from_file(NULL, fin, PRODUCT_GRIB, &err);
    CHECK(h != NULL);
    CHECK(err == CODES_SUCCESS);
    fclose(fin);

    len = strlen("grid_ccsds");
    CHECK_ERR(codes_set_string(h, "packingType", "grid_ccsds", &len));
    CHECK_ERR(codes_get_long(h, "numberOfValues", &numberOfValues));
    CHECK(numberOfValues > 0);
    values = (double*)malloc((size_t)numberOfValues * sizeof(double));
    CHECK(values != NULL);
    lcg_seed(0xCC5D5ULL);
    for (long k = 0; k < numberOfValues; k++)
        values[k] = lcg_next();
    CHECK_ERR(codes_set_double_array(h, "values", values, (size_t)numberOfValues));

    CHECK_ERR(codes_get_long(h, "offsetBeforeData", &offsetBeforeData));
    CHECK_ERR(codes_get_long(h, "offsetAfterData", &offsetAfterData));
    CHECK(offsetBeforeData > 0 && offsetAfterData > offsetBeforeData);
    CHECK_ERR(codes_get_message(h, &messageBuffer, &messageSize));
    CHECK((long)messageSize >= offsetAfterData);

    /* the packed values must decode back to the generated ones */
    CHECK_ERR(codes_get_size(h, "values", &dsize));
    CHECK((long)dsize == numberOfValues);
    decoded = (double*)malloc(dsize * sizeof(double));
    CHECK(decoded != NULL);
    CHECK_ERR(codes_get_double_array(h, "values", decoded, &dsize));
    lcg_seed(0xCC5D5ULL);
    for (size_t k = 0; k < dsize; k++) {
        double d = decoded[k] - lcg_next();
        if (d < 0)
            d = -d;
        if (d > maxdiff)
            maxdiff = d;
    }
    CHECK(maxdiff <= 0.01);
    free(values);
    free(decoded);
    CHECK_ERR(codes_handle_delete(h));
    return 0;
}
#endif

/* Replicates SingleGribMungePartFileHandle::read()
 * (src/fdb5/io/SingleGribMungePartFileHandle.cc) */
static int munge_test(const char* template_path)
{
    FILE* fin = fopen(template_path, "rb");
    long fsize;
    unsigned char* readBuffer;
    codes_handle* h;
    codes_handle* m;
    int err = 0;
    size_t valueSize;
    const void* messageBuffer = NULL;
    size_t messageSize = 0;
    FILE* fout;
    FILE* fcheck;

    CHECK(fin != NULL);
    CHECK(fseek(fin, 0, SEEK_END) == 0);
    fsize = ftell(fin);
    CHECK(fsize > 0);
    CHECK(fseek(fin, 0, SEEK_SET) == 0);
    readBuffer = (unsigned char*)malloc((size_t)fsize);
    CHECK(readBuffer != NULL);
    CHECK(fread(readBuffer, 1, (size_t)fsize, fin) == (size_t)fsize);
    fclose(fin);

    /* codes_handle_new_from_message(0, readBuffer, length_) */
    h = codes_handle_new_from_message(0, readBuffer, (size_t)fsize);
    CHECK(h != NULL);

    /* for (const auto& kv : substitute_): codes_set_string(handle, key, value, &valueSize) */
    valueSize = strlen("xxxy");
    CHECK_ERR(codes_set_string(h, "expver", "xxxy", &valueSize));
    valueSize = strlen("12");
    CHECK_ERR(codes_set_string(h, "step", "12", &valueSize));

    /* codes_get_message(handle, &messageBuffer, &messageSize) + copy messageSize bytes */
    CHECK_ERR(codes_get_message(h, &messageBuffer, &messageSize));
    CHECK(messageBuffer != NULL && messageSize > 0);
    fout = fopen("temp_fdb_munged.grib", "wb");
    CHECK(fout != NULL);
    fwrite(messageBuffer, 1, messageSize, fout);
    fclose(fout);
    CHECK_ERR(codes_handle_delete(h));
    free(readBuffer);

    /* the munged message is what fdb hands to the consumer: verify the keys */
    fcheck = fopen("temp_fdb_munged.grib", "rb");
    CHECK(fcheck != NULL);
    m = codes_handle_new_from_file(NULL, fcheck, PRODUCT_GRIB, &err);
    CHECK(m != NULL);
    CHECK(err == CODES_SUCCESS);
    fclose(fcheck);
    {
        char buf[32];
        size_t blen = sizeof(buf);
        long v = 0;
        CHECK_ERR(codes_get_string(m, "expver", buf, &blen));
        CHECK(strcmp(buf, "xxxy") == 0);
        CHECK_ERR(codes_get_long(m, "step", &v));
        CHECK(v == 12);
        /* keys not in the substitute set must survive the munge unchanged */
        blen = sizeof(buf);
        CHECK_ERR(codes_get_string(m, "shortName", buf, &blen));
        CHECK(strcmp(buf, "t") == 0);
        blen = sizeof(buf);
        CHECK_ERR(codes_get_string(m, "levtype", buf, &blen));
        CHECK(strcmp(buf, "pl") == 0);
        CHECK_ERR(codes_get_long(m, "paramId", &v));
        CHECK(v == 130);
    }
    codes_handle_delete(m);
    CHECK(remove("temp_fdb_munged.grib") == 0);
    return 0;
}

int main(int argc, char** argv)
{
    char path[4096];
    if (argc < 2) {
        fprintf(stderr, "usage: %s <ecCodes data dir>\n", argv[0]);
        return 1;
    }
    snprintf(path, sizeof(path), "%s/reduced_gaussian_pressure_level.grib2", argv[1]);
    /* fdb-hammer.cc write path: template GRIB -> rewritten MARS keys -> archive */
    if (hammer_test(path))
        return 1;
#if ECCODES_APPS_HAVE_AEC
    /* fdb-hammer.cc CCSDS note: offsets re-read after rewriting the values */
    if (ccsds_test(path))
        return 1;
#endif
    /* SingleGribMungePartFileHandle::read(): substitute keys and re-encode */
    if (munge_test(path))
        return 1;
    return 0;
}
