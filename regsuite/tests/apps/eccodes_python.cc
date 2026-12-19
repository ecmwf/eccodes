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
 * Repository: eccodes-python (the ecCodes Python bindings, package "eccodes"/"gribapi").
 *
 * Replicated files (paths relative to the repo root):
 *   - gribapi/gribapi.py   : the whole ctypes/cffi-less binding layer. It declares the C
 *     functions it needs in gribapi/grib_api.h (cffi cdef) and calls them via dlopen'ed
 *     libeccodes. This test calls the very same C entry points with the same semantics
 *     the binding relies on.
 *   - gribapi/grib_api.h / gribapi/eccodes.h : the cdef declarations (the binding's contract).
 *
 * Binding call sites replicated (gribapi.py -> C):
 *   grib_new_from_file/codes_new_from_file (lines 297-423) -> codes_handle_new_from_file(NULL,f,kind,&err);
 *     at end of file: returns NULL handle, err 0 -> binding returns None.
 *   grib_get (1998) picks the getter from codes_get_native_type: long->grib_get_long,
 *     double->grib_get_double, string->grib_get_string.
 *   grib_get_string_length (632) -> grib_get_length: returns the buffer size needed
 *     (1025 for "centre"-style keys); grib_get_string writes strlen+1 into *length.
 *   grib_get_size (614) -> grib_get_size; grib_get_double_array (1213) sizes the buffer
 *     with grib_get_size then passes length in/out; grib_get_long_array (1329) does the
 *     same with long*; grib_get_float_array (1233) with float*; grib_get_string_array
 *     (1266) allocates per-string buffers of grib_get_length bytes.
 *   grib_get_values (2076) -> grib_get_double_array(h,"values").
 *   grib_set_double_array (1179) -> grib_set_double_array; grib_set_string (511) ->
 *     grib_set_string(h,key,s,&len) with len=strlen; grib_set_long/double (1000/1025).
 *   grib_set_key_vals (1752) -> parse_keyval_string(NULL,str,1,GRIB_TYPE_UNDEFINED,
 *     values[1024] zero-initialised,&count) then grib_set_values(h,values,count).
 *   grib_write (545) -> grib_get_message + fwrite; grib_new_from_message (2417) ->
 *     grib_handle_new_from_message_copy(NULL,msg,len).
 *   grib_get_message_size/offset (1643/1659) -> grib_get_message_size/grib_get_message_offset.
 *   grib_keys_iterator_* (796-883) incl. namespaces and grib_keys_iterator_set_flags
 *     (grib_skip_* wrappers 648-738); codes_bufr_keys_iterator_* (884-965).
 *   grib_find_nearest (1833): npoints==1 -> grib_nearest_find_multiple(h,0,..1 point),
 *     npoints==4 -> grib_nearest_new/grib_nearest_find(flags=0)/grib_nearest_delete;
 *     grib_find_nearest_multiple (1918) -> grib_nearest_find_multiple.
 *   grib_get_data (2104) -> grib_get_data(h,lats,lons,values);
 *   codes_get_gaussian_latitudes (2367) -> grib_get_gaussian_latitudes(order,lats).
 *   grib_index_* (1401-2300): grib_index_new_from_file/get_size/get_long/get_string/
 *     select_long/new_from_index/write/read/delete.
 *   grib_multi_write (561) -> grib_multi_handle_new/grib_multi_handle_append(h,0,mh)/
 *     grib_multi_handle_write/delete; grib_multi_support_on/off (440-458).
 *   codes_bufr_new_from_samples (1092) -> codes_bufr_handle_new_from_samples(NULL,name);
 *   codes_bufr_copy_data (1132); codes_bufr_key_is_header (2602);
 *   codes_bufr_multi_element_constant_arrays_on/off (2520-2539).
 *   grib_is_missing (1799): for an undefined key C returns 1 with err=CODES_NOT_FOUND
 *     (binding raises KeyValueNotFoundError); grib_is_defined (1820).
 *   grib_get_api_version (2333): version = major*10000+minor*100+revision.
 *   grib_count_in_file (424); grib_clone (1152) -> grib_handle_clone.
 *   codes_definition_path/codes_samples_path (2436-2456); grib_context_set_debug (2466).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

/* Write one message to an open file (replicates gribapi.py grib_write). */
static int write_msg(codes_handle* h, FILE* f)
{
    const void* msg = NULL;
    size_t msg_len = 0;
    int err = codes_get_message(h, &msg, &msg_len);
    if (err) return err;
    if (fwrite(msg, 1, msg_len, f) != msg_len) return CODES_IO_PROBLEM;
    return 0;
}

int main()
{
    /* gribapi.py grib_get_api_version (2333): version = major*10000+minor*100+revision */
    CHECK(grib_get_api_version() > 0);

    /* gribapi.py codes_definition_path/codes_samples_path (2436-2456):
     * non-NULL paths from the default context. */
    codes_context* c = grib_context_get_default();
    CHECK(c != NULL);
    CHECK(codes_definition_path(c) != NULL);
    CHECK(codes_samples_path(c) != NULL);

    /* gribapi.py grib_multi_support_on/off (440-458), grib_set_debug (2466):
     * plain context calls, no error return. */
    grib_multi_support_on(c);
    grib_multi_support_off(c);
    grib_context_set_debug(c, 0);

    /* codes_bufr_multi_element_constant_arrays_on/off (2520-2539). */
    codes_bufr_multi_element_constant_arrays_on(c);
    codes_bufr_multi_element_constant_arrays_off(c);

    /* codes_new_from_samples (1046, GRIB branch) -> grib_handle_new_from_samples. */
    codes_handle* h = codes_handle_new_from_samples(c, "regular_ll_sfc_grib2");
    CHECK(h != NULL);

    /* grib_get (1998) dispatches on codes_get_native_type: string/long/double.
     * Observed native types for this sample: centre=3 (string), Ni=1 (long),
     * missingValue=1 (long), values=2 (double). */
    int type = 0;
    CHECK_ERR(codes_get_native_type(h, "centre", &type));
    CHECK(type == GRIB_TYPE_STRING);
    CHECK_ERR(codes_get_native_type(h, "Ni", &type));
    CHECK(type == GRIB_TYPE_LONG);
    CHECK_ERR(codes_get_native_type(h, "missingValue", &type));
    CHECK(type == GRIB_TYPE_LONG);
    CHECK_ERR(codes_get_native_type(h, "values", &type));
    CHECK(type == GRIB_TYPE_DOUBLE);
    /* Undefined key -> CODES_NOT_FOUND (binding raises KeyValueNotFoundError). */
    CHECK(codes_get_native_type(h, "no_such_key_anywhere", &type) == CODES_NOT_FOUND);

    /* grib_get_string_length (632): grib_get_length returns the buffer size needed
     * (1025 for "centre"); grib_get_string writes strlen+1 into *length on output. */
    size_t len = 0;
    CHECK_ERR(grib_get_length(h, "centre", &len));
    CHECK(len >= strlen("ecmf") + 1);
    char buf[1025];
    len = sizeof(buf);
    CHECK_ERR(grib_get_string(h, "centre", buf, &len));
    CHECK(strcmp(buf, "ecmf") == 0);
    CHECK(len == strlen("ecmf") + 1);

    /* grib_get_size (614): 1 for scalars, numberOfDataPoints for "values". */
    size_t size = 0;
    CHECK_ERR(grib_get_size(h, "centre", &size));
    CHECK(size == 1);
    CHECK_ERR(grib_get_size(h, "values", &size));
    CHECK(size == 496);
    CHECK(codes_get_size(h, "localTablesVersionNumber", &size) == CODES_NOT_FOUND);

    /* grib_get with ktype=int / ktype=float: grib_get_long / grib_get_double. */
    long lval = 0;
    CHECK_ERR(codes_get_long(h, "Ni", &lval));
    CHECK(lval == 16);
    CHECK_ERR(codes_get_long(h, "missingValue", &lval));
    CHECK(lval == 9999);
    double dval = 0;
    CHECK_ERR(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &dval));
    CHECK(fabs(dval - 60.0) < 1e-6);
    CHECK_ERR(codes_get_double(h, "longitudeOfLastGridPointInDegrees", &dval));
    CHECK(fabs(dval - 30.0) < 1e-6);
    /* Undefined key -> CODES_NOT_FOUND; message text must be available. */
    CHECK(codes_get_long(h, "no_such_key_anywhere", &lval) == CODES_NOT_FOUND);
    CHECK(codes_get_error_message(CODES_NOT_FOUND) != NULL);

    /* grib_is_missing (1799) / grib_is_defined (1820).
     * localTablesVersionNumber is absent from this sample:
     * C returns retval=1 with err=CODES_NOT_FOUND (binding raises KeyValueNotFoundError);
     * defined keys return retval=0, err=0. */
    int missing = -1, err = -1;
    err = 0;
    missing = codes_is_missing(h, "localTablesVersionNumber", &err);
    CHECK(missing == 1 && err == CODES_NOT_FOUND);
    missing = -1;
    missing = codes_is_missing(h, "centre", &err);
    CHECK(missing == 0 && err == 0);
    CHECK(codes_is_defined(h, "localTablesVersionNumber") == 0);
    CHECK(codes_is_defined(h, "centre") == 1);

    /* grib_set_long/grib_set_double/grib_set_string (1000/1025/511) round trips. */
    CHECK_ERR(codes_set_long(h, "date", 20200101));
    CHECK_ERR(codes_get_long(h, "date", &lval));
    CHECK(lval == 20200101);
    CHECK_ERR(codes_set_long(h, "step", 12));
    CHECK_ERR(codes_get_long(h, "step", &lval));
    CHECK(lval == 12);
    CHECK_ERR(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 55.5));
    CHECK_ERR(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &dval));
    CHECK(fabs(dval - 55.5) < 1e-6);
    CHECK_ERR(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 60.0)); /* restore */
    CHECK_ERR(codes_set_string(h, "stepType", "max", &(len = strlen("max"))));
    len = sizeof(buf);
    CHECK_ERR(grib_get_string(h, "stepType", buf, &len));
    CHECK(strcmp(buf, "max") == 0);
    /* grib_set_string passes the length of the encoded string (gribapi.py 522) */
    {
        const char* s = "instant";
        size_t slen = strlen(s);
        CHECK_ERR(codes_set_string(h, "stepType", s, &slen));
    }

    /* --- data values (grib_get_values/grib_set_values, gribapi.py 2076/2126) --- */
    {
        /* Set integer-valued data: values[i] = i, then read back as double
         * and float arrays (grib_get_array with ktype float32/float64). */
        double vals[496];
        for (size_t i = 0; i < 496; ++i)
            vals[i] = (double)i;
        CHECK_ERR(grib_set_double_array(h, "values", vals, 496));

        size_t n = 496;
        double dvals[496];
        CHECK_ERR(grib_get_double_array(h, "values", dvals, &n));
        CHECK(n == 496);
        for (size_t i = 0; i < 496; ++i)
            CHECK(dvals[i] == (double)i);

        /* grib_get_float_array: float32 path (ktype numpy.float32).
         * Values below are exactly representable in float. */
        for (size_t i = 0; i < 496; ++i)
            vals[i] = 0.5 * (double)i - 100.0;
        CHECK_ERR(grib_set_double_array(h, "values", vals, 496));
        float fvals[496];
        n = 496;
        CHECK_ERR(grib_get_float_array(h, "values", fvals, &n));
        CHECK(n == 496);
        for (size_t i = 0; i < 496; ++i)
            CHECK((double)fvals[i] == 0.5 * (double)i - 100.0);

        /* Too-small buffer -> CODES_ARRAY_TOO_SMALL (binding WrongArraySize paths). */
        n = 10;
        double small[10];
        CHECK(grib_get_double_array(h, "values", small, &n) == CODES_ARRAY_TOO_SMALL);

        /* grib_get_double_element / grib_get_double_elements (1675/1694). */
        double elem = 0;
        CHECK_ERR(grib_get_double_element(h, "values", 5, &elem));
        CHECK(elem == vals[5]);
        int idxs[3] = { 0, 5, 495 };
        double elems[3];
        CHECK_ERR(grib_get_double_elements(h, "values", idxs, 3, elems));
        CHECK(elems[0] == vals[0] && elems[1] == vals[5] && elems[2] == vals[495]);
    }

    /* grib_get_string_array (1266): the strings of an array key; the library
     * allocates them, the caller frees them. stepTypeInternal is a 2-element
     * string array in this sample. */
    {
        size_t slen = 0;
        CHECK_ERR(grib_get_length(h, "stepTypeInternal", &slen));
        CHECK(slen >= 2);
        size_t scount = 2;
        char* sarr[2] = { NULL, NULL };
        CHECK_ERR(grib_get_string_array(h, "stepTypeInternal", sarr, &scount));
        CHECK(scount == 2);
        CHECK_STR(sarr[0], "instant");
        CHECK_STR(sarr[1], "instant");
        for (int i = 0; i < 2; ++i)
            free(sarr[i]);
    }

    /* grib_set_key_vals (1752): parse_keyval_string with a zero-initialised
     * grib_values array (cffi zero-initialises), then grib_set_values. */
    {
        grib_values kv[64];
        memset(kv, 0, sizeof(kv));
        int count = 64;
        char kvstr[] = "date=20200102,step=6,missingValue=8888";
        CHECK_ERR(parse_keyval_string(NULL, kvstr, 1, GRIB_TYPE_UNDEFINED, kv, &count));
        CHECK(count == 3);
        CHECK(strcmp(kv[0].name, "date") == 0);
        CHECK(kv[0].type == GRIB_TYPE_LONG && kv[0].long_value == 20200102);
        CHECK(strcmp(kv[1].name, "step") == 0 && kv[1].long_value == 6);
        CHECK(strcmp(kv[2].name, "missingValue") == 0 && kv[2].long_value == 8888);
        CHECK_ERR(grib_set_values(h, kv, count));
        for (int i = 0; i < count; ++i)
            free((void*)kv[i].name); /* allocated by parse_keyval_string */
        long l = 0;
        CHECK_ERR(codes_get_long(h, "date", &l));
        CHECK(l == 20200102);
        CHECK_ERR(codes_get_long(h, "missingValue", &l));
        CHECK(l == 8888);
    }

    /* --- messages, files, clone (gribapi.py 545, 1152, 1643-1673, 2417-2434) --- */
    {
        const char* fname = "eccodes_python_two.grib";
        FILE* f = fopen(fname, "wb");
        CHECK(f != NULL);

        /* grib_write: grib_get_message then fwrite. */
        const void* msg = NULL;
        size_t msg_len = 0;
        CHECK_ERR(codes_get_message(h, &msg, &msg_len));
        CHECK(msg != NULL && msg_len > 0);
        /* Layout is fixed for this sample + the values set above. */
        CHECK(msg_len >= 100);
        CHECK(((const char*)msg)[0] == 'G' && ((const char*)msg)[1] == 'R');
        CHECK_ERR(write_msg(h, f));

        /* grib_get_message_size / grib_get_message_offset agree with the message. */
        size_t msize = 0;
        CHECK_ERR(codes_get_message_size(h, &msize));
        CHECK(msize == msg_len);
        long moff = -1;
        CHECK_ERR(codes_get_message_offset(h, &moff));
        CHECK(moff == 0);

        /* grib_clone (1152): copies are independent. */
        codes_handle* hc = codes_handle_clone(h);
        CHECK(hc != NULL);
        CHECK_ERR(codes_set_long(hc, "date", 19991231));
        long l1 = 0, l2 = 0;
        CHECK_ERR(codes_get_long(hc, "date", &l1));
        CHECK_ERR(codes_get_long(h, "date", &l2));
        CHECK(l1 == 19991231 && l2 == 20200102);
        CHECK_ERR(write_msg(hc, f));
        codes_handle_delete(hc);

        fclose(f);

        /* grib_count_in_file (424). */
        f = fopen(fname, "rb");
        CHECK(f != NULL);
        int nmsg = -1;
        CHECK_ERR(codes_count_in_file(c, f, &nmsg));
        CHECK(nmsg == 2);

        /* grib_new_from_file loop: EOF -> NULL handle, err 0; the binding
         * returns None (gribapi.py 415-421). */
        long offsets[2];
        size_t sizes[2];
        size_t k = 0;
        for (;;) {
            int ferr = 0;
            codes_handle* hm = codes_handle_new_from_file(c, f, PRODUCT_GRIB, &ferr);
            if (!hm) {
                CHECK_ERR(ferr);
                break;
            }
            CHECK_ERR(ferr);
            CHECK(k < 2);
            /* grib_get_message_offset: offset of the message within the file. */
            CHECK_ERR(codes_get_message_offset(hm, &moff));
            offsets[k] = moff;
            CHECK_ERR(codes_get_message_size(hm, &msize));
            sizes[k] = msize;
            ++k;
            long step = 0;
            CHECK_ERR(codes_get_long(hm, "step", &step));
            CHECK(step == 6); /* h and clone both carry step=6 from set_key_vals */
            long date = 0;
            CHECK_ERR(codes_get_long(hm, "date", &date));
            CHECK(date == (k == 1 ? 20200102 : 19991231));
            codes_handle_delete(hm);
        }
        fclose(f);
        CHECK(k == 2);
        /* offset of the 2nd message == size of the 1st message */
        CHECK(offsets[0] == 0 && offsets[1] == (long)sizes[0]);

        /* grib_new_from_message (2417): grib_handle_new_from_message_copy.
         * Also PRODUCT_ANY (any_new_from_file, gribapi.py 326). */
        FILE* fa = fopen(fname, "rb");
        CHECK(fa != NULL);
        char* mbuf = (char*)malloc(sizes[0]);
        CHECK(mbuf != NULL);
        size_t mread = fread(mbuf, 1, sizes[0], fa);
        CHECK(mread == sizes[0]);
        fclose(fa);
        codes_handle* hm = codes_handle_new_from_message_copy(c, mbuf, mread);
        CHECK(hm != NULL);
        CHECK_ERR(codes_get_long(hm, "step", &l1));
        CHECK(l1 == 6);
        codes_handle_delete(hm);
        free(mbuf);

        /* Any-product read via codes_handle_new_from_file(..., PRODUCT_ANY, ...). */
        f = fopen(fname, "rb");
        CHECK(f != NULL);
        int aerr = 0;
        hm = codes_handle_new_from_file(c, f, PRODUCT_ANY, &aerr);
        CHECK_ERR(aerr);
        CHECK(hm != NULL);
        codes_handle_delete(hm);
        fclose(f);

        CHECK(remove(fname) == 0);
    }

    /* --- geography: iterator, get_data, nearest, gaussian latitudes --- */
    {
        /* Reset the values to the plain 0..495 ramp for the index checks below. */
        double vals[496];
        for (size_t i = 0; i < 496; ++i)
            vals[i] = (double)i;
        CHECK_ERR(grib_set_double_array(h, "values", vals, 496));

        /* grib_iterator_new/next/delete (gribapi.py 739-795): walk all grid points;
         * regular_ll 16x31 grid: lat = 60 - 2*row, lon = 2*col. */
        int ierr = 0;
        grib_iterator* it = grib_iterator_new(h, 0, &ierr);
        CHECK_ERR(ierr);
        CHECK(it != NULL);
        double lat = 0, lon = 0, val = 0;
        size_t count = 0;
        while (grib_iterator_next(it, &lat, &lon, &val)) {
            size_t row = count / 16, col = count % 16;
            CHECK(fabs(lat - (60.0 - 2.0 * (double)row)) < 1e-6);
            CHECK(fabs(lon - (2.0 * (double)col)) < 1e-6);
            CHECK(val == vals[count]);
            ++count;
        }
        CHECK(count == 496);
        CHECK_ERR(grib_iterator_delete(it));

        /* grib_get_data (2104) -> grib_get_data(h,lats,lons,values): same geometry. */
        double lats[496], lons[496], gvals[496];
        CHECK_ERR(grib_get_data(h, lats, lons, gvals));
        CHECK(fabs(lats[0] - 60.0) < 1e-6 && fabs(lons[0] - 0.0) < 1e-6);
        CHECK(fabs(lats[495] - 0.0) < 1e-6 && fabs(lons[495] - 30.0) < 1e-6);
        CHECK(gvals[5] == vals[5]);

        /* grib_find_nearest with npoints=4 (1833): grib_nearest_new/find/delete.
         * Point (50,10): nearest grid point is row 5, col 6 -> index 86. */
        grib_nearest* nr = NULL;
        int nerr = -1;
        nr = grib_nearest_new(h, &nerr);
        CHECK_ERR(nerr);
        CHECK(nr != NULL);
        double olats[4], olons[4], ovals[4], odist[4];
        int oidx[4];
        size_t olen = 4;
        CHECK_ERR(grib_nearest_find(nr, h, 50.0, 10.0, 0, olats, olons, ovals, odist, oidx, &olen));
        CHECK(olen == 4);
        CHECK(oidx[0] == 86);
        CHECK(ovals[0] == vals[86]);
        CHECK(odist[0] >= 0.0);
        CHECK(fabs(olats[0] - 50.0) < 1e-6);
        CHECK(fabs(olons[0] - 12.0) < 1e-6);
        CHECK_ERR(grib_nearest_delete(nr));

        /* grib_find_nearest with npoints=1 and grib_find_nearest_multiple (1918):
         * both go through grib_nearest_find_multiple. */
        double m_inlats[2] = { 50.0, 10.0 };
        double m_inlons[2] = { 10.0, 20.0 };
        double m_olats[2], m_olons[2], m_ovals[2], m_odist[2];
        int m_oidx[2];
        CHECK_ERR(grib_nearest_find_multiple(h, 0, m_inlats, m_inlons, 2,
                                             m_olats, m_olons, m_ovals, m_odist, m_oidx));
        CHECK(m_oidx[0] == 85);  /* (50,10) is an exact grid point: row 5, col 5 */
        CHECK(m_oidx[1] == 410); /* (10,20) is an exact grid point: row 25, col 10 */
        CHECK(m_ovals[0] == vals[85] && m_ovals[1] == vals[410]);
        CHECK(fabs(m_olats[0] - 50.0) < 1e-6 && fabs(m_olons[0] - 10.0) < 1e-6);

        /* codes_get_gaussian_latitudes (2367): 2*order values, symmetric. */
        double glats[64];
        CHECK_ERR(grib_get_gaussian_latitudes(32, glats));
        CHECK(fabs(glats[0] - 87.8638) < 1e-3);
        CHECK(fabs(glats[0] + glats[63]) < 1e-6);
    }

    /* --- keys iterators (gribapi.py 796-883 and codes_bufr_keys_iterator 884-965) --- */
    {
        /* Default iterator: walk all keys, rewind, walk again (871). */
        grib_keys_iterator* ki = grib_keys_iterator_new(h, 0, NULL);
        CHECK(ki != NULL);
        size_t count1 = 0, count2 = 0;
        char first_name[64] = { 0 };
        while (grib_keys_iterator_next(ki)) {
            const char* name = grib_keys_iterator_get_name(ki);
            CHECK(name != NULL);
            if (count1 == 0) snprintf(first_name, sizeof(first_name), "%s", name);
            ++count1;
        }
        CHECK(count1 > 0);
        CHECK_ERR(grib_keys_iterator_rewind(ki));
        while (grib_keys_iterator_next(ki))
            ++count2;
        CHECK(count1 == count2);
        grib_keys_iterator_delete(ki);

        /* Namespaces used by the high-level API ("time", "mars", ...). */
        ki = grib_keys_iterator_new(h, 0, "time");
        CHECK(ki != NULL);
        int have_date = 0, have_step = 0;
        while (grib_keys_iterator_next(ki)) {
            const char* name = grib_keys_iterator_get_name(ki);
            if (strcmp(name, "dataDate") == 0) have_date = 1;
            if (strcmp(name, "stepRange") == 0) have_step = 1;
        }
        CHECK(have_date && have_step);
        grib_keys_iterator_delete(ki);

        ki = grib_keys_iterator_new(h, 0, "mars");
        CHECK(ki != NULL);
        int have_levtype = 0, have_param = 0;
        while (grib_keys_iterator_next(ki)) {
            const char* name = grib_keys_iterator_get_name(ki);
            if (strcmp(name, "levtype") == 0) have_levtype = 1;
            if (strcmp(name, "param") == 0) have_param = 1;
        }
        CHECK(have_levtype && have_param);
        grib_keys_iterator_delete(ki);

        /* grib_skip_* wrappers (648-738): grib_keys_iterator_set_flags ORs the
         * skip flags; the binding sets flags once and iterates a single pass. */
        ki = grib_keys_iterator_new(h, 0, NULL);
        CHECK(ki != NULL);
        CHECK_ERR(grib_keys_iterator_set_flags(ki, GRIB_KEYS_ITERATOR_SKIP_READ_ONLY |
                                                       GRIB_KEYS_ITERATOR_SKIP_COMPUTED |
                                                       GRIB_KEYS_ITERATOR_SKIP_DUPLICATES));
        size_t fcount1 = 0;
        while (grib_keys_iterator_next(ki))
            ++fcount1;
        CHECK(fcount1 > 0);
        CHECK(fcount1 <= count1); /* skipping can only reduce the count */
        grib_keys_iterator_delete(ki);

        /* The same filter given at construction time gives the same count */
        ki = grib_keys_iterator_new(h, GRIB_KEYS_ITERATOR_SKIP_READ_ONLY | GRIB_KEYS_ITERATOR_SKIP_COMPUTED | GRIB_KEYS_ITERATOR_SKIP_DUPLICATES, NULL);
        CHECK(ki != NULL);
        size_t fcount2 = 0;
        while (grib_keys_iterator_next(ki))
            ++fcount2;
        CHECK(fcount2 == fcount1);
        grib_keys_iterator_delete(ki);
    }

    /* --- index (gribapi.py 1401-2300) --- */
    {
        const char* ifname = "eccodes_python_idx.grib";
        FILE* f = fopen(ifname, "wb");
        CHECK(f != NULL);
        codes_handle* h2 = codes_handle_clone(h);
        CHECK(h2 != NULL);
        CHECK_ERR(codes_set_long(h2, "step", 12));
        CHECK_ERR(write_msg(h, f));  /* step=6  (set via set_key_vals above) */
        CHECK_ERR(write_msg(h2, f)); /* step=12 */
        codes_handle_delete(h2);
        fclose(f);

        int ierr = -1;
        grib_index* ix = grib_index_new_from_file(c, ifname, "shortName,step", &ierr);
        CHECK_ERR(ierr);
        CHECK(ix != NULL);

        /* grib_index_get_size: number of distinct values of the key. */
        size_t dsize = 0;
        CHECK_ERR(grib_index_get_size(ix, "step", &dsize));
        CHECK(dsize == 2);
        CHECK_ERR(grib_index_get_size(ix, "shortName", &dsize));
        CHECK(dsize == 1);

        /* grib_index_get_long/get_string: the distinct values (sorted). */
        long lvals[4];
        size_t lsize = 4;
        CHECK_ERR(grib_index_get_long(ix, "step", lvals, &lsize));
        CHECK(lsize == 2 && lvals[0] == 6 && lvals[1] == 12);
        char* svals[4];
        size_t ssize = 4;
        CHECK_ERR(grib_index_get_string(ix, "shortName", svals, &ssize));
        CHECK(ssize == 1);
        CHECK(strcmp(svals[0], "t") == 0);
        for (size_t i = 0; i < ssize; ++i)
            free(svals[i]);

        /* grib_index_select_long + grib_handle_new_from_index (1614).
         * All index keys must be selected before creating a handle. */
        CHECK_ERR(grib_index_select_long(ix, "step", 12));
        CHECK_ERR(grib_index_select_string(ix, "shortName", (char*)"t"));
        ierr = -1;
        codes_handle* hs = grib_handle_new_from_index(ix, &ierr);
        CHECK_ERR(ierr);
        CHECK(hs != NULL);
        long lv = 0;
        CHECK_ERR(codes_get_long(hs, "step", &lv));
        CHECK(lv == 12);
        codes_handle_delete(hs);

        /* grib_index_write / grib_index_read (2268/2285). */
        CHECK_ERR(grib_index_write(ix, "eccodes_python_idx.idx"));
        grib_index_delete(ix); /* void return (gribapi.py grib_index_release) */
        ierr = -1;
        ix = grib_index_read(c, "eccodes_python_idx.idx", &ierr);
        CHECK_ERR(ierr);
        CHECK(ix != NULL);
        dsize = 0;
        CHECK_ERR(grib_index_get_size(ix, "step", &dsize));
        CHECK(dsize == 2);
        grib_index_delete(ix);

        CHECK(remove(ifname) == 0);
        CHECK(remove("eccodes_python_idx.idx") == 0);
    }

    /* --- multi-field messages (gribapi.py grib_multi_write 561, grib_multi_new 1355) --- */
    {
        codes_handle* h2 = codes_handle_clone(h);
        CHECK(h2 != NULL);
        CHECK_ERR(codes_set_long(h2, "step", 12));
        grib_multi_handle* mh = grib_multi_handle_new(c);
        CHECK(mh != NULL);
        CHECK_ERR(grib_multi_handle_append(h, 0, mh));
        CHECK_ERR(grib_multi_handle_append(h2, 0, mh));
        FILE* f = fopen("eccodes_python_multi.grib", "wb");
        CHECK(f != NULL);
        CHECK_ERR(grib_multi_handle_write(mh, f));
        fclose(f);
        grib_multi_handle_delete(mh);
        codes_handle_delete(h2);

        int nmsg = -1;
        f = fopen("eccodes_python_multi.grib", "rb");
        CHECK(f != NULL);
        CHECK_ERR(codes_count_in_file(c, f, &nmsg));
        CHECK(nmsg == 2);
        int ferr = 0;
        codes_handle* hr = codes_handle_new_from_file(c, f, PRODUCT_GRIB, &ferr);
        CHECK_ERR(ferr);
        CHECK(hr != NULL);
        long lv = 0;
        CHECK_ERR(codes_get_long(hr, "step", &lv));
        CHECK(lv == 6); /* h carries step=6 from set_key_vals */
        codes_handle_delete(hr);
        hr = codes_handle_new_from_file(c, f, PRODUCT_GRIB, &ferr);
        CHECK_ERR(ferr);
        CHECK(hr != NULL);
        CHECK_ERR(codes_get_long(hr, "step", &lv));
        CHECK(lv == 12);
        codes_handle_delete(hr);
        fclose(f);
        CHECK(remove("eccodes_python_multi.grib") == 0);
    }

    /* --- BUFR (codes_bufr_new_from_samples 1092, codes_bufr_copy_data 1132,
     *     codes_bufr_key_is_header 2602, codes_bufr_keys_iterator 884-965) --- */
    {
        codes_handle* bh = codes_bufr_handle_new_from_samples(c, "BUFR4");
        CHECK(bh != NULL);
        long lv = 0;
        CHECK_ERR(codes_set_long(bh, "typicalYear", 2020));
        CHECK_ERR(codes_get_long(bh, "typicalYear", &lv));
        CHECK(lv == 2020);

        /* BUFR keys iterator: header keys of a bufr4 sample. */
        bufr_keys_iterator* bki = codes_bufr_keys_iterator_new(bh, 0);
        CHECK(bki != NULL);
        int have_mtn = 0, have_dd = 0;
        while (codes_bufr_keys_iterator_next(bki)) {
            const char* name = codes_bufr_keys_iterator_get_name(bki);
            CHECK(name != NULL);
            if (strcmp(name, "masterTableNumber") == 0) have_mtn = 1;
            if (strcmp(name, "dataCategory") == 0) have_dd = 1;
        }
        CHECK(have_mtn && have_dd);
        CHECK_ERR(codes_bufr_keys_iterator_rewind(bki));
        size_t bcount = 0;
        while (codes_bufr_keys_iterator_next(bki))
            ++bcount;
        CHECK(bcount > 0);
        codes_bufr_keys_iterator_delete(bki);

        /* codes_bufr_key_is_header (2602). */
        int berr = -1;
        CHECK(codes_bufr_key_is_header(bh, "typicalYear", &berr) == 1);
        CHECK_ERR(berr);

        /* codes_bufr_copy_data (1132): copy the (empty) data section. */
        codes_handle* bh2 = codes_bufr_handle_new_from_samples(c, "BUFR4");
        CHECK(bh2 != NULL);
        CHECK_ERR(codes_bufr_copy_data(bh, bh2));
        codes_handle_delete(bh2);

        /* Long-array path (binding grib_set_long_array/grib_get_long_array,
         * ECC-1113): unexpandedDescriptors is a long array in this sample:
         * size 1, value 307080. Round trip through set/get must be stable. */
        size_t un = 0;
        CHECK_ERR(codes_get_size(bh, "unexpandedDescriptors", &un));
        CHECK(un == 1);
        long ud[1] = { 0 };
        size_t uk = 1;
        CHECK_ERR(grib_get_long_array(bh, "unexpandedDescriptors", ud, &uk));
        CHECK(uk == 1 && ud[0] == 307080);
        long udset[1] = { 307080 };
        CHECK_ERR(grib_set_long_array(bh, "unexpandedDescriptors", udset, 1));
        ud[0] = 0;
        uk = 1;
        CHECK_ERR(grib_get_long_array(bh, "unexpandedDescriptors", ud, &uk));
        CHECK(uk == 1 && ud[0] == 307080);

        codes_handle_delete(bh);
    }

    /* grib_get_array(msgid, "values", ktype=int) -> grib_get_long_array of the
     * packed "values" key (gribapi.py 1329): the values truncated to integers */
    {
        double vals[496];
        for (size_t i = 0; i < 496; ++i)
            vals[i] = 0.75 * (double)i - 100.0;  // exactly representable with 24 bits
        CHECK_ERR(grib_set_double_array(h, "values", vals, 496));
        double back[496];
        size_t n = 496;
        CHECK_ERR(grib_get_double_array(h, "values", back, &n));
        long larr[496];
        n = 496;
        CHECK_ERR(grib_get_long_array(h, "values", larr, &n));
        CHECK_EQ(n, 496);
        for (size_t i = 0; i < 496; ++i)
            CHECK_EQ(larr[i], (long)back[i]);
    }

    codes_handle_delete(h);
    return 0;
}
