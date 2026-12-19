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
 * Repository: https://github.com/ecmwf/cwam  (ECWAM / ecWAM wave model)
 *
 * Replicates the ecCodes usage of the ECWAM GRIB seam, which is the only direct
 * ecCodes consumer in the repo:
 *
 *   tests/bringup/igrib_eccodes.c  - the eccodes-backed implementation of the ported
 *       ECWAM igrib_* seam (every codes_* call site of the repo lives here).  Replicated:
 *         :77   codes_context_get_default()            (ig_ctx())
 *         :88   codes_get_error_message(err)           (ig_die: prints rc and message)
 *         :200-:505 igrib_get_int8/int/real4/real8/char -> codes_get_long/double/string,
 *               with the Fortran (ptr,len) key strings trimmed of trailing blanks (f_cstr)
 *         :283-:345 igrib_get_*_array -> codes_get_long_array / codes_get_double_array with
 *               the length argument used as "in: capacity, out: actual"
 *         :364-:479 igrib_set_*  -> codes_set_long/double/string and the array variants
 *         :519-:567 igrib_get_value: dispatch on codes_get_native_type(); the model reads the
 *               LONG key "step" into an 8-byte REAL(JPRD) slot, so an 8-byte slot must go to
 *               codes_get_double regardless of the native type
 *         :741  codes_handle_new_from_file(ctx,f,PRODUCT_GRIB,&err); NULL handle + err==0
 *               is mapped to CODES_END_OF_FILE (-1) and is NON-fatal (:766)
 *         :611  wmo_read_grib_from_file(f,kbuf,&len) with len = n_kbuf*4 bytes; CODES_BUFFER_TOO_SMALL
 *               and CODES_END_OF_FILE are forwarded unchanged to the Fortran status code
 *         :792  codes_handle_new_from_message_copy(ctx,kbuf,n_kbuf*4) - the buffer is the
 *               4-byte-word-padded copy of the message (igrib_get_message zero-pads the tail),
 *               so the length passed is >= the true message length
 *         :811  codes_handle_delete, :839 codes_get_message, :823 codes_get_message_size,
 *               :880 codes_handle_clone, :858 codes_grib_handle_new_from_samples(ctx,name),
 *               :900 codes_is_defined
 *   src/preset_wgrib_template.c    - builds the output GRIB template from a sample and fills it:
 *         :131  igrib_new_from_samples(h,"gg_sfc_grib1"), :134 "gg_sfc_grib2"
 *         :163/:166 igrib_get_int(h,"editionNumber")     - the version of the IFS template handle
 *         igrib_set_char(h,"gridType","regular_ll"/"reduced_gg"), ("class"),("expver"),
 *         ("modelIdentifier","ECMF"), ("ccccIdentifiers"), ("typeOfPacking","grid_simple_matrix")
 *         igrib_set_int(h,"Ni"),("Nj"),("bitsPerValue"),("bitmapPresent"),("level"),
 *         ("localDefinitionNumber"),("productDefinitionTemplateNumber"),("discipline"),
 *         ("generatingProcessIdentifier"),("tablesVersion")
 *   src/wgribencode.c:466/:468     - igrib_set_real8_array/real4_array(h,"values",...)
 *   src/readpre.c:644, src/grib2wgrid.c:1267 - igrib_get_real8/4_array(h,"values",...)
 *   ifs/fortran/yowgrib.F90:68-70  - JPGRIB_SUCCESS/END_OF_FILE/BUFFER_TOO_SMALL are the
 *       GRIB_* constants: the seam passes the ecCodes error codes straight through, so their
 *       numeric values (0, -1, -3) are part of the app's contract.
 *
 * Aspects depended on: the context-taking constructors, the Fortran-style key access with
 * (pointer,length) strings, the native-type dispatch, the array length in/out convention, the
 * padded-message round trip through codes_handle_new_from_message_copy, the EOF convention of
 * codes_handle_new_from_file / wmo_read_grib_from_file, and the numeric error codes.
 *
 * Usage: ./cwam <data_dir>    (cwd = scratch dir; samples via ECCODES_SAMPLES_PATH)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <eccodes.h>
#include "apps_test.h"

/* Success tolerance used by the model for decoded wave spectra (readpre.c compares
 * the decoded field against the encoded one) */
static int close_to(double a, double b, double tol)
{
    double d = a - b;
    if (d < 0) d = -d;
    return d <= tol;
}

/* ------------------------------------------------------------------ */
/*  The seam's INT32 handle table (igrib_eccodes.c:70-120)             */
/* ------------------------------------------------------------------ */

#define IGRIB_MAX_HANDLES 64

static codes_handle* g_handles[IGRIB_MAX_HANDLES]; /* slot 0 unused */

static codes_handle* hnd_get(int32_t id)
{
    return (id >= 1 && id < IGRIB_MAX_HANDLES) ? g_handles[id] : NULL;
}

/* The app hands out 1-based indices as opaque INT32 handles: the handle
 * pointer must survive the round trip through an int (igrib_eccodes.c:102). */
static int32_t hnd_put(codes_handle* h)
{
    for (int32_t i = 1; i < IGRIB_MAX_HANDLES; ++i) {
        if (g_handles[i] == NULL) {
            g_handles[i] = h;
            return i;
        }
    }
    return -1;
}

static void hnd_del(int32_t id)
{
    if (id >= 1 && id < IGRIB_MAX_HANDLES) g_handles[id] = NULL;
}

/* igrib_eccodes.c:157-176: Fortran CHARACTER(LEN=*) keys are blank padded and
 * not NUL terminated; the seam trims trailing blanks before calling ecCodes. */
static const char* f_cstr(const char* s, size_t n, char* buf, size_t bufsz)
{
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\0'))
        --n;
    if (n > bufsz - 1) n = bufsz - 1;
    memcpy(buf, s, n);
    buf[n] = '\0';
    return buf;
}

/* igrib_eccodes.c:519 igrib_get_value: reconstruct the destination kind from
 * (native ecCodes type, slot width). value_len == 8 means REAL(JPRD) even for a
 * key ecCodes types as LONG ("step"), because int64 reads use igrib_get_int8. */
static int igrib_get_value(codes_handle* h, const char* key, void* value, size_t value_len)
{
    int ntype = CODES_TYPE_UNDEFINED;
    (void)codes_get_native_type(h, key, &ntype);

    if (ntype == CODES_TYPE_STRING || (ntype == CODES_TYPE_UNDEFINED && value_len > sizeof(double))) {
        char sbuf[1024];
        size_t slen = sizeof sbuf;
        int err = codes_get_string(h, key, sbuf, &slen);
        if (value && value_len > 0) {
            memset(value, ' ', value_len);
            if (err == CODES_SUCCESS) {
                size_t n = strlen(sbuf);
                if (n > value_len) n = value_len;
                memcpy(value, sbuf, n);
            }
        }
        return err;
    }
    if (ntype == CODES_TYPE_DOUBLE || value_len == sizeof(double)) {
        double d = 0.0;
        int err = codes_get_double(h, key, &d);
        if (err == CODES_SUCCESS && value) {
            if (value_len >= sizeof(double))
                *(double*)value = d;
            else if (value_len >= sizeof(float))
                *(float*)value = (float)d;
        }
        return err;
    }
    {
        long l = 0;
        int err = codes_get_long(h, key, &l);
        if (err == CODES_SUCCESS && value && value_len >= sizeof(int32_t))
            *(int32_t*)value = (int32_t)l;
        return err;
    }
}

/* ==================================================================== */

static const char* data_dir = ".";

int main(int argc, char* argv[])
{
    codes_context* ctx = NULL;
    codes_handle *h = NULL, *h2 = NULL, *h3 = NULL;
    char path[4096], kb[64];
    long l = 0;
    double d = 0.0;
    size_t len = 0, mlen = 0, cap = 0;
    int err = 0, id = 0;
    const void* msg = NULL;

    if (argc > 1) data_dir = argv[1];

    /* ---- ifs/fortran/yowgrib.F90:68-70: the seam forwards the ecCodes error codes
     * straight through, so JPGRIB_* == GRIB_* == CODES_* must keep their values ---- */
    CHECK(CODES_SUCCESS == GRIB_SUCCESS && CODES_SUCCESS == 0);
    CHECK(CODES_END_OF_FILE == GRIB_END_OF_FILE && CODES_END_OF_FILE == -1);
    CHECK(CODES_BUFFER_TOO_SMALL == GRIB_BUFFER_TOO_SMALL && CODES_BUFFER_TOO_SMALL == -3);
    /* igrib_eccodes.c:85/:88 prints these strings through the abort path */
    CHECK(codes_get_error_message(CODES_END_OF_FILE)[0] != '\0');
    CHECK(codes_get_error_message(CODES_BUFFER_TOO_SMALL)[0] != '\0');
    /* ifs/fortran/igrib_seams.F90:136 hardcodes the native-type numbers */
    CHECK(CODES_TYPE_LONG == 1 && CODES_TYPE_DOUBLE == 2 && CODES_TYPE_STRING == 3);

    /* ---- igrib_eccodes.c:77 ig_ctx() ---- */
    ctx = codes_context_get_default();
    CHECK(ctx != NULL);

    /* ---- src/preset_wgrib_template.c:131 over igrib_eccodes.c:858:
     * the GRIB1 output template comes from the sample gg_sfc_grib1 ---- */
    h = codes_grib_handle_new_from_samples(ctx, "gg_sfc_grib1");
    CHECK(h != NULL);
    id = hnd_put(h);
    CHECK(id == 1);          /* the seam's INT32 handle is a 1-based table index */
    CHECK(hnd_get(id) == h); /* codes_handle* survives the round trip through int32_t */

    /* src/preset_wgrib_template.c:166 igrib_get_int(h,"editionNumber") */
    CHECK(codes_is_defined(h, "editionNumber") == 1);
    CHECK(codes_get_long(h, "editionNumber", &l) == CODES_SUCCESS && l == 1);

    /* ---- igrib_eccodes.c:526 codes_get_native_type drives igrib_get_value ---- */
    CHECK(codes_get_native_type(h, "gridType", &err) == CODES_SUCCESS && err == CODES_TYPE_STRING);
    CHECK(codes_get_native_type(h, "values", &err) == CODES_SUCCESS && err == CODES_TYPE_DOUBLE);
    CHECK(codes_get_native_type(h, "Nj", &err) == CODES_SUCCESS && err == CODES_TYPE_LONG);
    /* "step" is LONG for ecCodes but the model reads it into a REAL(JPRD) slot:
     * initmdl.c igrib_get_value(handle,"step",real8) must still succeed ---- */
    CHECK(codes_get_native_type(h, "step", &err) == CODES_SUCCESS && err == CODES_TYPE_LONG);

    /* ---- igrib_eccodes.c:157 f_cstr: Fortran keys arrive blank padded ---- */
    CHECK(codes_get_long(h, f_cstr("Nj            ", 14, kb, sizeof kb), &l) == CODES_SUCCESS);
    CHECK(l == 96); /* the Gaussian reduced sample has 96 rows */

    /* ---- igrib_get_value string slots are blank padded to the Fortran width
     * (initmdl.c reads class/expver/stream/type as CHARACTER(LEN=2..4)) ---- */
    {
        char cls[3] = { 0, 0, 0 }, expv[5] = { 0, 0, 0, 0, 0 };
        CHECK(igrib_get_value(h, "class", cls, 2) == CODES_SUCCESS);
        cls[2] = '\0';
        CHECK(strcmp(cls, "od") == 0);
        CHECK(igrib_get_value(h, "expver", expv, 4) == CODES_SUCCESS);
        expv[4] = '\0';
        CHECK(strcmp(expv, "0001") == 0);
    }
    /* LONG key read as REAL: the 8-byte slot forces codes_get_double ---- */
    CHECK(igrib_get_value(h, "step", &d, sizeof(double)) == CODES_SUCCESS && d == 0.0);
    {
        int32_t nj = 0;
        CHECK(igrib_get_value(h, "Nj", &nj, sizeof(int32_t)) == CODES_SUCCESS && nj == 96);
    }
    /* igrib_get_real8(h,"latitudeOfFirstGridPointInDegrees"): the Gaussian reduced sample
     * starts at 88.572 (not the pole); the model compares the grid corners with a tolerance */
    CHECK(igrib_get_value(h, "latitudeOfFirstGridPointInDegrees", &d, sizeof(double)) == CODES_SUCCESS);
    CHECK(close_to(d, 88.572, 1e-6));

    /* ---- src/preset_wgrib_template.c: igrib_set_char(h,"gridType",...) and the
     * Ni/Nj/bitsPerValue settings that turn the sample into the wave output grid.
     * The model then encodes Ni*Nj values (src/wgribencode.c:466), so the grid
     * change must resize the data section (grib1: Ni*Nj = 32 points). ---- */
    {
        double vals[32];
        size_t sz = 0;
        int32_t ni = 0, nj = 0;
        char grid[32];

        len = strlen("regular_ll");
        CHECK(codes_set_string(h, "gridType", "regular_ll", &len) == CODES_SUCCESS);
        CHECK(codes_set_long(h, "Ni", 8) == CODES_SUCCESS);
        CHECK(codes_set_long(h, "Nj", 4) == CODES_SUCCESS);
        CHECK(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 90.0) == CODES_SUCCESS);
        CHECK(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", 0.0) == CODES_SUCCESS);
        CHECK(codes_set_double(h, "jDirectionIncrementInDegrees", 20.0) == CODES_SUCCESS);
        CHECK(codes_set_double(h, "iDirectionIncrementInDegrees", 45.0) == CODES_SUCCESS);
        CHECK(codes_set_long(h, "bitsPerValue", 12) == CODES_SUCCESS); /* yowgribhd: 16/9 bits */

        CHECK(igrib_get_value(h, "Ni", &ni, sizeof(int32_t)) == CODES_SUCCESS && ni == 8);
        CHECK(igrib_get_value(h, "Nj", &nj, sizeof(int32_t)) == CODES_SUCCESS && nj == 4);
        sz = sizeof grid; /* igrib_get_char: length in/out, Fortran-style blank padded key */
        CHECK(codes_get_string(h, f_cstr("gridType   ", 10, kb, sizeof kb), grid, &sz) == CODES_SUCCESS);
        CHECK(strcmp(grid, "regular_ll") == 0);

        /* The grid change does not resize the encoded data, so the model always re-encodes
         * exactly Ni*Nj values itself (src/wgribencode.c:466): that set must replace the
         * sample data and make the value count Ni*Nj. */
        for (int i = 0; i < 32; ++i)
            vals[i] = 0.5 + 0.25 * i;
        CHECK(codes_set_double_array(h, "values", vals, 32) == CODES_SUCCESS);
        CHECK(codes_get_size(h, "values", &sz) == CODES_SUCCESS && sz == 32);

        /* igrib_eccodes.c:839/:823 igrib_write: codes_get_message + fwrite */
        CHECK(codes_get_message(h, &msg, &mlen) == CODES_SUCCESS && mlen > 0);
        CHECK(codes_get_message_size(h, &sz) == CODES_SUCCESS && sz == mlen);

        /* igrib_eccodes.c:692 igrib_get_message copies the message into an INT32 array
         * and zero-pads the tail; igrib_eccodes.c:792 then rebuilds a handle from that
         * padded buffer, passing n_kbuf*4 (>= the true message length). */
        cap = ((mlen + 3) / 4) * 4;
        int32_t* wbuf = (int32_t*)calloc(cap / 4 + 1, sizeof(int32_t));
        CHECK(wbuf != NULL);
        memset(wbuf, 0, (cap / 4 + 1) * sizeof(int32_t));
        memcpy(wbuf, msg, mlen);
        h2 = codes_handle_new_from_message_copy(ctx, wbuf, cap);
        CHECK(h2 != NULL); /* the padding after 7777 must be tolerated */
        free(wbuf);

        CHECK(hnd_get(id) == h);
        CHECK(codes_get_long(h2, "Nj", &l) == CODES_SUCCESS && l == 4);
        CHECK(codes_get_long(h2, "Ni", &l) == CODES_SUCCESS && l == 8);
        CHECK(codes_get_long(h2, "bitsPerValue", &l) == CODES_SUCCESS && l == 12);
        CHECK(codes_get_long(h2, "paramId", &l) == CODES_SUCCESS && l == 167);
        CHECK(codes_get_size(h2, "values", &sz) == CODES_SUCCESS && sz == 32);

        /* src/readpre.c:644 igrib_get_real8_array(h,"values",...) must give back the
         * encoded field: 12 bits per value over the 0.5..8.25 range is lossy, so the
         * model compares with a tolerance derived from the packing. */
        double got[32];
        sz = 32;
        CHECK(codes_get_double_array(h2, "values", got, &sz) == CODES_SUCCESS && sz == 32);
        for (int i = 0; i < 32; ++i)
            CHECK(close_to(got[i], vals[i], 0.01));

        /* igrib_eccodes.c:880 igrib_clone: the model keeps a clone of the template */
        h3 = codes_handle_clone(h2);
        CHECK(h3 != NULL);
        CHECK(codes_get_long(h3, "Nj", &l) == CODES_SUCCESS && l == 4);
        CHECK(codes_handle_delete(h3) == CODES_SUCCESS);
        h3 = NULL;
    }
    /* ---- igrib_eccodes.c:741/:764 write-then-read-back through the file seam.
     * The model writes each wave field with igrib_write (codes_get_message + fwrite)
     * and reads input files message by message until the seam reports EOF. ---- */
    {
        FILE* fp = NULL;
        codes_handle *ha = NULL, *hb = NULL;
        int ea = 0;
        size_t sz = 0;

        CHECK(codes_get_message(h2, &msg, &mlen) == CODES_SUCCESS);
        fp = fopen("cwam_temp.grb", "wb");
        CHECK(fp != NULL);
        CHECK(fwrite(msg, 1, mlen, fp) == mlen);
        CHECK(fwrite(msg, 1, mlen, fp) == mlen); /* two messages, as the model writes a run */
        fclose(fp);

        fp = fopen("cwam_temp.grb", "rb");
        CHECK(fp != NULL);
        ha = codes_handle_new_from_file(ctx, fp, PRODUCT_GRIB, &err);
        CHECK(ha != NULL && err == CODES_SUCCESS);
        CHECK(hnd_put(ha) == id + 1); /* the seam allocates the next INT32 slot */
        hb = codes_handle_new_from_file(ctx, fp, PRODUCT_GRIB, &err);
        CHECK(hb != NULL && err == CODES_SUCCESS);

        /* igrib_eccodes.c:749: at end of file ecCodes returns a NULL handle with
         * err == CODES_SUCCESS; the seam turns that into JPGRIB_END_OF_FILE (-1),
         * which the Fortran callers treat as a normal loop terminator. */
        ea = 0;
        CHECK(codes_handle_new_from_file(ctx, fp, PRODUCT_GRIB, &ea) == NULL);
        CHECK(ea == CODES_SUCCESS);
        CHECK(CODES_END_OF_FILE == -1);

        /* src/readpre.c:644 igrib_get_real8_array(h,"values") on a message from a file */
        {
            double back[32];
            sz = 32;
            CHECK(codes_get_double_array(ha, "values", back, &sz) == CODES_SUCCESS && sz == 32);
            CHECK(close_to(back[0], 0.5, 0.01) && close_to(back[31], 8.25, 0.01));
        }
        CHECK(codes_handle_delete(ha) == CODES_SUCCESS);
        hnd_del(id + 1);
        CHECK(codes_handle_delete(hb) == CODES_SUCCESS);
        hnd_del(id + 2);
        CHECK(hnd_get(id + 1) == NULL); /* the freed slot is reusable */
        fclose(fp);

        /* ---- igrib_eccodes.c:611 igrib_read_from_file: wmo_read_grib_from_file with the
         * capacity in bytes (n_kbuf*4) and the ecCodes error code passed straight through
         * (the Fortran seam grows its buffer on -3 and stops on -1). ---- */
        {
            int32_t* rbuf = (int32_t*)calloc(mlen + 8, sizeof(int32_t));
            size_t rlen = 0;
            CHECK(rbuf != NULL);

            fp = fopen("cwam_temp.grb", "rb");
            CHECK(fp != NULL);
            rlen = 8; /* smaller than one message */
            CHECK(wmo_read_grib_from_file(fp, rbuf, &rlen) == CODES_BUFFER_TOO_SMALL);
            fclose(fp);

            fp = fopen("cwam_temp.grb", "rb");
            CHECK(fp != NULL);
            rlen = mlen + 8;
            CHECK(wmo_read_grib_from_file(fp, rbuf, &rlen) == CODES_SUCCESS);
            CHECK(rlen == mlen); /* *kbytes = size of the message read */
            rlen = mlen + 8;
            CHECK(wmo_read_grib_from_file(fp, rbuf, &rlen) == CODES_SUCCESS);
            rlen = mlen + 8;
            CHECK(wmo_read_grib_from_file(fp, rbuf, &rlen) == CODES_END_OF_FILE);
            fclose(fp);
            free(rbuf);
        }
        CHECK(remove("cwam_temp.grb") == 0);
    }

    /* ---- src/preset_wgrib_template.c reads the model's own GRIB input the same way;
     * here a real GRIB1 file of the test data (the seam has no hardcoded values). ---- */
    {
        FILE* fp = NULL;
        codes_handle* hr = NULL;
        long ni = 0, nj = 0;
        size_t nvals = 0;
        snprintf(path, sizeof path, "%s/lfpw.grib1", data_dir);
        fp = fopen(path, "rb");
        CHECK(fp != NULL);
        hr = codes_handle_new_from_file(ctx, fp, PRODUCT_GRIB, &err);
        CHECK(hr != NULL && err == CODES_SUCCESS);
        CHECK(codes_get_long(hr, "editionNumber", &l) == CODES_SUCCESS && l == 1);
        CHECK(codes_get_long(hr, "paramId", &l) == CODES_SUCCESS && l == 129);
        CHECK(codes_get_long(hr, "level", &l) == CODES_SUCCESS && l == 50);
        /* initmdl.c reads step through the generic seam into a REAL(JPRD) slot */
        CHECK(igrib_get_value(hr, "step", &d, sizeof(double)) == CODES_SUCCESS && d == 24.0);
        CHECK(codes_get_long(hr, "Ni", &ni) == CODES_SUCCESS && ni == 240);
        CHECK(codes_get_long(hr, "Nj", &nj) == CODES_SUCCESS && nj == 121);
        /* the model allocates its array from Ni*Nj and reads exactly that many values */
        CHECK(codes_get_size(hr, "values", &nvals) == CODES_SUCCESS && nvals == (size_t)(ni * nj));
        CHECK(codes_get_native_type(hr, "values", &err) == CODES_SUCCESS && err == CODES_TYPE_DOUBLE);
        {
            double* v = (double*)malloc(nvals * sizeof(double));
            size_t got = nvals;
            CHECK(v != NULL);
            CHECK(codes_get_double_array(hr, "values", v, &got) == CODES_SUCCESS);
            CHECK(got == nvals);
            /* the first message of lfpw.grib1 is geopotential at 50 mb (shortName "z") */
            CHECK(v[0] > 19000.0 && v[0] < 21000.0);
            /* igrib_get_int_array: the capacity variant used for integer keys */
            long iv[4];
            got = 4;
            CHECK(codes_get_long_array(hr, "Ni", iv, &got) == CODES_SUCCESS && got == 1 && iv[0] == 240);
            free(v);
        }
        CHECK(codes_is_defined(hr, "step") == 1);
        CHECK(codes_handle_delete(hr) == CODES_SUCCESS);
        fclose(fp);
    }

    /* ---- cleanup: igrib_release / igrib_close_file ---- */
    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    hnd_del(id);
    CHECK(hnd_get(id) == NULL);
    CHECK(codes_handle_delete(h2) == CODES_SUCCESS);
    return 0;
}
