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
 * Repository: scm-data (https://github.com/ecmwf/scm-data)
 *
 * Replicates the two direct ecCodes usages of the SCM forcing tools:
 *
 * 1) src/timeint/timeint.cc (C++, the "timeint" interpolation tool, C API):
 *      :91  codes_handle_new_from_file(NULL, imonin, PRODUCT_GRIB, &iret)
 *           with `if (iret != GRIB_SUCCESS) abort()` on the first record
 *      :98  codes_handle_clone(igribin)            (template of the output)
 *      :101 codes_get_long("bitmapPresent") ; :103 codes_set_double("missingValue", 9999.)
 *      :106 codes_get_long("numberOfValues") ; :107 codes_get_long("NV")
 *           -> nlevs = NV/2-1 when NV>0 else 1     (vertical levels in the climatology)
 *      :165 further records read until a NULL handle marks the end of the file
 *      :173 codes_get_long("paramId")              (matched against "code.table")
 *      :190 codes_get_long("dataDate")             (month of the climatology record)
 *      :200 codes_get_long("level")                (only when NV > 0)
 *      :207 codes_get_size("values") ; :210 codes_get_double_array("values")
 *      :263 codes_set_long("paramId") ; :264 "dataDate" ; :265 "dataTime" ; :268 "level"
 *      :271 codes_set_double_array("values")
 *      :275 codes_write_message(igribout, youtfi, "w") checked against CODES_SUCCESS
 *      :286 codes_handle_delete(igribin)
 *
 * 2) scripts/scm_command.py (Python bindings, mirrored with their C equivalents
 *    as explained in the brief, because eccodes-python is a thin C wrapper):
 *      SCMCommand_GribLs_EcCodes (lines 85-101): codes_grib_new_from_file until None,
 *        codes_get(gid, k) for k in [dataDate, dataTime, stepRange, shortName, level,
 *        parameterName], CodesInternalError caught per key -> key skipped,
 *        codes_release.  codes_get picks the type with codes_get_native_type.
 *      SCMCommand_GribCopy_EcCodes (lines 182-203): codes_get("shortName") compared
 *        against a "/"-separated list (config grib_shortnames), codes_write(gid, fout)
 *        for the matches only, codes_release for all.
 *      SCMCommand_GribGet_EcCodes (lines 272-282): walk to the Nth message and
 *        codes_get(gid, key) (used for "dataDate", the start date of a run).
 *
 * Input is built from the regular_ll_sfc_grib1 sample with the keys the tools set,
 * as the SCM climatologies and OpenIFS derive outputs are plain GRIB1 fields.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <string>
#include "apps_test.h"

/* hourdiff() from src/timeint/ec_datetime.c, as called at timeint.cc:257-258 */
static long hours_between(long y1, long m1, long d1, long h1, long y2, long m2, long d2, long h2)
{
    /* days since 1970-01-01, proleptic Gregorian (same arithmetic as ymdhms.c) */
    auto days = [](long y, long m, long d) -> long {
        long a = (14 - m) / 12;
        long yy = y + 4800 - a;
        long mm = m + 12 * a - 3;
        return d + (153 * mm + 2) / 5 + 365 * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
    };
    return 24 * (days(y2, m2, d2) - days(y1, m1, d1)) + (h2 - h1);
}

/* scm_data_clim.py::clim_check -> grib_ls_output.count(search_pattern) */
static int count_substring(const std::string& text, const std::string& pattern)
{
    int n = 0;
    size_t pos = 0;
    while ((pos = text.find(pattern, pos)) != std::string::npos) {
        n++;
        pos += pattern.size();
    }
    return n;
}

/* ------------------------------------------------------------------ */
/* Input: a monthly climatology like the "_mon_in" file timeint reads.  */
/* ------------------------------------------------------------------ */
static int build_climate_file(const char* path, size_t* nvalues_out)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
    CHECK(h != NULL);
    size_t nv = 0;
    CHECK(codes_get_size(h, "values", &nv) == GRIB_SUCCESS);
    CHECK(nv > 0);

    /* timeint.cc:106/107 expects a surface climatology: NV == 0 -> nlevs == 1 */
    long nvlev = -1;
    CHECK(codes_get_long(h, "NV", &nvlev) == GRIB_SUCCESS);
    CHECK(nvlev == 0);

    /* the keys getini1c/timeint look at in a climatology record (paramId 130 = T) */
    CHECK(apps_set_string(h, "packingType", "grid_simple") == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "paramId", 130) == GRIB_SUCCESS);
    CHECK(codes_set_long(h, "bitmapPresent", 0) == GRIB_SUCCESS);

    const long dates[2] = { 20000115, 20000215 }; /* Jan and Feb climatology */
    const double base[2] = { 100.0, 200.0 };
    std::vector<double> v(nv);
    for (int m = 0; m < 2; m++) {
        CHECK(codes_set_long(h, "dataDate", dates[m]) == GRIB_SUCCESS);
        for (size_t i = 0; i < nv; i++)
            v[i] = base[m];
        CHECK(codes_set_double_array(h, "values", v.data(), nv) == GRIB_SUCCESS);
        CHECK(codes_write_message(h, path, m == 0 ? "w" : "a") == CODES_SUCCESS);
    }
    codes_handle_delete(h);
    *nvalues_out = nv;
    return 0;
}

/* ------------------------------------------------------------------ */
/* 1) src/timeint/timeint.cc : interpolate two climatology months      */
/* ------------------------------------------------------------------ */
static int timeint_replicate(const char* climfile, const char* outfile, size_t nexpected)
{
    /* the command line of the tool: --basetime=2000020112 --grib_code=130.128 */
    const long ibasetime = 2000020112;
    const long iyyyy = ibasetime / 1000000;
    const long imm = (ibasetime / 10000) % 100;
    const long idd = (ibasetime / 100) % 100;
    const long ihh = ibasetime % 100;
    const double zcodemo = 130.128;

    FILE* fin = fopen(climfile, "rb");
    CHECK(fin != NULL);

    /* timeint.cc:91 first record, iret checked against GRIB_SUCCESS */
    int iret = 0;
    codes_handle* hin = codes_handle_new_from_file(NULL, fin, PRODUCT_GRIB, &iret);
    CHECK(hin != NULL);
    CHECK(iret == GRIB_SUCCESS);

    /* timeint.cc:98 the output message is a clone of the first input record */
    codes_handle* hout = codes_handle_clone(hin);
    CHECK(hout != NULL);

    /* timeint.cc:101-110 header unpacking: bitmap, number of values, levels */
    long ibitmap = -1, nvalues = -1, nv = -1;
    CHECK(codes_get_long(hin, "bitmapPresent", &ibitmap) == GRIB_SUCCESS);
    const double zmiss = 9999.0;
    if (ibitmap == 1)
        CHECK(codes_set_double(hin, "missingValue", zmiss) == GRIB_SUCCESS);
    CHECK(codes_get_long(hin, "numberOfValues", &nvalues) == GRIB_SUCCESS);
    CHECK(codes_get_long(hin, "NV", &nv) == GRIB_SUCCESS);
    CHECK((size_t)nvalues == nexpected);
    const long nlevs = (nv > 0) ? (nv / 2 - 1) : 1;
    CHECK(nlevs == 1);

    /* timeint.cc:152-162 the two bracketing climatology months */
    long imt1, imt2, iyt1, iyt2;
    if (idd >= 15) {
        imt1 = imm;
        imt2 = 1 + (imm % 12);
        iyt1 = iyyyy;
        iyt2 = (imt2 == 1) ? iyt1 + 1 : iyt1;
    }
    else {
        imt1 = 1 + ((imm + 10) % 12);
        imt2 = imm;
        iyt1 = (imt1 == 12) ? iyyyy - 1 : iyyyy;
        iyt2 = iyyyy;
    }
    CHECK(imt1 == 1 && imt2 == 2 && iyt1 == 2000 && iyt2 == 2000);

    std::vector<std::vector<double>> clim1(nvalues, std::vector<double>(nlevs));
    std::vector<std::vector<double>> clim2(nvalues, std::vector<double>(nlevs));
    std::vector<double> expt(nvalues, 0.0);

    /* timeint.cc:163-231 the read loop, terminated by a NULL handle */
    const long icodemo = (long)floor(zcodemo);
    const long itable = (long)lround(1000 * (zcodemo - (double)icodemo));
    CHECK(itable == 128); /* table 128: code stays 130 */
    long ibitmap_last = ibitmap;
    int ifound = 0;
    bool lfirst = true;
    for (;;) {
        if (!lfirst) {
            /* the tool overwrites its handle here; every record it reads past the
               first is released below instead of being leaked */
            codes_handle_delete(hin);
            hin = codes_handle_new_from_file(nullptr, fin, PRODUCT_GRIB, &iret);
            if (!hin) break;
        }
        lfirst = false;

        long icode = 0;
        CHECK(codes_get_long(hin, "paramId", &icode) == GRIB_SUCCESS); /* :173 */
        if (icode != icodemo) continue;

        CHECK(codes_get_long(hin, "bitmapPresent", &ibitmap_last) == GRIB_SUCCESS);
        if (ibitmap_last == 1)
            CHECK(codes_set_double(hin, "missingValue", zmiss) == GRIB_SUCCESS);
        long idate = 0;
        CHECK(codes_get_long(hin, "dataDate", &idate) == GRIB_SUCCESS); /* :190 */
        const long imo = (idate / 100) % 100;
        if (imo != imt1 && imo != imt2) continue;
        ifound++;

        long ilev = 1;
        if (nv > 0) CHECK(codes_get_long(hin, "level", &ilev) == GRIB_SUCCESS); /* :200 */

        size_t n = 0;
        CHECK(codes_get_size(hin, "values", &n) == GRIB_SUCCESS); /* :207 */
        CHECK(n == (size_t)nvalues);
        std::vector<double> values(n);
        CHECK(codes_get_double_array(hin, "values", values.data(), &n) == GRIB_SUCCESS); /* :210 */
        for (size_t i = 0; i < n; i++) {
            if (imo == imt1) clim1[i][ilev - 1] = values[i];
            if (imo == imt2) clim2[i][ilev - 1] = values[i];
        }
    }
    CHECK(ifound == 2);       /* both climatology months were found */
    CHECK(ibitmap_last == 0); /* write path below assumes no bitmap */

    /* timeint.cc:255-260 interpolation weights from the two month mid-points */
    const long ihdiff2 = hours_between(iyt2, imt2, 15, 0, iyyyy, imm, idd, ihh);
    const long ihdiff = hours_between(iyt2, imt2, 15, 0, iyt1, imt1, 15, 0);
    const double zwei1 = (double)ihdiff2 / (double)ihdiff;
    const double zwei2 = 1.0 - zwei1;
    CHECK(ihdiff2 == -324 && ihdiff == -744);
    CHECK(fabs(zwei1 - 324.0 / 744.0) < 1e-12);

    for (long lev = 0; lev < nlevs; lev++) {
        for (long i = 0; i < nvalues; i++) {
            if (clim1[i][lev] == zmiss || clim2[i][lev] == zmiss)
                expt[i] = zmiss;
            else
                expt[i] = zwei1 * clim1[i][lev] + zwei2 * clim2[i][lev];
        }

        /* timeint.cc:263-271 recode the cloned message */
        CHECK(codes_set_long(hout, "paramId", icodemo) == GRIB_SUCCESS);
        CHECK(codes_set_long(hout, "dataDate", iyyyy * 10000 + imm * 100 + idd) == GRIB_SUCCESS);
        CHECK(codes_set_long(hout, "dataTime", ihh * 100) == GRIB_SUCCESS);
        if (nv > 0) CHECK(codes_set_long(hout, "level", lev) == GRIB_SUCCESS);
        CHECK(codes_set_double_array(hout, "values", expt.data(), expt.size()) == GRIB_SUCCESS);

        /* timeint.cc:275 write, return code checked against CODES_SUCCESS */
        CHECK(codes_write_message(hout, outfile, "w") == CODES_SUCCESS);
    }

    if (hin) codes_handle_delete(hin); /* the loop leaves a NULL handle at EOF */
    codes_handle_delete(hout);
    CHECK(fclose(fin) == 0);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 2) scripts/scm_command.py : the eccodes-python bindings are a thin  */
/*    wrapper of this C API, so its calls are mirrored 1:1.            */
/* ------------------------------------------------------------------ */

/* eccodes.codes_get(gid, key): the binding selects the type with
   codes_get_native_type (long -> int, double -> float, else str).
   The result is formatted the way Python would str() it. */
static int py_codes_get(codes_handle* h, const char* key, char* out, size_t outlen)
{
    int type = 0;
    int err = codes_get_native_type(h, key, &type);
    if (err != GRIB_SUCCESS) return err;

    size_t size = 0;
    err = codes_get_size(h, key, &size);
    if (err != GRIB_SUCCESS) return err;

    if (type == CODES_TYPE_LONG && size == 1) {
        long v = 0;
        err = codes_get_long(h, key, &v);
        if (err == GRIB_SUCCESS) snprintf(out, outlen, "%ld", v);
        return err;
    }
    if (type == CODES_TYPE_DOUBLE && size == 1) {
        double v = 0;
        err = codes_get_double(h, key, &v);
        if (err == GRIB_SUCCESS) snprintf(out, outlen, "%g", v);
        return err;
    }
    if (size == 1) {
        char v[512] = { 0 };
        size_t len = sizeof(v) - 1;
        err = codes_get_string(h, key, v, &len);
        if (err == GRIB_SUCCESS) snprintf(out, outlen, "%s", v);
        return err;
    }
    return GRIB_INVALID_ARGUMENT; /* array key: none of the app's keys is one */
}

/* SCMCommand_GribLs_EcCodes.execute(): build a grib_ls-like listing.
   A key that cannot be read is logged and skipped (CodesInternalError). */
static int grib_ls_replicate(const char* path, int* nmessages, int* nkeyerrors, std::string* listing)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int n = 0, nerr = 0;
    const char* keys[] = { "dataDate", "dataTime", "stepRange", "shortName", "level", "parameterName" };
    for (;;) {
        int err = 0;
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        if (!h) {
            CHECK(err == GRIB_SUCCESS || err == GRIB_END_OF_FILE);
            break;
        }
        char buf[512];
        std::string row;
        for (const char* key : keys) {
            if (py_codes_get(h, key, buf, sizeof(buf)) != GRIB_SUCCESS) {
                nerr++;
                continue;
            }
            /* the app formats each value into a 15-char column */
            char line[544];
            snprintf(line, sizeof(line), "%-15s ", buf);
            /* f"{value:15}" pads to 15 columns but never truncates a longer value */
            CHECK(strlen(line) >= 16);
            row += line;
        }
        *listing += row + "\n";
        n++;
        codes_handle_delete(h); /* the binding's codes_release */
    }
    CHECK(fclose(f) == 0);
    *nmessages = n;
    *nkeyerrors = nerr;
    return 0;
}

/* SCMCommand_GribCopy_EcCodes.execute(): keep the messages whose shortName is in a
   "/"-separated list (config scm_data_oifs_setup.yml: grib_shortnames), and
   codes_write(gid, outfile) the survivors.  codes_write is codes_get_message + fwrite. */
static int grib_copy_replicate(const char* src, const char* dst, const char* shortnm_str, int* ncopied)
{
    FILE* fin = fopen(src, "rb");
    FILE* fout = fopen(dst, "wb");
    CHECK(fin != NULL && fout != NULL);

    std::vector<std::string> wanted;
    { /* fvalues = fval_string.split("/") */
        std::string s(shortnm_str), tok;
        for (size_t i = 0; i <= s.size(); i++) {
            if (i == s.size() || s[i] == '/') {
                wanted.push_back(tok);
                tok.clear();
            }
            else
                tok += s[i];
        }
    }

    int nc = 0;
    for (;;) {
        int err = 0;
        codes_handle* h = codes_grib_handle_new_from_file(NULL, fin, &err);
        if (!h) {
            CHECK(err == GRIB_SUCCESS || err == GRIB_END_OF_FILE);
            break;
        }

        char val[256] = { 0 };
        bool matches = true;
        if (py_codes_get(h, "shortName", val, sizeof(val)) != GRIB_SUCCESS) matches = false;
        if (matches) {
            matches = false;
            for (const std::string& w : wanted)
                if (w == val) {
                    matches = true;
                    break;
                }
        }
        if (matches) {
            const void* msg = NULL;
            size_t len = 0;
            CHECK(codes_get_message(h, &msg, &len) == GRIB_SUCCESS);
            CHECK(fwrite(msg, 1, len, fout) == len);
            nc++;
        }
        codes_handle_delete(h);
    }
    CHECK(fclose(fin) == 0);
    CHECK(fclose(fout) == 0);
    *ncopied = nc;
    return 0;
}

/* SCMCommand_GribGet_EcCodes.execute(key="dataDate", count=1): walk the file to the
   count-th message and read one key; the output text is parsed by scm_data_oifs.py
   (find_oifs_dates_times -> result.stdout.strip()). */
static int grib_get_replicate(const char* path, const char* key, int count, char* out, size_t outlen)
{
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    int n = 1;
    int rc = 1;
    for (;;) {
        int err = 0;
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        if (!h) break;
        n = n + 1;
        rc = py_codes_get(h, key, out, outlen);
        codes_handle_delete(h);
        if (n == count) break;
    }
    CHECK(fclose(f) == 0);
    CHECK(rc == GRIB_SUCCESS);
    return 0;
}

/* A "derive" file like the OpenIFS output the tools filter with grib_copy:
   four surface GRIB1 fields with the shortNames of the config grib_shortnames lists
   that exist in the standard tables (t, u, v, lnsp), one date per message so the
   grib_get walk is observable. */
static int build_derive_file(const char* path)
{
    const char* names[] = { "t", "u", "v", "lnsp" };
    const long dates[] = { 20000201, 20000202, 20000203, 20000204 };
    for (int i = 0; i < 4; i++) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib1");
        CHECK(h != NULL);
        CHECK(apps_set_string(h, "packingType", "grid_simple") == GRIB_SUCCESS);
        CHECK(apps_set_string(h, "shortName", names[i]) == GRIB_SUCCESS);
        CHECK(codes_set_long(h, "level", 0) == GRIB_SUCCESS);
        CHECK(codes_set_long(h, "dataDate", dates[i]) == GRIB_SUCCESS);
        CHECK(codes_write_message(h, path, i == 0 ? "w" : "a") == CODES_SUCCESS);
        codes_handle_delete(h);
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <data_dir>\n", argv[0]);
        return 1;
    }
    const char* clim = "temp.scm_data_clim.grib";
    const char* out = "temp.scm_data_out.grib";
    const char* derive = "temp.scm_data_derive.grib";
    const char* copied = "temp.scm_data_copied.grib";
    const char* notgrib = "temp.scm_data_notgrib.grib";

    /* ---- 1) src/timeint/timeint.cc ---- */
    size_t nv = 0;
    CHECK(build_climate_file(clim, &nv) == 0);
    CHECK(timeint_replicate(clim, out, nv) == 0);

    { /* the interpolated record is what getini1c appends to the derive file */
        FILE* f = fopen(out, "rb");
        CHECK(f != NULL);
        int n = -1;
        CHECK(codes_count_in_file(NULL, f, &n) == GRIB_SUCCESS);
        CHECK(n == 1); /* nlevs == 1 -> one record */
        int err = 0;
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        CHECK(h != NULL && err == GRIB_SUCCESS);
        long param = 0, date = 0, time = 0, lev = -1, bmp = -1;
        CHECK(codes_get_long(h, "paramId", &param) == GRIB_SUCCESS);
        CHECK(codes_get_long(h, "dataDate", &date) == GRIB_SUCCESS);
        CHECK(codes_get_long(h, "dataTime", &time) == GRIB_SUCCESS);
        CHECK(codes_get_long(h, "level", &lev) == GRIB_SUCCESS);
        CHECK(codes_get_long(h, "bitmapPresent", &bmp) == GRIB_SUCCESS);
        CHECK(param == 130);     /* codes_set_long paramId      */
        CHECK(date == 20000201); /* codes_set_long dataDate     */
        CHECK(time == 1200);     /* codes_set_long dataTime     */
        CHECK(lev == 0);
        CHECK(bmp == 0);
        size_t n2 = nv;
        std::vector<double> v(n2);
        CHECK(codes_get_double_array(h, "values", v.data(), &n2) == GRIB_SUCCESS);
        CHECK(n2 == nv);
        const double want = (324.0 / 744.0) * 100.0 + (1.0 - 324.0 / 744.0) * 200.0;
        for (size_t i = 0; i < n2; i++)
            CHECK(fabs(v[i] - want) < 0.1); /* the two months, weighted    */
        codes_handle_delete(h);
        CHECK(fclose(f) == 0);
    }

    /* ---- 2) scripts/scm_command.py ---- */
    CHECK(build_derive_file(derive) == 0);

    { /* SCMCommand_GribLs_EcCodes: the listing text is what clim_check counts */
        std::string listing;
        int nmsg = 0, nerr = 0;
        CHECK(grib_ls_replicate(derive, &nmsg, &nerr, &listing) == 0);
        CHECK(nmsg == 4);
        CHECK(nerr == 0); /* all six keys exist on these messages */
        CHECK(listing.find("Logarithm of surface pressure") != std::string::npos);
        CHECK(listing.find("20000201") != std::string::npos);
        /* scm_data_clim.py::clim_check counts "aluvp" (a local OpenIFS shortName that
           is absent from the standard tables, as here) -> "do not append" */
        CHECK(count_substring(listing, "aluvp") == 0);
        CHECK(count_substring(listing, "lnsp") == 1);
    }

    { /* SCMCommand_GribCopy_EcCodes with the spec list of the setup yaml */
        int ncopied = 0;
        CHECK(grib_copy_replicate(derive, copied, "t/lnsp", &ncopied) == 0);
        CHECK(ncopied == 2);
        std::string listing;
        int nmsg = 0, nerr = 0;
        CHECK(grib_ls_replicate(copied, &nmsg, &nerr, &listing) == 0);
        CHECK(nmsg == 2);
        CHECK(count_substring(listing, "lnsp") == 1);
        CHECK(count_substring(listing, "u ") == 0); /* the u/v fields were dropped */
    }

    { /* SCMCommand_GribGet_EcCodes(key="dataDate", count=1) as called by
         scm_data_oifs.py::find_oifs_dates_times.  NOTE the off-by-one of the app:
         count starts at 1 and is incremented before being compared, so count=1 never
         matches and the value of the LAST message is returned.  grib_get -w count=1
         (the command-line variant of the same factory) returns the FIRST message. */
        char value[256] = { 0 };
        CHECK(grib_get_replicate(derive, "dataDate", 1, value, sizeof(value)) == 0);
        CHECK(strcmp(value, "20000204") == 0);
        CHECK(grib_get_replicate(derive, "dataDate", 2, value, sizeof(value)) == 0);
        CHECK(strcmp(value, "20000201") == 0);
    }

    { /* timeint.cc:91-95 aborts when the first read does not return GRIB_SUCCESS;
         the same error code is what makes the Python binding raise CodesInternalError */
        FILE* f = fopen(notgrib, "wb");
        CHECK(f != NULL);
        CHECK(fwrite("not a GRIB message\n", 1, 19, f) == 19);
        CHECK(fclose(f) == 0);
        f = fopen(notgrib, "rb");
        CHECK(f != NULL);
        int iret = 0;
        codes_handle* h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &iret);
        CHECK(h == NULL);
        CHECK(iret != GRIB_SUCCESS);
        codes_handle_delete(h);
        CHECK(fclose(f) == 0);
    }

    remove(clim);
    remove(out);
    remove(derive);
    remove(copied);
    remove(notgrib);
    return 0;
}
