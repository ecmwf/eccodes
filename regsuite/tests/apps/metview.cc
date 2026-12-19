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
 * Repository: https://github.com/ecmwf/metview (C++ application linking the ecCodes C API).
 *
 * Replicated call sites (paths relative to the repo root):
 *   src/libMetview/GribMetaData.cc, GribMvDump::read() and GribMetaData::getKeyList()/readMessage()
 *     - grib_handle_new_from_file() loop over the messages of a file, message counting and the
 *       per-message "offset" key (MvQGribMessageScanner::visitMessages reads it the same way)
 *     - keys iterator per namespace: grib_keys_iterator_new(gh, GRIB_KEYS_ITERATOR_ALL_KEYS, ns)
 *       with namespaces "Default" (nullptr), "geography", "ls", "mars", "parameter", "statistics",
 *       "time", "vertical", then grib_keys_iterator_next/get_name/delete
 *     - key classification via grib_get_native_type() + grib_get_size(), then scalar reads
 *       grib_get_string()/grib_get_long()/grib_get_double() and "Array (len)" for arrays
 *     - readMessage(): paramId read either as long or as string ("readIntAsString")
 *     - gribapiVersionNumber() -> grib_get_api_version()
 *   src/libMetview/MvGrid.cc
 *     - MvGridBase::valueAt(): grib_get_double_element(handle, "values", i, &val), falling back to
 *       the missing value when it fails; MvGridBase::getValues() (commented-out in the code but
 *       the array read is the standard path): grib_get_size("values") + grib_get_double_array()
 *     - MvGridUsingGribIterator: grib_iterator_new(field, 0, &err), grib_iterator_next(lat,lon,val),
 *       grib_iterator_delete; used by MvLatLonGrid::gridPoint()
 *     - MvLatLonGrid::interpolatePoint(): grib_nearest_new(), grib_nearest_find(4 points,
 *       GRIB_NEAREST_NEIGHBOUR flags), inverse-distance interpolation over the 4 neighbours with
 *       the missing-value check, grib_nearest_delete()
 *   src/libMetview/MvObsSet.cc
 *     - MvObsSet::MvObsSet(): codes_count_in_file(nullptr, fp, &n); MvObsSet::next(): the
 *       codes_handle_new_from_file(nullptr, fp, PRODUCT_BUFR, &err) loop; MvObsSet::expand():
 *       codes_set_long(h, "skipExtraKeyAttributes", 1) + codes_set_long(h, "unpack", 1)
 *     - MvObsSet::write()/writeCompressed(): codes_handle_clone + "extractSubset"/
 *       "extractSubsetList" + "doExtractSubsets" + codes_get_message + fwrite
 *   src/libMetview/MvObs.cc
 *     - MvObs::value()/intValue()/allValues(): codes_get_size() then codes_get_double() /
 *       codes_get_long() for scalars, codes_get_double_array()/codes_get_string_array() for
 *       arrays; the "#n#" rank keys for compressed data, the "/subsetNumber=k/key" filter keys
 *       for uncompressed multi-subset messages, and the CODES_MISSING_DOUBLE/LONG translation to
 *       metview's own missing values (kBufrMissingValue)
 *     - MvObs::setNextDescriptor()/descriptor_to_key(): codes_bufr_keys_iterator_new(h, 0),
 *       codes_bufr_keys_iterator_next/get_name/delete, skipping and reading "<key>->code"
 *   src/libMetview/BufrMetaData.cc
 *     - readMessageKeys(): codes_bufr_data_section_keys_iterator_new(ch) + next/get_name/delete
 *       after skipExtraKeyAttributes/unpack, rank-prefix stripping ("#1#key" -> "key")
 *     - getDataSectionValues(): codes_get_native_type + codes_get_size + codes_get_string_array /
 *       codes_get_long_array / codes_get_double_array with CODES_MISSING_* as missing values
 *   src/libMetview/MvEccBufr.cc, MvEccBufrMessage::MvEccBufrMessage(codes_handle*)
 *     - the BUFR header key set: "offset", "editionNumber", "dataCategory", "dataSubCategory",
 *       "masterTableNumber", "masterTablesVersionNumber", "localTablesVersionNumber",
 *       "bufrHeaderCentre", "bufrHeaderSubCentre", "numberOfSubsets", "compressedData",
 *       "unexpandedDescriptors" (size + long array) and "rdbType" (centre 98 only)
 *
 * Aspects protected: the keys-iterator namespaces and their key names/types, scalar vs array
 * reads, the "values" element access, the grid-point iterator and nearest-neighbour results,
 * BUFR header keys, subset extraction (single and list) and the message round-trip, the rank
 * and /subsetNumber= key syntaxes and the missing-value conventions.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "apps_test.h"

static int test_grib_keys(const char* data_dir)
{
    /* Part 2 - GribMvDump::read / GribMetaData::getKeyList: keys iterator over namespaces */

    const char* gfile = "regular_latlon_surface.grib2";
    char path[4096];
    snprintf(path, sizeof(path), "%s/%s", data_dir, gfile);
    FILE* gf = fopen(path, "rb");
    CHECK(gf != NULL);

    int gerr = 0;
    long msgCount = 0;
    grib_handle* gh = NULL;
    /* GribMetaData::readMessages()/MvQGribMessageScanner::visitMessages(): loop with
     * grib_handle_new_from_file(0, fp, &err) until EOF (err != 0) */
    while ((gh = grib_handle_new_from_file(0, gf, &gerr)) != NULL || gerr != CODES_SUCCESS) {
        CHECK(gh != NULL);
        msgCount++;
        /* MvQGribMessageScanner::visitMessages(): codes_get_long(ch, "offset") per message */
        long off = -1;
        CHECK(codes_get_long(gh, "offset", &off) == CODES_SUCCESS);
        grib_handle_delete(gh);
    }
    fclose(gf);
    CHECK(msgCount == 1); /* regular_latlon_surface.grib2 holds exactly one message */

    gf = fopen(path, "rb");
    CHECK(gf != NULL);
    gerr = 0;
    gh = grib_handle_new_from_file(0, gf, &gerr);
    CHECK(gh != NULL && gerr == CODES_SUCCESS);
    fclose(gf);

    /* GribMetaData::gribapiVersionNumber() -> grib_get_api_version() */
    CHECK(grib_get_api_version() > 0);

    /* GribMvDump::read(): the namespace list and GRIB_KEYS_ITERATOR_ALL_KEYS */
    const char* namespaces[] = { "Default", "geography", "ls", "mars", "parameter", "statistics", "time", "vertical" };
    const int nnames = 8;
    unsigned long key_iterator_filter_flags = GRIB_KEYS_ITERATOR_ALL_KEYS;
    /* keys found while iterating (used for the concrete checks below) */
    int found_Ni = 0, found_Nj = 0, found_shortName_ls = 0, found_shortName_par = 0;
    int found_dataDate = 0, found_paramId = 0, found_units = 0;
    for (int ns = 0; ns < nnames; ns++) {
        /* "Default" means no namespace filter (nullptr) */
        grib_keys_iterator* kiter = grib_keys_iterator_new(gh, key_iterator_filter_flags,
                                                           strcmp(namespaces[ns], "Default") == 0 ? NULL : (char*)namespaces[ns]);
        CHECK(kiter != NULL);
        int nkeys = 0;
        while (grib_keys_iterator_next(kiter)) {
            const char* name = grib_keys_iterator_get_name(kiter);
            if (!name)
                continue;
            nkeys++;
            size_t len = 0;
            int keyType = CODES_TYPE_UNDEFINED;
            /* readMessage()/read(): classify with native type + size, then read scalar */
            if (grib_get_native_type(gh, name, &keyType) == CODES_SUCCESS && grib_get_size(gh, name, &len) == CODES_SUCCESS) {
                char sval[1024];
                size_t slen = sizeof(sval);
                if (keyType == CODES_TYPE_STRING || len == 1) {
                    if (grib_get_string(gh, name, sval, &slen) == CODES_SUCCESS) {
                        if (strcmp(namespaces[ns], "ls") == 0 && strcmp(name, "shortName") == 0) {
                            CHECK(strcmp(sval, "2t") == 0);
                            found_shortName_ls = 1;
                        }
                        if (strcmp(namespaces[ns], "parameter") == 0 && strcmp(name, "units") == 0) {
                            CHECK(strcmp(sval, "K") == 0);
                            found_units = 1;
                        }
                        if (strcmp(namespaces[ns], "vertical") == 0 && strcmp(name, "typeOfLevel") == 0)
                            CHECK(strcmp(sval, "heightAboveGround") == 0);
                    }
                }
                if (keyType == CODES_TYPE_LONG && len == 1) {
                    long lval = 0;
                    if (grib_get_long(gh, name, &lval) == CODES_SUCCESS) {
                        if (strcmp(namespaces[ns], "geography") == 0 && strcmp(name, "Ni") == 0) {
                            CHECK(lval == 16);
                            found_Ni = 1;
                        }
                        if (strcmp(namespaces[ns], "geography") == 0 && strcmp(name, "Nj") == 0) {
                            CHECK(lval == 31);
                            found_Nj = 1;
                        }
                        if (strcmp(namespaces[ns], "time") == 0 && strcmp(name, "dataDate") == 0) {
                            CHECK(lval == 20080206);
                            found_dataDate = 1;
                        }
                        if (strcmp(namespaces[ns], "vertical") == 0 && strcmp(name, "level") == 0)
                            CHECK(lval == 2);
                        if (strcmp(namespaces[ns], "parameter") == 0 && strcmp(name, "paramId") == 0) {
                            CHECK(lval == 167);
                            found_paramId = 1;
                        }
                        if (strcmp(namespaces[ns], "ls") == 0 && strcmp(name, "paramId") == 0)
                            CHECK(lval == 167);
                    }
                }
                if (keyType == CODES_TYPE_DOUBLE && len == 1) {
                    double dval = 0;
                    CHECK(grib_get_double(gh, name, &dval) == CODES_SUCCESS);
                }
            }
            if (strcmp(namespaces[ns], "parameter") == 0 && strcmp(name, "shortName") == 0)
                found_shortName_par = 1;
        }
        grib_keys_iterator_delete(kiter);
        /* each namespace must yield keys, even "statistics" on this field */
        CHECK(nkeys > 0);
    }
    CHECK(found_Ni && found_Nj && found_shortName_ls && found_shortName_par);
    CHECK(found_dataDate && found_paramId && found_units);

    /* readMessage(): paramId read as string (readIntAsString variant) */
    {
        char sval[64];
        size_t slen = sizeof(sval);
        CHECK(grib_get_string(gh, "paramId", sval, &slen) == CODES_SUCCESS);
        CHECK(strcmp(sval, "167") == 0);
        slen = sizeof(sval); /* readMessage() resets vlen = MAX_VAL_LEN before each call */
        CHECK(grib_get_string(gh, "centre", sval, &slen) == CODES_SUCCESS);
        CHECK(strcmp(sval, "ecmf") == 0);
        long ed = 0;
        CHECK(grib_get_long(gh, "editionNumber", &ed) == CODES_SUCCESS);
        CHECK(ed == 2);
    }
    grib_handle_delete(gh);
    return 0;
}

static int test_grib_data(const char* data_dir)
{
    FILE* gf = NULL;
    int gerr = 0;
    char path[4096];
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", data_dir);
    /* Part 3 - MvGridBase/MvLatLonGrid: values array, element access, iterator, nearest */

    {
        gf = fopen(path, "rb");
        CHECK(gf != NULL);
        gerr = 0;
        grib_handle* gd = grib_handle_new_from_file(0, gf, &gerr);
        CHECK(gd != NULL && gerr == CODES_SUCCESS);
        fclose(gf);

        size_t nvals = 0;
        /* MvGridBase::getValues(): grib_get_size(handle, "values", &len) */
        CHECK(grib_get_size(gd, "values", &nvals) == CODES_SUCCESS);
        CHECK(nvals == 496); /* Ni=16 x Nj=31 */
        double* values = (double*)malloc(nvals * sizeof(double));
        CHECK(values != NULL);
        size_t nread = nvals;
        /* MvGridBase::getValues(): grib_get_double_array(handle, "values", values_, &len) */
        CHECK(grib_get_double_array(gd, "values", values, &nread) == CODES_SUCCESS);
        CHECK(nread == nvals);

        /* MvGridBase::valueAt(): grib_get_double_element(handle, "values", i, &val) */
        for (size_t i = 0; i < nvals; i += 31) {
            double val = 0;
            CHECK(grib_get_double_element(gd, "values", (long)i, &val) == CODES_SUCCESS);
            CHECK_CLOSE(val, values[i], 1e-9);
        }

        /* MvGridUsingGribIterator: grib_iterator_new(handle, 0, &err) */
        gerr = 0;
        grib_iterator* iter = grib_iterator_new(gd, 0, &gerr);
        CHECK(gerr == GRIB_SUCCESS && iter != NULL);
        double lat = 0, lon = 0, val = 0;
        size_t npts = 0;
        double latmin = 999, latmax = -999;
        /* advance() loops grib_iterator_next(iter, &laty, &lonx, &val) */
        while (grib_iterator_next(iter, &lat, &lon, &val)) {
            CHECK(lat >= -90.0 && lat <= 90.0);
            if (lat < latmin)
                latmin = lat;
            if (lat > latmax)
                latmax = lat;
            npts++;
        }
        CHECK(npts == nvals);
        CHECK_CLOSE(latmin, 0.0, 1e-6);
        CHECK_CLOSE(latmax, 60.0, 1e-6);
        grib_iterator_delete(iter);

        /* first point of the iterator: lat 60, lon 0 (scanning mode 0) */
        iter = grib_iterator_new(gd, 0, &gerr);
        CHECK(gerr == GRIB_SUCCESS);
        CHECK(grib_iterator_next(iter, &lat, &lon, &val) == 1);
        CHECK_CLOSE(lat, 60.0, 1e-6);
        CHECK_CLOSE(lon, 0.0, 1e-6);
        CHECK_CLOSE(val, values[0], 1e-9);
        grib_iterator_delete(iter);

        /* MvLatLonGrid::interpolatePoint(): grib_nearest_new + grib_nearest_find with 4 points */
        gerr = 0;
        grib_nearest* gn = grib_nearest_new(gd, &gerr);
        CHECK(gerr == GRIB_SUCCESS && gn != NULL);
        double nlats[4], nlons[4], nvals4[4], ndists[4];
        int nidx[4];
        size_t num = 4;
        gerr = grib_nearest_find(gn, gd, 59.0, 10.0, 0, nlats, nlons, nvals4, ndists, nidx, &num);
        CHECK(gerr == GRIB_SUCCESS && num == 4);
        for (int i = 0; i < 4; i++) {
            /* the four neighbours are the surrounding grid points */
            CHECK_CLOSE(nlats[i], (nlats[i] > 59.0) ? 60.0 : 58.0, 1e-6);
            CHECK_CLOSE(nlons[i], (nlons[i] > 10.0) ? 12.0 : 10.0, 1e-6);
            CHECK(ndists[i] > 0.0);
            /* nearest values must match the values array at the returned indexes */
            CHECK(nidx[i] >= 0 && (size_t)nidx[i] < nvals);
            CHECK_CLOSE(nvals4[i], values[nidx[i]], 1e-9);
        }
        /* inverse-distance interpolation exactly as in MvLatLonGrid::interpolatePoint() */
        double total = ndists[0] + ndists[1] + ndists[2] + ndists[3];
        double interp = 0.0;
        for (int i = 0; i < 4; i++)
            interp += nvals4[i] * (ndists[i] / total);
        double vmin = nvals4[0], vmax = nvals4[0];
        for (int i = 1; i < 4; i++) {
            if (nvals4[i] < vmin)
                vmin = nvals4[i];
            if (nvals4[i] > vmax)
                vmax = nvals4[i];
        }
        CHECK(interp >= vmin && interp <= vmax);
        grib_nearest_delete(gn);
        free(values);
        grib_handle_delete(gd);
    }
    return 0;
}

static int test_bufr_uncompressed(const char* data_dir)
{
    /* Part 4 - MvObsSet/MvObs/BufrMetaData: BUFR file scan, header keys, subset value access */

    char bupath[4096];
    snprintf(bupath, sizeof(bupath), "%s/bufr/synop_multi_subset.bufr", data_dir);
    FILE* bf = fopen(bupath, "rb");
    CHECK(bf != NULL);

    int res = 0;
    /* MvObsSet::MvObsSet() / BufrMetaData::computeTotalMessageNum(): codes_count_in_file */
    CHECK(codes_count_in_file(NULL, bf, &res) == CODES_SUCCESS);
    CHECK(res == 1);
    fclose(bf);

    bf = fopen(bupath, "rb");
    CHECK(bf != NULL);
    int berr = 0;
    codes_handle* bh = codes_handle_new_from_file(NULL, bf, PRODUCT_BUFR, &berr);
    CHECK(bh != NULL && berr == CODES_SUCCESS);
    fclose(bf);

    /* MvEccBufrMessage::MvEccBufrMessage(codes_handle*): the header key set */
    long lval = 0;
    CHECK(codes_get_long(bh, "offset", &lval) == CODES_SUCCESS);
    CHECK(codes_get_long(bh, "editionNumber", &lval) == CODES_SUCCESS && lval == 4);
    CHECK(codes_get_long(bh, "dataCategory", &lval) == CODES_SUCCESS && lval == 0);
    CHECK(codes_get_long(bh, "dataSubCategory", &lval) == CODES_SUCCESS && lval == 0);
    CHECK(codes_get_long(bh, "masterTableNumber", &lval) == CODES_SUCCESS && lval == 0);
    CHECK(codes_get_long(bh, "masterTablesVersionNumber", &lval) == CODES_SUCCESS && lval == 14);
    CHECK(codes_get_long(bh, "localTablesVersionNumber", &lval) == CODES_SUCCESS && lval == 0);
    CHECK(codes_get_long(bh, "bufrHeaderCentre", &lval) == CODES_SUCCESS && lval == 88);
    CHECK(codes_get_long(bh, "bufrHeaderSubCentre", &lval) == CODES_SUCCESS && lval == 0);
    CHECK(codes_get_long(bh, "typicalDate", &lval) == CODES_SUCCESS && lval == 20150126);
    CHECK(codes_get_long(bh, "typicalTime", &lval) == CODES_SUCCESS && lval == 100000);
    CHECK(codes_get_long(bh, "numberOfSubsets", &lval) == CODES_SUCCESS && lval == 12);
    CHECK(codes_get_long(bh, "compressedData", &lval) == CODES_SUCCESS && lval == 0);
    CHECK(codes_get_long(bh, "section2Present", &lval) == CODES_SUCCESS);
    CHECK(codes_get_long(bh, "typicalYear", &lval) == CODES_SUCCESS && lval == 2015);
    CHECK(codes_get_long(bh, "typicalHour", &lval) == CODES_SUCCESS && lval == 10);

    size_t ndesc = 0;
    CHECK(codes_get_size(bh, "unexpandedDescriptors", &ndesc) == CODES_SUCCESS);
    CHECK(ndesc > 0);
    long* descriptors = (long*)malloc(ndesc * sizeof(long));
    CHECK(descriptors != NULL);
    CHECK(codes_get_long_array(bh, "unexpandedDescriptors", descriptors, &ndesc) == CODES_SUCCESS);
    for (size_t i = 0; i < ndesc; i++)
        CHECK(descriptors[i] > 0);
    free(descriptors);

    /* centre != 98 -> MvEccBufrMessage does not read "rdbType" (ECMWF-local key) */

    /* MvObsSet::expand()/BufrMetaData::readMessageKeys(): unpack with extra attributes skipped */
    CHECK(codes_set_long(bh, "skipExtraKeyAttributes", 1) == CODES_SUCCESS);
    CHECK(codes_set_long(bh, "unpack", 1) == CODES_SUCCESS);

    /* MvObs::value(): uncompressed multi-subset access through "/subsetNumber=k/key" */
    double dval = 0;
    CHECK(codes_get_size(bh, "/subsetNumber=1/airTemperature", &ndesc) == CODES_SUCCESS && ndesc == 1);
    CHECK(codes_get_double(bh, "/subsetNumber=1/airTemperature", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 276.45, 1e-6);
    CHECK(codes_get_double(bh, "/subsetNumber=2/airTemperature", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 266.55, 1e-6);
    CHECK(codes_get_double(bh, "/subsetNumber=3/airTemperature", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 275.25, 1e-6);

    /* rank keys on the unfiltered handle: "#1#" is the first occurrence/subset */
    CHECK(codes_get_double(bh, "#1#airTemperature", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 276.45, 1e-6);
    CHECK(codes_get_double(bh, "#1#latitude", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 69.6523, 1e-6);
    CHECK(codes_get_double(bh, "#1#longitude", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 18.9057, 1e-6);

    /* MvObs::intValue(): "#1#blockNumber"=1, "#1#stationNumber"=27 */
    CHECK(codes_get_long(bh, "#1#blockNumber", &lval) == CODES_SUCCESS && lval == 1);
    CHECK(codes_get_long(bh, "#1#stationNumber", &lval) == CODES_SUCCESS && lval == 27);
    /* MvObs::value(): missing values translate CODES_MISSING_DOUBLE to kBufrMissingValue */
    CHECK(codes_get_double(bh, "#1#pressureReducedToMeanSeaLevel", &dval) == CODES_SUCCESS);
    CHECK(dval == CODES_MISSING_DOUBLE);
    int misserr = 0;
    CHECK(codes_is_missing(bh, "#1#pressureReducedToMeanSeaLevel", &misserr) == 1 && misserr == 0);

    /* MvObs::allValues(): collect one value per subset, uncompressed data */
    {
        int nsub = 12;
        int ngot = 0;
        for (int k = 1; k <= nsub; k++) {
            char kname[256];
            snprintf(kname, sizeof(kname), "/subsetNumber=%d/airTemperature", k);
            size_t nn = 0;
            if (codes_get_size(bh, kname, &nn) != CODES_SUCCESS || nn == 0)
                continue;
            CHECK(nn == 1);
            CHECK(codes_get_double(bh, kname, &dval) == CODES_SUCCESS);
            if (k == 1)
                CHECK_CLOSE(dval, 276.45, 1e-6);
            if (k == 2)
                CHECK_CLOSE(dval, 266.55, 1e-6);
            if (k == 3)
                CHECK_CLOSE(dval, 275.25, 1e-6);
            ngot++;
        }
        CHECK(ngot == nsub);
    }

    /* MvObs::setNextDescriptor(): codes_bufr_keys_iterator over all keys, skipping "->" keys */
    {
        codes_bufr_keys_iterator* kiter = codes_bufr_keys_iterator_new(bh, 0);
        CHECK(kiter != NULL);
        int cnt = 0, nArrow = 0, foundLat = 0;
        const char* name = NULL;
        while (codes_bufr_keys_iterator_next(kiter)) {
            name = codes_bufr_keys_iterator_get_name(kiter);
            if (!name)
                continue;
            cnt++;
            if (strstr(name, "->"))
                nArrow++; /* skipConfidence: keys containing "->" are skipped by metview */
            else if (strcmp(name, "#1#latitude") == 0)
                foundLat = 1;
        }
        codes_bufr_keys_iterator_delete(kiter);
        CHECK(cnt > 100);
        CHECK(nArrow == 0); /* skipExtraKeyAttributes=1 -> no "->" keys */
        CHECK(foundLat);
    }

    /* MvObs::descriptor_to_key(): map descriptor -> key name via "<key>->code" */
    {
        codes_bufr_keys_iterator* kiter = codes_bufr_keys_iterator_new(bh, 0);
        CHECK(kiter != NULL);
        int foundTemp = 0, foundLatCode = 0;
        const char* name = NULL;
        while (codes_bufr_keys_iterator_next(kiter)) {
            name = codes_bufr_keys_iterator_get_name(kiter);
            if (!name)
                continue;
            char cbuf[512];
            snprintf(cbuf, sizeof(cbuf), "%s->code", name);
            long codeVal = 0;
            if (codes_get_long(bh, cbuf, &codeVal) != CODES_SUCCESS)
                continue;
            if (codeVal == 12101) { /* airTemperature */
                const char* stripped = name;
                if (name[0] == '#') {
                    const char* p = strchr(name + 1, '#');
                    if (p)
                        stripped = p + 1;
                }
                CHECK(strcmp(stripped, "airTemperature") == 0);
                foundTemp = 1;
            }
            if (codeVal == 5001)
                foundLatCode = 1;
        }
        codes_bufr_keys_iterator_delete(kiter);
        CHECK(foundTemp && foundLatCode);
    }

    /* BufrMetaData::readMessageKeys(): codes_bufr_data_section_keys_iterator_new + rank strip */
    {
        codes_bufr_keys_iterator* kiter = codes_bufr_data_section_keys_iterator_new(bh);
        CHECK(kiter != NULL);
        int cnt = 0, foundTemp = 0, foundLat = 0;
        const char* name = NULL;
        while (codes_bufr_keys_iterator_next(kiter)) {
            name = codes_bufr_keys_iterator_get_name(kiter);
            if (!name)
                continue;
            char sbuf[256];
            snprintf(sbuf, sizeof(sbuf), "%s", name);
            char* p = sbuf;
            if (p[0] == '#') { /* rank prefix "#n#" removal as in readMessageKeys() */
                char* q = strchr(p + 1, '#');
                if (q)
                    p = q + 1;
            }
            if (strcmp(p, "airTemperature") == 0)
                foundTemp = 1;
            if (strcmp(p, "latitude") == 0)
                foundLat = 1;
            cnt++;
        }
        codes_bufr_keys_iterator_delete(kiter);
        CHECK(cnt > 100);
        CHECK(foundTemp && foundLat);
    }

    /* BufrMetaData::getDataSectionValues(): native type + typed array reads */
    {
        int keyType = CODES_TYPE_UNDEFINED;
        size_t n = 0;
        CHECK(codes_get_native_type(bh, "#1#latitude", &keyType) == CODES_SUCCESS);
        CHECK(keyType == CODES_TYPE_DOUBLE);
        CHECK(codes_get_size(bh, "#1#latitude", &n) == CODES_SUCCESS && n == 1);
        CHECK(codes_get_native_type(bh, "#1#blockNumber", &keyType) == CODES_SUCCESS);
        CHECK(keyType == CODES_TYPE_LONG);
        /* array read of all subset latitudes: "latitude" (12 subsets, uncompressed) */
        CHECK(codes_get_size(bh, "latitude", &n) == CODES_SUCCESS);
        CHECK(n == 12);
        double lats[16];
        size_t nread = 16;
        CHECK(codes_get_double_array(bh, "latitude", lats, &nread) == CODES_SUCCESS);
        CHECK(nread == 12);
        CHECK_CLOSE(lats[0], 69.6523, 1e-6);
        CHECK_CLOSE(lats[1], 69.4552, 1e-6);
        /* string array read (as used for CODES_TYPE_STRING keys) */
        CHECK(codes_get_native_type(bh, "#1#stationOrSiteName", &keyType) == CODES_SUCCESS);
    }
    codes_handle_delete(bh);
    return 0;
}

static int test_bufr_compressed(const char* data_dir)
{
    /* Part 6 - MvEccBufr/MvObsSet::writeCompressed/MvObs::cloneSubset: compressed BUFR */

    char cmpath[4096];
    snprintf(cmpath, sizeof(cmpath), "%s/bufr/207003.bufr", data_dir);
    FILE* cf = fopen(cmpath, "rb");
    CHECK(cf != NULL);
    int cerr = 0;
    codes_handle* ch = codes_handle_new_from_file(NULL, cf, PRODUCT_BUFR, &cerr);
    CHECK(ch != NULL && cerr == CODES_SUCCESS);
    fclose(cf);

    /* header keys of the compressed message (MvEccBufrMessage) */
    long lval = 0;
    CHECK(codes_get_long(ch, "editionNumber", &lval) == CODES_SUCCESS && lval == 3);
    CHECK(codes_get_long(ch, "dataCategory", &lval) == CODES_SUCCESS && lval == 21);
    CHECK(codes_get_long(ch, "dataSubCategory", &lval) == CODES_SUCCESS && lval == 202);
    CHECK(codes_get_long(ch, "masterTablesVersionNumber", &lval) == CODES_SUCCESS && lval == 15);
    CHECK(codes_get_long(ch, "bufrHeaderCentre", &lval) == CODES_SUCCESS && lval == 98);
    CHECK(codes_get_long(ch, "typicalDate", &lval) == CODES_SUCCESS && lval == 20121102);
    CHECK(codes_get_long(ch, "numberOfSubsets", &lval) == CODES_SUCCESS && lval == 2);
    CHECK(codes_get_long(ch, "compressedData", &lval) == CODES_SUCCESS && lval == 1);
    /* centre == 98 -> MvEccBufrMessage also tries "rdbType", ignoring any error (the key is
     * not always present; only the codes_bufr_header path uses it directly) */
    codes_get_long(ch, "rdbType", &lval);
    size_t ndesc = 0;
    CHECK(codes_get_size(ch, "unexpandedDescriptors", &ndesc) == CODES_SUCCESS && ndesc > 0);
    long* descriptors = (long*)malloc(ndesc * sizeof(long));
    CHECK(descriptors != NULL);
    size_t ndread = ndesc;
    CHECK(codes_get_long_array(ch, "unexpandedDescriptors", descriptors, &ndread) == CODES_SUCCESS);
    CHECK(ndread == ndesc);
    CHECK(descriptors[0] == 310060);
    free(descriptors);

    CHECK(codes_set_long(ch, "skipExtraKeyAttributes", 1) == CODES_SUCCESS);
    CHECK(codes_set_long(ch, "unpack", 1) == CODES_SUCCESS);

    /* MvObs::value() on compressed data: "#1#key" with a single collapsed element means
     * "all subsets have the same value" */
    double dval = 0;
    CHECK(codes_get_size(ch, "#1#channelNumber", &ndesc) == CODES_SUCCESS && ndesc == 1);
    CHECK(codes_get_double(ch, "#1#channelNumber", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 1.0, 1e-9);
    CHECK(codes_get_double(ch, "#1#waveNumber", &dval) == CODES_SUCCESS);
    CHECK_CLOSE(dval, 65000.0, 1e-9);

    /* MvObs::cloneSubset(): clone + extractSubset + codes_get_message + new_from_message_copy */
    {
        codes_handle* h2 = codes_handle_clone(ch);
        CHECK(h2 != NULL);
        CHECK(codes_set_long(h2, "skipExtraKeyAttributes", 1) == CODES_SUCCESS);
        CHECK(codes_set_long(h2, "unpack", 1) == CODES_SUCCESS);
        CHECK(codes_set_long(h2, "extractSubset", 2) == CODES_SUCCESS);
        CHECK(codes_set_long(h2, "doExtractSubsets", 1) == CODES_SUCCESS);
        const void* buffer = NULL;
        size_t size = 0;
        CHECK(codes_get_message(h2, &buffer, &size) == CODES_SUCCESS);
        codes_handle* h3 = codes_handle_new_from_message_copy(NULL, buffer, size);
        CHECK(h3 != NULL);
        CHECK(codes_get_long(h3, "numberOfSubsets", &lval) == CODES_SUCCESS && lval == 1);
        CHECK(codes_set_long(h3, "unpack", 1) == CODES_SUCCESS);
        CHECK(codes_get_double(h3, "#1#channelNumber", &dval) == CODES_SUCCESS);
        CHECK_CLOSE(dval, 1.0, 1e-9);
        codes_handle_delete(h3);
        codes_handle_delete(h2);
    }

    /* MvObsSet::writeCompressed(obs, subsetVec): "extractSubsetList" long array, message
     * round-trip through a file written with codes_get_message + fwrite */
    {
        codes_handle* h2 = codes_handle_clone(ch);
        CHECK(h2 != NULL);
        CHECK(codes_set_long(h2, "skipExtraKeyAttributes", 1) == CODES_SUCCESS);
        CHECK(codes_set_long(h2, "unpack", 1) == CODES_SUCCESS);
        long subs[2] = { 1, 2 };
        CHECK(codes_set_long_array(h2, "extractSubsetList", subs, 2) == CODES_SUCCESS);
        CHECK(codes_set_long(h2, "doExtractSubsets", 1) == CODES_SUCCESS);
        const void* buffer = NULL;
        size_t size = 0;
        CHECK(codes_get_message(h2, &buffer, &size) == CODES_SUCCESS);
        FILE* out = fopen("metview_tmp_subsets.bufr", "wb");
        CHECK(out != NULL);
        CHECK(fwrite(buffer, 1, size, out) == size);
        fclose(out);
        codes_handle_delete(h2);

        /* read the written file back: one message holding both subsets */
        FILE* in = fopen("metview_tmp_subsets.bufr", "rb");
        CHECK(in != NULL);
        int res = 0;
        CHECK(codes_count_in_file(NULL, in, &res) == CODES_SUCCESS);
        CHECK(res == 1);
        int rerr = 0;
        codes_handle* h3 = codes_handle_new_from_file(NULL, in, PRODUCT_BUFR, &rerr);
        CHECK(h3 != NULL && rerr == CODES_SUCCESS);
        fclose(in);
        CHECK(codes_get_long(h3, "numberOfSubsets", &lval) == CODES_SUCCESS && lval == 2);
        CHECK(codes_get_long(h3, "compressedData", &lval) == CODES_SUCCESS && lval == 1);
        codes_handle_delete(h3);
        CHECK(remove("metview_tmp_subsets.bufr") == 0);
    }
    codes_handle_delete(ch);

    return 0;
}

int main(int argc, char** argv)
{
    const char* data_dir = (argc > 1) ? argv[1] : ".";
    if (test_grib_keys(data_dir))
        return 1;
    if (test_grib_data(data_dir))
        return 1;
    if (test_bufr_uncompressed(data_dir))
        return 1;
    if (test_bufr_compressed(data_dir))
        return 1;
    return 0;
}
