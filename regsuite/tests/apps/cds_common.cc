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
 * Repository: cds-common (https://github.com/ecmwf/cds-common)
 *
 * Replicates cds_common/message_iterators.py, the GRIB reading layer used by
 * every CADS/CDS adaptor (used from cads-adaptors as well):
 *
 * - _grib_file_iterator(): codes_grib_new_from_file() loop until None, releasing
 *     each handle (codes_release).
 * - grib_bytes_iterator(): for a whole response held in memory it calls
 *     codes_new_from_message(data[offset:]), reads the message length with
 *     codes_get(msg,'totalLength') (WrongLengthError if <= 0) and advances the
 *     offset by that length. The comment there states that codes_new_from_message
 *     does NOT check for a truncated message ("MARS currently relies on using
 *     this function to read truncated messages"), so the iterator checks the end
 *     of message explicitly with codes_get(msg,'7777') == '7777'
 *     (WrongLengthError "Malformed end of message" otherwise).
 * - FieldSet.add_file()/get_message(): remembers fileobj.tell() after every
 *     message and later seeks (fileobj.seek(pos)) back to any message to
 *     re-read it with codes_grib_new_from_file(): random access to the fields
 *     of a file, used by grib_file_ordered_iterator().
 *
 * The input file is created in the scratch directory from a sample so that the
 * number of messages and their content are under the test's control.
 */

#include <stdlib.h>

#include "apps_test.h"

#define NMSG 3

/* build a file with NMSG messages (same grid, different dataDate) from a sample */
static int make_file(const char* path)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    if (!h) return 1;
    FILE* fout = fopen(path, "wb");
    if (!fout) return 1;
    for (int i = 0; i < NMSG; i++) {
        if (codes_set_long(h, "dataDate", 20200101 + i) != 0) return 1;
        const void* msg = NULL;
        size_t len = 0;
        if (codes_get_message(h, &msg, &len) != 0) return 1;
        if (fwrite(msg, 1, len, fout) != len) return 1;
    }
    fclose(fout);
    codes_handle_delete(h);
    return 0;
}

int main()
{
    int err = 0;
    const char* path = "cds_common.grib2";
    CHECK(make_file(path) == 0);

    /* ---- _grib_file_iterator(): read every message, record tell() positions ----
       (FieldSet.add_file(): pos = fileobj.tell() after each message) */
    FILE* f = fopen(path, "rb");
    CHECK(f != NULL);
    long offsets[NMSG + 1];
    int count = 0;
    long dates[NMSG];
    while (count < NMSG + 1) {
        long before = ftell(f);
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err); /* codes_grib_new_from_file */
        if (!h) break;                                                    /* "if msg is None: break" */
        CHECK(err == 0);
        CHECK(count < NMSG);
        long total = 0;
        CHECK(codes_get_long(h, "totalLength", &total) == 0); /* msglen in grib_bytes_iterator */
        long date = 0;
        CHECK(codes_get_long(h, "dataDate", &date) == 0);
        offsets[count] = before;
        dates[count] = date;
        codes_handle_delete(h); /* codes_release in the finally clause */
        /* fileobj.tell() after the read is the offset of the next message */
        offsets[count + 1] = ftell(f);
        CHECK(offsets[count + 1] - offsets[count] == total); /* message occupies totalLength bytes */
        count++;
    }
    CHECK(count == NMSG); /* the loop terminated on None after NMSG messages */

    /* ---- FieldSet.get_message(): seek back and re-read a message ---- */
    for (int i = NMSG - 1; i >= 0; i--) {
        CHECK(fseek(f, offsets[i], SEEK_SET) == 0);
        codes_handle* h = codes_grib_handle_new_from_file(NULL, f, &err);
        CHECK(err == 0 && h != NULL);
        long date = 0;
        CHECK(codes_get_long(h, "dataDate", &date) == 0);
        CHECK(date == dates[i]); /* random access returns the same field */
        codes_handle_delete(h);
    }
    fclose(f);

    /* ---- grib_bytes_iterator(): walk a whole in-memory response ---- */
    f = fopen(path, "rb");
    CHECK(f != NULL);
    CHECK(fseek(f, 0, SEEK_END) == 0);
    long filesize = ftell(f);
    CHECK(fseek(f, 0, SEEK_SET) == 0);
    unsigned char* data = (unsigned char*)malloc((size_t)filesize);
    CHECK(data != NULL);
    CHECK(fread(data, 1, (size_t)filesize, f) == (size_t)filesize);
    fclose(f);

    long offset = 0;
    int nmessages = 0;
    while (offset < filesize) {
        /* codes_new_from_message(data[offset:]) */
        codes_handle* h = codes_handle_new_from_message_copy(NULL, data + offset, (size_t)(filesize - offset));
        CHECK(h != NULL);
        long msglen = 0;
        CHECK(codes_get_long(h, "totalLength", &msglen) == 0);
        CHECK(msglen > 0); /* WrongLengthError 'Message length is ...' if <= 0 */
        /* explicit truncation check of the app: codes_get(msg,'7777') == '7777' */
        char sevens[8];
        size_t slen = sizeof(sevens);
        CHECK(codes_get_string(h, "7777", sevens, &slen) == 0);
        CHECK(strcmp(sevens, "7777") == 0); /* else WrongLengthError 'Malformed end of message' */
        codes_handle_delete(h);
        offset += msglen;
        nmessages++;
    }
    CHECK(offset == filesize); /* the byte stream is exactly NMSG messages */
    CHECK(nmessages == NMSG);

    /* ---- truncation detection: codes_new_from_message accepts a truncated
       message (MARS relies on it) and the app then fails on the missing '7777'.
       Replicate with the last message minus its 4-byte end marker. ---- */
    {
        size_t tlen = (size_t)(filesize - offsets[NMSG - 1] - 4); /* truncated last message */
        codes_handle* h = codes_handle_new_from_message_copy(NULL, data + offsets[NMSG - 1], tlen);
        CHECK(h != NULL); /* handle is created despite the truncation */
        long msglen = 0;
        CHECK(codes_get_long(h, "totalLength", &msglen) == 0); /* header still readable */
        CHECK(msglen > 0);
        char sevens[8];
        size_t slen = sizeof(sevens);
        int e = codes_get_string(h, "7777", sevens, &slen);
        /* grib_bytes_iterator raises WrongLengthError when this read fails */
        CHECK(e != 0);
        codes_handle_delete(h);
    }

    free(data);
    CHECK(remove(path) == 0);
    return 0;
}
