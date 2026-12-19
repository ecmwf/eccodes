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
 * Test for the repository: llm-pathfinder-eval-harness
 * (https://github.com/ecmwf/llm-pathfinder-eval-harness)
 *
 * Replicated ecCodes usage (all of it through the Python bindings, which are
 * thin wrappers of the C API used here with each key's native type, as
 * eccodes-python selects the type with codes_get_native_type):
 *
 * 1) koder-sandbox/src/koder_sandbox/synthetic.py: encode_field() (lines 474-560)
 *    Builds one GRIB2 message on a regular lat-lon grid from a sample:
 *      - ec.codes_grib_new_from_samples("regular_ll_sfc_grib2" | "regular_ll_pl_grib2")
 *        ("sample = "regular_ll_pl_grib2" if levtype in ("pl", "ml") else "regular_ll_sfc_grib2"")
 *      - ec.codes_set(h, "centre", "ecmf")
 *      - ec.codes_set(h, "productDefinitionTemplateNumber", 11 if rng else 1 / 8)
 *        for ensemble (number) and/or time-range (rng) fields
 *      - ec.codes_set(h, "paramId", pid); if the resulting shortName does not
 *        match the requested parameter and the field is instantaneous, the
 *        message is rebuilt from the sample with a statistical template
 *        ("parameters defined with a statistical process (max/accum) only
 *        resolve under a statistical template: retry as a range field")
 *      - ec.codes_set(h, "typeOfLevel", "isobaricInhPa"/"hybrid"), "level"
 *      - ec.codes_set(h, "dataDate", ...), "dataTime" (hour * 100)
 *      - ec.codes_set(h, "stepType", ...), "stepRange"/"step"
 *      - ec.codes_set(h, "perturbationNumber", ...), "numberOfForecastsInEnsemble"
 *      - ec.codes_set(h, "setLocalDefinition", 1), "localDefinitionNumber", 1,
 *        "class", "type", "stream", "expver"  (ECMWF MARS local keys)
 *      - ec.codes_set(h, "Ni", ...), "Nj", latitude/longitudeOfFirst/LastGridPointInDegrees,
 *        i/jDirectionIncrementInDegrees, jScansPositively
 *      - ec.codes_set_values(h, values)  -> codes_set_double_array
 *      - ec.codes_get_message(h)         -> the bytes are written to a .grib file
 *      - ec.codes_release(h)             -> codes_handle_delete
 *    An unknown paramId makes codes_set(paramId) fail -> app raises UnknownParam.
 *
 * 2) koder-sandbox/src/koder_sandbox/stubs.py: _classic_gaussian_points() (lines 1091-1120)
 *      - eccodes.codes_grib_new_from_samples(f"reduced_gg_pl_{n}_grib2")
 *        for the classic reduced Gaussian grids N32..N1280; a missing sample
 *        (exception) makes the app raise SandboxUnsupported
 *      - eccodes.codes_get_array(handle, "pl")             -> codes_get_long_array
 *        (points per latitude row, zipped with the latitudes)
 *      - eccodes.codes_get_array(handle, "distinctLatitudes") -> codes_get_double_array
 *      - eccodes.codes_release(handle) in a finally block
 *
 * 3) koder-sandbox/tests/test_inspection.py:
 *    test_grib_summary_counts_bitmap_missing_values (lines 77-91)
 *      - ec.codes_grib_new_from_file(f)      -> codes_handle_new_from_file(PRODUCT_GRIB)
 *      - ec.codes_get_values(h)              -> codes_get_double_array
 *      - ec.codes_set(h, "missingValue", 9999.0), ec.codes_set(h, "bitmapPresent", 1)
 *      - ec.codes_set_values(h, values)      (first 3 values set to the missing value)
 *      - ec.codes_get_message(h) + original file bytes -> 2-message file,
 *        the inspection report then counts "missing: 3 values in 1 of 5 fields"
 *
 * Depends on: GRIB2 samples (regular lat-lon and reduced Gaussian),
 * paramId/shortName/typeOfLevel/stepType concepts, GRIB2 product definition
 * templates 4.0/4.8/4.11, ECMWF local section (setLocalDefinition/
 * localDefinitionNumber/class/type/stream/expver), grid_simple packing,
 * bitmap/missing-value handling, pl/distinctLatitudes of Gaussian samples,
 * codes_get_message.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

/* Check helpers: print the offending key value, return 0 on mismatch. */
static int expect_string(codes_handle* h, const char* key, const char* want)
{
    char buf[128] = { 0 };
    size_t len = sizeof(buf);
    if (codes_get_string(h, key, buf, &len) != GRIB_SUCCESS ||
        strcmp(buf, want) != 0) {
        fprintf(stderr, "%s:%d: key %s = \"%s\", expected \"%s\"\n",
                __FILE__, __LINE__, key, buf, want);
        return 0;
    }
    return 1;
}

static int expect_long(codes_handle* h, const char* key, long want)
{
    long v = 0;
    if (codes_get_long(h, key, &v) != GRIB_SUCCESS || v != want) {
        fprintf(stderr, "%s:%d: key %s = %ld, expected %ld\n",
                __FILE__, __LINE__, key, v, want);
        return 0;
    }
    return 1;
}

static int expect_double(codes_handle* h, const char* key, double want)
{
    double v = 0;
    if (codes_get_double(h, key, &v) != GRIB_SUCCESS ||
        fabs(v - want) > 1e-6) {
        fprintf(stderr, "%s:%d: key %s = %g, expected %g\n",
                __FILE__, __LINE__, key, v, want);
        return 0;
    }
    return 1;
}

/*
 * C replication of koder_sandbox/synthetic.py: encode_field().
 * Returns a handle holding the fully set-up (unencoded) message.
 */
static codes_handle* encode_field(const char* sample,
                                  long paramId, const char* expectShort,
                                  const char* levtype, long level,
                                  long dataDate, long dataTime,
                                  const char* stepType, long step,
                                  const char* stepRange, long setTemplate,
                                  long number, long nMembers,
                                  const char* marsClass, const char* marsType,
                                  const char* stream, const char* expver,
                                  long Ni, long Nj,
                                  double latFirst, double latLast,
                                  double lonFirst, double lonLast,
                                  double dx, double dy,
                                  const double* values, size_t nvalues)
{
    char shortName[64] = { 0 };
    size_t slen = sizeof(shortName);
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, sample);
    CHECK_OR_NULL(h != NULL);
    /* ec.codes_set(h, "centre", "ecmf") */
    CHECK_OR_NULL(apps_set_string(h, "centre", "ecmf") == GRIB_SUCCESS);
    if (setTemplate >= 0) {
        /* ec.codes_set(h, "productDefinitionTemplateNumber", 11/8/1) */
        CHECK_OR_NULL(codes_set_long(h, "productDefinitionTemplateNumber", setTemplate) == GRIB_SUCCESS);
    }
    /* ec.codes_set(h, "paramId", pid); native type of paramId is long */
    CHECK_OR_NULL(codes_set_long(h, "paramId", paramId) == GRIB_SUCCESS);
    /* str(ec.codes_get(h, "shortName")): native type of shortName is string */
    slen = sizeof(shortName);
    CHECK_OR_NULL(codes_get_string(h, "shortName", shortName, &slen) == GRIB_SUCCESS);
    if (strcmp(shortName, expectShort) != 0 && stepRange == NULL) {
        /* App retry (synthetic.py:515-523): statistical parameters only resolve
         * under a statistical template; rebuild from the sample as a range field. */
        codes_handle_delete(h);
        h = codes_grib_handle_new_from_samples(NULL, sample);
        CHECK_OR_NULL(h != NULL);
        CHECK_OR_NULL(apps_set_string(h, "centre", "ecmf") == GRIB_SUCCESS);
        CHECK_OR_NULL(codes_set_long(h, "productDefinitionTemplateNumber",
                                     number >= 0 ? 11 : 8) == GRIB_SUCCESS);
        CHECK_OR_NULL(codes_set_long(h, "paramId", paramId) == GRIB_SUCCESS);
    }
    if (strcmp(levtype, "pl") == 0) {
        CHECK_OR_NULL(apps_set_string(h, "typeOfLevel", "isobaricInhPa") == GRIB_SUCCESS);
        CHECK_OR_NULL(codes_set_long(h, "level", level) == GRIB_SUCCESS);
    }
    else if (strcmp(levtype, "ml") == 0) {
        CHECK_OR_NULL(apps_set_string(h, "typeOfLevel", "hybrid") == GRIB_SUCCESS);
        CHECK_OR_NULL(codes_set_long(h, "level", level) == GRIB_SUCCESS);
    }
    /* ec.codes_set(h, "dataDate", int(date.strftime("%Y%m%d"))); dataTime = hour * 100 */
    CHECK_OR_NULL(codes_set_long(h, "dataDate", dataDate) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_long(h, "dataTime", dataTime) == GRIB_SUCCESS);
    if (stepRange != NULL) {
        /* ec.codes_set(h, "stepType", step_type); ec.codes_set(h, "stepRange", f"{a}-{b}") */
        CHECK_OR_NULL(apps_set_string(h, "stepType", stepType) == GRIB_SUCCESS);
        CHECK_OR_NULL(apps_set_string(h, "stepRange", stepRange) == GRIB_SUCCESS);
    }
    else {
        CHECK_OR_NULL(apps_set_string(h, "stepType", "instant") == GRIB_SUCCESS);
        CHECK_OR_NULL(codes_set_long(h, "step", step) == GRIB_SUCCESS);
    }
    if (number >= 0) {
        /* ensemble fields (EPP): perturbationNumber, numberOfForecastsInEnsemble */
        CHECK_OR_NULL(codes_set_long(h, "perturbationNumber", number) == GRIB_SUCCESS);
        CHECK_OR_NULL(codes_set_long(h, "numberOfForecastsInEnsemble", nMembers) == GRIB_SUCCESS);
    }
    /* ECMWF local (MARS) keys, as in synthetic.py:540-545 */
    CHECK_OR_NULL(codes_set_long(h, "setLocalDefinition", 1) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_long(h, "localDefinitionNumber", 1) == GRIB_SUCCESS);
    CHECK_OR_NULL(apps_set_string(h, "class", marsClass) == GRIB_SUCCESS);
    CHECK_OR_NULL(apps_set_string(h, "type", marsType) == GRIB_SUCCESS);
    CHECK_OR_NULL(apps_set_string(h, "stream", stream) == GRIB_SUCCESS);
    CHECK_OR_NULL(apps_set_string(h, "expver", expver) == GRIB_SUCCESS);
    /* regular lat-lon grid of the synthetic plan */
    CHECK_OR_NULL(codes_set_long(h, "Ni", Ni) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_long(h, "Nj", Nj) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", latFirst) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_double(h, "latitudeOfLastGridPointInDegrees", latLast) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", lonFirst) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_double(h, "longitudeOfLastGridPointInDegrees", lonLast) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_double(h, "iDirectionIncrementInDegrees", dx) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_double(h, "jDirectionIncrementInDegrees", dy) == GRIB_SUCCESS);
    CHECK_OR_NULL(codes_set_long(h, "jScansPositively", 1) == GRIB_SUCCESS);
    /* ec.codes_set_values(h, values) -> codes_set_double_array("values") */
    CHECK_OR_NULL(codes_set_double_array(h, "values", values, nvalues) == GRIB_SUCCESS);
    return h;
}

/* ec.codes_get_message(h) + Path.write_bytes(), then read the file back. */
static codes_handle* write_reopen(codes_handle* h, const char* path)
{
    const void* msg = NULL;
    size_t msg_size = 0;
    FILE* f = NULL;
    int err = 0;
    codes_handle* r = NULL;
    CHECK_OR_NULL(codes_get_message(h, &msg, &msg_size) == GRIB_SUCCESS && msg != NULL);
    f = fopen(path, "wb");
    CHECK_OR_NULL(f != NULL);
    CHECK_OR_NULL(fwrite(msg, 1, msg_size, f) == msg_size);
    CHECK_OR_NULL(fclose(f) == 0);
    f = fopen(path, "rb");
    CHECK_OR_NULL(f != NULL);
    r = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
    CHECK_OR_NULL(err == GRIB_SUCCESS && r != NULL);
    CHECK_OR_NULL(fclose(f) == 0);
    return r;
}

static int check_field_values(codes_handle* h, const double* values, size_t nvalues)
{
    double* got = (double*)malloc(nvalues * sizeof(double));
    size_t n = nvalues;
    size_t i;
    if (!got)
        return 0;
    if (codes_get_double_array(h, "values", got, &n) != GRIB_SUCCESS || n != nvalues) {
        fprintf(stderr, "%s:%d: values size %zu, expected %zu\n", __FILE__, __LINE__, n, nvalues);
        free(got);
        return 0;
    }
    for (i = 0; i < nvalues; i++) {
        if (fabs(got[i] - values[i]) > 1e-5) {
            fprintf(stderr, "%s:%d: values[%zu] = %g, expected %g\n",
                    __FILE__, __LINE__, i, got[i], values[i]);
            free(got);
            return 0;
        }
    }
    free(got);
    return 1;
}

int main(int argc, char** argv)
{
    const char* data_dir = (argc > 1) ? argv[1] : ".";
    (void)data_dir; /* samples are found through ECCODES_SAMPLES_PATH */

    /* 4 x 3 regular lat-lon grid as produced by the synthetic plans
     * (lats ascending -> jScansPositively=1, 1 degree increments) */
    const long Ni = 4, Nj = 3;

    /* ---- Case 1: 2t surface instantaneous field (synthetic.py default plan) ---- */
    {
        codes_handle* h = NULL;
        codes_handle* r = NULL;
        const double v[12] = { 280, 281, 282, 283, 284, 285, 286, 287, 288, 289, 290, 291 };
        /* sample regular_ll_sfc_grib2, paramId 167 (2t), no template change */
        h = encode_field("regular_ll_sfc_grib2", 167, "2t", "sfc", 0,
                         20240101, 1200, "instant", 0, NULL, -1, -1, 0,
                         "od", "fc", "oper", "0001",
                         Ni, Nj, 40, 42, 0, 3, 1, 1, v, 12);
        CHECK(h != NULL);
        r = write_reopen(h, "llpeh_2t.grib"); /* app writes the message bytes to a file */
        CHECK(r != NULL);
        /* the harness inspection/stubs read these keys back from the file */
        CHECK(expect_string(r, "shortName", "2t"));
        CHECK(expect_long(r, "paramId", 167));
        CHECK(expect_string(r, "centre", "ecmf"));
        CHECK(expect_long(r, "dataDate", 20240101));
        CHECK(expect_long(r, "dataTime", 1200));
        CHECK(expect_string(r, "stepType", "instant"));
        CHECK(expect_long(r, "step", 0));
        /* setting paramId 167 (2t) selects heightAboveGround/2 m from the
         * paramId concept; the app never overrides typeOfLevel for sfc */
        CHECK(expect_string(r, "typeOfLevel", "heightAboveGround"));
        CHECK(expect_long(r, "level", 2));
        CHECK(expect_long(r, "Ni", Ni));
        CHECK(expect_long(r, "Nj", Nj));
        CHECK(expect_double(r, "latitudeOfFirstGridPointInDegrees", 40));
        CHECK(expect_double(r, "latitudeOfLastGridPointInDegrees", 42));
        CHECK(expect_double(r, "longitudeOfFirstGridPointInDegrees", 0));
        CHECK(expect_double(r, "longitudeOfLastGridPointInDegrees", 3));
        CHECK(expect_double(r, "iDirectionIncrementInDegrees", 1));
        CHECK(expect_double(r, "jDirectionIncrementInDegrees", 1));
        CHECK(expect_long(r, "jScansPositively", 1));
        /* ECMWF local section: MARS identification of the synthetic fields */
        CHECK(expect_long(r, "localDefinitionNumber", 1));
        CHECK(expect_string(r, "class", "od"));
        CHECK(expect_string(r, "type", "fc"));
        CHECK(expect_string(r, "stream", "oper"));
        CHECK(expect_string(r, "expver", "0001"));
        CHECK(check_field_values(r, v, 12)); /* decoded values survive packing */
        codes_handle_delete(h);
        codes_handle_delete(r);
    }

    /* ---- Case 2: t on pressure level 500 hPa (OPENDATA_PARAMS_PL) ---- */
    {
        codes_handle* h = NULL;
        codes_handle* r = NULL;
        const double v[12] = { 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271 };
        /* sample regular_ll_pl_grib2, levtype pl: typeOfLevel isobaricInhPa + level */
        h = encode_field("regular_ll_pl_grib2", 130, "t", "pl", 500,
                         20240101, 0, "instant", 6, NULL, -1, -1, 0,
                         "od", "an", "oper", "0001",
                         Ni, Nj, 40, 42, 0, 3, 1, 1, v, 12);
        CHECK(h != NULL);
        r = write_reopen(h, "llpeh_t500.grib");
        CHECK(r != NULL);
        CHECK(expect_string(r, "shortName", "t"));
        CHECK(expect_long(r, "paramId", 130));
        CHECK(expect_string(r, "typeOfLevel", "isobaricInhPa"));
        CHECK(expect_long(r, "level", 500));
        CHECK(expect_long(r, "step", 6));
        CHECK(check_field_values(r, v, 12));
        codes_handle_delete(h);
        codes_handle_delete(r);
    }

    /* ---- Case 3: tp accumulated (paramId 228 -> template 4.8, stepRange 0-12) ---- */
    {
        codes_handle* h = NULL;
        codes_handle* r = NULL;
        const double v[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
        /* tp is in vocab.ACCUMULATED: step_parts -> ("accum", None, (0, s)) */
        h = encode_field("regular_ll_sfc_grib2", 228, "tp", "sfc", 0,
                         20240101, 1200, "accum", 0, "0-12", 8, -1, 0,
                         "od", "fc", "oper", "0001",
                         Ni, Nj, 40, 42, 0, 3, 1, 1, v, 12);
        CHECK(h != NULL);
        r = write_reopen(h, "llpeh_tp.grib");
        CHECK(r != NULL);
        CHECK(expect_string(r, "shortName", "tp"));
        CHECK(expect_long(r, "paramId", 228));
        CHECK(expect_long(r, "productDefinitionTemplateNumber", 8));
        CHECK(expect_string(r, "stepType", "accum"));
        CHECK(expect_string(r, "stepRange", "0-12"));
        CHECK(expect_long(r, "startStep", 0));
        CHECK(expect_long(r, "endStep", 12));
        CHECK(check_field_values(r, v, 12));
        codes_handle_delete(h);
        codes_handle_delete(r);
    }

    /* ---- Case 4: mx2t6 maximum (paramId 121 -> template 4.8, stepRange 0-6) ---- */
    {
        codes_handle* h = NULL;
        codes_handle* r = NULL;
        const double v[12] = { 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 301 };
        /* mx2t6 is in vocab.MAX_MIN_PARAMS: step_parts -> ("max", None, (0, s));
         * vocab maps mx2t6 to paramId 121; with the 6-hour max window the
         * shortName concept re-resolves the message to mx2t6 */
        h = encode_field("regular_ll_sfc_grib2", 121, "mx2t6", "sfc", 0,
                         20240101, 1200, "max", 0, "0-6", 8, -1, 0,
                         "od", "fc", "oper", "0001",
                         Ni, Nj, 40, 42, 0, 3, 1, 1, v, 12);
        CHECK(h != NULL);
        r = write_reopen(h, "llpeh_mx2t6.grib");
        CHECK(r != NULL);
        CHECK(expect_string(r, "shortName", "mx2t6"));
        CHECK(expect_long(r, "paramId", 121));
        CHECK(expect_long(r, "productDefinitionTemplateNumber", 8));
        CHECK(expect_long(r, "typeOfStatisticalProcessing", 2)); /* maximum */
        CHECK(expect_long(r, "lengthOfTimeRange", 6));
        CHECK(expect_string(r, "stepRange", "0-6"));
        CHECK(check_field_values(r, v, 12));
        codes_handle_delete(h);
        codes_handle_delete(r);
    }

    /* ---- Case 5: 10u ensemble field with time range (template 4.11) ---- */
    {
        codes_handle* h = NULL;
        codes_handle* r = NULL;
        const double v[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
        /* number is not None and rng: productDefinitionTemplateNumber 11,
         * perturbationNumber 5, numberOfForecastsInEnsemble 10, stepRange "6-12" */
        h = encode_field("regular_ll_sfc_grib2", 165, "10u", "sfc", 0,
                         20240101, 0, "accum", 0, "6-12", 11, 5, 10,
                         "od", "ef", "enfo", "0001",
                         Ni, Nj, 40, 42, 0, 3, 1, 1, v, 12);
        CHECK(h != NULL);
        r = write_reopen(h, "llpeh_efs.grib");
        CHECK(r != NULL);
        CHECK(expect_string(r, "shortName", "10u"));
        CHECK(expect_long(r, "paramId", 165));
        CHECK(expect_long(r, "productDefinitionTemplateNumber", 11));
        CHECK(expect_long(r, "perturbationNumber", 5));
        CHECK(expect_long(r, "numberOfForecastsInEnsemble", 10));
        CHECK(expect_string(r, "stepRange", "6-12"));
        CHECK(expect_string(r, "type", "ef")); /* ensemble fields use mars type ef */
        CHECK(expect_string(r, "stream", "enfo"));
        CHECK(check_field_values(r, v, 12));
        codes_handle_delete(h);
        codes_handle_delete(r);
    }

    /* ---- Case 6: unknown paramId -> ec.codes_set raises, app raises UnknownParam ---- */
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
        int err = 0;
        CHECK(h != NULL);
        err = codes_set_long(h, "paramId", 999999); /* not in the param database */
        CHECK(err != GRIB_SUCCESS);                 /* app: raise UnknownParam(short) */
        codes_handle_delete(h);
    }

    /* ---- Case 7: bitmap missing values (test_inspection.py:77-91) ---- */
    {
        codes_handle* h = NULL;
        codes_handle* r = NULL;
        FILE* f = NULL;
        int err = 0;
        double v[12];
        size_t n = 12;
        size_t file_size = 0;
        void* file_bytes = NULL;

        /* with open(grib, "rb") as f: h = ec.codes_grib_new_from_file(f) */
        f = fopen("llpeh_2t.grib", "rb");
        CHECK(f != NULL);
        h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(err == GRIB_SUCCESS && h != NULL);
        CHECK(fclose(f) == 0);
        CHECK(codes_get_double_array(h, "values", v, &n) == GRIB_SUCCESS && n == 12);
        /* ec.codes_set(h, "missingValue", 9999.0); ec.codes_set(h, "bitmapPresent", 1) */
        CHECK(codes_set_double(h, "missingValue", 9999.0) == GRIB_SUCCESS);
        CHECK(codes_set_long(h, "bitmapPresent", 1) == GRIB_SUCCESS);
        v[0] = v[1] = v[2] = 9999.0; /* values[:3] = 9999.0 */
        CHECK(codes_set_double_array(h, "values", v, 12) == GRIB_SUCCESS);
        /* p.write_bytes(ec.codes_get_message(h) + grib.read_bytes()) */
        f = fopen("llpeh_gappy.grib", "wb");
        CHECK(f != NULL);
        {
            const void* msg = NULL;
            size_t msg_size = 0;
            CHECK(codes_get_message(h, &msg, &msg_size) == GRIB_SUCCESS);
            CHECK(fwrite(msg, 1, msg_size, f) == msg_size);
        }
        CHECK(fclose(f) == 0);
        codes_handle_delete(h);
        /* append the original message bytes (grib.read_bytes()) */
        f = fopen("llpeh_2t.grib", "rb");
        CHECK(f != NULL);
        CHECK(fseek(f, 0, SEEK_END) == 0);
        file_size = (size_t)ftell(f);
        rewind(f);
        file_bytes = malloc(file_size);
        CHECK(file_bytes != NULL);
        CHECK(fread(file_bytes, 1, file_size, f) == file_size);
        CHECK(fclose(f) == 0);
        f = fopen("llpeh_gappy.grib", "ab");
        CHECK(f != NULL);
        CHECK(fwrite(file_bytes, 1, file_size, f) == file_size);
        CHECK(fclose(f) == 0);
        free(file_bytes);
        /* the inspection report counts missing values per field */
        f = fopen("llpeh_gappy.grib", "rb");
        CHECK(f != NULL);
        r = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(err == GRIB_SUCCESS && r != NULL);
        CHECK(expect_long(r, "bitmapPresent", 1));
        CHECK(expect_long(r, "numberOfMissing", 3));
        codes_handle_delete(r);
        /* second message: untouched copy of case 1, no missing values */
        r = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
        CHECK(err == GRIB_SUCCESS && r != NULL);
        CHECK(expect_long(r, "bitmapPresent", 0));
        CHECK(expect_long(r, "numberOfMissing", 0));
        CHECK(expect_string(r, "shortName", "2t"));
        codes_handle_delete(r);
        CHECK(fclose(f) == 0);
    }

    /* ---- Case 8: classic reduced Gaussian grid points (stubs.py:1091-1120) ----
     * _classic_gaussian_points(n) reads the tabulated row lengths (pl) and the
     * latitudes of the N<n> grid from the ecCodes sample for that resolution. */
    {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "reduced_gg_pl_32_grib2");
        size_t npl = 0, nlats = 0;
        long* pl = NULL;
        double* lats = NULL;
        long npts = 0;
        size_t i, sum = 0;
        long maxpl = 0;
        CHECK(h != NULL);
        /* eccodes.codes_get_array(handle, "pl"): native type long */
        CHECK(codes_get_size(h, "pl", &npl) == GRIB_SUCCESS);
        CHECK(codes_get_size(h, "distinctLatitudes", &nlats) == GRIB_SUCCESS);
        CHECK(npl == nlats); /* the app zips lats with pl row by row */
        CHECK(npl == 64);    /* N32: 2n Gaussian latitudes */
        pl = (long*)malloc(npl * sizeof(long));
        lats = (double*)malloc(nlats * sizeof(double));
        CHECK(pl != NULL && lats != NULL);
        CHECK(codes_get_long_array(h, "pl", pl, &npl) == GRIB_SUCCESS && npl == 64);
        CHECK(codes_get_double_array(h, "distinctLatitudes", lats, &nlats) == GRIB_SUCCESS && nlats == 64);
        /* lats[0] < lats[-1] -> app flips to north-to-south; the samples are
         * already north-to-south (descending) */
        CHECK(lats[0] > lats[nlats - 1]);
        CHECK(fabs(lats[0] - 87.8638) < 1e-3); /* first Gaussian latitude of N32 */
        /* row lengths sum up to the grid point count, peak at the equator row */
        CHECK(codes_get_long(h, "numberOfDataPoints", &npts) == GRIB_SUCCESS);
        for (i = 0; i < npl; i++) {
            CHECK(pl[i] > 0);
            sum += (size_t)pl[i];
            if (pl[i] > maxpl)
                maxpl = pl[i];
        }
        CHECK((long)sum == npts); /* 6114 for N32 */
        CHECK(maxpl == 128);      /* rows nearest the equator carry 4n points */
        CHECK(pl[0] == 20);       /* polar row of N32 */
        free(pl);
        free(lats);
        codes_handle_delete(h); /* eccodes.codes_release(handle) in finally */
        /* f"reduced_gg_pl_{n}_grib2" with no sample -> exception -> the app
         * raises SandboxUnsupported */
        CHECK(codes_grib_handle_new_from_samples(NULL, "reduced_gg_pl_999_grib2") == NULL);
    }

    CHECK(remove("llpeh_2t.grib") == 0);
    CHECK(remove("llpeh_efs.grib") == 0);
    CHECK(remove("llpeh_gappy.grib") == 0);
    CHECK(remove("llpeh_mx2t6.grib") == 0);
    CHECK(remove("llpeh_t500.grib") == 0);
    CHECK(remove("llpeh_tp.grib") == 0);
    return 0;
}
