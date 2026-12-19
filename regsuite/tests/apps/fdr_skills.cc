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
 * Test for app "fdr_skills" -- repository: https://github.com/ecmwf/fdr-skills
 * (Claude-code skills for ECMWF extreme-weather case reviews; the analysis
 * scripts run under `uv` and read GRIB/BUFR with the eccodes Python bindings).
 *
 * Replicated files/functions (paths relative to the repo root, all under
 * plugins/fdr-skills/scripts/):
 *   evolution.py:102-132  read_ens(): codes_grib_new_from_file loop until None,
 *                         codes_get Ni/Nj, latitudeOfFirst/LastGridPointInDegrees,
 *                         longitudeOfFirst/LastGridPointInDegrees, int(perturbationNumber)
 *                         only for ENS members, int(endStep), codes_get_values
 *                         reshaped to (Nj, Ni), str(units) -> precipitation converted
 *                         to mm, codes_release in a finally block.
 *   rain_scan.py:40-64    read_tp(): same loop on accumulated precipitation; the IFS
 *                         tp is in m and is converted to mm when units == "m",
 *                         keyed by endStep.
 *   ens_point_extremes.py:93-119, ens_low_plumes.py:66-86, ens_low_wind_plumes.py:53-74,
 *   ens_box_min.py:45-63  codes_get shortName used as a filter (other fields released and
 *                         skipped), codes_get_values compared against
 *                         codes_get(missingValue) to make NaNs,
 *                         codes_get_array("latitudes"/"longitudes") reshaped to (Nj,Ni)
 *                         to build the coordinate vectors, longitudeOfFirst + k *
 *                         iDirectionIncrementInDegrees (ens_point_extremes.py:104-105),
 *                         number read only when dataType == "pf" (else member 0),
 *                         codes_get(g,"step") and level (z500_scores.py:87).
 *   z500_scores.py:81-91, tc_series.py:72-80  eccodes.codes_new_from_message(bytes of one
 *                         message fetched over HTTP) then Ni/Nj/level/endStep/dataDate/
 *                         dataTime/values; codes_release in a finally block.
 *   tc_env_composite.py:23-82  BUFR: arr() = codes_get_array with the Python binding
 *                         raising KeyValueNotFoundError for an absent key (that is how the
 *                         per-step loop terminates), MISSING = CODES_MISSING_DOUBLE used to
 *                         mask the BUFR missing values, read_tracks():
 *                         codes_bufr_new_from_file loop, codes_set(h,"unpack",1),
 *                         numberOfSubsets, stormIdentifier inside try/except,
 *                         ensembleMemberNumber, "#N#latitude"/"#N#longitude"/
 *                         "#N#pressureReducedToMeanSeaLevel"/"#N#windSpeedAt10M"/
 *                         "#N#timePeriod" with the "#N#" delayed-replication prefix,
 *                         and the rule "array of size 1 is broadcast over the subsets".
 *
 * Aspect of ecCodes protected by this test: the key-reading behaviour that the Python
 * bindings forward 1:1 to the C API - native type of each key (long/double/string, which
 * decides whether Python codes_get returns an int, a float or a str), scalar vs array
 * size, the geometry keys of a regular_ll grid, the decoded values, the ENS dataType /
 * member-number keys, reading a message from an in-memory buffer, the BUFR unpack +
 * "#N#key" delayed replication naming, BUFC missing values as CODES_MISSING_DOUBLE and
 * the CODES_NOT_FOUND error that the binding turns into KeyValueNotFoundError.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "apps_test.h"

/* python: eccodes.codes_get(h, key) -> int / float / str following codes_get_native_type */
static int get_long(codes_handle* h, const char* key, long* v)
{
    int type = 0;
    if (codes_get_native_type(h, key, &type) != GRIB_SUCCESS) return 1;
    CHECK(type == CODES_TYPE_LONG); /* binding would return a float or a str instead */
    return codes_get_long(h, key, v) != GRIB_SUCCESS;
}

static int get_double(codes_handle* h, const char* key, double* v)
{
    int type = 0;
    if (codes_get_native_type(h, key, &type) != GRIB_SUCCESS) return 1;
    CHECK(type == CODES_TYPE_DOUBLE);
    return codes_get_double(h, key, v) != GRIB_SUCCESS;
}

static int get_string(codes_handle* h, const char* key, char* buf, size_t len)
{
    int type = 0;
    buf[0] = 0;
    if (codes_get_native_type(h, key, &type) != GRIB_SUCCESS) return 1;
    CHECK(type == CODES_TYPE_STRING);
    return codes_get_string(h, key, buf, &len) != GRIB_SUCCESS;
}

/* python: np.array(eccodes.codes_get_array(h, key)) ; returns 0 on success, -1 if the key
 * is absent (the binding raises KeyValueNotFoundError, which arr() catches -> None) */
static int get_dbl_array(codes_handle* h, const char* key, double** out, size_t* n)
{
    *out = NULL;
    *n = 0;
    if (codes_get_size(h, key, n) != GRIB_SUCCESS) return -1;
    *out = (double*)malloc((*n ? *n : 1) * sizeof(double));
    if (!*out) return -1;
    if (codes_get_double_array(h, key, *out, n) != GRIB_SUCCESS) {
        free(*out);
        *out = NULL;
        return -1;
    }
    return 0;
}

/* Build the input file in the scratch cwd: the three message shapes the scripts read
 * (ENS pressure-level GRIB1, accumulated-precipitation surface GRIB1, GRIB2 field as
 * delivered by the Copernicus Climate Data Store). The apps never encode data, they only
 * read it, so the messages just carry the keys the apps look at. */
static int write_msg(codes_handle* h, FILE* f)
{
    const void* buf = NULL;
    size_t size = 0;
    CHECK(codes_get_message(h, &buf, &size) == GRIB_SUCCESS); /* python: codes_write -> get message + write */
    CHECK(fwrite(buf, 1, size, f) == size);
    return 0;
}

static int build_grib(const char* path)
{
    codes_handle* h = NULL;

    FILE* f = fopen(path, "wb");
    CHECK(f != NULL);

    /* msl, ENS member 3 at 500 hPa, step 24, GRIB1 (MARS type=pf output) */
    h = codes_grib_handle_new_from_samples(NULL, "regular_ll_pl_grib1");
    CHECK(h != NULL);
    CHECK(apps_set_string(h, "shortName", "msl") == 0);
    CHECK(codes_set_long(h, "level", 500) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "step", 24) == GRIB_SUCCESS);
    CHECK(apps_set_string(h, "dataType", "pf") == 0);
    CHECK(codes_set_long(h, "perturbationNumber", 3) == GRIB_SUCCESS);
    CHECK(write_msg(h, f) == 0);
    codes_handle_delete(h);

    /* tp, accumulated precipitation, step 24, GRIB1: the IFS product is in m
     * (rain_scan.py:57 converts it to mm when units == "m") */
    h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
    CHECK(h != NULL);
    CHECK(apps_set_string(h, "shortName", "tp") == 0);
    CHECK(codes_set_long(h, "step", 24) == GRIB_SUCCESS);
    CHECK(write_msg(h, f) == 0);
    codes_handle_delete(h);

    /* msl at 500 hPa, step 24, GRIB2 (the CDS "reanalysis" product the scripts fetch by
     * byte range and hand to codes_new_from_message) */
    h = codes_grib_handle_new_from_samples(NULL, "regular_ll_pl_grib2");
    CHECK(h != NULL);
    CHECK(apps_set_string(h, "shortName", "msl") == 0);
    CHECK(codes_set_long(h, "level", 500) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "step", 24) == GRIB_SUCCESS);
    CHECK(apps_set_string(h, "dataType", "pf") == 0);
    CHECK(write_msg(h, f) == 0);
    codes_handle_delete(h);

    CHECK(fclose(f) == 0);
    return 0;
}

/* evolution.py/rain_scan.py/ens_*.py: the per-message read, keyed by the fields written above */
static int check_msl_ens(codes_handle* h)
{
    char s[64];
    long ni = 0, nj = 0, step = 0, endStep = 0, level = 0, member = 0, pnum = 0, missing = 0, date = 0, time = 0;
    double la1 = 0, la2 = 0, lo1 = 0, lo2 = 0, dxi = 0;

    /* ens_point_extremes.py:71 - shortName is a string key and is used as the filter */
    CHECK(get_string(h, "shortName", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "msl") == 0);

    /* evolution.py:111 - the grid shape, used to reshape the values */
    CHECK(get_long(h, "Ni", &ni) == 0);
    CHECK(get_long(h, "Nj", &nj) == 0);
    CHECK(ni == 16 && nj == 31);

    /* evolution.py:112-115 - the corner coordinates */
    CHECK(get_double(h, "latitudeOfFirstGridPointInDegrees", &la1) == 0);
    CHECK(get_double(h, "latitudeOfLastGridPointInDegrees", &la2) == 0);
    CHECK(get_double(h, "longitudeOfFirstGridPointInDegrees", &lo1) == 0);
    CHECK(get_double(h, "longitudeOfLastGridPointInDegrees", &lo2) == 0);
    CHECK(la1 == 60 && la2 == 0 && lo1 == 0 && lo2 == 30);

    /* ens_point_extremes.py:105 - lon = lon0 + k * iDirectionIncrementInDegrees */
    CHECK(get_double(h, "iDirectionIncrementInDegrees", &dxi) == 0);
    CHECK(dxi == 2);
    CHECK(lo2 == lo1 + (ni - 1) * dxi); /* the two ways the apps build the coordinate axis agree */

    /* evolution.py:123 - codes_get_values, reshaped by the app to (Nj, Ni) */
    double* vals = NULL;
    size_t nv = 0;
    CHECK(get_dbl_array(h, "values", &vals, &nv) == 0);
    CHECK(nv == (size_t)(ni * nj));
    for (size_t i = 0; i < nv; ++i)
        CHECK(vals[i] == 1); /* constant sample field: the apps look for the min/max of these */

    /* ens_point_extremes.py:101 - np.where(v == codes_get(missingValue), nan, v) */
    CHECK(get_long(h, "missingValue", &missing) == 0);
    CHECK(missing == 9999);
    for (size_t i = 0; i < nv; ++i)
        CHECK(vals[i] != (double)missing); /* no bitmap: no value is missing */
    free(vals);

    /* ens_low_plumes.py:76-77 - codes_get_array("latitudes"/"longitudes") reshaped, and its
     * first column / first row used as the 1-D coordinate vectors */
    double* lats = NULL;
    double* lons = NULL;
    size_t nla = 0, nlo = 0;
    CHECK(get_dbl_array(h, "latitudes", &lats, &nla) == 0);
    CHECK(get_dbl_array(h, "longitudes", &lons, &nlo) == 0);
    CHECK(nla == nv && nlo == nv);
    CHECK(lats[0] == la1 && lats[ni] == la1 - dxi && lats[nv - 1] == la2);
    CHECK(lons[0] == lo1 && lons[ni - 1] == lo2);
    free(lats);
    free(lons);

    /* ens_point_extremes.py:113 - number is only read when dataType == "pf" */
    CHECK(get_string(h, "dataType", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "pf") == 0);
    CHECK(get_long(h, "perturbationNumber", &pnum) == 0); /* evolution.py:119 */
    long num = 0;
    CHECK(get_long(h, "number", &num) == 0); /* ens_point_extremes.py:113: same GRIB1 section-1 field */
    CHECK(num == pnum);
    member = (strcmp(s, "pf") == 0) ? num : 0;
    CHECK(member == 3);

    /* evolution.py:122 and z500_scores.py:87 - the step and the vertical coordinate */
    CHECK(get_long(h, "step", &step) == 0);
    CHECK(get_long(h, "endStep", &endStep) == 0);
    CHECK(step == 24 && endStep == 24);
    CHECK(get_long(h, "level", &level) == 0);
    CHECK(level == 500);
    /* z500_scores.py:87 - (level, endStep, dataDate, dataTime) identifies the fetched message */
    CHECK(get_long(h, "dataDate", &date) == 0);
    CHECK(date == 20070323);
    CHECK(get_long(h, "dataTime", &time) == 0);
    CHECK(time == 1200);
    return 0;
}

/* rain_scan.py:40-64 - accumulated precipitation: the unit string decides the *1000 */
static int check_tp(codes_handle* h)
{
    char s[64];
    long endStep = 0, level = 0, dataTypeIsPf = 0;
    CHECK(get_string(h, "shortName", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "tp") == 0);
    CHECK(get_string(h, "units", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "m") == 0); /* IFS tp comes in m; the app multiplies by 1000 to get mm */
    double dxi = 0;
    CHECK(get_double(h, "iDirectionIncrementInDegrees", &dxi) == 0);
    CHECK(dxi == 2);
    CHECK(get_long(h, "endStep", &endStep) == 0);
    CHECK(endStep == 24); /* rain_scan.py:62 - the values are keyed by endStep */
    CHECK(get_long(h, "level", &level) == 0);
    CHECK(level == 0); /* a surface field: ens_point_extremes.py keeps it out of the hPa loops */
    CHECK(get_string(h, "dataType", s, sizeof(s)) == 0);
    dataTypeIsPf = strcmp(s, "pf") == 0;
    CHECK(dataTypeIsPf == 0); /* deterministic: the app uses member 0 without reading number */
    return 0;
}

/* z500_scores.py:81-91 and tc_series.py:72-80 - one message picked out of the file by byte
 * range and rebuilt in memory with codes_new_from_message */
static int check_from_message(const char* path)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int err = 0;
    codes_handle* h = NULL;
    for (int i = 0; i < 3; ++i) { /* the GRIB2 message is the third one written */
        codes_handle_delete(h);
        h = codes_grib_handle_new_from_file(NULL, f, &err);
        CHECK(h != NULL);
    }
    fclose(f);

    const void* buf = NULL;
    size_t size = 0;
    CHECK(codes_get_message(h, &buf, &size) == GRIB_SUCCESS);
    /* codes_get_message hands out the handle's own buffer: copy it before releasing, which is
     * what the python app effectively does when it slices the downloaded bytes */
    void* copy = malloc(size);
    CHECK(copy != NULL);
    memcpy(copy, buf, size);
    codes_handle_delete(h);

    /* python: eccodes.codes_new_from_message(bytes) */
    codes_handle* m = codes_handle_new_from_message_copy(NULL, copy, size);
    CHECK(m != NULL);
    free(copy);

    char s[64];
    long ni = 0, nj = 0, level = 0, endStep = 0, date = 0, time = 0;
    double la1 = 0, lo1 = 0;
    CHECK(get_string(m, "shortName", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "msl") == 0);
    CHECK(get_long(m, "Ni", &ni) == 0);
    CHECK(get_long(m, "Nj", &nj) == 0);
    CHECK(ni == 16 && nj == 31); /* z500_scores.py:86 asserts the shape before reshaping */
    CHECK(get_double(m, "latitudeOfFirstGridPointInDegrees", &la1) == 0);
    CHECK(get_double(m, "longitudeOfFirstGridPointInDegrees", &lo1) == 0);
    CHECK(la1 == 60 && lo1 == 0);
    CHECK(get_long(m, "level", &level) == 0); /* z500_scores.py:87 */
    CHECK(level == 500);
    CHECK(get_long(m, "endStep", &endStep) == 0);
    CHECK(get_long(m, "dataDate", &date) == 0);
    CHECK(get_long(m, "dataTime", &time) == 0);
    CHECK(endStep == 24 && date == 20070323 && time == 1200);

    double* vals = NULL;
    size_t nv = 0;
    CHECK(get_dbl_array(m, "values", &vals, &nv) == 0);
    CHECK(nv == (size_t)(ni * nj));
    for (size_t i = 0; i < nv; ++i)
        CHECK(fabs(vals[i] - 273.15) < 0.01); /* the sample field survives the round trip */
    free(vals);

    /* The GRIB2 message is not an ENS member: the app's "number" read only works because it
     * is guarded by dataType == "pf"; on a plain GRIB2 grid the key simply is not there, and
     * the binding raises KeyValueNotFoundError (python: except -> the caller's default). */
    int type = 0;
    CHECK(get_string(m, "dataType", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "pf") == 0);
    err = codes_get_native_type(m, "number", &type);
    CHECK(err == CODES_NOT_FOUND);
    codes_handle_delete(m);
    return 0;
}

/* the GRIB2 message in the same file: z500_scores.py/tc_series.py read GRIB2 from the
 * Copernicus CDS with exactly the same key names as for the GRIB1 MARS output */
static int check_g2(codes_handle* h)
{
    char s[64];
    long edition = 0, level = 0, endStep = 0, ni = 0, nj = 0;
    CHECK(get_long(h, "edition", &edition) == 0);
    CHECK(edition == 2);
    CHECK(get_string(h, "shortName", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "msl") == 0);
    CHECK(get_long(h, "level", &level) == 0);
    CHECK(level == 500);
    CHECK(get_long(h, "endStep", &endStep) == 0);
    CHECK(endStep == 24);
    CHECK(get_long(h, "Ni", &ni) == 0);
    CHECK(get_long(h, "Nj", &nj) == 0);
    CHECK(ni == 16 && nj == 31);
    CHECK(get_string(h, "units", s, sizeof(s)) == 0);
    CHECK(strcmp(s, "Pa") == 0); /* evolution.py:124 - the unit string decides the conversion */
    return 0;
}

/* the whole file, read the way the apps read one of their MARS/CDS outputs */
static int read_grib(const char* path)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);

    int n = 0;
    CHECK(codes_count_in_file(NULL, f, &n) == GRIB_SUCCESS); /* evolution.py counts the messages first */
    CHECK(n == 3);
    rewind(f);

    int err = 0, count = 0;
    for (;;) {
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        if (!h) { /* python: codes_grib_new_from_file returns None at the end of the file */
            CHECK(err == GRIB_SUCCESS || err == GRIB_END_OF_FILE);
            break;
        }
        CHECK(count < 3);
        if (count == 0) CHECK(check_msl_ens(h) == 0);
        if (count == 1) CHECK(check_tp(h) == 0);
        if (count == 2) CHECK(check_g2(h) == 0);
        ++count;
        codes_handle_delete(h); /* python: finally: codes_release(h) */
    }
    fclose(f);
    CHECK(count == 3);
    return check_from_message(path);
}

/* tc_env_composite.py:37-82 - the ECMWF TC track BUFR: one message per storm, one subset per
 * ENS member, the per-step positions in delayed replication ("#N#key") */
static int read_bufr(const char* path)
{
    static const long nsub_exp[3] = { 52, 52, 37 };
    static const char* sid_exp[3] = { "27W", "70E", "71W" };

    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);

    int count = 0;
    for (;;) {
        int err = 0;
        codes_handle* h = codes_bufr_handle_new_from_file(NULL, f, &err);
        if (!h) {
            CHECK(err == GRIB_SUCCESS || err == GRIB_END_OF_FILE);
            break;
        }
        CHECK(count < 3);

        CHECK(codes_set_long(h, "unpack", 1) == GRIB_SUCCESS); /* tc_env_composite.py:45 */

        long nsub = 0;
        CHECK(get_long(h, "numberOfSubsets", &nsub) == 0); /* :46 - the width of the track table */
        CHECK(nsub == nsub_exp[count]);

        /* :48-50 - stormIdentifier inside try/except; a string key in this template */
        char sid[64];
        CHECK(get_string(h, "stormIdentifier", sid, sizeof(sid)) == 0);
        CHECK(strcmp(sid, sid_exp[count]) == 0);

        /* :51-53 - ensembleMemberNumber, used only when it has one value per subset */
        size_t nmem = 0;
        CHECK(codes_get_size(h, "ensembleMemberNumber", &nmem) == GRIB_SUCCESS);
        CHECK(nmem == (size_t)nsub);
        long* mem = (long*)malloc(nmem * sizeof(long));
        CHECK(mem != NULL);
        CHECK(codes_get_long_array(h, "ensembleMemberNumber", mem, &nmem) == GRIB_SUCCESS);
        free(mem);

        /* :54-55 - the analysis position: one scalar in message 1, one value per subset in
         * messages 2 and 3. The app broadcasts a size-1 array over the subsets (grid()). */
        double* lat1 = NULL;
        size_t n1 = 0;
        CHECK(get_dbl_array(h, "#1#latitude", &lat1, &n1) == 0);
        CHECK(n1 == 1); /* scalar, whatever numberOfSubsets says */
        if (count == 0)
            CHECK(lat1[0] == 5.5);
        else
            /* :25-32 - MISSING = CODES_MISSING_DOUBLE is masked to NaN; the observed centre of
             * storms 2 and 3 really is missing in this file */
            CHECK(lat1[0] == CODES_MISSING_DOUBLE);
        free(lat1);

        double* lat2 = NULL;
        size_t n2 = 0;
        CHECK(get_dbl_array(h, "#2#latitude", &lat2, &n2) == 0);
        CHECK((count == 0 && n2 == 1) || (count > 0 && n2 == (size_t)nsub));
        free(lat2);

        /* :58-61 - the per-step loop: it runs while "#i#timePeriod" exists and stops on the
         * KeyValueNotFoundError that arr() turns into None */
        int nper = 0;
        long prevTp = 0;
        for (int i = 1;; ++i) {
            char key[64];
            snprintf(key, sizeof(key), "#%d#timePeriod", i);
            long* tp = NULL;
            size_t n = 0;
            if (codes_get_size(h, key, &n) != GRIB_SUCCESS) {
                err = codes_get_size(h, key, &n);
                CHECK(err == CODES_NOT_FOUND); /* python: except KeyValueNotFoundError -> break */
                break;
            }
            tp = (long*)malloc((n ? n : 1) * sizeof(long));
            CHECK(tp != NULL);
            CHECK(codes_get_long_array(h, key, tp, &n) == GRIB_SUCCESS);
            CHECK(n == 1 || n == (size_t)nsub); /* scalar step, or one step per subset */
            CHECK(tp[0] > 0);
            if (count == 0 && i == 1)
                CHECK(tp[0] == 6); /* storm 1 starts at +6 h */
            else if (i > 1)
                CHECK(tp[0] > prevTp); /* the app keys its tables on the increasing step */
            prevTp = tp[0];
            free(tp);
            ++nper;
        }
        CHECK(nper >= 12);

        /* :56-57,68-69 - the pressure and wind blocks, one value per subset */
        double* pres = NULL;
        size_t np = 0;
        CHECK(get_dbl_array(h, "#1#pressureReducedToMeanSeaLevel", &pres, &np) == 0);
        CHECK(np == (size_t)nsub);
        int nmiss = 0;
        for (size_t i = 0; i < np; ++i)
            if (pres[i] == CODES_MISSING_DOUBLE) ++nmiss; /* app: a[a == MISSING] = np.nan */
        CHECK(nmiss == 0 || nmiss < (int)np);             /* never the whole block */
        free(pres);

        double* wind = NULL;
        size_t nw = 0;
        CHECK(get_dbl_array(h, "#1#windSpeedAt10M", &wind, &nw) == 0);
        CHECK(nw == (size_t)nsub);
        free(wind);

        long year = 0;
        CHECK(get_long(h, "year", &year) == 0); /* the analysis time of the track */
        CHECK(year == 2015);

        ++count;
        codes_handle_delete(h); /* :79 - codes_release(h) */
    }
    fclose(f);
    CHECK(count == 3);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <data_dir>\n", argv[0]);
        return 1;
    }
    CHECK(build_grib("temp.apps_fdr_skills.grib") == 0);
    CHECK(read_grib("temp.apps_fdr_skills.grib") == 0);
    char bufr[2048];
    snprintf(bufr, sizeof(bufr), "%s/bufr/tropical_cyclone.bufr", argv[1]);
    CHECK(read_bufr(bufr) == 0);
    CHECK(remove("temp.apps_fdr_skills.grib") == 0);
    return 0;
}
