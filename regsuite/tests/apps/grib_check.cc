/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

/* Test replicating how the ECMWF repository "grib-check" uses ecCodes.
 *
 * grib-check (https://github.com/ecmwf/grib-check) is a Python tool that validates
 * project-specific conventions of GRIB files. It uses the eccodes Python bindings
 * (thin wrappers of the C API) in:
 *
 *  - src/grib_check/Grib.py
 *      codes_grib_new_from_file  -> iterates the messages of a file, counting them
 *                                   (StopIteration at end of file, an exception on
 *                                   an unreadable message is reported as a failure)
 *      codes_get_gaussian_latitudes(order) -> get_gaussian_latitudes(), used by
 *                                   checker/GeneralChecks.py::_gaussian_grid for
 *                                   gridType regular_gg/reduced_gg (data type 40)
 *  - src/grib_check/Message.py
 *      codes_keys_iterator_new(h,"ls") / ("mars") -> Message.get_report() dumps all
 *                                   keys of the "ls" and "mars" namespaces
 *      codes_get(h, key, ktype=None|int|float|str) -> values are read with the key's
 *                                   native type, or forced to long/double/string
 *      codes_get_size, codes_is_missing, codes_get_double_array, codes_get_long_array
 *      codes_set(h, key, value)  -> checker/GeneralChecks.py sets "stepRange" to its
 *                                   current value so eccodes recomputes the validity
 *                                   date/time metadata, then restores
 *                                   lengthOfTimeRange/startStep/endStep
 *      codes_get_message         -> GribCheck.py passes the message buffer to workers
 *                                   which rebuild a message with codes_new_from_message
 *      codes_release
 *  - src/grib_check/TiggeName.py ( TiggeName.__verify() )
 *      codes_get_long / codes_get_string of keys: type, levtype, number, level,
 *      origin, date, time, model, expver, step, tigge_short_name; on error the value
 *      is -1/None and the error is counted. Builds the TIGGE WMO file name:
 *      "z_tigge_c_<origin>_<date><time>00_<model>_<expver>_<type>_<levtype>_<step>_<number>_<level>_<tigge_short_name>.grib"
 *      (levtype "sfc" is renamed "sl"; "number" is only read when type is "fc";
 *       "level" is only read when levtype is not "sfc")
 *  - src/grib_check/checker/GeneralChecks.py ( Message.minmax() )
 *      values = codes_get_double_array("values"); if bitMapIndicator != 255 the values
 *      equal to "missingValue" are skipped when computing min/max
 *
 * The C API equivalents are exercised below on data/tigge_ecmwf.grib2, the kind of
 * TIGGE file grib-check is designed for.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

/* Prints the failed expression with file:line and returns 1 (app reports failures) */

/* Message.get(key): read a key with its native type, as the Python binding does
 * when codes_get() is called without ktype (long->int, double->float, else string).
 * Returns 0 on success. */
static int get_native(codes_handle* h, const char* key)
{
    int err = 0;
    int type = CODES_TYPE_UNDEFINED;
    size_t len;
    long lval = 0;
    double dval = 0;
    char sval[64] = { 0 };
    err = codes_get_native_type(h, key, &type);
    if (err) return err; /* the app catches the exception -> KeyValue(key, None) */
    switch (type) {
        case CODES_TYPE_LONG:
            err = codes_get_long(h, key, &lval);
            break;
        case CODES_TYPE_DOUBLE:
            err = codes_get_double(h, key, &dval);
            break;
        case CODES_TYPE_STRING:
            len = sizeof(sval);
            err = codes_get_string(h, key, sval, &len);
            break;
        default:
            break; /* the binding raises for other types */
    }
    return err;
}

/* TiggeName.__verify(): replicate the TIGGE WMO file name construction */
static int check_tigge_name(codes_handle* h, const char* expected)
{
    int err = 0;
    long number = 0;
    long level = 0;
    long date = 0;
    long time_ = 0;
    long step = 0;
    char marstype[32] = { 0 };
    char levtype[32] = { 0 };
    char origin[32] = { 0 };
    char model[32] = { 0 };
    char expver[32] = { 0 };
    char shortName_[32] = { 0 };
    char name[256];
    size_t len;

    /* TiggeName.__sget(h, ...) -> codes_get_string */
    len = sizeof(marstype);
    CHECK(codes_get_string(h, "type", marstype, &len) == 0);
    len = sizeof(levtype);
    CHECK(codes_get_string(h, "levtype", levtype, &len) == 0);
    len = sizeof(origin);
    CHECK(codes_get_string(h, "origin", origin, &len) == 0);
    len = sizeof(model);
    CHECK(codes_get_string(h, "model", model, &len) == 0);
    len = sizeof(expver);
    CHECK(codes_get_string(h, "expver", expver, &len) == 0);
    len = sizeof(shortName_);
    CHECK(codes_get_string(h, "tigge_short_name", shortName_, &len) == 0);

    /* TiggeName.__get(h, ...) -> codes_get_long */
    CHECK(codes_get_long(h, "date", &date) == 0);
    CHECK(codes_get_long(h, "time", &time_) == 0);
    CHECK(codes_get_long(h, "step", &step) == 0);

    if (strcmp(marstype, "fc") == 0) {
        /* app reads "number" only for type fc; for plain af forecasts the key is
         * missing -> the binding raises and the app keeps val = -1 */
        err = codes_get_long(h, "number", &number);
        if (err != 0)
            number = -1;
        CHECK(err != 0); /* "number" must indeed be missing on this message */
    }
    if (strcmp(levtype, "sfc") == 0) {
        strcpy(levtype, "sl");
    }
    else {
        CHECK(codes_get_long(h, "level", &level) == 0);
    }

    sprintf(name,
            "z_tigge_c_%s_%08ld%04ld00_%s_%s_%s_%s_%04ld_%03ld_%04ld_%s.grib",
            origin, date, time_, model, expver, marstype, levtype, step, number,
            level, shortName_);
    CHECK(strcmp(name, expected) == 0);
    return 0;
}

/* Message.get_report(): dump all keys of the "ls" and "mars" namespaces using the
 * native type of each key */
static int check_key_iterators(codes_handle* h)
{
    codes_keys_iterator* ki = NULL;
    int count = 0;
    int found_centre = 0, found_shortName = 0, found_date = 0;
    size_t len;
    char centre[32] = { 0 };

    /* Message.get_report(): codes_keys_iterator_new(h, "ls")
     * (the binding passes filter_flags = 0 = CODES_KEYS_ITERATOR_ALL_KEYS) */
    ki = codes_keys_iterator_new(h, 0, "ls");
    CHECK(ki != NULL);
    while (codes_keys_iterator_next(ki)) {
        const char* name = codes_keys_iterator_get_name(ki);
        CHECK(get_native(h, name) == 0);
        ++count;
        if (strcmp(name, "centre") == 0)
            found_centre = 1;
        if (strcmp(name, "shortName") == 0)
            found_shortName = 1;
    }
    codes_keys_iterator_delete(ki);
    CHECK(count >= 10); /* grib_ls prints ~10 columns for this namespace */
    CHECK(found_centre && found_shortName);

    /* the dumped value of "centre" is a string read via the native type */
    len = sizeof(centre);
    CHECK(codes_get_string(h, "centre", centre, &len) == 0);
    CHECK(strcmp(centre, "ecmf") == 0);

    /* same for the "mars" namespace */
    count = 0;
    ki = codes_keys_iterator_new(h, 0, "mars");
    CHECK(ki != NULL);
    while (codes_keys_iterator_next(ki)) {
        const char* name = codes_keys_iterator_get_name(ki);
        CHECK(get_native(h, name) == 0);
        ++count;
        if (strcmp(name, "date") == 0)
            found_date = 1;
    }
    codes_keys_iterator_delete(ki);
    CHECK(count >= 5);
    CHECK(found_date);

    /* Message.get() with an explicit ktype: message['typeOfFirstFixedSurface', int] */
    {
        long lval = 0;
        CHECK(codes_get_long(h, "typeOfFirstFixedSurface", &lval) == 0);
        CHECK(lval == 103); /* heightAboveGround, for the 10u field */
    }
    return 0;
}

/* checker/GeneralChecks.py::_check_validity_datetime: setting "stepRange" to its
 * current value makes eccodes recompute the validity date/time; the app then
 * restores lengthOfTimeRange/startStep/endStep and expects the same validity
 * date/time as before (numberOfTimeRanges must be 1) */
static int check_stepRange_recompute(codes_handle* h)
{
    long saved_validityDate = 0, saved_validityTime = 0;
    long validityDate = 0, validityTime = 0;
    long stepRange = 0, lengthOfTimeRange = 0, startStep = 0, endStep = 0;
    long numberOfTimeRanges = 0;
    long indicatorOfUnitForTimeRange[8];
    size_t n = 8;
    char stepType[32] = { 0 };
    size_t len = sizeof(stepType);

    CHECK(codes_get_string(h, "stepType", stepType, &len) == 0);
    CHECK(strcmp(stepType, "accum") == 0); /* this message is accumulated */

    CHECK(codes_get_long(h, "numberOfTimeRanges", &numberOfTimeRanges) == 0);
    CHECK(numberOfTimeRanges == 1);

    CHECK(codes_get_long(h, "validityDate", &saved_validityDate) == 0);
    CHECK(codes_get_long(h, "validityTime", &saved_validityTime) == 0);
    CHECK(saved_validityDate == 20060618);
    CHECK(saved_validityTime == 0);

    /* message.get("stepRange", int): the app forces the long type; on the
     * step range "0-96" codes_get_long succeeds and yields 96 (the end step) */
    CHECK(codes_get_long(h, "stepRange", &stepRange) == 0);
    CHECK(stepRange == 96);
    CHECK(codes_get_long(h, "lengthOfTimeRange", &lengthOfTimeRange) == 0);
    CHECK(lengthOfTimeRange == 96);
    CHECK(codes_get_long(h, "startStep", &startStep) == 0);
    CHECK(startStep == 0);
    CHECK(codes_get_long(h, "endStep", &endStep) == 0);
    CHECK(endStep == 96);

    /* message.set("stepRange", ...), then the app restores the saved values */
    CHECK(codes_set_long(h, "stepRange", stepRange) == 0);
    CHECK(codes_set_long(h, "lengthOfTimeRange", lengthOfTimeRange) == 0);
    CHECK(codes_set_long(h, "startStep", startStep) == 0);
    CHECK(codes_set_long(h, "endStep", endStep) == 0);

    /* the recompute must reproduce the saved validity date/time and steps */
    CHECK(codes_get_long(h, "validityDate", &validityDate) == 0);
    CHECK(codes_get_long(h, "validityTime", &validityTime) == 0);
    CHECK(validityDate == saved_validityDate);
    CHECK(validityTime == saved_validityTime);
    CHECK(codes_get_long(h, "startStep", &startStep) == 0);
    CHECK(startStep == 0);
    CHECK(codes_get_long(h, "endStep", &endStep) == 0);
    CHECK(endStep == 96);
    CHECK(codes_get_long(h, "lengthOfTimeRange", &lengthOfTimeRange) == 0);
    CHECK(lengthOfTimeRange == 96);

    /* checker: message.get_long_array("indicatorOfUnitForTimeRange")[0] */
    CHECK(codes_get_long_array(h, "indicatorOfUnitForTimeRange",
                               indicatorOfUnitForTimeRange, &n) == 0);
    CHECK(n >= 1);
    CHECK(indicatorOfUnitForTimeRange[0] == 1); /* hours */
    return 0;
}

/* Message.minmax(): values array, bitmap handling */
static int check_values(codes_handle* h)
{
    int err = 0;
    long Ni = 0, Nj = 0, bitMapIndicator = 0;
    size_t size = 0, nvalues = 0;
    double* values = NULL;
    double minv = 0, maxv = 0, missingValue = 0;
    size_t i;

    CHECK(codes_get_long(h, "Ni", &Ni) == 0);
    CHECK(codes_get_long(h, "Nj", &Nj) == 0);
    CHECK(Ni > 0 && Nj > 0);

    /* GeneralChecks._latlon_grid: message.is_missing("numberOfPointsAlongAParallel")
     * (alias of Ni) must be false for a regular grid */
    CHECK(codes_is_missing(h, "numberOfPointsAlongAParallel", &err) == 0);

    CHECK(codes_get_size(h, "values", &size) == 0);
    CHECK(size == (size_t)(Ni * Nj)); /* 36 * 19 for this file */

    values = (double*)malloc(size * sizeof(double));
    CHECK(values != NULL);
    nvalues = size; /* the size argument is the capacity in, count out */
    CHECK(codes_get_double_array(h, "values", values, &nvalues) == 0);
    CHECK(nvalues == size);

    /* Message.minmax(): no bitmap here (bitMapIndicator == 255), plain min/max */
    CHECK(codes_get_long(h, "bitMapIndicator", &bitMapIndicator) == 0);
    CHECK(bitMapIndicator == 255);
    CHECK(codes_get_double(h, "missingValue", &missingValue) == 0);
    CHECK(fabs(missingValue - 9999.0) < 1e-6);
    minv = maxv = values[0];
    for (i = 1; i < nvalues; ++i) {
        if (values[i] < minv) minv = values[i];
        if (values[i] > maxv) maxv = values[i];
        CHECK(fabs(values[i] - missingValue) > 0); /* no missing values in this field */
    }
    CHECK(minv <= maxv);
    free(values);

    /* message.get("typeOfStatisticalProcessing", int) on an instantaneous field:
     * the key is missing, the binding raises and the app stores None */
    {
        long lval = 0;
        CHECK(codes_get_long(h, "typeOfStatisticalProcessing", &lval) != 0);
    }
    /* message.get_array("typeOfStatisticalProcessing") -> codes_get_native_type
     * fails for a missing key -> the app raises its own exception */
    {
        int type = CODES_TYPE_UNDEFINED;
        CHECK(codes_get_native_type(h, "typeOfStatisticalProcessing", &type) != 0);
    }
    return 0;
}

int main(int argc, char** argv)
{
    const char* datadir = NULL;
    char path[512];
    FILE* f = NULL;
    int err = 0;
    int count = 0, nmessages = 0;
    codes_handle* h = NULL;
    int seen_accum = 0;

    if (argc > 1)
        datadir = argv[1];
    CHECK(datadir != NULL);

    /* Grib.py: codes_grib_new_from_file on <data>/tigge_ecmwf.grib2 */
    snprintf(path, sizeof(path), "%s/tigge_ecmwf.grib2", datadir);

    /* GribCheck counts the messages of a file before checking them */
    f = fopen(path, "rb");
    CHECK(f != NULL);
    CHECK(codes_count_in_file(NULL, f, &count) == 0);
    CHECK(count > 200); /* 252 messages in this file */
    fclose(f);

    /* Grib.py.__next__(): iterate all messages with codes_grib_new_from_file */
    f = fopen(path, "rb");
    CHECK(f != NULL);
    while ((h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err)) != NULL) {
        ++nmessages;
        CHECK(err == 0);
        if (nmessages == 1) {
            /* ---- TiggeName.py on the first message (10u, cf, sfc, step 96) ---- */
            CHECK(check_tigge_name(h,
                                   "z_tigge_c_ecmf_20060614000000_glob_prod_cf_sl_0096_000_0000_10u.grib") == 0);
            /* ---- Message.get_report(): key iterators ---- */
            CHECK(check_key_iterators(h) == 0);
            /* ---- Message.get() of the keys printed in the report ---- */
            {
                long lval = 0;
                char sval[32] = { 0 };
                size_t len = sizeof(sval);
                CHECK(codes_get_long(h, "discipline", &lval) == 0);
                CHECK(lval == 0);
                CHECK(codes_get_long(h, "parameterCategory", &lval) == 0);
                CHECK(lval == 2);
                CHECK(codes_get_long(h, "parameterNumber", &lval) == 0);
                CHECK(lval == 2); /* 10u */
                CHECK(codes_get_long(h, "paramId", &lval) == 0);
                CHECK(lval == 165); /* ECMWF paramId of 10u */
                CHECK(codes_get_string(h, "model", sval, &len) == 0);
                CHECK(strcmp(sval, "glob") == 0);
            }
            /* ---- Message.minmax(): values / bitmap ---- */
            CHECK(check_values(h) == 0);
            /* ---- GribCheck.py: message buffer passed to the workers ---- */
            {
                size_t size = 0;
                const void* buffer = NULL;
                CHECK(codes_get_message(h, &buffer, &size) == 0);
                codes_handle* h2 = NULL;
                long lval = 0;
                char sval[32] = { 0 };
                size_t len = sizeof(sval);
                CHECK(buffer != NULL);
                CHECK(size > 0);
                /* Message(message_buffer=...): codes_new_from_message */
                h2 = codes_handle_new_from_message(NULL, buffer, size);
                CHECK(h2 != NULL);
                CHECK(codes_get_long(h2, "step", &lval) == 0);
                CHECK(lval == 96);
                CHECK(codes_get_string(h2, "shortName", sval, &len) == 0);
                CHECK(strcmp(sval, "10u") == 0);
                codes_handle_delete(h2);
            }
        }
        if (nmessages == 3) {
            /* ---- TiggeName.py on the third message (10u, af -> type fc, step 0):
             * "number" is missing, the app keeps -1 and still builds the name ---- */
            CHECK(check_tigge_name(h,
                                   "z_tigge_c_ecmf_20060614000000_glob_prod_fc_sl_0000_-01_0000_10u.grib") == 0);
        }
        /* ---- GeneralChecks._check_validity_datetime on the first accumulated
         * message with a numeric stepRange (ttr, stepRange 0) ---- */
        if (!seen_accum) {
            char stepType[32] = { 0 };
            size_t len = sizeof(stepType);
            if (codes_get_string(h, "stepType", stepType, &len) == 0 &&
                strcmp(stepType, "accum") == 0) {
                seen_accum = 1; /* first accumulated message (ttr, stepRange 0-96) */
                CHECK(check_stepRange_recompute(h) == 0);
            }
        }
        codes_handle_delete(h);
    }
    /* Grib.py: iteration stops at end of file without an error */
    CHECK(err == 0 || err == CODES_END_OF_FILE);
    CHECK(nmessages == count);
    CHECK(seen_accum == 1); /* the stepRange-recompute block must have run */
    fclose(f);

    /* ---- Grib.py::get_gaussian_latitudes on a Gaussian grid (GeneralChecks
     * _gaussian_grid): codes_get_gaussian_latitudes(N, lats) fills 2*N values,
     * from +90 to -90, strictly decreasing ---- */
    {
        codes_handle* gg = codes_grib_handle_new_from_samples(NULL, "gg_sfc_grib2");
        long N = 0, Nj = 0;
        double* lats = NULL;
        long i;
        CHECK(gg != NULL);
        CHECK(codes_get_long(gg, "N", &N) == 0);
        CHECK(N > 0);
        CHECK(codes_get_long(gg, "Nj", &Nj) == 0);
        CHECK(Nj == 2 * N); /* regular Gaussian grid */
        lats = (double*)malloc(2 * N * sizeof(double));
        CHECK(lats != NULL);
        CHECK(codes_get_gaussian_latitudes(N, lats) == 0);
        /* the 2*N Gaussian latitudes, strictly decreasing, symmetric about the
         * equator (e.g. +-88.5721685 for N48) */
        CHECK(lats[0] < 90.0 && lats[0] > 0.0);
        CHECK(fabs(lats[2 * N - 1] + lats[0]) < 1e-6);
        for (i = 1; i < 2 * N; ++i)
            CHECK(lats[i] < lats[i - 1]);          /* strictly decreasing */
        CHECK(lats[N - 1] > 0.0 && lats[N] < 0.0); /* straddles the equator */
        free(lats);
        codes_handle_delete(gg);
    }

    /* ---- Grib.py.__next__(): an unreadable message is reported as a failure
     * (the binding raises; here codes_handle_new_from_file must fail) ---- */
    {
        FILE* bad = NULL;
        codes_handle* hb = NULL;
        bad = fopen("temp.grib_check_bad.grib", "wb");
        CHECK(bad != NULL);
        fwrite("this is not a GRIB message at all............", 1, 45, bad);
        fclose(bad);
        bad = fopen("temp.grib_check_bad.grib", "rb");
        CHECK(bad != NULL);
        hb = codes_handle_new_from_file(NULL, bad, PRODUCT_GRIB, &err);
        CHECK(hb == NULL && err != 0);
        fclose(bad);
        CHECK(remove("temp.grib_check_bad.grib") == 0);
    }

    /* ---- TiggeName.validate(): codes_get_long/codes_get_string on a key that
     * does not exist must fail (the app counts an error and keeps going) ---- */
    {
        codes_handle* h3 = codes_grib_handle_new_from_samples(NULL, "GRIB2");
        long lval = 0;
        char sval[32] = { 0 };
        size_t len = sizeof(sval);
        CHECK(h3 != NULL);
        CHECK(codes_get_long(h3, "no_such_key_grib_check", &lval) != 0);
        CHECK(codes_get_string(h3, "no_such_key_grib_check", sval, &len) != 0);
        codes_handle_delete(h3);
    }

    codes_context_delete(codes_context_get_default());
    return 0;
}
