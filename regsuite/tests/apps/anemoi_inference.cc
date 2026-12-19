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
 * Repository: anemoi-inference (https://github.com/ecmwf/anemoi-inference)
 *
 * Replicates the GRIB output encoding of ML model fields onto GRIB templates:
 *  - src/anemoi/inference/grib/encoding.py
 *      grib_keys()            keys dict ordered by ORDERING (edition, typeOfLevel,
 *                             stepType, productDefinitionTemplateNumber, number
 *                             first), levtype -> typeOfLevel (pl/ml/pt/pv via
 *                             LEVTYPES), type -> dataType, generatingProcessIdentifier
 *                             defaults to 255, "stream" is only kept when the
 *                             template has a local definition (metadata.localUsePresent),
 *                             levelist -> level, param -> paramId or shortName (_param).
 *      encode_time_processing instant -> step; accumulation/average -> startStep,
 *                             endStep, stepType and (edition 2) PDT=8, PDT=11 for ensemble.
 *      encode_message()       codes_handle_clone of the template handle, all keys
 *                             set together (interdependent keys), NaN -> missingValue
 *                             + bitmapPresent=1 (check_nans), deleteLocalDefinition.
 *      check_encoding()       verifies the handle against the expected keys
 *                             (get_long for ints, get for strings), retrying once
 *                             against a clone before failing.
 *      GribWriter.write()     retries the whole encoding with edition=2 when it
 *                             fails with edition 1; GRIB2_ONLY keys (typeOfGeneratingProcess)
 *                             are dropped for edition 1 (pop) because they do not exist there.
 *      GribWriter.target()    output file name rendered from handle keys:
 *                             '{dateTime}_{step:03d}.grib' (utils/templating.py).
 *  - src/anemoi/inference/grib/templates/file.py + samples.py + tests/unit/test_grib.py:
 *                             templates loaded from GRIB files / samples
 *                             (codes_grib_handle_new_from_samples, codes_handle_new_from_file),
 *                             missingValue set on the template.
 *  - src/anemoi/inference/outputs/parallel.py (_template_message_bytes):
 *                             a template clone with zero values and the
 *                             bitsPerValue of the template set back.
 *  - src/anemoi/inference/outputs/gribfile.py:
 *                             handle.items("mars") namespace iteration for the
 *                             archive requests (class, expver, stream, type, date,
 *                             time, step, levtype, param).
 *
 * Aspects protected: ordered setting of interdependent keys (stepType/PDT/startStep/
 * endStep), PDT 8 and PDT 11 with "number", edition 1 and edition 2 encoding, the
 * edition=2 retry path, localUsePresent gating "stream", mars namespace values,
 * NaN -> bitmap encoding, dateTime/step key strings used for file names,
 * GRIB2_ONLY keys undefined in edition 1.
 */

#include "apps_test.h"


/* check_encoding() expected key: is_int mirrors the app's isinstance(v, int) */
struct ExpectedKey
{
    const char* key;
    int is_int;
    long i;
    const char* s;
};

static ExpectedKey want_long(const char* key, long v)
{
    ExpectedKey k;
    k.key = key;
    k.is_int = 1;
    k.i = v;
    k.s = nullptr;
    return k;
}

static ExpectedKey want_str(const char* key, const char* v)
{
    ExpectedKey k;
    k.key = key;
    k.is_int = 0;
    k.i = 0;
    k.s = v;
    return k;
}

static codes_handle* open_file_handle(const char* path)
{
    int err = 0;
    FILE* f = fopen(path, "rb");
    codes_handle* h = nullptr;
    if (!f)
        return nullptr;
    h = codes_grib_handle_new_from_file(nullptr, f, &err);
    fclose(f);
    return err == 0 ? h : nullptr;
}

/* GribWriter.target(): the file name template '{validityDate}_{step:03d}.grib'
   is rendered from the values of the handle keys (utils/templating.py); the
   computed keys validityDate/step must be readable on the encoded handle */
static int rendered_name(codes_handle* h, char* out, size_t size)
{
    long validityDate = 0;
    long step = 0;
    CHECK_ERR(codes_get_long(h, "validityDate", &validityDate));
    CHECK_ERR(codes_get_long(h, "step", &step));
    snprintf(out, size, "%08ld_%03ld.grib", validityDate, step);
    return 0;
}

/* check_encoding(): verify the handle against the expected keys; on mismatch
   retry once against a clone, like the app does ("keys only recomputed by
   eccodes once the message has been cloned") */
static int check_encoding(codes_handle* h, const ExpectedKey* keys, size_t n, int first)
{
    size_t mismatches = 0;
    for (size_t i = 0; i < n; i++) {
        const ExpectedKey* k = &keys[i];
        if (k->is_int) {
            long w = 0;
            if (codes_get_long(h, k->key, &w) != 0 || w != k->i)
                mismatches++;
        }
        else {
            char w[64];
            size_t l = sizeof(w);
            if (codes_get_string(h, k->key, w, &l) != 0 || strcmp(w, k->s) != 0)
                mismatches++;
        }
    }
    if (mismatches && first) {
        codes_handle* c = codes_handle_clone(h);
        int err;
        if (!c)
            return 1;
        err = check_encoding(c, keys, n, 0);
        codes_handle_delete(c);
        return err;
    }
    return mismatches ? 1 : 0;
}

/* write the message of the handle to an open FILE* (GribWriter: handle.write(file)) */
static int write_message(codes_handle* h, FILE* f)
{
    const void* buffer = nullptr;
    size_t size = 0;
    CHECK_ERR(codes_get_message(h, &buffer, &size));
    if (fwrite(buffer, size, 1, f) != 1)
        return 1;
    return 0;
}

/* The small 3x2 grid used by the anemoi test fixtures
   (anemoi-datasets tests/create/test_output.py::_write_grib, reused in
   anemoi-inference tests/unit/test_grib.py) */
static int set_small_grid(codes_handle* h)
{
    int err = 0;
    err |= codes_set_long(h, "Ni", 3);
    err |= codes_set_long(h, "Nj", 2);
    err |= codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 1.0);
    err |= codes_set_double(h, "longitudeOfFirstGridPointInDegrees", 0.0);
    err |= codes_set_double(h, "latitudeOfLastGridPointInDegrees", 0.0);
    err |= codes_set_double(h, "longitudeOfLastGridPointInDegrees", 2.0);
    err |= codes_set_double(h, "iDirectionIncrementInDegrees", 1.0);
    err |= codes_set_double(h, "jDirectionIncrementInDegrees", 1.0);
    return err;
}

int main()
{
    int err;
    FILE* f;
    double values[6];

    /* ==================================================================
       1) Template handling (grib/templates/file.py + samples.py): build a
          template with a local definition (as a MARS-retrieved template
          has), write it to a file and load it back (the "input"/"file"/
          "samples" providers all end with a handle from a GRIB file).
          ================================================================== */
    codes_handle* t = codes_grib_handle_new_from_samples(nullptr, "regular_ll_pl_grib2");
    CHECK(t != nullptr);
    CHECK_ERR(set_small_grid(t));
    /* anemoi-inference tests set missingValue on the template (test_grib.py) */
    CHECK_ERR(codes_set_double(t, "missingValue", -9999.0));
    /* templates from MARS carry an ECMWF local definition: grib_keys() only
       sets "stream" when localUsePresent, and class/expver are only settable
       then */
    CHECK_ERR(codes_set_long(t, "setLocalDefinition", 1));
    f = fopen("anemoi_inference_template.grib", "wb");
    CHECK(f != nullptr);
    CHECK_ERR(write_message(t, f));
    fclose(f);
    codes_handle_delete(t);

    codes_handle* tmpl = open_file_handle("anemoi_inference_template.grib");
    CHECK(tmpl != nullptr);
    long localUsePresent = 0;
    CHECK_ERR(codes_get_long(tmpl, "localUsePresent", &localUsePresent));
    CHECK(localUsePresent == 1); /* gates the "stream" key in grib_keys() */

    /* ==================================================================
       2) Instantaneous field, edition 2: z at 500 hPa (variable z, grib_keys
          param=z levtype=pl levelist=500 -> paramId/typeOfLevel/level).
          Keys are set in the app's ORDERING: edition, typeOfLevel, stepType,
          productDefinitionTemplateNumber, number, then the rest.
          ================================================================== */
    for (int i = 0; i < 6; i++)
        values[i] = 5000.0 + i;

    codes_handle* m1 = codes_handle_clone(tmpl); /* encode_message(): handle.clone() */
    CHECK(m1 != nullptr);
    CHECK_ERR(codes_set_long(m1, "edition", 2));
    CHECK_ERR(apps_set_string(m1, "typeOfLevel", "isobaricInhPa")); /* LEVTYPES: pl */
    CHECK_ERR(codes_set_long(m1, "paramId", 129));                  /* use_grib_paramid path */
    CHECK_ERR(codes_set_double(m1, "level", 500.0));                /* levelist -> level */
    CHECK_ERR(codes_set_long(m1, "step", 6));                       /* encode_time_processing */
    CHECK_ERR(apps_set_string(m1, "stepType", "instant"));
    CHECK_ERR(codes_set_long(m1, "date", 20240101));
    CHECK_ERR(codes_set_long(m1, "time", 1200));
    CHECK_ERR(apps_set_string(m1, "dataType", "fc")); /* type -> dataType */
    CHECK_ERR(apps_set_string(m1, "class", "mc"));    /* encoding config (aifs-module) */
    CHECK_ERR(apps_set_string(m1, "expver", "0001"));
    /* "stream" only set because the template has a local definition */
    CHECK_ERR(apps_set_string(m1, "stream", "oper"));
    /* GRIB2_ONLY key: only present for edition 2 */
    CHECK_ERR(codes_set_long(m1, "typeOfGeneratingProcess", 4));
    /* metadata.setdefault("generatingProcessIdentifier", 255) */
    CHECK_ERR(codes_set_long(m1, "generatingProcessIdentifier", 255));
    CHECK_ERR(codes_set_double_array(m1, "values", values, 6));

    ExpectedKey check1[] = {
        want_long("step", 6),
        want_long("level", 500),
        want_long("paramId", 129),
        want_str("shortName", "z"), /* _param(int): paramId, checked via shortName */
        want_long("date", 20240101),
        want_long("time", 1200),
        want_str("stepType", "instant"),
        want_str("typeOfLevel", "isobaricInhPa"),
        want_str("dataType", "fc"),
        want_str("class", "mc"),
        want_str("expver", "0001"),
        want_str("stream", "oper"),
        want_long("generatingProcessIdentifier", 255),
        want_long("productDefinitionTemplateNumber", 0),
    };
    CHECK_ERR(check_encoding(m1, check1, sizeof(check1) / sizeof(check1[0]), 1));

    /* The output file name is rendered from handle keys (GribWriter.target) */
    char name[128];
    CHECK_ERR(rendered_name(m1, name, sizeof(name)));
    CHECK(strcmp(name, "20240101_006.grib") == 0);

    f = fopen("anemoi_inference_out.grib", "wb");
    CHECK(f != nullptr);
    CHECK_ERR(write_message(m1, f));

    /* ==================================================================
       3) Accumulated field: tp with period [0, 6] (encode_time_processing
          accumulation): startStep/endStep/stepType and, edition 2 non
          ensemble, productDefinitionTemplateNumber=8. The app's ORDERING
          (stepType and PDT before startStep/endStep) is what makes the
          values stick: with PDT=8 set first, startStep=0 is preserved.
          ================================================================== */
    codes_handle* m2 = codes_handle_clone(tmpl);
    CHECK(m2 != nullptr);
    CHECK_ERR(codes_set_long(m2, "edition", 2));
    CHECK_ERR(apps_set_string(m2, "stepType", "accum"));
    CHECK_ERR(codes_set_long(m2, "productDefinitionTemplateNumber", 8));
    CHECK_ERR(codes_set_long(m2, "startStep", 0));
    CHECK_ERR(codes_set_long(m2, "endStep", 6));
    CHECK_ERR(codes_set_long(m2, "paramId", 228));
    CHECK_ERR(codes_set_long(m2, "date", 20240101));
    CHECK_ERR(codes_set_long(m2, "time", 1200));
    CHECK_ERR(codes_set_long(m2, "generatingProcessIdentifier", 255));
    for (int i = 0; i < 6; i++)
        values[i] = 3.0;
    CHECK_ERR(codes_set_double_array(m2, "values", values, 6));

    ExpectedKey check2[] = {
        want_long("productDefinitionTemplateNumber", 8),
        want_str("stepType", "accum"),
        want_long("startStep", 0),
        want_long("endStep", 6),
        want_long("paramId", 228),
        want_str("shortName", "tp"),
        want_long("date", 20240101),
    };
    CHECK_ERR(check_encoding(m2, check2, sizeof(check2) / sizeof(check2[0]), 1));
    CHECK_ERR(write_message(m2, f));
    codes_handle_delete(m2);

    /* ==================================================================
       4) Ensemble + average field: average u at 100 hPa (the MARS param of
          an averaged field carries the stepType prefix, "avg_u"): ensemble ->
          PDT=11 and "number" (ORDERING: number right after PDT); stepType and
          PDT are set before startStep/endStep (interdependent keys).
          ================================================================== */
    codes_handle* m3 = codes_handle_clone(tmpl);
    CHECK(m3 != nullptr);
    CHECK_ERR(codes_set_long(m3, "edition", 2));
    CHECK_ERR(apps_set_string(m3, "typeOfLevel", "isobaricInhPa"));
    CHECK_ERR(apps_set_string(m3, "stepType", "avg"));
    CHECK_ERR(codes_set_long(m3, "productDefinitionTemplateNumber", 11));
    CHECK_ERR(codes_set_long(m3, "number", 1));
    CHECK_ERR(codes_set_long(m3, "startStep", 3));
    CHECK_ERR(codes_set_long(m3, "endStep", 6));
    CHECK_ERR(apps_set_string(m3, "shortName", "avg_u")); /* _param("avg_u"): not numeric -> shortName */
    CHECK_ERR(codes_set_double(m3, "level", 100.0));
    CHECK_ERR(codes_set_long(m3, "date", 20240101));
    CHECK_ERR(codes_set_long(m3, "time", 1200));
    CHECK_ERR(codes_set_long(m3, "generatingProcessIdentifier", 255));
    for (int i = 0; i < 6; i++)
        values[i] = 0.5 + 0.25 * i;
    CHECK_ERR(codes_set_double_array(m3, "values", values, 6));

    /* the app names the param of an averaged field with the stepType prefix,
       and eccodes maps it to its own paramId (235131 = avg_u) */
    ExpectedKey check3[] = {
        want_long("productDefinitionTemplateNumber", 11),
        want_long("number", 1),
        want_long("perturbationNumber", 1), /* the coded key behind mars "number" */
        want_str("stepType", "avg"),
        want_long("startStep", 3),
        want_long("endStep", 6),
        want_str("shortName", "avg_u"),
        want_long("paramId", 235131),
        want_long("level", 100),
    };
    CHECK_ERR(check_encoding(m3, check3, sizeof(check3) / sizeof(check3[0]), 1));
    CHECK_ERR(write_message(m3, f));
    codes_handle_delete(m3);
    codes_handle_delete(m1); /* m1's message bytes were taken already */

    /* ==================================================================
       5) Model-level field: LEVTYPES maps levtype ml -> typeOfLevel hybrid
          (the aifs-module templates are hybrid level 60); pt -> theta.
          ================================================================== */
    codes_handle* m4 = codes_handle_clone(tmpl);
    CHECK(m4 != nullptr);
    CHECK_ERR(codes_set_long(m4, "edition", 2));
    CHECK_ERR(apps_set_string(m4, "typeOfLevel", "hybrid"));
    CHECK_ERR(codes_set_double(m4, "level", 60.0));
    CHECK_ERR(codes_set_long(m4, "paramId", 130));
    CHECK_ERR(codes_set_long(m4, "step", 6));
    CHECK_ERR(apps_set_string(m4, "stepType", "instant"));
    CHECK_ERR(codes_set_long(m4, "date", 20240101));
    CHECK_ERR(codes_set_long(m4, "time", 1200));
    CHECK_ERR(codes_set_long(m4, "generatingProcessIdentifier", 255));
    for (int i = 0; i < 6; i++)
        values[i] = 250.0;
    CHECK_ERR(codes_set_double_array(m4, "values", values, 6));

    ExpectedKey check4[] = {
        want_str("typeOfLevel", "hybrid"),
        want_long("level", 60),
        want_str("shortName", "t"),
    };
    CHECK_ERR(check_encoding(m4, check4, sizeof(check4) / sizeof(check4[0]), 1));
    CHECK_ERR(write_message(m4, f));
    fclose(f);
    codes_handle_delete(m4);

    codes_handle* m4b = codes_handle_clone(tmpl);
    CHECK(m4b != nullptr);
    CHECK_ERR(apps_set_string(m4b, "typeOfLevel", "theta")); /* LEVTYPES: pt */
    CHECK_ERR(codes_set_double(m4b, "level", 850.0));
    CHECK_ERR(codes_set_long(m4b, "paramId", 130));
    for (int i = 0; i < 6; i++)
        values[i] = 1.0;
    CHECK_ERR(codes_set_double_array(m4b, "values", values, 6));
    ExpectedKey check4b[] = {
        want_str("typeOfLevel", "theta"),
        want_long("level", 850),
    };
    CHECK_ERR(check_encoding(m4b, check4b, sizeof(check4b) / sizeof(check4b[0]), 1));
    codes_handle_delete(m4b);

    /* ==================================================================
       6) handle.items("mars") for the archive requests (outputs/gribfile.py
          collect_archive_requests + ArchiveCollector): the mars namespace must
          contain the MARS keys used to build the requests (UNIQUE keys class,
          expver, stream, type, date, time), with the encoded values.
          ================================================================== */
    {
        codes_handle* r = open_file_handle("anemoi_inference_out.grib");
        int found_class = 0, found_stream = 0, found_type = 0, found_expver = 0;
        int found_date = 0, found_time = 0, found_step = 0, found_param = 0;
        char classv[64] = "", streamv[64] = "", typev[64] = "", expverv[64] = "";
        codes_keys_iterator* kiter;
        CHECK(r != nullptr);
        kiter = codes_keys_iterator_new(r, CODES_KEYS_ITERATOR_ALL_KEYS, "mars");
        CHECK(kiter != nullptr);
        while (codes_keys_iterator_next(kiter)) {
            const char* key = codes_keys_iterator_get_name(kiter);
            char val[64];
            size_t l = sizeof(val);
            if (codes_get_string(r, key, val, &l) != 0)
                continue; /* _fix() tolerates keys missing from the namespace */
            if (strcmp(key, "class") == 0) {
                found_class = 1;
                snprintf(classv, sizeof(classv), "%s", val);
            }
            if (strcmp(key, "stream") == 0) {
                found_stream = 1;
                snprintf(streamv, sizeof(streamv), "%s", val);
            }
            if (strcmp(key, "type") == 0) {
                found_type = 1;
                snprintf(typev, sizeof(typev), "%s", val);
            }
            if (strcmp(key, "expver") == 0) {
                found_expver = 1;
                snprintf(expverv, sizeof(expverv), "%s", val);
            }
            if (strcmp(key, "date") == 0)
                found_date = 1;
            if (strcmp(key, "time") == 0)
                found_time = 1;
            if (strcmp(key, "step") == 0)
                found_step = 1;
            if (strcmp(key, "param") == 0)
                found_param = 1;
        }
        codes_keys_iterator_delete(kiter);
        CHECK(found_class && found_stream && found_type && found_expver);
        CHECK(found_date && found_time && found_step && found_param);
        CHECK(strcmp(classv, "mc") == 0);
        CHECK(strcmp(streamv, "oper") == 0);
        CHECK(strcmp(typev, "fc") == 0);
        CHECK(strcmp(expverv, "0001") == 0);
        codes_handle_delete(r);
    }

    /* ==================================================================
       7) Re-read the written file (what the output consumers see): the
          first message must still pass check_encoding (encode_message +
          codes_write round trip).
          ================================================================== */
    {
        int count = 0;
        f = fopen("anemoi_inference_out.grib", "rb");
        CHECK(f != nullptr);
        CHECK_ERR(codes_count_in_file(nullptr, f, &count));
        CHECK(count == 4);
        codes_handle* h = codes_grib_handle_new_from_file(nullptr, f, &err);
        fclose(f);
        CHECK_ERR(err);
        CHECK(h != nullptr);
        ExpectedKey check1b[] = {
            want_long("edition", 2),
            want_long("step", 6),
            want_long("level", 500),
            want_long("paramId", 129),
            want_str("stepType", "instant"),
            want_str("typeOfLevel", "isobaricInhPa"),
            want_str("class", "mc"),
            want_str("stream", "oper"),
            want_long("generatingProcessIdentifier", 255),
            want_long("typeOfGeneratingProcess", 4),
        };
        CHECK_ERR(check_encoding(h, check1b, sizeof(check1b) / sizeof(check1b[0]), 1));
        double back[6];
        size_t l = 6;
        CHECK_ERR(codes_get_double_array(h, "values", back, &l));
        CHECK(l == 6);
        for (int i = 0; i < 6; i++)
            CHECK(fabs(back[i] - (5000.0 + i)) < 1e-6);
        codes_handle_delete(h);
    }

    /* ==================================================================
       8) Edition 1 encoding (GRIB1_ONLY/GRIB2_ONLY handling in grib_keys):
          typeOfGeneratingProcess does not exist in edition 1 (the app pops
          it); stepType/startStep/endStep exist without PDT.
          ================================================================== */
    {
        codes_handle* t1 = codes_grib_handle_new_from_samples(nullptr, "regular_ll_pl_grib1");
        CHECK(t1 != nullptr);
        CHECK_ERR(set_small_grid(t1));
        CHECK_ERR(codes_set_double(t1, "missingValue", -9999.0));
        /* GRIB2_ONLY: the app must drop typeOfGeneratingProcess for edition 1
           because the key is not defined there */
        CHECK(codes_is_defined(t1, "typeOfGeneratingProcess") == 0);

        codes_handle* m5 = codes_handle_clone(t1);
        CHECK(m5 != nullptr);
        CHECK_ERR(codes_set_long(m5, "edition", 1));
        CHECK_ERR(apps_set_string(m5, "typeOfLevel", "isobaricInhPa"));
        CHECK_ERR(codes_set_long(m5, "paramId", 129));
        CHECK_ERR(codes_set_double(m5, "level", 500.0));
        CHECK_ERR(codes_set_long(m5, "date", 20240101));
        CHECK_ERR(codes_set_long(m5, "time", 1200));
        CHECK_ERR(apps_set_string(m5, "dataType", "fc"));
        /* accum in edition 1: stepType/startStep/endStep, no PDT */
        CHECK_ERR(apps_set_string(m5, "stepType", "accum"));
        CHECK_ERR(codes_set_long(m5, "startStep", 0));
        CHECK_ERR(codes_set_long(m5, "endStep", 6));
        for (int i = 0; i < 6; i++)
            values[i] = 5000.0 + i;
        CHECK_ERR(codes_set_double_array(m5, "values", values, 6));

        ExpectedKey check5[] = {
            want_long("edition", 1),
            want_long("level", 500),
            want_long("paramId", 129),
            want_str("shortName", "z"),
            want_long("startStep", 0),
            want_long("endStep", 6),
            want_str("stepType", "accum"),
            want_long("step", 6), /* check_encoding: get_long("step") == endStep */
            want_long("date", 20240101),
            want_str("dataType", "fc"),
        };
        CHECK_ERR(check_encoding(m5, check5, sizeof(check5) / sizeof(check5[0]), 1));

        /* GribWriter.write retry path: productDefinitionTemplateNumber is a
           GRIB2 key, so encoding a key set that contains it fails on edition 1
           (the app catches, sets metadata["edition"]=2 and retries) ... */
        err = codes_set_long(m5, "productDefinitionTemplateNumber", 8);
        CHECK(err != 0);
        codes_handle_delete(m5);

        /* ... and succeeds on the same template with edition=2 set first
           (keys are interdependent: startStep/endStep must not be clobbered) */
        codes_handle* m6 = codes_handle_clone(t1);
        CHECK(m6 != nullptr);
        CHECK_ERR(codes_set_long(m6, "edition", 2));
        CHECK_ERR(apps_set_string(m6, "stepType", "accum"));
        CHECK_ERR(codes_set_long(m6, "productDefinitionTemplateNumber", 8));
        CHECK_ERR(codes_set_long(m6, "startStep", 0));
        CHECK_ERR(codes_set_long(m6, "endStep", 6));
        CHECK_ERR(codes_set_long(m6, "paramId", 228));
        CHECK(codes_is_defined(m6, "productDefinitionTemplateNumber") == 1);
        for (int i = 0; i < 6; i++)
            values[i] = 1.5;
        CHECK_ERR(codes_set_double_array(m6, "values", values, 6));
        ExpectedKey check6[] = {
            want_long("edition", 2),
            want_long("productDefinitionTemplateNumber", 8),
            want_long("startStep", 0),
            want_long("endStep", 6),
            want_str("stepType", "accum"),
            want_str("shortName", "tp"),
        };
        CHECK_ERR(check_encoding(m6, check6, sizeof(check6) / sizeof(check6[0]), 1));
        codes_handle_delete(m6);
        codes_handle_delete(t1);
    }

    /* ==================================================================
       9) NaN handling (encode_message with check_nans): NaNs are replaced
          by the missing value and missingValue + bitmapPresent=1 are set;
          after writing, the number of coded values drops by 1 and the
          decoded array contains the missing value at the NaN position
          (anemoi-inference tests/unit/test_grib.py::test_encode_message_nan_becomes_bitmap).
          ================================================================== */
    {
        codes_handle* m7 = codes_handle_clone(tmpl);
        CHECK(m7 != nullptr);
        CHECK_ERR(codes_set_long(m7, "edition", 2));
        CHECK_ERR(codes_set_long(m7, "paramId", 228));
        CHECK_ERR(codes_set_long(m7, "step", 6));
        CHECK_ERR(codes_set_long(m7, "date", 20240101));
        CHECK_ERR(codes_set_long(m7, "time", 1200));
        double mv = -9999.0;
        CHECK_ERR(codes_set_double(m7, "missingValue", mv));
        CHECK_ERR(codes_set_long(m7, "bitmapPresent", 1));
        for (int i = 0; i < 6; i++)
            values[i] = 8500.0;
        values[0] = mv; /* np.nan_to_num(values, nan=missing_value) */
        CHECK_ERR(codes_set_double_array(m7, "values", values, 6));
        long nvals = 0;
        CHECK_ERR(codes_get_long(m7, "numberOfValues", &nvals));
        CHECK(nvals == 5); /* one bitmap-missing point */

        f = fopen("anemoi_inference_nan.grib", "wb");
        CHECK(f != nullptr);
        CHECK_ERR(write_message(m7, f));
        fclose(f);
        codes_handle_delete(m7);

        codes_handle* r = open_file_handle("anemoi_inference_nan.grib");
        CHECK(r != nullptr);
        long nvals2 = 0;
        CHECK_ERR(codes_get_long(r, "numberOfValues", &nvals2));
        CHECK(nvals2 == 5);
        /* the app compares against the handle's own missingValue key (it is not
           coded in the message): _read_values + mv = handle.get("missingValue") */
        double mvr = 0.0;
        CHECK_ERR(codes_get_double(r, "missingValue", &mvr));
        double back[6];
        size_t l = 6;
        CHECK_ERR(codes_get_double_array(r, "values", back, &l));
        CHECK(l == 6);
        CHECK(back[0] == mvr); /* the missing point is filled with missingValue */
        for (int i = 1; i < 6; i++)
            CHECK(fabs(back[i] - 8500.0) < 1e-6);
        codes_handle_delete(r);
    }

    /* ==================================================================
      10) deleteLocalDefinition path (encode_message): without a local
          definition the app pops class/type/stream/expver/setLocalDefinition;
          generatingProcessIdentifier=255 must still be settable and the
          message must not know "class".
          ================================================================== */
    {
        codes_handle* m8 = codes_grib_handle_new_from_samples(nullptr, "regular_ll_sfc_grib2");
        CHECK(m8 != nullptr);
        CHECK_ERR(set_small_grid(m8));
        CHECK_ERR(codes_set_long(m8, "generatingProcessIdentifier", 255));
        CHECK_ERR(codes_set_long(m8, "paramId", 167));
        CHECK_ERR(codes_set_long(m8, "step", 6));
        CHECK_ERR(codes_set_long(m8, "date", 20240101));
        CHECK_ERR(codes_set_long(m8, "time", 1200));
        for (int i = 0; i < 6; i++)
            values[i] = 280.0;
        CHECK_ERR(codes_set_double_array(m8, "values", values, 6));
        /* class is only available with a local definition (grib_keys keeps it
           only when the dataset is MARS-like) */
        CHECK(codes_is_defined(m8, "class") == 0);
        ExpectedKey check8[] = {
            want_long("generatingProcessIdentifier", 255),
            want_str("shortName", "2t"),
            want_long("paramId", 167),
        };
        CHECK_ERR(check_encoding(m8, check8, sizeof(check8) / sizeof(check8[0]), 1));
        codes_handle_delete(m8);
    }

    /* ==================================================================
      11) outputs/parallel.py (_template_message_bytes): a template without
          data for the writer processes: clone, values set to zeros, then
          bitsPerValue set back to its value before (a constant field is
          packed with 0 bits per value)
          ================================================================== */
    {
        codes_handle* c = codes_handle_clone(tmpl);
        CHECK(c != nullptr);
        // A template field with data
        const double field[6] = { 1, 2, 3, 4, 5, 6 };
        CHECK_ERR(codes_set_long(c, "bitsPerValue", 16));
        CHECK_ERR(codes_set_double_array(c, "values", field, 6));
        long bpv = 0, n = 0;
        CHECK_ERR(codes_get_long(c, "bitsPerValue", &bpv));
        CHECK_EQ(bpv, 16);
        CHECK_ERR(codes_get_long(c, "numberOfDataPoints", &n));
        std::vector<double> zeros(n, 0.0);
        CHECK_ERR(codes_set_double_array(c, "values", zeros.data(), zeros.size()));
        CHECK_ERR(codes_set_long(c, "bitsPerValue", bpv));
        const void* buffer = nullptr;
        size_t size = 0;
        CHECK_ERR(codes_get_message(c, &buffer, &size));
        codes_handle* w = codes_handle_new_from_message_copy(nullptr, buffer, size);
        CHECK(w != nullptr);
        long bpv_w = 0;
        CHECK_ERR(codes_get_long(w, "bitsPerValue", &bpv_w));
        CHECK_EQ(bpv_w, bpv);
        codes_handle_delete(w);
        codes_handle_delete(c);
    }

    codes_handle_delete(tmpl);
    CHECK(remove("anemoi_inference_template.grib") == 0);
    CHECK(remove("anemoi_inference_out.grib") == 0);
    CHECK(remove("anemoi_inference_nan.grib") == 0);
    return 0;
}
