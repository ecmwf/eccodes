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
 * Replicates how ecmwf/pdbufr (the pandas BUFR reader) uses ecCodes.
 * pdbufr is pure Python on top of the eccodes bindings, which are thin wrappers
 * of the C API; each Python call site below is replicated by its C equivalent.
 *
 * Replicated call sites (paths relative to the pdbufr repo root):
 * - src/pdbufr/__main__.py:20                      eccodes.codes_get_api_version()
 * - src/pdbufr/high_level_bufr/codesfile.py        CodesFile: iterates messages with
 *                                                  eccodes.codes_new_from_file(f, PRODUCT_BUFR, ...);
 *                                                  len(file) -> eccodes.codes_count_in_file
 * - src/pdbufr/high_level_bufr/codesmessage.py     CodesMessage.get(): codes_get_size (>1 means
 *                                                  array -> codes_get_array) with native type
 *                                                  dispatch; __contains__ -> codes_is_defined;
 *                                                  size() -> codes_get_message_size;
 *                                                  dump() -> codes_get_message;
 *                                                  write() -> codes_write (the binding fwrites the
 *                                                  codes_get_message buffer; replicated here);
 *                                                  clone= -> codes_clone
 * - src/pdbufr/high_level_bufr/bufr.py             BufrMessage.unpack(): codes_set(id,"unpack",1);
 *                                                  BufrMessage.keys(): codes_bufr_keys_iterator_new/
 *                                                  next/get_name/delete; is_coord():
 *                                                  codes_get(key + "->code", int) with the rule
 *                                                  bufr_code_is_coord(code) = code <= 9999
 *                                                  (used by core/structure.py message_structure to
 *                                                  assign a level to every key)
 * - src/pdbufr/core/subset.py                      subset_info(): message["compressedData"] and
 *                                                  message["numberOfSubsets"] read before unpacking;
 *                                                  collect(): values by native type under the ranked
 *                                                  key names "#N#key"; in compressed messages the
 *                                                  values of a key that varies over the subsets form
 *                                                  an array of numberOfSubsets values (the app picks
 *                                                  value[subset_number]) while a constant key stays a
 *                                                  single value; missing values are detected as
 *                                                  value == CODES_MISSING_DOUBLE / CODES_MISSING_LONG
 *                                                  and turned into None; units are read with
 *                                                  message.get(key + "->units")
 * - src/pdbufr/core/structure.py                   make_message_uid(): edition, masterTableNumber,
 *                                                  numberOfSubsets, unexpandedDescriptors (array) and
 *                                                  the delayed replication factors read with KeyError
 *                                                  tolerance; uncompressed_subset_ranges(): the
 *                                                  positions of the "subsetNumber" keys in the
 *                                                  iteration order delimit the subsets, the keys
 *                                                  before the first one form the header
 * - src/pdbufr/readers/flat/block.py               message["skipExtraKeyAttributes"] = 1 then
 *                                                  message["unpack"] = 1; the keys and their values
 *                                                  must still be iterable/readable
 * - tests/readers/synop/test_synop_periods.py:47   f.write(eccodes.codes_get_message(mid))
 *
 * Protected aspects: the BUFR keys iterator (ranked names, order and count), the
 * unpack key, compressed and uncompressed multi-subset messages, the ->units and
 * ->code key attributes, the CODES_MISSING_LONG/CODES_MISSING_DOUBLE sentinels,
 * what is readable before unpacking, the message size and buffer, clone and write.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "apps_test.h"

/* pdbufr bufr_code_is_coord(): read the BUFR descriptor code of a key (->code attribute) */
static int read_code(codes_handle* h, const char* key, long* code)
{
    char attr[256];
    snprintf(attr, sizeof(attr), "%s->code", key);
    return codes_get_long(h, attr, code);
}

/* CodesMessage.get(): codes_get_size > 1 selects codes_get_array, otherwise a scalar
 * of the native type; returns 1 when the value is an array, 0 for a scalar */
static int get_python_style(codes_handle* h, const char* key, double* scalar, size_t* arr_len)
{
    size_t len = 0;
    int err = codes_get_size(h, key, &len);
    if (err) return err;
    *arr_len = len;
    int type = 0;
    err = codes_get_native_type(h, key, &type);
    if (err) return err;
    if (len > 1) {
        double v[256];
        size_t vl = 256;
        if (type == CODES_TYPE_STRING) return 1; /* string arrays are read through codes_get_string_array */
        err = codes_get_double_array(h, key, v, &vl);
        return err ? err : 1;
    }
    if (type == CODES_TYPE_LONG) {
        long lv = 0;
        err = codes_get_long(h, key, &lv);
        *scalar = (double)lv;
    }
    else {
        err = codes_get_double(h, key, scalar);
    }
    return err ? err : 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);
    const char* data_dir = argv[1];
    char filepath[1024];
    int err = 0;
    FILE* f = NULL;
    codes_handle* h = NULL;

    /* __main__.py: print("Found: ecCodes v%s." % eccodes.codes_get_api_version()) */
    CHECK(codes_get_api_version() > 0);

    /* ------------------------------------------------------------------
     * 1) BUFR 3, one subset: temp_101.bufr
     * ------------------------------------------------------------------ */
    snprintf(filepath, sizeof(filepath), "%s/bufr/temp_101.bufr", data_dir);
    f = fopen(filepath, "rb");
    CHECK(f != NULL);

    /* CodesFile.__len__ -> eccodes.codes_count_in_file */
    int count = 0;
    CHECK_ERR(codes_count_in_file(NULL, f, &count));
    CHECK_EQ(count, 1);

    /* CodesFile iteration -> codes_new_from_file(f, PRODUCT_BUFR, headers_only=False) */
    h = codes_handle_new_from_file(NULL, f, PRODUCT_BUFR, &err);
    CHECK(h != NULL);
    CHECK_ERR(err);

    /* subset_info() / make_message_uid() use header keys only: readers/custom.py
     * filters on them BEFORE message["unpack"] = 1 */
    long edition = 0, mtn = 0, nsub = 0, comp = -1;
    CHECK_ERR(codes_get_long(h, "edition", &edition));
    CHECK_EQ(edition, 3);
    CHECK_ERR(codes_get_long(h, "masterTableNumber", &mtn));
    CHECK_EQ(mtn, 0);
    CHECK_ERR(codes_get_long(h, "numberOfSubsets", &nsub));
    CHECK_EQ(nsub, 1);
    /* subset_info tries message["compressedData"] and falls back to False on KeyError */
    err = codes_get_long(h, "compressedData", &comp);
    CHECK(err == 0);
    CHECK_EQ(comp, 0);

    /* make_message_uid: unexpandedDescriptors is an array -> tuple(descriptors) */
    size_t uds = 0;
    CHECK_ERR(codes_get_size(h, "unexpandedDescriptors", &uds));
    CHECK_EQ(uds, 16);
    long ud[32];
    size_t udl = 32;
    CHECK_ERR(codes_get_long_array(h, "unexpandedDescriptors", ud, &udl));
    CHECK_EQ(udl, 16);
    CHECK_EQ(ud[0], 309007);
    CHECK_EQ(ud[1], 104000);

    /* make_message_uid reads the delayed replication factors with try/except KeyError:
     * before unpacking they are not defined */
    CHECK_EQ(codes_is_defined(h, "delayedDescriptorReplicationFactor"), 0);

    /* Before unpacking a data key is neither defined nor readable (the header
     * prefilter in readers/custom.py relies on the error raising a KeyError) */
    CHECK_EQ(codes_is_defined(h, "airTemperature"), 0);
    double tv = 0;
    CHECK(codes_get_double(h, "airTemperature", &tv) != 0);

    /* BufrMessage.unpack(): eccodes.codes_set(self.codes_id, "unpack", 1) */
    CHECK_ERR(codes_set_long(h, "unpack", 1));

    /* after unpacking the data key is defined (CodesMessage.__contains__) */
    CHECK_EQ(codes_is_defined(h, "airTemperature"), 1);
    CHECK_EQ(codes_is_defined(h, "delayedDescriptorReplicationFactor"), 1);
    size_t dl = 0;
    CHECK_ERR(codes_get_size(h, "delayedDescriptorReplicationFactor", &dl));
    CHECK_EQ(dl, 2);

    /* CodesMessage.get("airTemperature"): temp_101 is a TEMPPILOT message whose
     * temperature profile is delayed-replicated, so codes_get_size > 1 and the
     * binding reads codes_get_array (one value per level, profile order) */
    double scalar = 0;
    size_t arr_len = 0;
    CHECK_EQ(get_python_style(h, "airTemperature", &scalar, &arr_len), 1);
    CHECK_EQ(arr_len, 75);
    double prof[75];
    size_t pl75 = 75;
    CHECK_ERR(codes_get_double_array(h, "airTemperature", prof, &pl75));
    CHECK_CLOSE(prof[0], 272.1, 1e-9);
    CHECK_CLOSE(prof[74], 214.9, 1e-9);
    /* the first ranked occurrence carries the first value */
    CHECK_ERR(codes_get_double(h, "#1#airTemperature", &scalar));
    CHECK_CLOSE(scalar, 272.1, 1e-9);

    /* SimpleAccessor(dtype=str) reading the station identifier */
    char sbuf[64];
    size_t slen = sizeof(sbuf);
    CHECK_ERR(codes_get_string(h, "ident", sbuf, &slen));
    CHECK(strcmp(sbuf, "70219") == 0);

    /* BufrMessage.keys(): codes_bufr_keys_iterator_new/next/get_name/delete.
     * For BUFR the iteration returns the expanded key sequence: data keys are
     * ranked "#N#key" and extra key attributes ("<key>->units" style, here
     * ->percentConfidence) are part of the iteration (core/structure.py skips
     * names containing "->", pair_second_occurrences() too) */
    codes_bufr_keys_iterator* kiter = codes_bufr_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS);
    CHECK(kiter != NULL);
    int nkeys = 0;
    int has_ranked_air_temperature = 0;
    int attr_keys = 0;
    while (codes_bufr_keys_iterator_next(kiter)) {
        const char* name = codes_bufr_keys_iterator_get_name(kiter);
        CHECK(name != NULL);
        if (strcmp(name, "#1#airTemperature") == 0) has_ranked_air_temperature = 1;
        if (strstr(name, "->")) attr_keys++;
        nkeys++;
    }
    codes_bufr_keys_iterator_delete(kiter);
    /* the expanded keys are what core/structure.py filter_keys() consumes; some carry
     * "->" (data attributes like ->percentConfidence of descriptor 0 12 001), which
     * structure.py and block.py skip explicitly */
    CHECK(nkeys > 1000);
    CHECK(attr_keys > 0 && attr_keys < nkeys);
    CHECK(has_ranked_air_temperature);

    /* is_coord(): codes_get(key + "->code", int); coordinate iff code <= 9999 */
    long code = 0;
    CHECK_ERR(read_code(h, "latitude", &code));
    CHECK_EQ(code, 5001);
    CHECK(code <= 9999); /* 0 05 001 is a coordinate descriptor */
    CHECK_ERR(read_code(h, "airTemperature", &code));
    CHECK_EQ(code, 12001);
    CHECK(code > 9999); /* 0 12 001 is not */
    /* a key attribute of a non-descriptor key raises KeyError (the app maps it to False) */
    CHECK(read_code(h, "edition", &code) != 0);

    /* units: message.get(key + "->units") in core/subset.py collect() */
    slen = sizeof(sbuf);
    CHECK_ERR(codes_get_string(h, "airTemperature->units", sbuf, &slen));
    CHECK(strcmp(sbuf, "K") == 0);

    /* CodesMessage.size() and dump() */
    size_t msize = 0;
    CHECK_ERR(codes_get_message_size(h, &msize));
    const void* msg = NULL;
    size_t msglen = 0;
    CHECK_ERR(codes_get_message(h, &msg, &msglen));
    CHECK_EQ(msglen, msize);
    CHECK(msglen > 8);
    CHECK(memcmp(msg, "BUFR", 4) == 0);
    CHECK(memcmp((const char*)msg + msglen - 4, "7777", 4) == 0);

    /* CodesMessage(clone=...): codes_clone; write(): the binding fwrites the
     * codes_get_message buffer. The written message must re-read identically
     * (tests/readers/synop/test_synop_periods.py writes message buffers to a
     * temp file the same way) */
    codes_handle* clone = codes_handle_clone(h);
    CHECK(clone != NULL);
    const void* cmsg = NULL;
    size_t clen = 0;
    CHECK_ERR(codes_get_message(clone, &cmsg, &clen));
    CHECK_EQ(clen, msglen);
    CHECK(memcmp(cmsg, msg, clen) == 0);
    FILE* out = fopen("pdbufr_clone.bufr", "wb");
    CHECK(out != NULL);
    CHECK(fwrite(cmsg, 1, clen, out) == clen);
    fclose(out);
    FILE* cf = fopen("pdbufr_clone.bufr", "rb");
    codes_handle* rh = codes_handle_new_from_file(NULL, cf, PRODUCT_BUFR, &err);
    CHECK(rh != NULL);
    CHECK_ERR(codes_get_long(rh, "edition", &edition));
    CHECK_EQ(edition, 3);
    CHECK_ERR(codes_get_long(rh, "numberOfSubsets", &nsub));
    CHECK_EQ(nsub, 1);
    codes_handle_delete(rh);
    fclose(cf);
    CHECK(remove("pdbufr_clone.bufr") == 0);
    codes_handle_delete(clone);
    codes_handle_delete(h);
    fclose(f);

    /* ------------------------------------------------------------------
     * 2) BUFR 4 with 12 UNCOMPRESSED subsets: synop_multi_subset.bufr
     *    (core/subset.py uncompressed_subset_ranges and the ranked keys)
     * ------------------------------------------------------------------ */
    snprintf(filepath, sizeof(filepath), "%s/bufr/synop_multi_subset.bufr", data_dir);
    f = fopen(filepath, "rb");
    CHECK(f != NULL);
    h = codes_handle_new_from_file(NULL, f, PRODUCT_BUFR, &err);
    CHECK(h != NULL);
    CHECK_ERR(codes_get_long(h, "numberOfSubsets", &nsub));
    CHECK_EQ(nsub, 12);
    CHECK_ERR(codes_get_long(h, "compressedData", &comp));
    CHECK_EQ(comp, 0); /* is_uncompressed: subset_count = numberOfSubsets */
    CHECK_ERR(codes_set_long(h, "unpack", 1));

    /* uncompressed_subset_ranges(): 12 "subsetNumber" keys delimit the subsets and
     * the keys before the first one are the header (ending with unexpandedDescriptors) */
    kiter = codes_bufr_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS);
    int subset_number_count = 0;
    int first_subset_number_at = -1;
    int prev_was_header_end = 0;
    char prev[128];
    prev[0] = '\0';
    int idx = -1;
    while (codes_bufr_keys_iterator_next(kiter)) {
        idx++;
        const char* name = codes_bufr_keys_iterator_get_name(kiter);
        if (strcmp(name, "subsetNumber") == 0) {
            if (first_subset_number_at < 0) {
                first_subset_number_at = idx;
                prev_was_header_end = strcmp(prev, "unexpandedDescriptors") == 0;
            }
            subset_number_count++;
        }
        snprintf(prev, sizeof(prev), "%s", name);
    }
    codes_bufr_keys_iterator_delete(kiter);
    CHECK_EQ(subset_number_count, 12);
    CHECK_EQ(first_subset_number_at, 22);
    CHECK(prev_was_header_end);

    /* ranked keys: the value of one subset is read under "#N#key" as a size-1 scalar */
    scalar = 0;
    CHECK_EQ(get_python_style(h, "#1#airTemperature", &scalar, &arr_len), 0);
    CHECK_EQ(arr_len, 1);
    CHECK_CLOSE(scalar, 276.45, 1e-9);
    double t12 = 0;
    CHECK_ERR(codes_get_double(h, "#12#airTemperature", &t12));
    CHECK_CLOSE(t12, 275.45, 1e-9);
    long snl = 0;
    CHECK_ERR(codes_get_long(h, "#5#subsetNumber", &snl));
    CHECK_EQ(snl, 5);

    /* the key attributes work on ranked keys too (core/subset.py and
     * readers/synop.py read <ranked key>->units, high_level_bufr reads ->code) */
    slen = sizeof(sbuf);
    CHECK_ERR(codes_get_string(h, "#1#airTemperature->units", sbuf, &slen));
    CHECK(strcmp(sbuf, "K") == 0);
    CHECK_ERR(read_code(h, "#1#blockNumber", &code));
    CHECK_EQ(code, 1001); /* coordinate */
    CHECK_ERR(read_code(h, "#1#airTemperature", &code));
    CHECK_EQ(code, 12101); /* not a coordinate */

    /* the unranked key spans the subsets (array of one value per subset) */
    scalar = 0;
    CHECK_EQ(get_python_style(h, "year", &scalar, &arr_len), 1);
    CHECK_EQ(arr_len, 12);

    /* string array: the station identifier of every subset */
    char* names[12];
    size_t nlen = 12;
    CHECK_ERR(codes_get_string_array(h, "stationOrSiteName", names, &nlen));
    CHECK_EQ(nlen, 12);
    CHECK(strncmp(names[0], "TROMSO-HOLT", 11) == 0);
    for (size_t i = 0; i < nlen; i++)
        free(names[i]);

    /* missing values: subset.py maps value == CODES_MISSING_DOUBLE to None;
     * the surface pressure of the first subset is MISSING in this message */
    double p1 = 0;
    CHECK_ERR(codes_get_double(h, "#1#pressure", &p1));
    CHECK(p1 == CODES_MISSING_DOUBLE);

    codes_handle_delete(h);
    fclose(f);

    /* ------------------------------------------------------------------
     * 3) readers/flat/block.py: message["skipExtraKeyAttributes"] = 1 then
     *    message["unpack"] = 1: the keys iteration and the values the flat
     *    reader consumes must be identical to the path without the flag
     * ------------------------------------------------------------------ */
    snprintf(filepath, sizeof(filepath), "%s/bufr/temp_101.bufr", data_dir);
    f = fopen(filepath, "rb");
    CHECK(f != NULL);
    h = codes_handle_new_from_file(NULL, f, PRODUCT_BUFR, &err);
    CHECK(h != NULL);
    CHECK_ERR(codes_set_long(h, "skipExtraKeyAttributes", 1));
    CHECK_ERR(codes_set_long(h, "unpack", 1));
    CHECK_ERR(codes_get_double(h, "#1#airTemperature", &scalar));
    CHECK_CLOSE(scalar, 272.1, 1e-9);
    kiter = codes_bufr_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS);
    CHECK(kiter != NULL);
    int has_ranked_skip = 0;
    while (codes_bufr_keys_iterator_next(kiter)) {
        if (strcmp(codes_bufr_keys_iterator_get_name(kiter), "#1#airTemperature") == 0)
            has_ranked_skip = 1;
    }
    codes_bufr_keys_iterator_delete(kiter);
    CHECK(has_ranked_skip);
    codes_handle_delete(h);
    fclose(f);

    /* ------------------------------------------------------------------
     * 4) BUFR 4 COMPRESSED with 128 subsets: aaen_55.bufr
     *    (core/subset.py compressed path)
     * ------------------------------------------------------------------ */
    snprintf(filepath, sizeof(filepath), "%s/bufr/aaen_55.bufr", data_dir);
    f = fopen(filepath, "rb");
    CHECK(f != NULL);
    h = codes_handle_new_from_file(NULL, f, PRODUCT_BUFR, &err);
    CHECK(h != NULL);
    CHECK_ERR(codes_get_long(h, "compressedData", &comp));
    CHECK_EQ(comp, 1); /* is_compressed: subset_count = numberOfSubsets */
    CHECK_ERR(codes_get_long(h, "numberOfSubsets", &nsub));
    CHECK_EQ(nsub, 128);
    CHECK_ERR(codes_set_long(h, "unpack", 1));

    /* a key whose value varies over the subsets is returned as an array of
     * numberOfSubsets values; BufrSubsetCollector then picks value[subset_number]
     * (the C equivalent of the numpy indexing is codes_get_double_element) */
    CHECK_EQ(get_python_style(h, "#1#scanLineNumber", &scalar, &arr_len), 1);
    CHECK_EQ(arr_len, (size_t)nsub);
    double e0 = 0, e127 = 0;
    CHECK_ERR(codes_get_double_element(h, "#1#scanLineNumber", 0, &e0));
    CHECK_ERR(codes_get_double_element(h, "#1#scanLineNumber", 127, &e127));
    CHECK_CLOSE(e0, 66, 0);
    CHECK_CLOSE(e127, 70, 0);
    CHECK(e0 != e127);

    /* a key constant over all subsets stays a single value: subset.py checks
     * len(value) == subset_count before indexing, constants are used as they are */
    long year = 0;
    CHECK_ERR(codes_get_long(h, "#1#year", &year));
    CHECK_EQ(year, 2012);
    CHECK_EQ(codes_is_defined(h, "#1#year"), 1);
    size_t yl = 0;
    CHECK_ERR(codes_get_size(h, "#1#year", &yl));
    CHECK_EQ(yl, 1);

    /* units attribute of a code-table key in a compressed message */
    slen = sizeof(sbuf);
    CHECK_ERR(codes_get_string(h, "#1#satelliteIdentifier->units", sbuf, &slen));
    CHECK(strcmp(sbuf, "CODE TABLE") == 0);

    codes_handle_delete(h);
    fclose(f);

    return 0;
}
