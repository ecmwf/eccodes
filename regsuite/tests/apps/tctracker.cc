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
 * Repository: https://github.com/ecmwf/tctracker
 *
 * Replicated files/functions (paths relative to the repo root):
 *   script/tc_new_bufr_template.py
 *     bufr_encoder.bufr_encode():
 *       codes_bufr_new_from_samples('BUFR3_local_satellite' / 'BUFR4_local_satellite'),
 *       codes_set_array('inputDelayedDescriptorReplicationFactor'), codes_set('edition'),
 *       the section 0/1/2 keys (masterTableNumber, bufrHeaderCentre=98, dataCategory=7,
 *       dataSubCategory=32, internationalDataSubCategory, masterTablesVersionNumber=35,
 *       localTablesVersionNumber=0, typicalYear / typicalYearOfCentury, rdbType=8, oldSubtype=32,
 *       local*, rdbtime*, rectime*, correction*, qualityControl, newSubtype, numberOfSubsets,
 *       localLongitude1/localLatitude1 (the "MARS needs a valid value" workaround),
 *       localNumberOfObservations, satelliteID=0, observedData=0, compressedData=0|1),
 *       codes_set_array('unexpandedDescriptors') with the 45 ECMWF-local descriptors of
 *       lines 484-491, centre=98, subCentre=CODES_MISSING_LONG, generatingApplication,
 *       stormIdentifier, longStormName, numericalModelIdentifier,
 *       techniqueForMakingUpInitialPerturbations, ensembleMemberNumber, ensembleForecastType,
 *       year/month/day/hour/minute, then codes_set('pack',1) + codes_get('totalLength') +
 *       codes_set('messageLength',<size>) + codes_write()
 *     bufr_encoder.write_pressure_wind_block(), write_step_block(),
 *     write_bearing_azimuth_block(): the ordered "#N#key" element names (#N#
 *       meteorologicalAttributeSignificance, #N#latitude, #N#longitude,
 *       #N#pressureReducedToMeanSeaLevel, #N#windSpeedAt10M, #N#windSpeedThreshold,
 *       #N#bearingOrAzimuth, #N#effectiveRadiusWithRespectToWindSpeedsAboveThreshold,
 *       #N#timeSignificance, #N#timePeriod), codes_set_array for the per-member values and
 *       codes_set for the threshold/bearing values, with the unit conversions hPa -> Pa (*100)
 *       and nautical mile -> m (*1852)
 *     main(): logs codes_get_api_version()
 *   tc_bufr.ksh:274-300
 *     "unset ECCODES_SAMPLES_PATH" and then python3 tc_new_bufr_template.py -v 4 ... .bufr4 and
 *     -v 3 ... .bufr, i.e. both BUFR editions are produced from the same track; tc_bufr.ksh:316
 *     concatenates them into track.<ext>.formars[4] for the MARS/FDB archive.
 *   legacy/tc_all.sh:202  does the same "unset ECCODES_SAMPLES_PATH".
 *
 * Aspect of ecCodes protected by this test: the BUFR encoding API (the Python bindings are thin
 * wrappers of it) - the local samples, the ECMWF local BUFR tables (masterTableNumber=0 with
 * masterTablesVersionNumber=35), the unexpanded-descriptor list and its delayed replication, the
 * generated "#N#key" element names used to fill the message (scalar and per-subset array), the
 * width/rounding of the descriptors used for the disseminated product, missing values,
 * pack/totalLength/messageLength and reading the coded message back.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

/* tc_new_bufr_template.py:484-491 - the descriptor list, set verbatim */
static const long kUnexpanded[] = { 1030, 1033, 1034, 1032, 1025, 1027,
                                    1090, 1091, 1092, 301011, 301012,
                                    8005, 301023, 8005, 301023,
                                    10051, 8005, 301023, 11012,
                                    107003, 19003, 105004, 5021, 5021, 201131, 19004, 201000,
                                    116000, 31001, 8021, 4024, 8005, 301023,
                                    10051, 8005, 301023, 11012, 107003, 19003,
                                    105004, 5021, 5021, 201131, 19004, 201000 };
static const size_t kNUnexpanded = sizeof(kUnexpanded) / sizeof(kUnexpanded[0]);

/* tc_new_bufr_template.py:712-715 - the three wind thresholds, the 4 bearing quadrants and the
 * conversion of the radii from nautical miles to metres */
static const double kWindThreshold[3] = { 17.5, 25.7, 32.9 };
static const double kBearingStart[4] = { 0, 90, 180, 270 };
static const double kBearingEnd[4] = { 90, 180, 270, 0 };
static const double kNauticalMile = 1852.0;

/* number of ensemble members (subsets) encoded in the test track */
#define N_MEMBERS 2

/* the _lbl_* counters of the Python encoder: they number the "#N#key" occurrences */
struct Labels
{
    int mas, lat, lon, p, ws, wst, ba, efR, ts, tp;
};

static int key(char* buf, size_t size, int n, const char* name)
{
    if ((size_t)sprintf(buf, "#%d#%s", n, name) >= size) {
        return -1;
    }
    return 0;
}

/* write_pressure_wind_block(): the block of one member group, written with codes_set_array so
 * that each subset gets its own value (the nMembers != 1 branch of the Python encoder) */
static int write_pressure_wind_block(codes_handle* h, struct Labels* lbl, int ix,
                                     const double* lat, const double* lon, const double* pres,
                                     const double* latw, const double* lonw, const double* wind,
                                     const double (*rad)[2])
{
    char k[160];
    long mas[2];
    double p[2];
    double r[2];
    int i, j;

    /* 08 005: 5 = location of the storm in the analysis (ix == 0), 1 = storm centre for a step */
    mas[0] = mas[1] = (ix == 0) ? 5 : 1;
    ++lbl->mas;
    CHECK(key(k, sizeof k, lbl->mas, "meteorologicalAttributeSignificance") == 0);
    CHECK(codes_set_long_array(h, k, mas, N_MEMBERS) == 0);

    ++lbl->lat;
    CHECK(key(k, sizeof k, lbl->lat, "latitude") == 0);
    CHECK(codes_set_double_array(h, k, (double*)lat, N_MEMBERS) == 0);

    ++lbl->lon;
    CHECK(key(k, sizeof k, lbl->lon, "longitude") == 0);
    CHECK(codes_set_double_array(h, k, (double*)lon, N_MEMBERS) == 0);

    /* pData = np.where(pData != MISSING, pData * 100.0, MISSING) - hPa to Pa */
    for (i = 0; i < N_MEMBERS; ++i)
        p[i] = pres[i] * 100.0;
    ++lbl->p;
    CHECK(key(k, sizeof k, lbl->p, "pressureReducedToMeanSeaLevel") == 0);
    CHECK(codes_set_double_array(h, k, p, N_MEMBERS) == 0);

    /* 08 003: location of the maximum wind */
    mas[0] = mas[1] = 3;
    ++lbl->mas;
    CHECK(key(k, sizeof k, lbl->mas, "meteorologicalAttributeSignificance") == 0);
    CHECK(codes_set_long_array(h, k, mas, N_MEMBERS) == 0);

    ++lbl->lat;
    CHECK(key(k, sizeof k, lbl->lat, "latitude") == 0);
    CHECK(codes_set_double_array(h, k, (double*)latw, N_MEMBERS) == 0);

    ++lbl->lon;
    CHECK(key(k, sizeof k, lbl->lon, "longitude") == 0);
    CHECK(codes_set_double_array(h, k, (double*)lonw, N_MEMBERS) == 0);

    ++lbl->ws;
    CHECK(key(k, sizeof k, lbl->ws, "windSpeedAt10M") == 0);
    CHECK(codes_set_double_array(h, k, (double*)wind, N_MEMBERS) == 0);

    /* write_bearing_azimuth_block(): 3 thresholds, each with 4 quadrant bearing pairs and the 4
     * effective radii (metres); the bearings and thresholds are the same for every member, so
     * the encoder writes them with codes_set (scalar) */
    for (i = 0; i < 3; ++i) {
        ++lbl->wst;
        CHECK(key(k, sizeof k, lbl->wst, "windSpeedThreshold") == 0);
        CHECK(codes_set_double(h, k, kWindThreshold[i]) == 0);
        for (j = 0; j < 4; ++j) {
            ++lbl->ba;
            CHECK(key(k, sizeof k, lbl->ba, "bearingOrAzimuth") == 0);
            CHECK(codes_set_double(h, k, kBearingStart[j]) == 0);
            ++lbl->ba;
            CHECK(key(k, sizeof k, lbl->ba, "bearingOrAzimuth") == 0);
            CHECK(codes_set_double(h, k, kBearingEnd[j]) == 0);
            /* values = effRad[:, ithreshold] with ithreshold running over the 12 columns */
            r[0] = rad[12 * ix + 4 * i + j][0] * kNauticalMile;
            r[1] = rad[12 * ix + 4 * i + j][1] * kNauticalMile;
            ++lbl->efR;
            CHECK(key(k, sizeof k, lbl->efR,
                      "effectiveRadiusWithRespectToWindSpeedsAboveThreshold") == 0);
            CHECK(codes_set_double_array(h, k, r, N_MEMBERS) == 0);
        }
    }
    return 0;
}

/* write_step_block(): timeSignificance 4, timePeriod 6*step, then the same block */
static int write_step_block(codes_handle* h, struct Labels* lbl, int ix,
                            const double* lat, const double* lon, const double* pres,
                            const double* latw, const double* lonw, const double* wind,
                            const double (*rad)[2])
{
    char k[160];
    ++lbl->ts;
    CHECK(key(k, sizeof k, lbl->ts, "timeSignificance") == 0);
    CHECK(codes_set_long(h, k, 4) == 0);
    ++lbl->tp;
    CHECK(key(k, sizeof k, lbl->tp, "timePeriod") == 0);
    CHECK(codes_set_long(h, k, 6 * ix) == 0);
    return write_pressure_wind_block(h, lbl, ix, lat, lon, pres, latw, lonw, wind, rad);
}

/* bufr_encode() from tc_new_bufr_template.py, for BUFR edition 3 or 4 */
static int encode_track(long edition, const char* outfile, size_t* written)
{
    char sample[64];
    char k[160];
    codes_handle* h = NULL;
    struct Labels lbl;
    long repl[1];
    double lat[N_MEMBERS] = { 12.5, 12.5 };
    double lon[N_MEMBERS] = { -45.5, -45.5 };
    double latw[N_MEMBERS] = { 13.0, 13.1 };
    double lonw[N_MEMBERS] = { -46.0, -46.1 };
    double pres[N_MEMBERS] = { 998.5, 999.5 };
    double wind[N_MEMBERS] = { 28.5, 30.5 };
    double rad[24][2];
    long members[N_MEMBERS] = { 51, 52 };
    long types[N_MEMBERS] = { 0, 0 };
    const void* msg = NULL;
    size_t len = 0;
    long totalLength = 0;
    FILE* f = NULL;
    int i, j;

    memset(&lbl, 0, sizeof lbl);
    /* 24 radii (2 blocks x 3 thresholds x 4 quadrants), distinct per member so that the
     * compression of equal values cannot hide a wrong value */
    for (i = 0; i < 24; ++i)
        for (j = 0; j < N_MEMBERS; ++j)
            rad[i][j] = 20.0 + i + 5 * j;

    sprintf(sample, "BUFR%ld_local_satellite", edition);
    /* ibufr = codes_bufr_new_from_samples('BUFR{0}_local_satellite'.format(self.version)) */
    h = codes_bufr_handle_new_from_samples(NULL, sample);
    CHECK(h != NULL);

    /* codes_set_array(ibufr, 'inputDelayedDescriptorReplicationFactor', (maxNumSteps,)) */
    repl[0] = 1; /* one 6-hourly forecast step */
    CHECK(codes_set_long_array(h, "inputDelayedDescriptorReplicationFactor", repl, 1) == 0);

    CHECK(codes_set_long(h, "edition", edition) == 0);
    CHECK(codes_set_long(h, "masterTableNumber", 0) == 0);
    CHECK(codes_set_long(h, "bufrHeaderSubCentre", 0) == 0);
    CHECK(codes_set_long(h, "bufrHeaderCentre", 98) == 0);
    CHECK(codes_set_long(h, "updateSequenceNumber", 0) == 0);
    CHECK(codes_set_long(h, "dataCategory", 7) == 0);
    CHECK(codes_set_long(h, "dataSubCategory", 32) == 0);
    /* internationalDataSubCategory is set for edition 4 only: 4 = ML ensemble */
    if (edition == 4) CHECK(codes_set_long(h, "internationalDataSubCategory", 4) == 0);
    CHECK(codes_set_long(h, "masterTablesVersionNumber", 35) == 0);
    CHECK(codes_set_long(h, "localTablesVersionNumber", 0) == 0);
    /* edition 3 stores the year of the century, edition 4 the full year */
    if (edition == 3) {
        CHECK(codes_set_long(h, "typicalYearOfCentury", 24) == 0);
    }
    else {
        CHECK(codes_set_long(h, "typicalYear", 2024) == 0);
    }
    CHECK(codes_set_long(h, "typicalMonth", 5) == 0);
    CHECK(codes_set_long(h, "typicalDay", 17) == 0);
    CHECK(codes_set_long(h, "typicalHour", 6) == 0);
    CHECK(codes_set_long(h, "typicalMinute", 0) == 0);
    CHECK(codes_set_long(h, "rdbType", 8) == 0);
    CHECK(codes_set_long(h, "oldSubtype", 32) == 0);
    CHECK(codes_set_long(h, "localYear", 2024) == 0);
    CHECK(codes_set_long(h, "localMonth", 5) == 0);
    CHECK(codes_set_long(h, "localDay", 17) == 0);
    CHECK(codes_set_long(h, "localHour", 6) == 0);
    CHECK(codes_set_long(h, "localMinute", 0) == 0);
    CHECK(codes_set_long(h, "localSecond", 0) == 0);
    CHECK(codes_set_long(h, "rdbtimeDay", 0) == 0);
    CHECK(codes_set_long(h, "rdbtimeHour", 0) == 0);
    CHECK(codes_set_long(h, "rdbtimeMinute", 0) == 0);
    CHECK(codes_set_long(h, "rdbtimeSecond", 0) == 0);
    CHECK(codes_set_long(h, "rectimeDay", 0) == 0);
    CHECK(codes_set_long(h, "rectimeHour", 0) == 0);
    CHECK(codes_set_long(h, "rectimeMinute", 0) == 0);
    CHECK(codes_set_long(h, "rectimeSecond", 0) == 0);
    CHECK(codes_set_long(h, "correction1", 0) == 0);
    CHECK(codes_set_long(h, "correction1Part", 0) == 0);
    CHECK(codes_set_long(h, "correction2", 0) == 0);
    CHECK(codes_set_long(h, "correction2Part", 0) == 0);
    CHECK(codes_set_long(h, "correction3", 0) == 0);
    CHECK(codes_set_long(h, "correction3Part", 0) == 0);
    CHECK(codes_set_long(h, "correction4", 0) == 0);
    CHECK(codes_set_long(h, "correction4Part", 0) == 0);
    CHECK(codes_set_long(h, "qualityControl", 0) == 0);
    CHECK(codes_set_long(h, "newSubtype", 0) == 0);
    CHECK(codes_set_long(h, "numberOfSubsets", N_MEMBERS) == 0);
    /* the section 2 keys must not be missing or MARS cannot store the message: the encoder puts
     * the first valid observation position in localLatitude1/localLongitude1 */
    CHECK(codes_set_double(h, "localLongitude1", lon[0]) == 0);
    CHECK(codes_set_double(h, "localLatitude1", lat[0]) == 0);
    CHECK(codes_set_double(h, "localLongitude2", lon[0]) == 0);
    CHECK(codes_set_double(h, "localLatitude2", lat[0]) == 0);
    CHECK(codes_set_long(h, "localNumberOfObservations", N_MEMBERS) == 0);
    CHECK(codes_set_long(h, "satelliteID", 0) == 0);
    CHECK(codes_set_long(h, "observedData", 0) == 0);
    /* compressedData: 0 for a single member, 1 for an ensemble */
    CHECK(codes_set_long(h, "compressedData", 1) == 0);

    CHECK(codes_set_long_array(h, "unexpandedDescriptors", (long*)kUnexpanded, kNUnexpanded) == 0);

    CHECK(codes_set_long(h, "centre", 98) == 0);
    /* codes_set(ibufr, 'subCentre', CODES_MISSING_LONG) */
    CHECK(codes_set_long(h, "subCentre", CODES_MISSING_LONG) == 0);
    CHECK(codes_set_long(h, "generatingApplication", 1) == 0);
    /* ReadTracks.F90 writes the identifier as 3 characters, longStormName is right-justified in
     * exactly 10 characters; both are the fixed widths of the IA5 descriptors 0 01 025/0 01 027 */
    {
        const char* stormId = "10S";
        const char* stormName = "    ALVARO";
        size_t n = strlen(stormId);
        CHECK(codes_set_string(h, "stormIdentifier", (char*)stormId, &n) == 0);
        n = strlen(stormName);
        CHECK(codes_set_string(h, "longStormName", (char*)stormName, &n) == 0);
        n = 4;
        CHECK(codes_set_string(h, "numericalModelIdentifier", (char*)"AIFS", &n) == 0);
    }
    CHECK(codes_set_long(h, "techniqueForMakingUpInitialPerturbations", 255) == 0);
    CHECK(codes_set_long_array(h, "ensembleMemberNumber", members, N_MEMBERS) == 0);
    CHECK(codes_set_long_array(h, "ensembleForecastType", types, N_MEMBERS) == 0);
    CHECK(codes_set_long(h, "year", 2024) == 0);
    CHECK(codes_set_long(h, "month", 5) == 0);
    CHECK(codes_set_long(h, "day", 17) == 0);
    CHECK(codes_set_long(h, "hour", 6) == 0);
    CHECK(codes_set_long(h, "minute", 0) == 0);

    /* the storm centre block: meteorologicalAttributeSignificance 1 then its position */
    {
        long one[N_MEMBERS] = { 1, 1 };
        ++lbl.mas;
        CHECK(key(k, sizeof k, lbl.mas, "meteorologicalAttributeSignificance") == 0);
        CHECK(codes_set_long_array(h, k, one, N_MEMBERS) == 0);
        ++lbl.lat;
        CHECK(key(k, sizeof k, lbl.lat, "latitude") == 0);
        CHECK(codes_set_double_array(h, k, lat, N_MEMBERS) == 0);
        ++lbl.lon;
        CHECK(key(k, sizeof k, lbl.lon, "longitude") == 0);
        CHECK(codes_set_double_array(h, k, lon, N_MEMBERS) == 0);
    }

    CHECK(write_pressure_wind_block(h, &lbl, 0, lat, lon, pres, latw, lonw, wind, rad) == 0);
    CHECK(write_step_block(h, &lbl, 1, lat, lon, pres, latw, lonw, wind, rad) == 0);
    /* 5 attribute groups, 5 latitudes, 5 longitudes, 2 pressures, 2 winds, 6 thresholds,
     * 48 bearings and 24 radii - the same counts the encoder's _lbl_ counters reach */
    CHECK(lbl.mas == 5);
    CHECK(lbl.lat == 5);
    CHECK(lbl.lon == 5);
    CHECK(lbl.p == 2);
    CHECK(lbl.ws == 2);
    CHECK(lbl.wst == 6);
    CHECK(lbl.ba == 48);
    CHECK(lbl.efR == 24);

    /* codes_set(ibufr, "pack", 1); then the real size, which the encoder says replaces "the
     * wrong totalLength from the BUFR SAMPLE" so that MARS can archive the message */
    CHECK(codes_set_long(h, "pack", 1) == 0);
    CHECK(codes_get_long(h, "totalLength", &totalLength) == 0);
    CHECK(codes_get_message(h, &msg, &len) == 0);
    CHECK(totalLength == (long)len);
    CHECK(len > 100);
    CHECK(memcmp((const char*)msg, "BUFR", 4) == 0);
    CHECK(memcmp((const char*)msg + len - 4, "7777", 4) == 0);
    CHECK(codes_set_long(h, "messageLength", (long)len) == 0);
    /* setting messageLength must not change the coded message */
    CHECK(codes_get_message(h, &msg, &len) == 0);
    CHECK(totalLength == (long)len);

    f = fopen(outfile, "wb");
    CHECK(f != NULL);
    /* codes_write(ibufr, fout) is a thin wrapper of codes_get_message + fwrite */
    CHECK(fwrite(msg, 1, len, f) == len);
    CHECK(fclose(f) == 0);
    codes_handle_delete(h);
    *written = len;
    return 0;
}

/* get a "#N#key" that the encoder filled with one value per member */
static int check_member_array(codes_handle* h, int n, const char* name, double v0, double v1,
                              double tol)
{
    char k[160];
    double v[2] = { 0, 0 };
    size_t size = 0;
    size_t got = 2;
    CHECK(key(k, sizeof k, n, name) == 0);
    /* the values of the replicated descriptor are one per subset */
    CHECK(codes_get_size(h, k, &size) == 0);
    CHECK(size == N_MEMBERS);
    CHECK(codes_get_double_array(h, k, v, &got) == 0);
    CHECK(got == N_MEMBERS);
    CHECK(v[0] > v0 - tol && v[0] < v0 + tol);
    CHECK(v[1] > v1 - tol && v[1] < v1 + tol);
    return 0;
}

/* get a "#N#key" that the encoder filled with codes_set (same value in every subset), which
 * BUFR compression stores once */
static int check_single(codes_handle* h, const char* name, double expect, double tol)
{
    double v = 0;
    size_t size = 0;
    CHECK(codes_get_size(h, name, &size) == 0);
    CHECK(size == 1);
    CHECK(codes_get_double(h, name, &v) == 0);
    CHECK(v > expect - tol && v < expect + tol);
    return 0;
}

/* read the file back (bufr_new_from_file + unpack) and check what was really coded */
static int check_track(long edition, const char* infile)
{
    codes_handle* h = NULL;
    int err = 0;
    long l = 0;
    size_t size = 0;
    FILE* f = fopen(infile, "rb");
    long pos;

    CHECK(f != NULL);
    h = codes_bufr_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL);
    CHECK(err == CODES_SUCCESS);
    CHECK(codes_set_long(h, "unpack", 1) == 0);

    /* the section 0-3 content the disseminated product must have */
    CHECK(codes_get_long(h, "edition", &l) == 0 && l == edition);
    CHECK(codes_get_long(h, "masterTableNumber", &l) == 0 && l == 0);
    CHECK(codes_get_long(h, "dataCategory", &l) == 0 && l == 7);
    CHECK(codes_get_long(h, "dataSubCategory", &l) == 0 && l == 32);
    CHECK(codes_get_long(h, "masterTablesVersionNumber", &l) == 0 && l == 35);
    CHECK(codes_get_long(h, "localTablesVersionNumber", &l) == 0 && l == 0);
    CHECK(codes_get_long(h, "numberOfSubsets", &l) == 0 && l == N_MEMBERS);
    CHECK(codes_get_long(h, "compressedData", &l) == 0 && l == 1);
    CHECK(codes_get_long(h, "centre", &l) == 0 && l == 98);
    /* rdbType=8 and oldSubtype=32 are what MARS uses to recognise the product */
    CHECK(codes_get_long(h, "rdbType", &l) == 0 && l == 8);
    CHECK(codes_get_long(h, "oldSubtype", &l) == 0 && l == 32);
    /* subCentre was set to CODES_MISSING_LONG */
    CHECK(codes_is_missing(h, "subCentre", &err) == 1);

    /* the totalLength in the message is the size of the file (that is why the encoder packs
     * before writing: it copies totalLength into messageLength) */
    CHECK(codes_get_long(h, "totalLength", &l) == 0);
    CHECK(fseek(f, 0, SEEK_END) == 0);
    pos = ftell(f);
    CHECK(pos == l);
    CHECK(fseek(f, 0, SEEK_SET) == 0);
    /* reading the whole message must give the same length again */
    {
        const void* msg = NULL;
        size_t len = 0;
        CHECK(codes_get_message(h, &msg, &len) == 0);
        CHECK((long)len == pos);
    }

    /* the 45 descriptors of the template, unchanged and in order */
    CHECK(codes_get_size(h, "unexpandedDescriptors", &size) == 0);
    CHECK(size == kNUnexpanded);
    {
        long desc[64];
        size_t n = 64;
        CHECK(codes_get_long_array(h, "unexpandedDescriptors", desc, &n) == 0);
        CHECK(n == kNUnexpanded);
        CHECK(desc[0] == 1030);
        CHECK(desc[1] == 1033);
        CHECK(desc[11] == 8005);
        CHECK(desc[kNUnexpanded - 1] == 201000);
    }

    /* the storm identification, in the fixed-width IA5 descriptors */
    {
        char buf[64];
        size_t blen = sizeof buf;
        CHECK(codes_get_string(h, "stormIdentifier", buf, &blen) == 0);
        CHECK(strcmp(buf, "10S") == 0);
        blen = sizeof buf;
        CHECK(codes_get_string(h, "longStormName", buf, &blen) == 0);
        CHECK(strcmp(buf, "    ALVARO") == 0);
        blen = sizeof buf;
        CHECK(codes_get_string(h, "numericalModelIdentifier", buf, &blen) == 0);
        CHECK(strcmp(buf, "AIFS") == 0);
    }

    /* the storm centre: significance 1 and the observation position (0 05 001 / 0 06 002 have a
     * resolution of 0.01 degrees) */
    CHECK(check_single(h, "#1#meteorologicalAttributeSignificance", 1, 0.001) == 0);
    CHECK(check_single(h, "#1#latitude", 12.5, 0.005) == 0);
    CHECK(check_single(h, "#1#longitude", -45.5, 0.005) == 0);

    /* analysis block: significance 5 (location in the analysis), the pressure in Pa (the encoder
     * multiplies hPa by 100; descriptor 0 10 051 has a resolution of 10 Pa) */
    CHECK(check_single(h, "#2#meteorologicalAttributeSignificance", 5, 0.001) == 0);
    CHECK(check_member_array(h, 1, "pressureReducedToMeanSeaLevel", 99850.0, 99950.0, 5.0) == 0);
    /* location of the maximum wind: significance 3, its position and the 10 m wind speed
     * (0 11 012 has a resolution of 0.1 m/s) */
    CHECK(check_single(h, "#3#meteorologicalAttributeSignificance", 3, 0.001) == 0);
    CHECK(check_member_array(h, 3, "latitude", 13.0, 13.1, 0.005) == 0);
    CHECK(check_member_array(h, 3, "longitude", -46.0, -46.1, 0.005) == 0);
    CHECK(check_member_array(h, 1, "windSpeedAt10M", 28.5, 30.5, 0.05) == 0);

    /* the wind radii block: the thresholds are integers (17.5 -> 18, 25.7 -> 26, 32.9 -> 33) and
     * the bearings are the 4 quadrant pairs; the radii come back in metres, rounded to the 100 m
     * resolution of the ECMWF local descriptor 1 90 004 (which the app widened to 14 bits in
     * 2020 to allow radii up to 1630 km) */
    CHECK(check_single(h, "#1#windSpeedThreshold", 18, 0.001) == 0);
    CHECK(check_single(h, "#2#windSpeedThreshold", 26, 0.001) == 0);
    CHECK(check_single(h, "#3#windSpeedThreshold", 33, 0.001) == 0);
    CHECK(check_single(h, "#1#bearingOrAzimuth", 0, 0.001) == 0);
    CHECK(check_single(h, "#2#bearingOrAzimuth", 90, 0.001) == 0);
    CHECK(check_single(h, "#3#bearingOrAzimuth", 90, 0.001) == 0);
    CHECK(check_single(h, "#4#bearingOrAzimuth", 180, 0.001) == 0);
    CHECK(check_single(h, "#7#bearingOrAzimuth", 270, 0.001) == 0);
    CHECK(check_single(h, "#8#bearingOrAzimuth", 0, 0.001) == 0);
    /* first radius of the first threshold: 20 NM = 37040 m and 25 NM = 46300 m */
    CHECK(check_member_array(h, 1,
                             "effectiveRadiusWithRespectToWindSpeedsAboveThreshold",
                             37000.0, 46300.0, 50.0) == 0);
    /* last radius of the analysis block: i = 11 -> 31 NM = 57412 m and 36 NM = 66672 m */
    CHECK(check_member_array(h, 12,
                             "effectiveRadiusWithRespectToWindSpeedsAboveThreshold",
                             57400.0, 66700.0, 50.0) == 0);

    /* the forecast step block */
    CHECK(check_single(h, "#1#timeSignificance", 4, 0.001) == 0);
    CHECK(check_single(h, "#1#timePeriod", 6, 0.001) == 0);
    /* for a step the first significance is 1 (storm centre), not 5 as in the analysis */
    CHECK(check_single(h, "#4#meteorologicalAttributeSignificance", 1, 0.001) == 0);
    CHECK(check_single(h, "#5#meteorologicalAttributeSignificance", 3, 0.001) == 0);
    CHECK(check_member_array(h, 2, "pressureReducedToMeanSeaLevel", 99850.0, 99950.0, 5.0) == 0);
    CHECK(check_member_array(h, 2, "windSpeedAt10M", 28.5, 30.5, 0.05) == 0);
    /* radii of the step block continue the numbering and the column index: #13# is rad[12],
     * i.e. 32 NM = 59264 m and 37 NM = 68524 m */
    CHECK(check_member_array(h, 13,
                             "effectiveRadiusWithRespectToWindSpeedsAboveThreshold",
                             59300.0, 68500.0, 50.0) == 0);
    CHECK(check_single(h, "#25#bearingOrAzimuth", 0, 0.001) == 0);
    /* the very last radius of the message: column 23 -> 43 NM = 79636 m and 48 NM = 88896 m */
    CHECK(check_member_array(h, 24,
                             "effectiveRadiusWithRespectToWindSpeedsAboveThreshold",
                             79600.0, 88900.0, 50.0) == 0);

    codes_handle_delete(h);
    CHECK(fclose(f) == 0);
    return 0;
}

int main()
{
    size_t len4 = 0, len3 = 0;


    /* main() of tc_new_bufr_template.py logs the ecCodes version it runs against */
    CHECK(codes_get_api_version() > 0);

    /* tc_bufr.ksh produces both editions from the same track file */
    CHECK(encode_track(4, "tctracker_temp.bufr4", &len4) == 0);
    CHECK(encode_track(3, "tctracker_temp.bufr", &len3) == 0);
    CHECK(check_track(4, "tctracker_temp.bufr4") == 0);
    CHECK(check_track(3, "tctracker_temp.bufr") == 0);


    CHECK(remove("tctracker_temp.bufr4") == 0);
    CHECK(remove("tctracker_temp.bufr") == 0);
    return 0;
}
