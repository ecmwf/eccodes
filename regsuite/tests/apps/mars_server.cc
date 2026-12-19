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
 * mars-server: backwards-compatibility test for the ecCodes C API.
 *
 * Repository: https://github.com/ecmwf/mars-server
 *
 * Replicated usage (paths relative to the repo root):
 *
 * - src/mars/marslib/GribHandle.cc (GribHandle::GribHandle):
 *     grib_keys_iterator_new(h, GRIB_KEYS_ITERATOR_ALL_KEYS, "mars")
 *       (namespace comes from Resource "gribToRequestNamespace", default "mars")
 *     grib_keys_iterator_next / get_name / get_string / get_double / get_long,
 *     grib_keys_iterator_delete
 *     grib_get_string/double/long(h, "paramId")   (Resource "useGRIBParamID")
 *     configurable "gribExtraIndexingKeys" fetched with the same three getters
 *     grib_get_long(h, "offset") / grib_get_long(h, "totalLength")
 *       (error -> SeriousBug via grib_get_error_message(err))
 *     grib_get_string(h, "packingType") == "grid_ccsds" is rejected
 *       (metkit_HAVE_FAIL_ON_CCSDS)
 *
 * - src/mars/marslib/ArchiveGribHook.cc (ArchiveGribHook::operator()):
 *     while ((h = grib_new_from_file(nullptr, file, 0, &err)) != nullptr)
 *     with headers_only = 0, scanning a GRIB file message by message;
 *     err must be 0 after the loop.
 *
 * - src/mars/admlib/VersionCmd.cc:
 *     codes_get_api_version() split into major/minor/patch, codes_get_git_sha1().
 *
 * - src/mars/sandbox/vorti.cc:
 *     grib_get_long(h, "Ni"/"Nj"), grib_get_double(h, "i/jDirectionIncrementInDegrees"),
 *     grib_get_size(h, "values"), grib_get_double_array(h, "values", ...).
 *
 * Each CHECK below carries a comment naming the app behaviour it protects.
 */

#include "apps_test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* SAMPLE = "regular_ll_sfc_grib2";
static const long THE_DATE = 20240501;
static const long THE_TIME = 1200;
static const long THE_STEPS[] = { 24, 48 };
#define NUM_MSGS 2
static const long THE_PARAMID = 167; /* 2t */

/* Replicates GribHandle::GribHandle(): harvest the "mars" namespace through the
 * keys iterator in string/double/long form, then read indexing keys. */
static int grib_handle_like(grib_handle* h, int msgIdx, const long* lengths)
{
    grib_keys_iterator* ks = grib_keys_iterator_new(h, GRIB_KEYS_ITERATOR_ALL_KEYS, "mars");
    CHECK(ks != NULL);

    int seen_date = 0, seen_time = 0, seen_step = 0, seen_param = 0, seen_levtype = 0;
    int nKeys = 0;
    char dateStr[80] = { 0 };
    char levtypeStr[80] = { 0 };
    long stepLong = -1, timeLong = -1;

    while (grib_keys_iterator_next(ks)) {
        const char* name = grib_keys_iterator_get_name(ks);
        if (!name)
            continue;

        /* the app stores every mars-namespace key in all three value forms */
        char val[80] = { 0 };
        size_t len = sizeof(val);
        if (grib_keys_iterator_get_string(ks, val, &len) == 0) {
            nKeys++;
            if (strcmp(name, "date") == 0) {
                seen_date = 1;
                strncpy(dateStr, val, sizeof(dateStr) - 1);
            }
            else if (strcmp(name, "time") == 0)
                seen_time = 1;
            else if (strcmp(name, "step") == 0)
                seen_step = 1;
            else if (strcmp(name, "param") == 0)
                seen_param = 1;
            else if (strcmp(name, "levtype") == 0) {
                seen_levtype = 1;
                strncpy(levtypeStr, val, sizeof(levtypeStr) - 1);
            }
        }
        len = 1;
        double d = 0;
        if (grib_keys_iterator_get_double(ks, &d, &len) == 0) {
            if (strcmp(name, "time") == 0)
                timeLong = (long)d;
        }
        len = 1;
        long l = 0;
        if (grib_keys_iterator_get_long(ks, &l, &len) == 0) {
            if (strcmp(name, "step") == 0)
                stepLong = l;
        }
    }
    grib_keys_iterator_delete(ks);

    /* MARS request keys must be derivable from the GRIB message (indexing).
     * With the stock definitions the "mars" namespace exposes at least
     * date/time/step/param/levtype; the app stores whatever keys are present. */
    CHECK(nKeys > 0);
    CHECK(seen_date && seen_time && seen_step && seen_param && seen_levtype);
    CHECK(strcmp(dateStr, "20240501") == 0); /* mars date as string */
    CHECK(strcmp(levtypeStr, "sfc") == 0);   /* mars level type as string */
    CHECK(timeLong == THE_TIME);             /* mars time as number */
    CHECK(stepLong == THE_STEPS[msgIdx]);    /* mars step as number */

    /* useGRIBParamID path: paramId is read in all three forms and stored as "param" */
    char paramStr[80] = { 0 };
    size_t len = sizeof(paramStr);
    CHECK(grib_get_string(h, "paramId", paramStr, &len) == 0);
    double paramD = 0;
    CHECK(grib_get_double(h, "paramId", &paramD) == 0);
    long paramL = 0;
    CHECK(grib_get_long(h, "paramId", &paramL) == 0);
    CHECK(paramL == THE_PARAMID);
    CHECK(paramD == (double)THE_PARAMID);
    CHECK(strcmp(paramStr, "167") == 0);

    /* gribExtraIndexingKeys path: extra keys are fetched tolerantly (all three forms) */
    const char* extraKey = "shortName";
    char extraStr[80] = { 0 };
    len = sizeof(extraStr);
    CHECK(grib_get_string(h, extraKey, extraStr, &len) == 0);
    CHECK(strcmp(extraStr, "2t") == 0);
    /* shortName has no numeric form; the app simply ignores such failed gets */
    int eDouble = grib_get_double(h, extraKey, &paramD);
    int eLong = grib_get_long(h, extraKey, &paramL);
    (void)eDouble;
    (void)eLong;

    /* indexing: offset of the message in the file, length of the message */
    long offset = 0, totalLength = 0;
    CHECK(grib_get_long(h, "offset", &offset) == 0);
    CHECK(grib_get_long(h, "totalLength", &totalLength) == 0);
    long expectedOffset = (msgIdx == 0) ? 0 : lengths[0];
    CHECK(offset == expectedOffset);
    CHECK(totalLength == lengths[msgIdx]);

    /* HAVE_FAIL_ON_CCSDS guard: packingType is inspected and grid_ccsds rejected */
    char packingType[80] = { 0 };
    len = sizeof(packingType);
    CHECK(grib_get_string(h, "packingType", packingType, &len) == 0);
    CHECK(strcmp(packingType, "grid_simple") == 0);
    CHECK(strcmp(packingType, "grid_ccsds") != 0);

    /* error reporting path: grib_get_error_message must explain a failed get */
    long v = 0;
    int e = grib_get_long(h, "mars_server_no_such_key", &v);
    CHECK(e != 0);
    const char* errMsg = grib_get_error_message(e);
    CHECK(errMsg != NULL && errMsg[0] != '\0');

    return 0;
}

/* Replicates sandbox/vorti.cc: grid geometry and values array of a regular ll field */
static int vorti_like(grib_handle* h)
{
    long Ni = 0, Nj = 0;
    double di = 0, dj = 0;
    CHECK(grib_get_long(h, "Ni", &Ni) == 0);
    CHECK(grib_get_long(h, "Nj", &Nj) == 0);
    CHECK(grib_get_double(h, "iDirectionIncrementInDegrees", &di) == 0);
    CHECK(grib_get_double(h, "jDirectionIncrementInDegrees", &dj) == 0);
    CHECK(Ni > 0 && Nj > 0);
    CHECK(di > 0 && dj > 0);

    size_t nval = 0;
    CHECK(grib_get_size(h, "values", &nval) == 0);
    CHECK(nval == (size_t)(Ni * Nj)); /* regular lat/lon: nvalues == Ni*Nj */

    double* values = (double*)malloc(nval * sizeof(double));
    CHECK(values != NULL);
    size_t n = nval;
    CHECK(grib_get_double_array(h, "values", values, &n) == 0);
    CHECK(n == nval);
    free(values);
    return 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2); /* data directory is argv[1]; unused: input is built from samples */
    const char* dataDir = argv[1];
    CHECK(dataDir != NULL);

    /* VersionCmd.cc: codes_get_api_version() split into major/minor/patch */
    long version = codes_get_api_version();
    CHECK(version > 0);
    long major = version / 10000;
    long minor = (version - major * 10000) / 100;
    long patch = version - major * 10000 - minor * 100;
    CHECK(major > 0 && minor >= 0 && minor < 100 && patch >= 0 && patch < 100);
    const char* sha1 = codes_get_git_sha1();
    CHECK(sha1 != NULL);

    /* Build a two-message GRIB2 file the way ArchiveGribHook would scan one */
    const char* fname = "mars_server_test.grib";
    long lengths[NUM_MSGS] = { 0, 0 };
    FILE* out = fopen(fname, "wb");
    CHECK(out != NULL);
    for (int i = 0; i < NUM_MSGS; i++) {
        grib_handle* h = grib_handle_new_from_samples(NULL, SAMPLE);
        CHECK(h != NULL);
        /* fields a MARS archive request would describe */
        CHECK(grib_set_long(h, "date", THE_DATE) == 0);
        CHECK(grib_set_long(h, "time", THE_TIME) == 0);
        CHECK(grib_set_long(h, "step", THE_STEPS[i]) == 0);
        CHECK(grib_set_long(h, "paramId", THE_PARAMID) == 0);
        const void* buf = NULL;
        size_t size = 0;
        CHECK(grib_get_message(h, &buf, &size) == 0);
        CHECK(buf != NULL && size > 0);
        CHECK(fwrite(buf, 1, size, out) == size);
        lengths[i] = (long)size;
        grib_handle_delete(h);
    }
    CHECK(fclose(out) == 0);

    /* ArchiveGribHook.cc: scan the file message by message with headers_only = 0 */
    FILE* in = fopen(fname, "rb");
    CHECK(in != NULL);
    int err = 0;
    int count = 0;
    grib_handle* h = NULL;
    while ((h = grib_new_from_file(NULL, in, 0, &err)) != NULL) {
        CHECK(count < NUM_MSGS);
        CHECK(grib_handle_like(h, count, lengths) == 0);
        if (count == 0)
            CHECK(vorti_like(h) == 0);
        grib_handle_delete(h); /* GribHandle takes ownership and deletes the handle */
        count++;
    }
    CHECK(err == 0); /* ArchiveGribHook throws when the loop ends with an error */
    CHECK(count == NUM_MSGS);
    CHECK(fclose(in) == 0);
    CHECK(remove(fname) == 0);
    return 0;
}
