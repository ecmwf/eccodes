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
 * Repository: https://github.com/ecmwf/cyclops (Python, tropical cyclone tracks)
 *
 * cyclops is a Python application: eccodes-python (BUFRMessage/GRIBMessage, gribapi) is a thin
 * wrapper of the C API replicated here.
 *
 * Replicated usage (paths relative to the repo root):
 *   src/cyclops/formats/bufr.py
 *     encode_featurelist(): BUFRWrapper.from_samples("BUFR{3,4}_local_satellite")  [line 380]
 *       -> codes_bufr_handle_new_from_samples
 *     _encode_header() (lines 240-345): the ECMWF local BUFR section 0/1/2 keys set in this exact
 *       order: inputDelayedDescriptorReplicationFactor(np.array([nsteps-1])), edition,
 *       masterTableNumber=0, bufrHeaderSubCentre=0, bufrHeaderCentre=98, updateSequenceNumber=0,
 *       dataCategory=7, internationalDataSubCategory (edition 4 only; 0 = EPS tracks),
 *       dataSubCategory=32, masterTablesVersionNumber=35 (template 316082), localTablesVersionNumber=0,
 *       typicalYear (ed4) / typicalYearOfCentury (ed3) + typicalMonth/Day/Hour/Minute, rdbType=8,
 *       oldSubtype=32, localYear..localSecond, the rdbtime and rectime keys, correction1..4 and
 *       correction{N}Part,
 *       qualityControl=0, newSubtype=0, numberOfSubsets, localLongitude{1,2}/localLatitude{1,2},
 *       localNumberOfObservations, satelliteID=0, observedData=0, compressedData (0 for one subset,
 *       1 for several) and unexpandedDescriptors=np.array([316082])
 *     _encode_featurelist() (lines 160-238): centre, subCentre=None -> set_missing,
 *       generatingApplication=1, stormIdentifier (str), longStormName (right-padded to 10 chars),
 *       techniqueForMakingUpInitialPerturbations=2, ensembleMemberNumber/ensembleForecastType (arrays),
 *       year/month/day/hour/minute, then the "#N#key" elements of _encode_timestep() (lines 113-158):
 *       #N#timeSignificance=4 and #N#timePeriod for every forecast step, #N#
 *       meteorologicalAttributeSignificance (1 = storm centre, 3 = max wind, 4/5 for the analysis
 *       positions), #N#latitude, #N#longitude, #N#pressureReducedToMeanSeaLevel, #N#windSpeedAt10M,
 *       #N#windSpeedThreshold (round(17.5/25.7/32.9) = 18/26/33), #N#bearingOrAzimuth (two per
 *       bearing, 8 per threshold) and #N#effectiveRadiusWithRespectToWindSpeedsAboveThreshold;
 *       a point that is None is encoded as CODES_MISSING_DOUBLE in every element (lines 43-77)
 *     bufr.pack() / bufr.unpack() (via src/cyclops/formats/_bufrutils.py BUFRWrapper, which for old
 *       bindings also reads totalLength and writes messageLength), message.write_to(file)
 *     decode_meta() (lines 348-366) and decode_featurelist() (lines 505-560): unexpandedDescriptors
 *       decides the shape of the wind radii (316082 -> 3 thresholds x 4 bearings),
 *       delayedDescriptorReplicationFactor gives the number of steps, ensembleMemberNumber/ensembleForecastType, the
 *       "#N#" reads with a fresh per-key counter (_RankHelper, line 369), get(key, default) which
 *       returns the default only when the key does not exist (decode_meta uses it for
 *       stormIdentifier, falling back to stormIdentifierLong), localDate/localTime as strings
 *       (make_datetime in _bufrutils.py parses "%Y%m%d" and "%H%M"/"%H"), longStormName is stripped,
 *       and the message is packed again before being written out
 *   src/cyclops/deduplicate_bufr.py (lines 36-52): unpack -> decode_meta -> pack -> write_to, i.e.
 *       a message must survive an unpack/pack round trip unchanged
 *   src/cyclops/aggregate_tracks.py (lines 170-198): reads back a BUFR file with
 *       eccodes.FileReader(..., CODES_PRODUCT_BUFR) and appends BUFR3 and BUFR4 messages to one file
 *   src/cyclops/strike_probability.py (lines 33-81, 153-232): template["numberOfDataPoints"],
 *       message.get_array("latitudes"/"longitudes"), template.get("edition"), template.copy() ->
 *       codes_clone, msg.set(dict) in insertion order for the GRIB1 branch bitsPerValue=8,
 *       indicatorOfTypeOfLevel=1, timeRangeIndicator=2, localDefinitionNumber=5, marsType="ep",
 *       localDecimalScaleFactor=0, dataDate, dataTime, stepRange="START-END", then
 *       msg.set_missing() for every None value and msg.set_array("values", prob), msg.write_to(f).
 *       The bindings' check_values=True (default for edition 1) reads every key back after setting it
 *   src/cyclops/stormtypes.py (lines 30-58): grib_metadata() -> GRIB1 thresholdIndicator=1,
 *       lowerThreshold=<wind speed threshold>, upperThreshold=None (set missing), paramId=131091/
 *       131089/131090; GRIB2 (experimental) parameterNumber from {131091: 7, 131089: 6, 131090: 5}
 *
 * Aspect protected: the BUFR encoding and decoding API (local samples, ECMWF local section 2 keys,
 * unexpanded descriptors with delayed replication, the generated "#N#" element names with the
 * per-key counter, missing elements, pack/unpack/totalLength/messageLength), plus the GRIB keys and
 * the values/grid round trip that the probability-of-strike product depends on.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "apps_test.h"

/* The "#N#" prefix numbering of src/cyclops/formats/bufr.py (_RankHelper + Counter): one counter
   per key name, incremented in the order the key is written */
typedef struct
{
    int met, lat, lon, pres, wind, thr, bear, rad, tsig, tper;
} ranks;

static const char* rank_next(int* counter, char* buf, size_t size, const char* name)
{
    *counter += 1;
    snprintf(buf, size, "#%d#%s", *counter, name);
    return buf;
}

/* The track written by encode_track() and checked by check_track(): 2 ensemble members, 3 steps
   of 6 hours. Every latitude/longitude is a multiple of 0.01, the coded resolution of
   the descriptors in template 316082, so that the values survive the BUFR binary coding exactly */
#define NM       2
#define NS       3
#define NTHR     3
#define NBEAR    4
#define INIT_LAT 12.5
#define INIT_LON 131.25
/* _WRAD_TH_3 = [17.5, 25.7, 32.9] coded with round() (bufr.py line 145) */
static const double kThresholds[NTHR] = { 18.0, 26.0, 33.0 };
/* _WRAD_B = [0.0, 90.0, 180.0, 270.0] */
static const double kBearings[NBEAR] = { 0.0, 90.0, 180.0, 270.0 };

static double p_lat1(int s, int m)
{ return 10.0 + 1.25 * s + 0.5 * m; }
static double p_lon1(int s, int m)
{ return 130.0 + 1.5 * s + 0.25 * m; }
static double p_pres(int s, int m)
{ return 98200.0 - 250.0 * s + 100.0 * m; }
static double p_lat2(int s, int m)
{ return 10.12 + 1.25 * s + 0.5 * m; }
static double p_lon2(int s, int m)
{ return 129.88 + 1.5 * s + 0.25 * m; }
static double p_vel(int s, int m)
{ return 27.5 + 2.5 * s + 1.0 * m; }
static double p_rad(int i, int j, int s, int m)
{
    return 50000.0 * (i + 1) + 10000.0 * j + 1000.0 * s + 500.0 * m;
}
/* member 1 has no point at the last step: _points_to_array() fills the record with the missing
   value (bufr.py lines 43-77) and _array_to_points() turns it back into None */
static int p_missing(int s, int m)
{ return s == NS - 1 && m == 1; }

/* Decoded comparison: the descriptors of template 316082 are coded in hundredths or coarser, so
   1e-6 is far below the coded resolution while still catching a change of scale or reference */
#define CLOSE(a, b) (fabs((a) - (b)) < 1e-6)
/* the per-member values of one element of one step, with the missing points filled in */
static void fill(double* arr, double (*fn)(int, int), int s)
{
    int m;
    for (m = 0; m < NM; m++) {
        arr[m] = p_missing(s, m) ? CODES_MISSING_DOUBLE : fn(s, m);
    }
}

/* encode_featurelist(): build one BUFR message for a forecast track and write it to a file */
static int encode_track(int edition, const char* fname, size_t* msg_len)
{
    char sample[64];
    char key[64];
    codes_handle* h = NULL;
    ranks r;
    long repl[1];
    long descr[1];
    long members[NM];
    long etypes[NM];
    double pos[NM];
    double arr[NM];
    int i, j, m, s;
    long total = 0;
    size_t len = 0;
    size_t slen = 0;
    const void* msg = NULL;
    FILE* out = NULL;

    memset(&r, 0, sizeof(r));

    /* BUFRWrapper.from_samples(f"BUFR{edition}_local_satellite") (bufr.py line 380) */
    sprintf(sample, "BUFR%d_local_satellite", edition);
    h = codes_bufr_handle_new_from_samples(NULL, sample);
    CHECK(h != NULL);

    /* _encode_header(): "inputDelayedDescriptorReplicationFactor", np.array([nsteps - 1]) */
    repl[0] = NS - 1;
    CHECK(codes_set_long_array(h, "inputDelayedDescriptorReplicationFactor", repl, 1) == 0);
    CHECK(codes_set_long(h, "edition", edition) == 0);
    CHECK(codes_set_long(h, "masterTableNumber", 0) == 0);
    CHECK(codes_set_long(h, "bufrHeaderSubCentre", 0) == 0);
    CHECK(codes_set_long(h, "bufrHeaderCentre", 98) == 0);
    CHECK(codes_set_long(h, "updateSequenceNumber", 0) == 0);
    CHECK(codes_set_long(h, "dataCategory", 7) == 0);
    /* internationalDataSubCategory exists in edition 4 only: 0 = "Forecast TC tracks from EPS" */
    if (edition == 4) {
        CHECK(codes_set_long(h, "internationalDataSubCategory", 0) == 0);
    }
    CHECK(codes_set_long(h, "dataSubCategory", 32) == 0);
    CHECK(codes_set_long(h, "masterTablesVersionNumber", 35) == 0);
    CHECK(codes_set_long(h, "localTablesVersionNumber", 0) == 0);
    /* edition 3 keeps the year of the century, edition 4 the full year */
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
    /* the rdbtime and rectime keys, then correction1..4 with its Part, all zeroed */
    {
        const char* bases[2] = { "rdbtime", "rectime" };
        const char* units[4] = { "Day", "Hour", "Minute", "Second" };
        int b, u;
        for (b = 0; b < 2; b++) {
            for (u = 0; u < 4; u++) {
                sprintf(key, "%s%s", bases[b], units[u]);
                CHECK(codes_set_long(h, key, 0) == 0);
            }
        }
        for (i = 1; i <= 4; i++) {
            sprintf(key, "correction%d", i);
            CHECK(codes_set_long(h, key, 0) == 0);
            sprintf(key, "correction%dPart", i);
            CHECK(codes_set_long(h, key, 0) == 0);
        }
    }
    CHECK(codes_set_long(h, "qualityControl", 0) == 0);
    CHECK(codes_set_long(h, "newSubtype", 0) == 0);
    CHECK(codes_set_long(h, "numberOfSubsets", NM) == 0);
    /* "MARS needs a valid value": both local position pairs get the initial position */
    for (i = 1; i <= 2; i++) {
        sprintf(key, "localLongitude%d", i);
        CHECK(codes_set_double(h, key, INIT_LON) == 0);
        sprintf(key, "localLatitude%d", i);
        CHECK(codes_set_double(h, key, INIT_LAT) == 0);
    }
    CHECK(codes_set_long(h, "localNumberOfObservations", NM) == 0);
    CHECK(codes_set_long(h, "satelliteID", 0) == 0);
    CHECK(codes_set_long(h, "observedData", 0) == 0);
    /* compressedData is 0 for a single subset and 1 for several (bufr.py line 341) */
    CHECK(codes_set_long(h, "compressedData", NM == 1 ? 0 : 1) == 0);
    descr[0] = 316082;
    CHECK(codes_set_long_array(h, "unexpandedDescriptors", descr, 1) == 0);

    /* _encode_featurelist(): the unranked 001/301 descriptors of the template */
    CHECK(codes_set_long(h, "centre", 98) == 0);
    CHECK(codes_set_missing(h, "subCentre") == 0);
    CHECK(codes_set_long(h, "generatingApplication", 1) == 0);
    slen = 3;
    CHECK(codes_set_string(h, "stormIdentifier", "001", &slen) == 0);
    /* f"{flist.tc_name:>10}": the name is right-padded to the width of the descriptor */
    slen = strlen("   CYCLOPS");
    CHECK(codes_set_string(h, "longStormName", "   CYCLOPS", &slen) == 0);
    CHECK(codes_set_long(h, "techniqueForMakingUpInitialPerturbations", 2) == 0);
    for (m = 0; m < NM; m++) {
        members[m] = m;
        /* ensTypes is 4 (EPS member), 1 for the control and 0 for the high-resolution member */
        etypes[m] = m == 0 ? 1 : 4;
    }
    CHECK(codes_set_long_array(h, "ensembleMemberNumber", members, NM) == 0);
    CHECK(codes_set_long_array(h, "ensembleForecastType", etypes, NM) == 0);
    CHECK(codes_set_long(h, "year", 2024) == 0);
    CHECK(codes_set_long(h, "month", 5) == 0);
    CHECK(codes_set_long(h, "day", 17) == 0);
    CHECK(codes_set_long(h, "hour", 6) == 0);
    CHECK(codes_set_long(h, "minute", 0) == 0);

    /* the initial position: meteorologicalAttributeSignificance 1, rank #1# */
    CHECK(codes_set_double(h, rank_next(&r.met, key, sizeof key, "meteorologicalAttributeSignificance"), 1.0) == 0);
    CHECK(codes_set_double(h, rank_next(&r.lat, key, sizeof key, "latitude"), INIT_LAT) == 0);
    CHECK(codes_set_double(h, rank_next(&r.lon, key, sizeof key, "longitude"), INIT_LON) == 0);
    /* _encode_timestep(): the ranked elements of every step, in the generator's order */
    for (s = 0; s < NS; s++) {
        if (s > 0) {
            /* timeSignificance 4 = start of the forecast period, timePeriod in hours */
            CHECK(codes_set_double(h, rank_next(&r.tsig, key, sizeof key, "timeSignificance"), 4.0) == 0);
            CHECK(codes_set_double(h, rank_next(&r.tper, key, sizeof key, "timePeriod"), 6.0 * s) == 0);
        }
        for (m = 0; m < NM; m++) {
            /* step 0: 5 = storm in the analysis for the unperturbed members, 4 = perturbed;
               later steps: 1 = storm centre */
            pos[m] = (s == 0) ? (etypes[m] == 4 ? 4.0 : 5.0) : 1.0;
        }
        CHECK(codes_set_double_array(h, rank_next(&r.met, key, sizeof key, "meteorologicalAttributeSignificance"), pos, NM) == 0);
        fill(arr, p_lat1, s);
        CHECK(codes_set_double_array(h, rank_next(&r.lat, key, sizeof key, "latitude"), arr, NM) == 0);
        fill(arr, p_lon1, s);
        CHECK(codes_set_double_array(h, rank_next(&r.lon, key, sizeof key, "longitude"), arr, NM) == 0);
        fill(arr, p_pres, s);
        CHECK(codes_set_double_array(h, rank_next(&r.pres, key, sizeof key, "pressureReducedToMeanSeaLevel"), arr, NM) == 0);

        /* the maximum wind position: meteorologicalAttributeSignificance 3 */
        for (m = 0; m < NM; m++) {
            pos[m] = 3.0;
        }
        CHECK(codes_set_double_array(h, rank_next(&r.met, key, sizeof key, "meteorologicalAttributeSignificance"), pos, NM) == 0);
        fill(arr, p_lat2, s);
        CHECK(codes_set_double_array(h, rank_next(&r.lat, key, sizeof key, "latitude"), arr, NM) == 0);
        fill(arr, p_lon2, s);
        CHECK(codes_set_double_array(h, rank_next(&r.lon, key, sizeof key, "longitude"), arr, NM) == 0);
        fill(arr, p_vel, s);
        CHECK(codes_set_double_array(h, rank_next(&r.wind, key, sizeof key, "windSpeedAt10M"), arr, NM) == 0);

        /* the wind radii: one threshold, then NBEAR bearings (start, end) and one radius array */
        for (i = 0; i < NTHR; i++) {
            CHECK(codes_set_double(h, rank_next(&r.thr, key, sizeof key, "windSpeedThreshold"), kThresholds[i]) == 0);
            for (j = 0; j < NBEAR; j++) {
                double bend = kBearings[(j + 1) % NBEAR];
                CHECK(codes_set_double(h, rank_next(&r.bear, key, sizeof key, "bearingOrAzimuth"), kBearings[j]) == 0);
                CHECK(codes_set_double(h, rank_next(&r.bear, key, sizeof key, "bearingOrAzimuth"), bend) == 0);
                for (m = 0; m < NM; m++) {
                    arr[m] = p_missing(s, m) ? CODES_MISSING_DOUBLE : p_rad(i, j, s, m);
                }
                CHECK(codes_set_double_array(h, rank_next(&r.rad, key, sizeof key, "effectiveRadiusWithRespectToWindSpeedsAboveThreshold"), arr, NM) == 0);
            }
        }
    }

    /* bufr.pack() (via _bufrutils.py) and message.write_to(file): totalLength must be the number
       of bytes of the packed message, and small enough for the legacy shim, which clamps it before
       writing it back as messageLength (_bufrutils.py:29-35). The BUFR key messageLength is an ECMWF
       RDB alias (definitions/bufr/rdb_key.def:34, unsigned[2]) and is NOT the section 0 length: on a
       message that never set it, reading it returns an unrelated value, so only totalLength is used */
    CHECK(codes_set_long(h, "pack", 1) == 0);
    CHECK(codes_get_long(h, "totalLength", &total) == 0);
    CHECK(total > 0 && total <= 65535);
    len = (size_t)total;
    CHECK(codes_get_message(h, &msg, &len) == 0);
    CHECK(len == (size_t)total);
    *msg_len = len;

    out = fopen(fname, "wb");
    CHECK(out != NULL);
    CHECK(fwrite(msg, 1, len, out) == len);
    CHECK(fclose(out) == 0);
    codes_handle_delete(h);
    return 0;
}

/* _array_to_points() detects a point that is None by comparing the decoded value with the missing
   value that _points_to_array() wrote (CODES_MISSING_DOUBLE) */
static int is_app_missing(double x)
{ return x == CODES_MISSING_DOUBLE; }

/* read one ranked element as an array over the ensemble members: bufr.get("#N#key", missing) */
static int get2(codes_handle* h, int* counter, const char* name, double* v)
{
    char key[64];
    size_t n = NM;
    int i;
    if (codes_get_double_array(h, rank_next(counter, key, sizeof key, name), v, &n) != 0) return 1;
    if (n == 0 || n > NM) return 2;
    /* a value written as a scalar for all subsets can come back with size 1 */
    for (i = (int)n; i < NM; i++) {
        v[i] = v[0];
    }
    return 0;
}

/* read one ranked element the app reads with to_scalar(bufr.get("#N#key"), check=True): all the
   per-subset values must be equal and the first one is used */
static int get1(codes_handle* h, int* counter, const char* name, double* value)
{
    char key[64];
    double v[NM];
    size_t n = NM;
    size_t i;
    if (codes_get_double_array(h, rank_next(counter, key, sizeof key, name), v, &n) != 0) return 1;
    if (n == 0) return 2;
    for (i = 1; i < n; i++) {
        if (v[i] != v[0]) return 3;
    }
    *value = v[0];
    return 0;
}

/* decode_featurelist() and decode_meta(): read back what encode_track() wrote */
static int check_track(int edition, const char* fname, size_t msg_len)
{
    codes_handle* h = NULL;
    FILE* f = NULL;
    unsigned char* orig = NULL;
    ranks r;
    double d[NM];
    double e[NM];
    double x = 0.0;
    long l[NM];
    long n = 0;
    size_t slen = 0;
    size_t dn = 0;
    char s[64];
    int i, j, m, st, err = 0;
    long reps[4];
    long descr[4];
    long nsteps = 0;

    memset(&r, 0, sizeof(r));

    /* the message bytes are needed again at the end for the unpack/pack round trip check */
    orig = (unsigned char*)malloc(msg_len);
    CHECK(orig != NULL);
    f = fopen(fname, "rb");
    CHECK(f != NULL);
    CHECK(fread(orig, 1, msg_len, f) == msg_len);
    CHECK(fclose(f) == 0);

    /* eccodes.FileReader(..., CODES_PRODUCT_BUFR) and message.unpack() */
    f = fopen(fname, "rb");
    CHECK(f != NULL);
    h = codes_bufr_handle_new_from_file(NULL, f, &err);
    CHECK(h != NULL);
    CHECK(err == 0);
    CHECK(codes_set_long(h, "unpack", 1) == 0);

    /* decode_featurelist: wrad_shape from the descriptors, 316082 -> 3 thresholds x 4 bearings */
    dn = 4;
    CHECK(codes_get_long_array(h, "unexpandedDescriptors", descr, &dn) == 0);
    CHECK(dn == 1 && descr[0] == 316082);

    /* decode_meta */
    CHECK(codes_get_long(h, "edition", &n) == 0 && n == edition);
    CHECK(codes_get_long(h, "numberOfSubsets", &n) == 0 && n == NM);
    CHECK(codes_get_long(h, "dataCategory", &n) == 0 && n == 7);
    CHECK(codes_get_long(h, "masterTablesVersionNumber", &n) == 0 && n == 35);
    CHECK(codes_get_long(h, "centre", &n) == 0 && n == 98);
    /* the app sets subCentre to None: it must come back as missing, not as a value */
    CHECK(codes_is_missing(h, "subCentre", &err) == 1 && err == 0);
    /* get("stormIdentifier", None) is defined; only then is stormIdentifierLong tried */
    CHECK(codes_is_defined(h, "stormIdentifier") == 1);
    CHECK(codes_is_defined(h, "stormIdentifierLong") == 0);
    slen = sizeof(s);
    CHECK(codes_get_string(h, "stormIdentifier", s, &slen) == 0);
    CHECK(strcmp(s, "001") == 0);
    /* longStormName is written right-padded and read with .strip(): keep the padding intact */
    slen = sizeof(s);
    CHECK(codes_get_string(h, "longStormName", s, &slen) == 0);
    CHECK(strlen(s) == 10);
    CHECK(strcmp(s, "   CYCLOPS") == 0);
    CHECK(codes_get_double(h, "localLatitude1", &x) == 0 && x == INIT_LAT);
    CHECK(codes_get_double(h, "localLongitude1", &x) == 0 && x == INIT_LON);
    /* make_datetime(localDate, localTime) parses "%Y%m%d" and then "%H%M" or "%H" */
    slen = sizeof(s);
    CHECK(codes_get_string(h, "localDate", s, &slen) == 0);
    {
        int yy = 0, mo = 0, dd = 0;
        CHECK(sscanf(s, "%4d%2d%2d", &yy, &mo, &dd) == 3);
        CHECK(yy == 2024 && mo == 5 && dd == 17);
    }
    slen = sizeof(s);
    CHECK(codes_get_string(h, "localTime", s, &slen) == 0);
    {
        int hh = -1, mi = -1;
        if (strlen(s) > 2) {
            CHECK(sscanf(s, "%2d%2d", &hh, &mi) == 2);
        }
        else {
            mi = 0;
            CHECK(sscanf(s, "%d", &hh) == 1);
        }
        CHECK(hh == 6 && mi == 0);
    }

    /* _RankHelper starts fresh for decoding: the first ranked element is the initial position */
    CHECK(get2(h, &r.met, "meteorologicalAttributeSignificance", d) == 0);
    CHECK(d[0] == 1.0 && d[1] == 1.0);
    CHECK(get2(h, &r.lat, "latitude", d) == 0);
    CHECK(d[0] == INIT_LAT && d[1] == INIT_LAT);
    CHECK(get2(h, &r.lon, "longitude", d) == 0);
    CHECK(d[0] == INIT_LON && d[1] == INIT_LON);

    /* nsteps = delayedDescriptorReplicationFactor[0] + 1 */
    dn = 4;
    CHECK(codes_get_long_array(h, "delayedDescriptorReplicationFactor", reps, &dn) == 0);
    CHECK(dn == 1 && reps[0] == NS - 1);
    nsteps = reps[0] + 1;
    CHECK(nsteps == NS);
    dn = NM;
    CHECK(codes_get_long_array(h, "ensembleMemberNumber", l, &dn) == 0);
    CHECK(dn == NM && l[0] == 0 && l[1] == 1);
    dn = NM;
    CHECK(codes_get_long_array(h, "ensembleForecastType", l, &dn) == 0);
    CHECK(dn == NM && l[0] == 1 && l[1] == 4);

    for (st = 0; st < (int)nsteps; st++) {
        if (st > 0) {
            CHECK(get1(h, &r.tsig, "timeSignificance", &x) == 0 && x == 4.0);
            /* step == st * increment, which _decode_timestep asserts */
            CHECK(get1(h, &r.tper, "timePeriod", &x) == 0 && x == 6.0 * st);
        }
        CHECK(get2(h, &r.met, "meteorologicalAttributeSignificance", d) == 0);
        if (st == 0) {
            CHECK(d[0] == 5.0 && d[1] == 4.0);
        }
        else {
            CHECK(d[0] == 1.0 && d[1] == 1.0);
        }
        CHECK(get2(h, &r.lat, "latitude", d) == 0);
        CHECK(get2(h, &r.lon, "longitude", e) == 0);
        for (m = 0; m < NM; m++) {
            if (p_missing(st, m)) {
                CHECK(is_app_missing(d[m]) && is_app_missing(e[m]));
            }
            else {
                CHECK(CLOSE(d[m], p_lat1(st, m)) && CLOSE(e[m], p_lon1(st, m)));
            }
        }
        CHECK(get2(h, &r.pres, "pressureReducedToMeanSeaLevel", d) == 0);
        for (m = 0; m < NM; m++) {
            if (p_missing(st, m)) {
                CHECK(is_app_missing(d[m]));
            }
            else {
                CHECK(CLOSE(d[m], p_pres(st, m)));
            }
        }
        CHECK(get2(h, &r.met, "meteorologicalAttributeSignificance", d) == 0);
        CHECK(d[0] == 3.0 && d[1] == 3.0);
        CHECK(get2(h, &r.lat, "latitude", d) == 0);
        CHECK(get2(h, &r.lon, "longitude", e) == 0);
        {
            double w[NM];
            CHECK(get2(h, &r.wind, "windSpeedAt10M", w) == 0);
            for (m = 0; m < NM; m++) {
                if (p_missing(st, m)) {
                    CHECK(is_app_missing(w[m]));
                    CHECK(is_app_missing(d[m]) && is_app_missing(e[m]));
                }
                else {
                    /* the max-wind position and the wind speed of the same point */
                    CHECK(CLOSE(d[m], p_lat2(st, m)) && CLOSE(e[m], p_lon2(st, m)));
                    CHECK(CLOSE(w[m], p_vel(st, m)));
                }
            }
        }
        /* the wind radii: threshold, then NBEAR pairs of bearings and one radius array each */
        for (i = 0; i < NTHR; i++) {
            CHECK(get1(h, &r.thr, "windSpeedThreshold", &x) == 0);
            CHECK(CLOSE(x, kThresholds[i]));
            for (j = 0; j < NBEAR; j++) {
                CHECK(get1(h, &r.bear, "bearingOrAzimuth", &d[0]) == 0);
                CHECK(get1(h, &r.bear, "bearingOrAzimuth", &e[0]) == 0);
                CHECK(CLOSE(d[0], kBearings[j]) && CLOSE(e[0], kBearings[(j + 1) % NBEAR]));
                CHECK(get2(h, &r.rad, "effectiveRadiusWithRespectToWindSpeedsAboveThreshold", d) == 0);
                for (m = 0; m < NM; m++) {
                    if (p_missing(st, m)) {
                        CHECK(is_app_missing(d[m]));
                    }
                    else {
                        CHECK(CLOSE(d[m], p_rad(i, j, st, m)));
                    }
                }
            }
        }
    }

    /* deduplicate_bufr.py: unpack -> decode_meta -> pack -> write_to. Re-packing the message that
       was just read must give back the same bytes, otherwise deduplication would corrupt tracks */
    CHECK(codes_set_long(h, "pack", 1) == 0);
    {
        const void* msg = NULL;
        size_t len = 0;
        CHECK(codes_get_message(h, &msg, &len) == 0);
        CHECK(len == msg_len);
        CHECK(memcmp(orig, msg, len) == 0);
    }

    codes_handle_delete(h);
    CHECK(fclose(f) == 0);
    free(orig);
    return 0;
}

/* strike_probability.py: the probability-of-strike GRIB1 output (lines 186-232) */
static int check_strike_grib1(const char* fname)
{
    codes_handle* t = NULL;
    codes_handle* o = NULL;
    double *lat = NULL, *lon = NULL, *prob = NULL, *back = NULL;
    const void* msg = NULL;
    char str[64];
    size_t npts = 0, nn = 0, slen = 0, len = 0, i;
    long n = 0, total = 0;
    double x = 0.0;
    int err = 0;
    FILE* f = NULL;

    /* eccodes.FileReader(args.template).peek(): the first message is the grid template */
    t = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
    CHECK(t != NULL);
    /* edition = template.get("edition") selects the metadata branch, 1 here */
    CHECK(codes_get_long(t, "edition", &n) == 0 && n == 1);
    /* storm_strikes(): np.zeros(template["numberOfDataPoints"]) */
    CHECK(codes_get_long(t, "numberOfDataPoints", &n) == 0 && n > 0);
    npts = (size_t)n;
    /* tree_from_grid(): message.get_array("latitudes") and ("longitudes") */
    lat = (double*)malloc(npts * sizeof(double));
    lon = (double*)malloc(npts * sizeof(double));
    prob = (double*)malloc(npts * sizeof(double));
    back = (double*)malloc(npts * sizeof(double));
    CHECK(lat != NULL && lon != NULL && prob != NULL && back != NULL);
    CHECK(codes_get_size(t, "latitudes", &nn) == 0 && nn == npts);
    nn = npts;
    CHECK(codes_get_double_array(t, "latitudes", lat, &nn) == 0 && nn == npts);
    nn = npts;
    CHECK(codes_get_double_array(t, "longitudes", lon, &nn) == 0 && nn == npts);
    /* the KDTree is built on these coordinates: they must be a real lat-lon grid */
    for (i = 0; i < npts; i++) {
        CHECK(lat[i] >= -90.0 && lat[i] <= 90.0);
        CHECK(lon[i] >= 0.0 && lon[i] < 360.0);
    }
    CHECK(lat[0] != lat[npts - 1]);
    CHECK(lon[0] != lon[npts - 1]);

    /* prob *= 100.0 / num over two track files: 100, 50 or 0 percent */
    for (i = 0; i < npts; i++) {
        prob[i] = (i % 3 == 0) ? 100.0 : ((i % 3 == 1) ? 50.0 : 0.0);
    }

    o = codes_handle_clone(t); /* template.copy() */
    CHECK(o != NULL);
    /* msg.set(metadata): the GRIB1 dict, in insertion order */
    CHECK(codes_set_long(o, "bitsPerValue", 8) == 0);
    CHECK(codes_set_long(o, "indicatorOfTypeOfLevel", 1) == 0);
    CHECK(codes_set_long(o, "timeRangeIndicator", 2) == 0);
    CHECK(codes_set_long(o, "localDefinitionNumber", 5) == 0);
    slen = 2;
    CHECK(codes_set_string(o, "marsType", "ep", &slen) == 0);
    CHECK(codes_set_long(o, "localDecimalScaleFactor", 0) == 0);
    CHECK(codes_set_long(o, "dataDate", 20240517) == 0);
    CHECK(codes_set_long(o, "dataTime", 600) == 0);
    slen = 4;
    CHECK(codes_set_string(o, "stepRange", "0-24", &slen) == 0);
    /* StormType("td", 131091, 0.0, 8.0).grib_metadata(): grib_speed_thr is 8 m/s */
    CHECK(codes_set_long(o, "thresholdIndicator", 1) == 0);
    CHECK(codes_set_double(o, "lowerThreshold", 8.0) == 0);
    CHECK(codes_set_long(o, "paramId", 131091) == 0);
    /* the "upperThreshold": None entry, set after the dict with msg.set_missing() */
    CHECK(codes_set_missing(o, "upperThreshold") == 0);
    CHECK(codes_set_double_array(o, "values", prob, npts) == 0);

    /* set(check_values=True) reads every key back and compares: the same has to hold here */
    CHECK(codes_get_long(o, "paramId", &n) == 0 && n == 131091);
    CHECK(codes_get_double(o, "lowerThreshold", &x) == 0 && x == 8.0);
    slen = sizeof(str);
    CHECK(codes_get_string(o, "marsType", str, &slen) == 0 && strcmp(str, "ep") == 0);
    slen = sizeof(str);
    CHECK(codes_get_string(o, "stepRange", str, &slen) == 0 && strcmp(str, "0-24") == 0);
    CHECK(codes_is_missing(o, "upperThreshold", &err) == 1 && err == 0);

    /* msg.write_to(f) */
    CHECK(codes_get_long(o, "totalLength", &total) == 0);
    len = (size_t)total;
    CHECK(codes_get_message(o, &msg, &len) == 0);
    CHECK(len == (size_t)total);
    f = fopen(fname, "wb");
    CHECK(f != NULL);
    CHECK(fwrite(msg, 1, len, f) == len);
    CHECK(fclose(f) == 0);
    codes_handle_delete(o);
    codes_handle_delete(t);

    /* the product read back from disk: every metadata key the app wrote must survive the packing */
    f = fopen(fname, "rb");
    CHECK(f != NULL);
    {
        int count = 0;
        CHECK(codes_count_in_file(NULL, f, &count) == 0 && count == 1);
    }
    o = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    CHECK(o != NULL && err == 0);
    CHECK(codes_get_long(o, "edition", &n) == 0 && n == 1);
    CHECK(codes_get_long(o, "paramId", &n) == 0 && n == 131091);
    CHECK(codes_get_long(o, "thresholdIndicator", &n) == 0 && n == 1);
    CHECK(codes_get_long(o, "localDefinitionNumber", &n) == 0 && n == 5);
    CHECK(codes_get_long(o, "timeRangeIndicator", &n) == 0 && n == 2);
    CHECK(codes_get_long(o, "bitsPerValue", &n) == 0 && n == 8);
    CHECK(codes_get_long(o, "dataDate", &n) == 0 && n == 20240517);
    CHECK(codes_get_long(o, "dataTime", &n) == 0 && n == 600);
    CHECK(codes_get_long(o, "numberOfDataPoints", &n) == 0 && (size_t)n == npts);
    CHECK(codes_get_double(o, "lowerThreshold", &x) == 0 && x == 8.0);

    /* the 0/50/100 pattern must survive the 8-bit packing chosen by the app */
    nn = npts;
    CHECK(codes_get_double_array(o, "values", back, &nn) == 0 && nn == npts);
    for (i = 0; i < npts; i++) {
        CHECK(fabs(back[i] - prob[i]) <= 1.0);
    }
    /* the output grid has to be the template grid: the probabilities are indexed by KDTree point */
    nn = npts;
    CHECK(codes_get_double_array(o, "latitudes", back, &nn) == 0 && nn == npts);
    for (i = 0; i < npts; i++) {
        CHECK(back[i] == lat[i]);
    }
    nn = npts;
    CHECK(codes_get_double_array(o, "longitudes", back, &nn) == 0 && nn == npts);
    for (i = 0; i < npts; i++) {
        CHECK(back[i] == lon[i]);
    }

    codes_handle_delete(o);
    CHECK(fclose(f) == 0);
    free(lat);
    free(lon);
    free(prob);
    free(back);
    return 0;
}

/* the experimental GRIB2 branch of strike_probability.py: stormtypes.grib_metadata(edition=2)
   maps paramId 131091 -> parameterNumber 7 (stormtypes.py lines 48-52), together with step,
   dataDate, dataTime and bitsPerValue. The temporalVicinityTowardsPast/Future keys that the app
   also sets for edition 2 need a GRIB2 template with a vicinity, which the samples do not have */
static int check_strike_grib2(void)
{
    codes_handle* h = NULL;
    long n = 0;

    h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(h != NULL);
    CHECK(codes_get_long(h, "edition", &n) == 0 && n == 2);
    CHECK(codes_set_long(h, "bitsPerValue", 8) == 0);
    CHECK(codes_set_long(h, "parameterNumber", 7) == 0);
    CHECK(codes_set_long(h, "dataDate", 20240517) == 0);
    CHECK(codes_set_long(h, "dataTime", 600) == 0);
    CHECK(codes_set_long(h, "step", 24) == 0);
    /* check_values=True in the bindings reads every key back after setting it */
    CHECK(codes_get_long(h, "parameterNumber", &n) == 0 && n == 7);
    CHECK(codes_get_long(h, "bitsPerValue", &n) == 0 && n == 8);
    CHECK(codes_get_long(h, "step", &n) == 0 && n == 24);
    CHECK(codes_get_long(h, "dataDate", &n) == 0 && n == 20240517);
    codes_handle_delete(h);
    return 0;
}

int main(int argc, char** argv)
{
    size_t len3 = 0;
    size_t len4 = 0;
    int count = 0;

    /* The harness passes the ecCodes data directory. cyclops needs no data file: its inputs are
       the BUFR samples (found through ECCODES_SAMPLES_PATH) and the GRIB samples */
    (void)argv;
    CHECK(argc >= 2);
    /* _bufrutils.py: codes_get_version_info()["bindings"] decides which BUFR wrapper is used */
    CHECK(codes_get_api_version() >= 20401);

    /* aggregate_tracks.py writes the BUFR3 and BUFR4 versions of the same track (lines 184-196) */
    if (encode_track(3, "cyclops_track_ed3.bufr", &len3) != 0) return 1;
    if (check_track(3, "cyclops_track_ed3.bufr", len3) != 0) return 1;
    if (encode_track(4, "cyclops_track_ed4.bufr", &len4) != 0) return 1;
    if (check_track(4, "cyclops_track_ed4.bufr", len4) != 0) return 1;
    /* the app writes the two editions to <outfile> and <outfile>_bufr4: both must be readable */
    CHECK(codes_count_in_filename(NULL, "cyclops_track_ed3.bufr", &count) == 0 && count == 1);
    CHECK(codes_count_in_filename(NULL, "cyclops_track_ed4.bufr", &count) == 0 && count == 1);

    /* strike_probability.py: the probability-of-strike product for both GRIB editions */
    if (check_strike_grib1("cyclops_strike.grib1") != 0) return 1;
    if (check_strike_grib2() != 0) return 1;

    CHECK(remove("cyclops_strike.grib1") == 0);
    CHECK(remove("cyclops_track_ed3.bufr") == 0);
    CHECK(remove("cyclops_track_ed4.bufr") == 0);
    return 0;
}
