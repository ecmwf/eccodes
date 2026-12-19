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
 * Replicates the ecCodes usage of the ECMWF application repository
 * https://github.com/ecmwf/pmap-ifs (a Python application: all its ecCodes use is
 * through the Python bindings, which are thin wrappers of the C API -- replicated
 * here with their C equivalents).
 *
 * Replicated call sites (paths relative to the repo root):
 *  - tests/_grib_synth.py:  build_message(), octahedral_pl(), first_gaussian_latitude(),
 *    write_grib() -- synthesise GRIB1/GRIB2 messages from the ecCodes samples
 *    reduced_gg_{ml,sfc}_grib{1,2}: set paramId/shortName, N, pl array, the grid corners,
 *    dataDate/dataTime, typeOfLevel/level, PVPresent + pv array, bitsPerValue, the values,
 *    then codes_get_message; write several messages into one file recording (offset,length).
 *  - src/pmap_ifs/io/grib_template.py: _encode()/_set_grid()/_decoded() -- the multio GRIB2
 *    writer: sample reduced_gg_sfc_grib2 + setLocalDefinition/localDefinitionNumber=1,
 *    class/stream/type/expver, paramId, the reduced-Gaussian geography, dataDate/dataTime/
 *    step, bitsPerValue, values; round-trip check of the encoded bytes: edition, paramId,
 *    units, typeOfLevel, level, mars.levtype, class, stream, type, expver, dataDate,
 *    dataTime, step, gridType, N, numberOfValues, bitsPerValue, scanningMode,
 *    latitudeOfFirstGridPoint, longitudeOfFirstGridPoint, angleSubdivisions, pl, values.
 *  - src/pmap_ifs/io/grib_reader.py: message_keys() -- codes_get without a ktype (the
 *    binding picks codes_get_native_type: long/double/string), KeyValueNotFoundError
 *    (GRIB_NOT_FOUND) mapped to "absent".
 *  - src/pmap_ifs/io/field_reader.py (and tests/_legacy_grib_reader.py): the rank-0 scan
 *    loop -- codes_new_from_message on raw buffers, codes_get_message_offset/
 *    codes_get_message_size to locate each message in the file, GribInternalError
 *    (invalid message) -> read error; the float32 fast path via codes_get_float_array
 *    when there is no decimal scale factor.
 *  - src/pmap_ifs/scm/importers/climatology.py: read_grib_records() -- per-message keys
 *    (paramId, typeOfLevel, gridType, N, numberOfDataPoints, bitmapPresent, missingValue,
 *    shortName, units, dataDate, dataTime) plus the latitudes/longitudes arrays and
 *    codes_get_values.
 *  - src/pmap_ifs/coupling/wave/grib_handles.py: WaveGribHandles._preset_template()/
 *    update() -- the wave-coupling GRIB templates: samples gg_sfc_grib1/gg_sfc_grib2 with
 *    the identity keys (localDefinitionNumber, stream, type, class, dataDate, time) and
 *    grid keys (truncateDegrees, numberOfPointsAlongAMeridian, the corner lat/lon,
 *    numberOfParallelsBetweenAPoleAndTheEquator, gridType) then the pl array; per output
 *    step the template bytes are re-opened with codes_new_from_message and re-encoded with
 *    type, timeRangeIndicator, stepType, stepUnits, endStep, paramId=165 and a single zero
 *    value (the step-0 branch sets timeRangeIndicator=1).
 *  - src/pmap_ifs/io/ocean_output.py: write_unstructured_template()/write_healpix_template()
 *    -- read the base message from a file (codes_grib_new_from_file), set
 *    gridType=unstructured_grid + uuidOfHGrid (a bytes key: the binding sends the identity
 *    string's bytes through codes_set_bytes) + numberOfGridUsed + numberOfGridInReference,
 *    then codes_write the result; and gridType=healpix + N (nside) + ordering, where the
 *    point count follows the payload (12*nside**2) and uuidOfHGrid is no longer present.
 *
 * Aspects of ecCodes the app depends on: the GRIB1/GRIB2 samples above; setting the
 * reduced-Gaussian geometry (N, pl, corners) on a sample; the ECMWF local definition
 * (localDefinitionNumber=1) and MARS identity keys on GRIB2; paramId/shortName mapping on
 * both editions; pv / PVPresent on hybrid levels; message offset/size of file messages;
 * native-type gets and GRIB_NOT_FOUND for absent keys; values round-trip at 24/16
 * bitsPerValue; gridType switching to unstructured_grid and healpix (with uuidOfHGrid as a
 * 16-byte key and the ordering/N healpix keys); error handling for invalid messages.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

/* Each check prints file:line and the failed expression and returns 1 (the app raises). */

/* tests/_grib_synth.py: first_gaussian_latitude(32) -- the northernmost Gaussian latitude
 * of the 32-row grid (numpy.leggauss(32) node, computed once and pinned; the app's
 * dependency is that ecCodes round-trips the value it is given). */
static const double FIRST_LAT_32 = 85.760587120443816;

/* The TCo-style 32-row octahedral grid of the repo's tests: N=16, 1600 points. */
static const int NLAT = 32;
static const long N_ROWS = 16;
static const size_t NPOINTS = 1600; /* sum(octahedral_pl(32)) = 2*(20+...+80) */
static const long PL[32] = { 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 60, 64, 68, 72, 76, 80,
                             80, 76, 72, 68, 64, 60, 56, 52, 48, 44, 40, 36, 32, 28, 24, 20 };
static const double LAST_LON = 355.5; /* 360 - 360/max(pl) (grib_template.py:_set_grid) */

/* The wave/ocean MARS identity of a run (model/config.py MultioControl defaults and
 * io/ocean_parameters.py GRID_IDENTITIES). */
static const char* UUID_HEX = "1d03f0efefdc1a3a8798ad53ee983140";

/* Temp files (created in the cwd, removed at exit). */
static const char* TMP_SCAN = "pmap_ifs_tmp_scan.grib";
static const char* TMP_BASE = "pmap_ifs_tmp_ocean_base.grib";
static const char* TMP_UNS = "pmap_ifs_tmp_uns.grib";
static const char* TMP_HP = "pmap_ifs_tmp_hp.grib";

static void cleanup(void)
{
    (void)remove(TMP_SCAN);
    (void)remove(TMP_BASE);
    (void)remove(TMP_UNS);
    (void)remove(TMP_HP);
}

/* codes_get_message -> a malloc'd copy the caller owns (the app's bytes(codes_get_message)). */
static int handle_bytes(codes_handle* h, unsigned char** out, size_t* len)
{
    const void* msg = NULL;
    size_t size = 0;
    int err = codes_get_message(h, &msg, &size);
    if (err || !msg)
        return err ? err : -1;
    unsigned char* buf = (unsigned char*)malloc(size);
    if (!buf)
        return -1;
    memcpy(buf, msg, size);
    *out = buf;
    *len = size;
    return 0;
}

/* grib_reader.py: message_keys() -- codes_get without a ktype: the binding asks
 * codes_get_native_type and then gets a long, a double or a string; KeyValueNotFoundError
 * (GRIB_NOT_FOUND) means "absent" (None in the app). */
static int get_native(codes_handle* h, const char* key,
                      long* lv, double* dv, char* sv, size_t svlen, int* present)
{
    int type = 0;
    *present = 0;
    int err = codes_get_native_type(h, key, &type);
    if (err == GRIB_NOT_FOUND)
        return 0; /* absent, like message_keys -> None */
    if (err)
        return err;
    size_t len = svlen;
    switch (type) {
        case CODES_TYPE_LONG:
            err = codes_get_long(h, key, lv);
            break;
        case CODES_TYPE_DOUBLE:
            err = codes_get_double(h, key, dv);
            break;
        case CODES_TYPE_STRING:
            err = codes_get_string(h, key, sv, &len);
            break;
        default:
            err = -1;
            break;
    }
    if (!err)
        *present = 1;
    return err;
}

int main(int argc, char** argv)
{
    atexit(cleanup);
    if (argc < 2) {
        fprintf(stderr, "usage: %s <data-dir>\n", argv[0]);
        return 1;
    }
    CHECK(codes_get_api_version() > 0); /* grib_reader.py: eccodes_module() must import */

    /* ---------------------------------------------------------------
     * tests/_grib_synth.py: build_message() -- a T (paramId 130) field on
     * hybrid model levels, GRIB2, from sample reduced_gg_ml_grib2.
     * --------------------------------------------------------------- */
    unsigned char* ml2 = NULL;
    size_t ml2_len = 0;
    double values[NPOINTS];
    for (size_t i = 0; i < NPOINTS; i++)
        values[i] = 200.0 + (double)(i % 97) * 0.5;

    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "reduced_gg_ml_grib2");
        CHECK(h);
        size_t slen = 4; /* the binding always passes a length to codes_set_string */
        /* paramId (an int) wins over shortName in build_message */
        CHECK(codes_set_long(h, "paramId", 130) == 0);
        CHECK(codes_set_long(h, "N", N_ROWS) == 0);
        CHECK(codes_set_long_array(h, "pl", PL, NLAT) == 0);
        CHECK(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", FIRST_LAT_32) == 0);
        CHECK(codes_set_double(h, "latitudeOfLastGridPointInDegrees", -FIRST_LAT_32) == 0);
        CHECK(codes_set_double(h, "longitudeOfLastGridPointInDegrees", LAST_LON) == 0);
        CHECK(codes_set_long(h, "dataDate", 20200120) == 0);
        CHECK(codes_set_long(h, "dataTime", 0) == 0);
        CHECK(codes_set_string(h, "typeOfLevel", "hybrid", &slen) == 0);
        CHECK(codes_set_long(h, "level", 1) == 0);
        /* PVPresent + pv: the hybrid-level coefficients of the run (the app sets a pv array
         * of the sample's own length) */
        size_t pvlen = 0;
        CHECK(codes_get_size(h, "pv", &pvlen) == 0);
        CHECK(pvlen > 0);
        double* pv = (double*)malloc(pvlen * sizeof(double));
        CHECK(pv != NULL);
        for (size_t i = 0; i < pvlen; i++)
            pv[i] = 0.5 + (double)i;
        CHECK(codes_set_long(h, "PVPresent", 1) == 0);
        CHECK(codes_set_double_array(h, "pv", pv, pvlen) == 0);
        CHECK(codes_set_long(h, "bitsPerValue", 24) == 0);
        CHECK(codes_set_double_array(h, "values", values, NPOINTS) == 0);
        CHECK(handle_bytes(h, &ml2, &ml2_len) == 0);
        free(pv);
        codes_handle_delete(h);
    }

    /* build_message(): a 2t (shortName) surface field, GRIB1, from reduced_gg_sfc_grib1. */
    unsigned char* sfc1 = NULL;
    size_t sfc1_len = 0;
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "reduced_gg_sfc_grib1");
        CHECK(h);
        size_t slen = 4;
        CHECK(codes_set_string(h, "shortName", "2t", &slen) == 0);
        CHECK(codes_set_long(h, "N", N_ROWS) == 0);
        CHECK(codes_set_long_array(h, "pl", PL, NLAT) == 0);
        CHECK(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", FIRST_LAT_32) == 0);
        CHECK(codes_set_double(h, "latitudeOfLastGridPointInDegrees", -FIRST_LAT_32) == 0);
        CHECK(codes_set_double(h, "longitudeOfLastGridPointInDegrees", LAST_LON) == 0);
        CHECK(codes_set_long(h, "dataDate", 20200120) == 0);
        CHECK(codes_set_long(h, "dataTime", 1200) == 0);
        CHECK(codes_set_long(h, "bitsPerValue", 16) == 0);
        CHECK(codes_set_double_array(h, "values", values, NPOINTS) == 0);
        CHECK(handle_bytes(h, &sfc1, &sfc1_len) == 0);
        codes_handle_delete(h);
    }

    /* ---------------------------------------------------------------
     * grib_template.py: _encode() -- the multio GRIB2 writer's template
     * (sample reduced_gg_sfc_grib2 + the ECMWF local definition + the MARS
     * identity), and _decoded()'s round-trip key list.
     * --------------------------------------------------------------- */
    unsigned char* tpl2 = NULL;
    size_t tpl2_len = 0;
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "reduced_gg_sfc_grib2");
        CHECK(h);
        size_t slen = 4;
        /* _encode(): "setLocalDefinition, localDefinitionNumber, class, stream, type,
         * expver" -- the ECMWF local section the multio encoder stamps */
        CHECK(codes_set_long(h, "setLocalDefinition", 1) == 0);
        CHECK(codes_set_long(h, "localDefinitionNumber", 1) == 0);
        CHECK(codes_set_string(h, "class", "rd", &slen) == 0);
        CHECK(codes_set_string(h, "stream", "oper", &slen) == 0);
        CHECK(codes_set_string(h, "type", "an", &slen) == 0);
        CHECK(codes_set_string(h, "expver", "i79a", &slen) == 0);
        CHECK(codes_set_long(h, "paramId", 167) == 0);
        /* typeOfLevel "surface": _encode() skips typeOfLevel/level for the surface */
        CHECK(codes_set_long(h, "N", N_ROWS) == 0);
        CHECK(codes_set_long_array(h, "pl", PL, NLAT) == 0);
        CHECK(codes_set_long(h, "scanningMode", 0) == 0); /* west->east, north->south */
        CHECK(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", FIRST_LAT_32) == 0);
        CHECK(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", 0.0) == 0);
        CHECK(codes_set_double(h, "latitudeOfLastGridPointInDegrees", -FIRST_LAT_32) == 0);
        CHECK(codes_set_double(h, "longitudeOfLastGridPointInDegrees", LAST_LON) == 0);
        CHECK(codes_set_long(h, "dataDate", 20200120) == 0);
        CHECK(codes_set_long(h, "dataTime", 1200) == 0);
        CHECK(codes_set_long(h, "step", 0) == 0);
        CHECK(codes_set_long(h, "bitsPerValue", 16) == 0);
        CHECK(codes_set_double_array(h, "values", values, NPOINTS) == 0);
        CHECK(handle_bytes(h, &tpl2, &tpl2_len) == 0);
        codes_handle_delete(h);
    }

    /* _decoded(): every key of the round-trip list must be present on the encoded bytes. */
    {
        codes_handle* h = codes_handle_new_from_message_copy(NULL, tpl2, tpl2_len);
        CHECK(h);
        const char* keys[] = { "edition", "paramId", "units", "typeOfLevel", "level",
                               "mars.levtype", "class", "stream", "type", "expver",
                               "dataDate", "dataTime", "step", "gridType", "N",
                               "numberOfValues", "bitsPerValue", "scanningMode",
                               "latitudeOfFirstGridPoint", "longitudeOfFirstGridPoint",
                               "angleSubdivisions" };
        for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
            int present = 0;
            long lv = 0;
            double dv = 0;
            char sv[64] = { 0 };
            int err = get_native(h, keys[i], &lv, &dv, sv, sizeof(sv), &present);
            CHECK(err == 0);
            CHECK(present); /* the app's dict comprehension would raise on an absent key */
        }
        long lv = 0;
        char sv[64];
        size_t len = sizeof(sv);
        CHECK(codes_get_long(h, "edition", &lv) == 0 && lv == 2);
        CHECK(codes_get_long(h, "paramId", &lv) == 0 && lv == 167);
        CHECK(codes_get_string(h, "units", sv, &len) == 0 && strcmp(sv, "K") == 0);
        len = sizeof(sv);
        /* _encode() sets no typeOfLevel for a surface field: the template keeps the
         * sample's own 2 m level type (heightAboveGround / level 2) */
        CHECK(codes_get_string(h, "typeOfLevel", sv, &len) == 0 && strcmp(sv, "heightAboveGround") == 0);
        CHECK(codes_get_long(h, "level", &lv) == 0 && lv == 2);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "mars.levtype", sv, &len) == 0 && strcmp(sv, "sfc") == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "class", sv, &len) == 0 && strcmp(sv, "rd") == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "stream", sv, &len) == 0 && strcmp(sv, "oper") == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "type", sv, &len) == 0 && strcmp(sv, "an") == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "expver", sv, &len) == 0 && strcmp(sv, "i79a") == 0);
        CHECK(codes_get_long(h, "dataDate", &lv) == 0 && lv == 20200120);
        CHECK(codes_get_long(h, "dataTime", &lv) == 0 && lv == 1200);
        CHECK(codes_get_long(h, "step", &lv) == 0 && lv == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "gridType", sv, &len) == 0 && strcmp(sv, "reduced_gg") == 0);
        CHECK(codes_get_long(h, "N", &lv) == 0 && lv == N_ROWS);
        CHECK(codes_get_long(h, "numberOfValues", &lv) == 0 && lv == (long)NPOINTS);
        CHECK(codes_get_long(h, "bitsPerValue", &lv) == 0 && lv == 16);
        CHECK(codes_get_long(h, "scanningMode", &lv) == 0 && lv == 0);
        /* the geography round-trips: the field reader re-derives the grid from these */
        double dv = 0;
        CHECK(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &dv) == 0);
        CHECK_CLOSE(dv, FIRST_LAT_32, 1e-5);
        CHECK(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &dv) == 0);
        CHECK_CLOSE(dv, LAST_LON, 1e-5);
        /* pl and the values round-trip (check_template_message) */
        long plback[NLAT];
        size_t pln = NLAT;
        CHECK(codes_get_long_array(h, "pl", plback, &pln) == 0 && pln == NLAT);
        for (int i = 0; i < NLAT; i++)
            CHECK(plback[i] == PL[i]);
        size_t vn = NPOINTS;
        double* vback = (double*)malloc(NPOINTS * sizeof(double));
        CHECK(vback != NULL);
        CHECK(codes_get_double_array(h, "values", vback, &vn) == 0 && vn == NPOINTS);
        for (size_t i = 0; i < NPOINTS; i++)
            CHECK_CLOSE(vback[i], values[i], 1e-3);
        free(vback);
        codes_handle_delete(h);
    }

    /* ---------------------------------------------------------------
     * The synthesized ml2 message decodes with the reader's metadata keys
     * (_legacy_grib_reader.py / grib_reader.py: grib_parameter_metadata --
     * shortName, paramId, units, name, typeOfLevel), the pv coefficients
     * (inidata/request.py reads pv), and the values.
     * --------------------------------------------------------------- */
    {
        codes_handle* h = codes_handle_new_from_message_copy(NULL, ml2, ml2_len);
        CHECK(h);
        char sv[64];
        size_t len = sizeof(sv);
        long lv = 0;
        CHECK(codes_get_string(h, "shortName", sv, &len) == 0 && strcmp(sv, "t") == 0);
        CHECK(codes_get_long(h, "paramId", &lv) == 0 && lv == 130);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "units", sv, &len) == 0 && strcmp(sv, "K") == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "name", sv, &len) == 0 && strcmp(sv, "Temperature") == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(h, "typeOfLevel", sv, &len) == 0 && strcmp(sv, "hybrid") == 0);
        CHECK(codes_get_long(h, "level", &lv) == 0 && lv == 1);
        CHECK(codes_get_long(h, "edition", &lv) == 0 && lv == 2);
        /* the pv array of the message is the run's hybrid-level coefficient array */
        size_t pvlen = 0;
        CHECK(codes_get_size(h, "pv", &pvlen) == 0 && pvlen > 0);
        double* pv = (double*)malloc(pvlen * sizeof(double));
        CHECK(pv != NULL);
        size_t pvback = pvlen;
        CHECK(codes_get_double_array(h, "pv", pv, &pvback) == 0 && pvback == pvlen);
        for (size_t i = 0; i < pvlen; i++)
            CHECK_CLOSE(pv[i], 0.5 + (double)i, 1e-12);
        free(pv);
        size_t vn = NPOINTS;
        double* vback = (double*)malloc(NPOINTS * sizeof(double));
        CHECK(vback != NULL);
        CHECK(codes_get_double_array(h, "values", vback, &vn) == 0 && vn == NPOINTS);
        for (size_t i = 0; i < NPOINTS; i++)
            CHECK_CLOSE(vback[i], values[i], 1e-3);
        free(vback);
        codes_handle_delete(h);
    }

    /* ---------------------------------------------------------------
     * write_grib() + field_reader.py: several messages in one file; the
     * scan loop locates each message by offset/size and reads its keys.
     * --------------------------------------------------------------- */
    {
        size_t span_ml = ml2_len, span_sfc = sfc1_len;
        FILE* f = fopen(TMP_SCAN, "wb");
        CHECK(f != NULL);
        CHECK(fwrite(ml2, 1, ml2_len, f) == ml2_len);
        CHECK(fwrite(sfc1, 1, sfc1_len, f) == sfc1_len);
        fclose(f);

        f = fopen(TMP_SCAN, "rb");
        CHECK(f != NULL);
        size_t offsets[2] = { 0, span_ml };
        size_t lengths[2] = { span_ml, span_sfc };
        long want_pid[2] = { 130, 167 };
        /* GRIB2 ml sample: hybrid; GRIB1 2t sample: surface */
        const char* want_tol[2] = { "hybrid", "surface" };
        for (int m = 0; m < 2; m++) {
            int err = 0;
            codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
            CHECK(h != NULL); /* two messages are in the file */
            /* field_reader.py: codes_get_message_offset/size say where the message is */
            off_t off = -1;
            size_t size = 0;
            CHECK(codes_get_message_offset(h, &off) == 0);
            CHECK(codes_get_message_size(h, &size) == 0);
            CHECK((size_t)off == offsets[m]);
            CHECK(size == lengths[m]);
            /* climatology.py read_grib_records(): head keys select, then the grid */
            long pid = 0;
            CHECK(codes_get_long(h, "paramId", &pid) == 0 && pid == want_pid[m]);
            char tol[64];
            size_t tlen = sizeof(tol);
            CHECK(codes_get_string(h, "typeOfLevel", tol, &tlen) == 0);
            CHECK(strcmp(tol, want_tol[m]) == 0);
            long nvals = 0, npts = 0;
            CHECK(codes_get_long(h, "numberOfValues", &nvals) == 0 && nvals == (long)NPOINTS);
            CHECK(codes_get_long(h, "numberOfDataPoints", &npts) == 0 && npts == (long)NPOINTS);
            /* the shared grid: latitudes/longitudes arrays of the field */
            size_t gn = NPOINTS;
            double* lats = (double*)malloc(NPOINTS * sizeof(double));
            double* lons = (double*)malloc(NPOINTS * sizeof(double));
            CHECK(lats && lons);
            CHECK(codes_get_double_array(h, "latitudes", lats, &gn) == 0 && gn == NPOINTS);
            gn = NPOINTS;
            CHECK(codes_get_double_array(h, "longitudes", lons, &gn) == 0 && gn == NPOINTS);
            CHECK_CLOSE(lats[0], FIRST_LAT_32, 1e-5);
            CHECK_CLOSE(lats[NPOINTS - 1], -FIRST_LAT_32, 1e-5); /* the southernmost row */
            CHECK_CLOSE(lons[0], 0.0, 1e-9);
            /* the widest (80-point) northern row reaches the last longitude */
            CHECK_CLOSE(lons[799], LAST_LON, 1e-5);
            free(lats);
            free(lons);
            /* field_reader.py: the float32 fast path when decimalScaleFactor is 0 */
            long dsf = -1;
            CHECK(codes_get_long(h, "decimalScaleFactor", &dsf) == 0);
            if (dsf == 0) {
                size_t fn = NPOINTS;
                float* fvals = (float*)malloc(NPOINTS * sizeof(float));
                CHECK(fvals != NULL);
                CHECK(codes_get_float_array(h, "values", fvals, &fn) == 0 && fn == NPOINTS);
                for (size_t i = 0; i < NPOINTS; i++)
                    CHECK_CLOSE((double)fvals[i], values[i], 1e-2);
                free(fvals);
            }
            codes_handle_delete(h);
        }
        /* and the scan ends at EOF (new_from_file -> None in the app) */
        int err = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(h == NULL);
        fclose(f);
    }

    /* ---------------------------------------------------------------
     * coupling/wave/grib_handles.py: the wave-coupling templates -- the
     * ecCodes samples gg_sfc_grib1/gg_sfc_grib2 with the identity keys
     * ("local def, stream, type and class in this order before rest"),
     * the grid keys, then pl.
     * --------------------------------------------------------------- */
    for (int edition = 1; edition <= 2; edition++) {
        char samp[32];
        snprintf(samp, sizeof(samp), "gg_sfc_grib%d", edition);
        unsigned char* tmpl = NULL;
        size_t tmpl_len = 0;
        {
            codes_handle* h = codes_grib_handle_new_from_samples(NULL, samp);
            CHECK(h);
            size_t slen = 4;
            /* _identity_keys, in PRESET_GRIB_TEMPLATE's order */
            CHECK(codes_set_long(h, "localDefinitionNumber", 1) == 0);
            CHECK(codes_set_string(h, "stream", "oper", &slen) == 0);
            CHECK(codes_set_string(h, "type", "fc", &slen) == 0);
            CHECK(codes_set_string(h, "class", "rd", &slen) == 0);
            CHECK(codes_set_long(h, "dataDate", 20200120) == 0);
            CHECK(codes_set_long(h, "time", 1200) == 0);
            /* _grid_keys: the geography of the atmosphere grid as the wave model sees it */
            CHECK(codes_set_long(h, "truncateDegrees", 1) == 0);
            CHECK(codes_set_long(h, "numberOfPointsAlongAMeridian", NLAT) == 0);
            CHECK(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", FIRST_LAT_32) == 0);
            CHECK(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", 0.0) == 0);
            CHECK(codes_set_double(h, "latitudeOfLastGridPointInDegrees", -FIRST_LAT_32) == 0);
            CHECK(codes_set_double(h, "longitudeOfLastGridPointInDegrees", LAST_LON) == 0);
            CHECK(codes_set_long(h, "numberOfParallelsBetweenAPoleAndTheEquator", 16) == 0);
            CHECK(codes_set_string(h, "gridType", "reduced_gg", &slen) == 0);
            CHECK(codes_set_long_array(h, "pl", PL, NLAT) == 0);
            CHECK(handle_bytes(h, &tmpl, &tmpl_len) == 0);
            codes_handle_delete(h);
        }
        /* update(): the clone is re-encoded with the trigger block -- the MARS type,
         * the time indicators (instant, step units then hours), the parameter 165
         * and the single zero value */
        {
            codes_handle* h = codes_handle_new_from_message(NULL, tmpl, tmpl_len);
            CHECK(h);
            size_t slen = 4;
            CHECK(codes_set_string(h, "type", "fc", &slen) == 0);
            long isec = 2 * 3600; /* nstep=2, tstep=3600 s */
            CHECK(codes_set_long(h, "timeRangeIndicator", 0) == 0);
            CHECK(codes_set_string(h, "stepType", "instant", &slen) == 0);
            CHECK(codes_set_string(h, "stepUnits", "s", &slen) == 0);
            CHECK(codes_set_long(h, "endStep", isec) == 0);
            CHECK(codes_set_string(h, "stepUnits", "h", &slen) == 0); /* isec % 3600 == 0 */
            CHECK(codes_set_long(h, "paramId", 165) == 0);
            double zero = 0.0;
            CHECK(codes_set_double_array(h, "values", &zero, 1) == 0);
            unsigned char* msg = NULL;
            size_t msg_len = 0;
            CHECK(handle_bytes(h, &msg, &msg_len) == 0);
            codes_handle_delete(h);
            codes_handle* r = codes_handle_new_from_message_copy(NULL, msg, msg_len);
            CHECK(r);
            long lv = 0;
            CHECK(codes_get_long(r, "edition", &lv) == 0 && lv == edition);
            CHECK(codes_get_long(r, "paramId", &lv) == 0 && lv == 165);
            char sv[32];
            size_t len = sizeof(sv);
            CHECK(codes_get_string(r, "type", sv, &len) == 0 && strcmp(sv, "fc") == 0);
            len = sizeof(sv);
            CHECK(codes_get_string(r, "stepType", sv, &len) == 0 && strcmp(sv, "instant") == 0);
            CHECK(codes_get_long(r, "endStep", &lv) == 0 && lv == 2); /* hours */
            free(msg);
            codes_handle_delete(r);
        }
        /* update() step-0 branch: isec <= 0 -> timeRangeIndicator back to 1 */
        if (edition == 2) {
            codes_handle* h = codes_handle_new_from_message(NULL, tmpl, tmpl_len);
            CHECK(h);
            size_t slen = 4;
            CHECK(codes_set_string(h, "type", "fc", &slen) == 0);
            CHECK(codes_set_long(h, "timeRangeIndicator", 0) == 0);
            CHECK(codes_set_string(h, "stepType", "instant", &slen) == 0);
            CHECK(codes_set_string(h, "stepUnits", "s", &slen) == 0);
            CHECK(codes_set_long(h, "endStep", 0) == 0);
            CHECK(codes_set_string(h, "stepType", "instant", &slen) == 0);
            CHECK(codes_set_long(h, "timeRangeIndicator", 1) == 0);
            CHECK(codes_set_string(h, "stepUnits", "h", &slen) == 0);
            CHECK(codes_set_long(h, "paramId", 165) == 0);
            double zero = 0.0;
            CHECK(codes_set_double_array(h, "values", &zero, 1) == 0);
            unsigned char* msg = NULL;
            size_t msg_len = 0;
            CHECK(handle_bytes(h, &msg, &msg_len) == 0);
            codes_handle_delete(h);
            codes_handle* r = codes_handle_new_from_message_copy(NULL, msg, msg_len);
            CHECK(r);
            long lv = 0;
            /* the app relies on the re-encoded message: the parameter, the single zero
             * value and the hours step units. (timeRangeIndicator set to 1 is re-derived
             * from stepType 'instant' at pack time -- the app does not read it back.) */
            CHECK(codes_get_long(r, "paramId", &lv) == 0 && lv == 165);
            CHECK(codes_get_long(r, "numberOfValues", &lv) == 0 && lv == 1);
            char sv2[32];
            size_t slen2 = sizeof(sv2);
            CHECK(codes_get_string(r, "stepUnits", sv2, &slen2) == 0 && strcmp(sv2, "h") == 0);
            CHECK(codes_get_long(r, "endStep", &lv) == 0 && lv == 0);
            free(msg);
            codes_handle_delete(r);
        }
        free(tmpl);
    }

    /* ---------------------------------------------------------------
     * ocean_output.py: write_unstructured_template() -- the base message
     * read from a file gets gridType=unstructured_grid, uuidOfHGrid (a
     * bytes key: 16 raw bytes; the binding sends the string's bytes),
     * numberOfGridUsed and numberOfGridInReference, then is written.
     * --------------------------------------------------------------- */
    {
        FILE* f = fopen(TMP_BASE, "wb");
        CHECK(f != NULL);
        CHECK(fwrite(tpl2, 1, tpl2_len, f) == tpl2_len);
        fclose(f);

        f = fopen(TMP_BASE, "rb");
        CHECK(f != NULL);
        int err = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(h != NULL && err == 0);
        fclose(f);
        size_t slen = strlen("unstructured_grid");
        CHECK(codes_set_string(h, "gridType", "unstructured_grid", &slen) == 0);
        unsigned char uuid[16];
        for (int i = 0; i < 16; i++) {
            unsigned int byte = 0;
            CHECK(sscanf(UUID_HEX + 2 * i, "%2x", &byte) == 1);
            uuid[i] = (unsigned char)byte;
        }
        size_t ulen = sizeof(uuid);
        CHECK(codes_set_bytes(h, "uuidOfHGrid", uuid, &ulen) == 0);
        CHECK(codes_set_long(h, "numberOfGridUsed", 8) == 0);
        CHECK(codes_set_long(h, "numberOfGridInReference", 7) == 0);
        /* codes_write(gid, written) -> codes_get_message + fwrite */
        unsigned char* msg = NULL;
        size_t msg_len = 0;
        CHECK(handle_bytes(h, &msg, &msg_len) == 0);
        codes_handle_delete(h);
        FILE* o = fopen(TMP_UNS, "wb");
        CHECK(o != NULL);
        CHECK(fwrite(msg, 1, msg_len, o) == msg_len);
        fclose(o);
        free(msg);

        /* the template reads back with the identity the plan routes on */
        f = fopen(TMP_UNS, "rb");
        CHECK(f != NULL);
        codes_handle* g = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(g != NULL && err == 0);
        fclose(f);
        char sv[64];
        size_t len = sizeof(sv);
        CHECK(codes_get_string(g, "gridType", sv, &len) == 0);
        CHECK(strcmp(sv, "unstructured_grid") == 0);
        len = sizeof(sv);
        CHECK(codes_get_string(g, "uuidOfHGrid", sv, &len) == 0);
        CHECK(len == strlen(UUID_HEX));
        CHECK(strncmp(sv, UUID_HEX, strlen(UUID_HEX)) == 0);
        long lv = 0;
        CHECK(codes_get_long(g, "numberOfGridUsed", &lv) == 0 && lv == 8);
        CHECK(codes_get_long(g, "numberOfGridInReference", &lv) == 0 && lv == 7);

        /* write_healpix_template(): the same base becomes healpix -- gridType, N=nside
         * and ordering; the point count follows the payload (12*nside**2) and the
         * unstructured identity is gone */
        CHECK(apps_set_string(g, "gridType", "healpix") == 0);
        CHECK(codes_set_long(g, "N", 16) == 0);
        CHECK(codes_set_long(g, "ordering", 1) == 0); /* nested */
        size_t hp_nv = 12 * 16 * 16;
        double* hp_vals = (double*)malloc(hp_nv * sizeof(double));
        CHECK(hp_vals != NULL);
        for (size_t i = 0; i < hp_nv; i++)
            hp_vals[i] = (double)(i % 11);
        CHECK(codes_set_double_array(g, "values", hp_vals, hp_nv) == 0);
        free(hp_vals);
        msg = NULL;
        CHECK(handle_bytes(g, &msg, &msg_len) == 0);
        codes_handle_delete(g);
        o = fopen(TMP_HP, "wb");
        CHECK(o != NULL);
        CHECK(fwrite(msg, 1, msg_len, o) == msg_len);
        fclose(o);
        free(msg);

        f = fopen(TMP_HP, "rb");
        CHECK(f != NULL);
        codes_handle* q = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(q != NULL && err == 0);
        fclose(f);
        len = sizeof(sv);
        CHECK(codes_get_string(q, "gridType", sv, &len) == 0);
        CHECK(strcmp(sv, "healpix") == 0);
        CHECK(codes_get_long(q, "N", &lv) == 0 && lv == 16);
        CHECK(codes_get_long(q, "ordering", &lv) == 0 && lv == 1);
        CHECK(codes_get_long(q, "numberOfValues", &lv) == 0 && lv == (long)hp_nv);
        /* test_healpix_remap.py: "uuidOfHGrid" not in the healpix message */
        int present = 0;
        long lv2 = 0;
        double dv2 = 0;
        CHECK(get_native(q, "uuidOfHGrid", &lv2, &dv2, sv, sizeof(sv), &present) == 0);
        CHECK(!present);
        codes_handle_delete(q);
    }

    /* ---------------------------------------------------------------
     * field_reader.py: an invalid raw buffer -> GribInternalError (the
     * read error the rank-0 scan turns into FieldReadError). The C call
     * returns a handle whose reads fail with GRIB_INVALID_MESSAGE: the
     * error code the binding raises.
     * --------------------------------------------------------------- */
    {
        char junk[8] = { 0, 0, 0, 1, 'a', 'b', 'c', 'd' };
        codes_handle* bad = codes_handle_new_from_message(NULL, junk, sizeof(junk));
        CHECK(bad != NULL);
        long lv = -9;
        /* no key of the broken message can be read: the error the binding raises */
        CHECK(codes_get_long(bad, "paramId", &lv) != 0);
        codes_handle_delete(bad);
    }

    free(ml2);
    free(sfc1);
    free(tpl2);
    return 0;
}
