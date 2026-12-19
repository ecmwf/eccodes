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
 * Repository: pgen (https://github.com/ecmwf/pgen)
 *
 * pgen's only direct ecCodes usage is the BUFR *encoder*; GRIB input/output goes through
 * metkit/MIR, and the parts that touch the GRIB encoding (the files in src/pgen/compat/ and
 * src/pgen/handler/GTSGribOutput.cc) use the ecCodes *internals* (grib_handle/grib_info through
 * mir/util/Grib.h), which cannot be replicated from the public API.
 *
 * Replicated call sites:
 *   src/pgen/bufr/BufrEncoder.cc
 *     - encode(): traced_codes_bufr_handle_new_from_samples(NULL, "BUFR3")            (line 123)
 *     - encode(): synthesises a *delayed replication* descriptor into
 *                 unexpandedDescriptors: *j = 100000 + 1000 * elements + repeats     (line 160),
 *                 elements = descriptors following the '0' entry of the body,
 *                 repeats  = settings.size() (number of forecast steps).
 *                 Same trick as the generated example src/pgen/bufr/hres.c (102041 = 2 x 41)
 *     - encode(): CODES_CALL(traced_codes_set_long_array(h, "unexpandedDescriptors", ...)) (line 167)
 *     - encode(): CODES_CALL(traced_codes_set_long(h, "setToMissingIfOutOfRange", 1))      (line 183)
 *     - encode(): "pack" is set inside a try block; a failing pack makes encode() return 0
 *                 so that the alternative descriptor is tried                            (line 188)
 *     - encode(): CODES_CALL(traced_codes_get_message(h, &message, &size)) + write to the sink (line 213)
 *   src/pgen/bufr/BufrSetters.cc
 *     - LongSetter/DoubleSetter::encode(): codes_set_long()/codes_set_double() for one subset,
 *       codes_set_long_array()/codes_set_double_array() with numberOfSubsets values above that (lines 42-86)
 *     - ValuesSetter/ConstantsSetter::encode(): with compressedData the replicated descriptor is
 *       filled occurrence by occurrence using the "#<k>#<accessor>" key names  (lines 500-513)
 *   src/pgen/bufr/hres.c (generated from share/pgen/bufr.json by src/pgen/bufr/json2c.py)
 *     - codes_handle_new_from_message_copy(), codes_write_message(h, "test.bufr", "w")
 *   src/pgen/bufr/WPBufr.cc + share/pgen/bufr.json
 *     - the "header" values applied to every message (bufrHeaderCentre 98, bufrHeaderSubCentre 0,
 *       dataCategory 252, dataSubCategory 0, masterTablesVersionNumber 6, localTablesVersionNumber 1,
 *       updateSequenceNumber 1, typical*, numberOfSubsets, observedData, compressedData) and the
 *       descriptor numbers of the "codes" map (used below)
 *   src/pgen/bufr/Bufr.h
 *     - codes_call()/CODES_GET(): CODES_NOT_FOUND means "key absent", and codes_get_error_message(e)
 *       is formatted into the eckit exception text
 *
 * The encoded messages are written to / read back from the scratch directory (cwd); "unpack" is the
 * ecCodes BUFR read convention (see tests/bufr_get_element.cc) and is used here only to check the
 * values pgen put into the message.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "apps_test.h"

/* same as CHECK for the helpers that hand back a handle */

/* descriptor numbers from share/pgen/bufr.json ("codes"), as used by the sfc-144 body */
static const long DESC_dataType = 8195;
static const long DESC_ensembleMemberNumber = 5195;
static const long DESC_year = 4001;
static const long DESC_month = 4002;
static const long DESC_day = 4003;
static const long DESC_hour = 4004;
static const long DESC_latitude = 5001;
static const long DESC_longitude = 6001;
static const long DESC_timePeriod = 4024;
static const long DESC_maxTemperatureAt2mPast6Hours = 12199;

static const char* outFile = "temp.apps_pgen_test.bufr";

/*
 * BufrEncoder::encode() + the "header" part of share/pgen/bufr.json, which WPBufr applies to every
 * message through LongSetter/DoubleSetter. numberOfSubsets is the number of ensemble members
 * (WeatherParameter::subsets_) and compressedData is (ensembleNumbers().size() > 1).
 */
static codes_handle* buildHandle(int nsub, int elements, int repeats, long* replication)
{
    /* BufrEncoder::encode(): *j = 100000 + 1000 * elements + repeats */
    *replication = 100000 + 1000 * elements + repeats;

    codes_handle* h = codes_bufr_handle_new_from_samples(NULL, "BUFR3");
    if (!h) return 0;

    CHECK_OR_NULL(codes_set_long(h, "bufrHeaderCentre", 98) == 0);
    CHECK_OR_NULL(codes_set_long(h, "bufrHeaderSubCentre", 0) == 0);
    CHECK_OR_NULL(codes_set_long(h, "dataCategory", 252) == 0);
    CHECK_OR_NULL(codes_set_long(h, "dataSubCategory", 0) == 0);
    CHECK_OR_NULL(codes_set_long(h, "masterTablesVersionNumber", 6) == 0);
    CHECK_OR_NULL(codes_set_long(h, "localTablesVersionNumber", 1) == 0);
    CHECK_OR_NULL(codes_set_long(h, "updateSequenceNumber", 1) == 0);
    CHECK_OR_NULL(codes_set_long(h, "typicalYearOfCentury", 16) == 0);
    CHECK_OR_NULL(codes_set_long(h, "typicalMonth", 6) == 0);
    CHECK_OR_NULL(codes_set_long(h, "typicalDay", 4) == 0);
    CHECK_OR_NULL(codes_set_long(h, "typicalHour", 12) == 0);
    CHECK_OR_NULL(codes_set_long(h, "typicalMinute", 30) == 0);
    CHECK_OR_NULL(codes_set_long(h, "numberOfSubsets", nsub) == 0);
    CHECK_OR_NULL(codes_set_long(h, "observedData", 1) == 0);
    CHECK_OR_NULL(codes_set_long(h, "compressedData", nsub > 1 ? 1 : 0) == 0);

    long d[11] = { DESC_dataType, DESC_ensembleMemberNumber, DESC_year, DESC_month, DESC_day, DESC_hour,
                   DESC_latitude, DESC_longitude, *replication, DESC_timePeriod,
                   DESC_maxTemperatureAt2mPast6Hours };
    CHECK_OR_NULL(codes_set_long_array(h, "unexpandedDescriptors", d, 11) == 0);
    return h;
}

/* LongSetter::encode(): codes_set_long for a single subset, codes_set_long_array above that */
static int setLong(codes_handle* h, const char* key, long value, int nsub)
{
    if (nsub > 1) {
        long v[8];
        int i;
        for (i = 0; i < nsub; ++i)
            v[i] = value;
        CHECK(codes_set_long_array(h, key, v, nsub) == 0);
    }
    else {
        CHECK(codes_set_long(h, key, value) == 0);
    }
    return 0;
}

/* DoubleSetter::encode(): the same for the double valued descriptors */
static int setDouble(codes_handle* h, const char* key, double value, int nsub)
{
    if (nsub > 1) {
        double v[8];
        int i;
        for (i = 0; i < nsub; ++i)
            v[i] = value + 0.5 * i;
        CHECK(codes_set_double_array(h, key, v, nsub) == 0);
    }
    else {
        CHECK(codes_set_double(h, key, value) == 0);
    }
    return 0;
}

/* hres.c writes the encoded message to a file: it must be a self-describing BUFR message */
static int checkMessage(const void* msg, size_t size)
{
    const unsigned char* b = (const unsigned char*)msg;
    CHECK(size > 12);
    CHECK(memcmp(b, "BUFR", 4) == 0);
    /* section 0: 'BUFR' in octets 1-4, total message length in octets 5-7 */
    CHECK((size_t)(((size_t)b[4] << 16) | ((size_t)b[5] << 8) | (size_t)b[6]) == size);
    CHECK(memcmp(b + size - 4, "7777", 4) == 0);
    return 0;
}

/* the section 1 values pgen writes must survive encoding and decoding */
static int checkHeader(codes_handle* r, int nsub, int compressed)
{
    long v = -1;
    CHECK(codes_get_long(r, "edition", &v) == 0 && v == 3);
    CHECK(codes_get_long(r, "bufrHeaderCentre", &v) == 0 && v == 98);
    CHECK(codes_get_long(r, "dataCategory", &v) == 0 && v == 252);
    CHECK(codes_get_long(r, "dataSubCategory", &v) == 0 && v == 0);
    CHECK(codes_get_long(r, "masterTablesVersionNumber", &v) == 0 && v == 6);
    CHECK(codes_get_long(r, "localTablesVersionNumber", &v) == 0 && v == 1);
    CHECK(codes_get_long(r, "updateSequenceNumber", &v) == 0 && v == 1);
    CHECK(codes_get_long(r, "numberOfSubsets", &v) == 0 && v == nsub);
    CHECK(codes_get_long(r, "compressedData", &v) == 0 && v == compressed);
    /* the typical* header keys must come back as the derived typicalDate / typicalTime */
    CHECK(codes_get_long(r, "typicalDate", &v) == 0 && v == 20160604);
    CHECK(codes_get_long(r, "typicalTime", &v) == 0 && v == 123000);
    return 0;
}

/*
 * The deterministic case (numberOfSubsets == 1): ValuesSetter writes the whole replicated descriptor
 * in one codes_set_*_array() call, and LongSetter/DoubleSetter use their scalar flavours.
 * The result is checked by reading the message back (ecCodes BUFR read convention: "unpack").
 */
static int testSingleSubset(void)
{
    const int nsub = 1, nrep = 3;
    long replication = 0;
    codes_handle* h = buildHandle(nsub, 2, nrep, &replication);
    CHECK(h != 0);
    CHECK(replication == 100000 + 1000 * 2 + nrep);

    /*
     * ValuesSetter::encode() sizes its arrays with settings.size() (the number of forecast steps);
     * ecCodes must expect exactly that many values for a descriptor inside the delayed replication.
     */
    size_t n = 0;
    CHECK(codes_get_size(h, "timePeriod", &n) == 0);
    CHECK(n == (size_t)nrep);
    CHECK(codes_get_size(h, "maximumTemperatureAt2mPast6Hours", &n) == 0);
    CHECK(n == (size_t)nrep);

    CHECK(setLong(h, "dataType", 9, nsub) == 0);
    CHECK(setLong(h, "ensembleMemberNumber", 0, nsub) == 0);
    CHECK(setLong(h, "year", 2016, nsub) == 0);
    CHECK(setLong(h, "month", 6, nsub) == 0);
    CHECK(setLong(h, "day", 4, nsub) == 0);
    CHECK(setLong(h, "hour", 12, nsub) == 0);
    CHECK(setDouble(h, "latitude", 25.33, nsub) == 0);
    CHECK(setDouble(h, "longitude", 110.3, nsub) == 0);

    long tp[3] = { 6, 12, 18 };
    double mx[3] = { 296.4, 297.4, 5000.0 }; /* the last one cannot be coded: see below */
    CHECK(codes_set_long_array(h, "timePeriod", tp, nrep) == 0);
    CHECK(codes_set_double_array(h, "maximumTemperatureAt2mPast6Hours", mx, nrep) == 0);

    /*
     * pgen sets this key on every message so that an out-of-range value is coded missing instead of
     * making "pack" fail (a failing pack would end up in the "Failed to encode BUFR" path).
     */
    CHECK(codes_set_long(h, "setToMissingIfOutOfRange", 1) == 0);
    CHECK(codes_set_long(h, "pack", 1) == 0);

    size_t size = 0;
    CHECK(codes_get_message_size(h, &size) == 0);
    CHECK(size > 0);

    const void* msg = 0;
    size_t got = 0;
    CHECK(codes_get_message(h, &msg, &got) == 0);
    CHECK(got == size);
    CHECK(checkMessage(msg, got) == 0);

    /* hres.c: a handle from a copy of the encoded message */
    codes_handle* c = codes_handle_new_from_message_copy(NULL, msg, got);
    CHECK(c != 0);
    CHECK(checkHeader(c, nsub, 0) == 0);
    n = 0;
    CHECK(codes_get_size(c, "unexpandedDescriptors", &n) == 0);
    CHECK(n == 11);
    long d[11];
    n = 11;
    CHECK(codes_get_long_array(c, "unexpandedDescriptors", d, &n) == 0);
    /* the replication descriptor built by pgen survives the round trip */
    CHECK(d[8] == replication);
    CHECK(d[9] == DESC_timePeriod);
    CHECK(d[10] == DESC_maxTemperatureAt2mPast6Hours);
    codes_handle_delete(c);

    /* hres.c: codes_write_message(), then read the file back the way a consumer would */
    CHECK(codes_write_message(h, outFile, "w") == 0);
    FILE* f = fopen(outFile, "rb");
    CHECK(f != 0);
    int err = 0;
    codes_handle* r = codes_bufr_handle_new_from_file(NULL, f, &err);
    fclose(f);
    CHECK(r != 0);
    CHECK(checkHeader(r, nsub, 0) == 0);
    CHECK(codes_set_long(r, "unpack", 1) == 0);

    /* the values pgen encoded are the values that come out */
    long back_tp[3] = { 0, 0, 0 };
    n = 3;
    CHECK(codes_get_long_array(r, "timePeriod", back_tp, &n) == 0);
    CHECK(n == 3);
    CHECK(back_tp[0] == 6 && back_tp[1] == 12 && back_tp[2] == 18);

    double back[3] = { 0, 0, 0 };
    n = 3;
    CHECK(codes_get_double_array(r, "maximumTemperatureAt2mPast6Hours", back, &n) == 0);
    CHECK(n == 3);
    CHECK(fabs(back[0] - mx[0]) < 1e-4);
    CHECK(fabs(back[1] - mx[1]) < 1e-4);

    /* the other descriptors of the subset are not missing */
    int merr = 0;
    CHECK(codes_is_missing(r, "timePeriod", &merr) == 0);
    CHECK(merr == 0);
    double v = 0;
    CHECK(codes_get_double(r, "latitude", &v) == 0);
    CHECK(fabs(v - 25.33) < 1e-4);

    /*
     * The 5000 K value could not be coded: thanks to setToMissingIfOutOfRange it became a missing
     * value instead of making "pack" fail (codes_is_missing() returns 1 for the descriptor).
     */
    merr = 0;
    CHECK(codes_is_missing(r, "maximumTemperatureAt2mPast6Hours", &merr) == 1);
    CHECK(merr == 0);
    CHECK(back[2] != mx[0]); /* certainly not one of the temperatures that were set */

    codes_handle_delete(r);
    remove(outFile);
    codes_handle_delete(h);
    return 0;
}

/*
 * The ensemble case (numberOfSubsets > 1, compressedData = 1): BufrSetters switch to the array
 * flavours and ValuesSetter fills the replicated descriptor occurrence by occurrence with the
 * "#<k>#<accessor>" key names.
 */
static int testEnsemble(void)
{
    const int nsub = 3, nrep = 4;
    long replication = 0;
    codes_handle* h = buildHandle(nsub, 2, nrep, &replication);
    CHECK(h != 0);

    CHECK(setLong(h, "dataType", 9, nsub) == 0);
    CHECK(setLong(h, "ensembleMemberNumber", 7, nsub) == 0);
    CHECK(setLong(h, "year", 2016, nsub) == 0);
    CHECK(setDouble(h, "latitude", 25.33, nsub) == 0);
    CHECK(setDouble(h, "longitude", 110.3, nsub) == 0);

    int k;
    for (k = 1; k <= nrep; ++k) {
        char key[128];
        long tp[8];
        double v[8], back[8];
        size_t n = 0;
        int j;
        for (j = 0; j < nsub; ++j)
            tp[j] = 6 * k;
        for (j = 0; j < nsub; ++j)
            v[j] = 296.4 + 0.1 * k + 0.5 * j;
        for (j = 0; j < 8; ++j)
            back[j] = 0;

        snprintf(key, sizeof(key), "#%d#timePeriod", k);
        /* pgen sets one value per subset for the k-th occurrence of the replicated descriptor */
        CHECK(codes_set_long_array(h, key, tp, nsub) == 0);
        CHECK(codes_get_size(h, key, &n) == 0);
        CHECK(n == (size_t)nsub);

        snprintf(key, sizeof(key), "#%d#maximumTemperatureAt2mPast6Hours", k);
        CHECK(codes_set_double_array(h, key, v, nsub) == 0);
        n = 8;
        CHECK(codes_get_double_array(h, key, back, &n) == 0);
        CHECK(n == (size_t)nsub);
        for (j = 0; j < nsub; ++j) {
            CHECK(fabs(back[j] - v[j]) < 1e-4);
        }
    }

    CHECK(codes_set_long(h, "setToMissingIfOutOfRange", 1) == 0);
    CHECK(codes_set_long(h, "pack", 1) == 0);

    const void* msg = 0;
    size_t size = 0;
    CHECK(codes_get_message(h, &msg, &size) == 0);
    CHECK(checkMessage(msg, size) == 0);

    codes_handle* r = codes_handle_new_from_message_copy(NULL, msg, size);
    CHECK(r != 0);
    CHECK(checkHeader(r, nsub, 1) == 0);
    codes_handle_delete(r);

    codes_handle_delete(h);
    return 0;
}

/*
 * src/pgen/bufr/Bufr.h: codes_call(e, call, missingOK) compares the code with CODES_NOT_FOUND and
 * formats codes_get_error_message(e) into the thrown eckit::SeriousBug text.
 */
static int testErrorCodeContract(void)
{
    /* the legacy aliases pgen compiles against must keep existing and keep their values */
    CHECK(CODES_NOT_FOUND == GRIB_NOT_FOUND);
    CHECK(CODES_SUCCESS == GRIB_SUCCESS);

    codes_handle* h = codes_bufr_handle_new_from_samples(NULL, "BUFR3");
    CHECK(h != 0);

    long v = 0;
    int e = codes_get_long(h, "thisKeyDoesNotExist", &v);
    CHECK(e == CODES_NOT_FOUND);
    /* the exact text pgen ends up logging */
    CHECK(strcmp(codes_get_error_message(e), "Key/value not found") == 0);
    CHECK(strcmp(codes_get_error_message(CODES_SUCCESS), "No error") == 0);

    codes_handle_delete(h);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <data_dir>\n", argv[0]);
        return 1;
    }

    if (testSingleSubset() != 0) return 1;
    if (testEnsemble() != 0) return 1;
    if (testErrorCodeContract() != 0) return 1;

    printf("%s OK\n", argv[0]);
    return 0;
}
