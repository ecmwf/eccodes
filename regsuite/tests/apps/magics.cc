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
 * Replicates how the magics repository (https://github.com/ecmwf/magics) uses ecCodes
 * in its GRIB and BUFR decoders.
 *
 * Call sites replicated (paths relative to the repo root):
 *  - src/decoders/GribDecoder.cc
 *      version():            grib_get_api_version()                     (line 86)
 *      open():               codes_count_in_file + loop of
 *                            codes_handle_new_from_file(0,f,PRODUCT_GRIB) for a
 *                            multi-field file                              (lines 833-845)
 *      GribAddressRecordMode (src/decoders/GribAddressMode.h:90-100):
 *                            read+delete n-1 handles, then take the next one
 *      getLong/getstring/getDouble: grib_get_long / grib_get_string / grib_get_double
 *                            with keys date, hour, minute, dataDate, centre, typeOfLevel,
 *                            level, paramId, missingValue, stepRange, startStep, endStep,
 *                            significanceOfReferenceTime, earthIsOblate, typeOfGrid, ...
 *      absent-key handling:  error != 0 -> grib_get_error_message + value ignored
 *                            (getLong("significanceOfReferenceTime",false) etc.)
 *      setDouble:            grib_set_double("missingValue",...)
 *                            (src/decoders/GribRegularInterpretor.cc:513)
 *      decodePoints():       grib_iterator_new/grib_iterator_next/grib_iterator_delete,
 *                            points with val != missingValue                (lines 952-967)
 *      nearestGridpoints():  grib_nearest_new + codes_grib_nearest_find with
 *                            GRIB_NEAREST_SAME_GRID, then pick the closest of the 4 results
 *      raw()/GribRegularInterpretor.cc: grib_get_size("values"),
 *                            grib_get_double_array("values"), grid definition keys
 *  - src/decoders/TileDecoder.cc:254: codes_get_double_elements("values", indices)
 *  - src/eckit_readers/MvObsSet.cc (BUFR obs path used by src/decoders/ObsDecoder.cc):
 *      codes_handle_new_from_file(NULL,f,PRODUCT_BUFR), codes_count_in_file,
 *      codes_set_long("skipExtraKeyAttributes",1), codes_set_long("unpack",1),
 *      codes_bufr_keys_iterator_new/next/get_name/delete,
 *      clone + codes_set_long("extractSubset",n) + codes_set_long("doExtractSubsets",1)
 *      then codes_get_double for a subset value, codes_get_message to re-encode.
 *
 * Aspects depended on: message sequential reading and counting, key access by
 * grib_* and codes_* names, missing value semantics, iterators (value/BUFR keys),
 * nearest-neighbour lookup, array element extraction, BUFR unpack/subset extraction.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "apps_test.h"

static int copy_file(const char* src, const char* dst, const char* mode)
{
    FILE* in = fopen(src, "rb");
    if (!in) return 1;
    FILE* out = fopen(dst, mode);
    if (!out) {
        fclose(in);
        return 1;
    }
    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
        fwrite(buf, 1, n, out);
    fclose(in);
    fclose(out);
    return 0;
}

static const char* data_dir = 0;

/* ---- GribDecoder.cc / GribAddressMode.h / GribRegularInterpretor.cc ---- */
static int test_grib(void)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib1", data_dir);
    /* magics opens whatever file it is given; build a 2-message file the way
       GribDecoder::open(loop_) consumes one: count, then read them one by one */
    CHECK(copy_file(path, "temp.magics.grib", "wb") == 0);
    snprintf(path, sizeof(path), "%s/regular_latlon_surface.grib2", data_dir);
    CHECK(copy_file(path, "temp.magics.grib", "ab") == 0);

    FILE* file = fopen("temp.magics.grib", "rb");
    CHECK(file != 0);

    /* GribDecoder::open loop_: codes_count_in_file then that many reads (line 837) */
    int count = 0;
    CHECK(codes_count_in_file(0, file, &count) == 0);
    CHECK(count == 2);

    int error = 999;
    codes_handle* msg1 = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &error);
    CHECK(error == 0);
    CHECK(msg1 != 0);
    codes_handle* msg2 = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &error);
    CHECK(error == 0);
    CHECK(msg2 != 0);
    error = 999;
    codes_handle* msg3 = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &error);
    CHECK(msg3 == 0); /* end of file: magics keeps reading until NULL */
    codes_handle_delete(msg3);

    long lval = -1;
    int err;
    /* GribAddressRecordMode: to reach position 2 we read+delete the first message.
       Here we just check the two handles differ by edition (1 then 2) */
    err = grib_get_long(msg1, "edition", &lval);
    CHECK(err == 0 && lval == 1);
    err = grib_get_long(msg2, "edition", &lval);
    CHECK(err == 0 && lval == 2);

    /* GribDecoder::getLong on the keys the decoder requests for titles/loop ids */
    err = grib_get_long(msg2, "dataDate", &lval);
    CHECK(err == 0 && lval == 20080206);
    err = grib_get_long(msg2, "date", &lval);
    CHECK(err == 0 && lval == 20080206);
    err = grib_get_long(msg2, "hour", &lval);
    CHECK(err == 0 && lval == 12); /* ecCodes gives the plain hour, not HHMM */
    err = grib_get_long(msg2, "minute", &lval);
    CHECK(err == 0 && lval == 0);
    err = grib_get_long(msg2, "startStep", &lval);
    CHECK(err == 0 && lval == 0);
    err = grib_get_long(msg2, "endStep", &lval);
    CHECK(err == 0 && lval == 0);
    err = grib_get_long(msg2, "level", &lval);
    CHECK(err == 0 && lval == 2);
    err = grib_get_long(msg2, "paramId", &lval);
    CHECK(err == 0 && lval == 167);
    /* dataRepresentationType is read unconditionally on the field (line 491): it
       exists in GRIB1 and is absent in GRIB2 -> magics tolerates the error */
    err = grib_get_long(msg1, "dataRepresentationType", &lval);
    CHECK(err == 0 && lval == 0);

    /* GribDecoder::getstring */
    char sval[1024];
    size_t slen = sizeof(sval);
    err = grib_get_string(msg2, "centre", sval, &slen);
    CHECK(err == 0 && strcmp(sval, "ecmf") == 0);
    slen = sizeof(sval);
    err = grib_get_string(msg2, "typeOfLevel", sval, &slen);
    CHECK(err == 0 && strcmp(sval, "heightAboveGround") == 0);
    slen = sizeof(sval);
    err = grib_get_string(msg2, "typeOfGrid", sval, &slen); /* representation() (line 1671) */
    CHECK(err == 0 && strcmp(sval, "regular_ll") == 0);
    slen = sizeof(sval);
    err = grib_get_string(msg2, "stepRange", sval, &slen); /* computeStep default */
    CHECK(err == 0 && strcmp(sval, "0") == 0);

    /* GribDecoder::getDouble and setDouble */
    double dval = 0;
    err = grib_get_double(msg2, "missingValue", &dval);
    CHECK(err == 0 && dval == 9999);
    err = grib_set_double(msg2, "missingValue", 1234.5); /* GribRegularInterpretor.cc:513 */
    CHECK(err == 0);
    err = grib_get_double(msg2, "missingValue", &dval);
    CHECK(err == 0 && dval == 1234.5);

    /* error handling of absent keys: warnIfKeyAbsent path returns 0/"" in magics.
       getLong("significanceOfReferenceTime", false): present in GRIB2, absent in GRIB1 */
    err = grib_get_long(msg2, "significanceOfReferenceTime", &lval);
    CHECK(err == 0 && lval == 1); /* GRIB2 section 1: code figure 1 = analysis */
    err = grib_get_long(msg1, "significanceOfReferenceTime", &lval);
    CHECK(err != 0); /* GRIB1: absent -> magics ignores the error */
    CHECK(grib_get_error_message(err) != 0);
    const char* absent = "mars.experimentVersionNumber";
    err = grib_get_long(msg2, absent, &lval);
    CHECK(err != 0);

    /* grid keys used by GribRegularInterpretor (lines 123, 441-445, 462, 500-520) */
    err = grib_get_long(msg2, "Ni", &lval);
    CHECK(err == 0 && lval == 16);
    err = grib_get_long(msg2, "Nj", &lval);
    CHECK(err == 0 && lval == 31);
    err = grib_get_long(msg2, "jScansPositively", &lval);
    CHECK(err == 0 && lval == 0);
    err = grib_get_long(msg2, "iScansPositively", &lval);
    CHECK(err == 0 && lval == 1);
    err = grib_get_long(msg2, "jPointsAreConsecutive", &lval);
    CHECK(err == 0 && lval == 0);
    err = grib_get_long(msg2, "earthIsOblate", &lval); /* isEarthOblate() (line 299) */
    CHECK(err == 0 && (lval == 0 || lval == 1));
    double d1 = 0, d2 = 0, d3 = 0, d4 = 0;
    CHECK(grib_get_double(msg2, "latitudeOfFirstGridPointInDegrees", &d1) == 0);
    CHECK(grib_get_double(msg2, "longitudeOfFirstGridPointInDegrees", &d2) == 0);
    CHECK(grib_get_double(msg2, "latitudeOfLastGridPointInDegrees", &d3) == 0);
    CHECK(grib_get_double(msg2, "longitudeOfLastGridPointInDegrees", &d4) == 0);
    CHECK(fabs(d1 - 60) < 1e-9 && fabs(d2 - 0) < 1e-9 && fabs(d3 - 0) < 1e-9 && fabs(d4 - 30) < 1e-9);

    /* decodePoints(): grib_iterator over the field, skipping missing values (line 952) */
    unsigned long flags = 0;
    grib_iterator* iter = grib_iterator_new(msg2, flags, &error);
    CHECK(iter != 0);
    CHECK(error == 0);
    int nb = 0;
    double sum = 0, minv = 1e30, maxv = -1e30;
    double firstLat = 0, firstLon = 0, firstVal = 0;
    double lat, lon, v;
    while (grib_iterator_next(iter, &lat, &lon, &v)) {
        if (v != 1234.5) { /* missingValue comparison as in decodePoints */
            if (nb == 0) {
                firstLat = lat;
                firstLon = lon;
                firstVal = v;
            }
            sum += v;
            if (v < minv) minv = v;
            if (v > maxv) maxv = v;
            nb++;
        }
    }
    grib_iterator_delete(iter);
    CHECK(nb == 496);
    CHECK(fabs(firstLat - 60) < 1e-9);
    CHECK(fabs(firstLon - 0) < 1e-9);  /* scan starts at first grid point (60N,0E) */
    CHECK(fabs(minv - 270.47) < 0.01); /* reference from grib_get minimum */
    CHECK(fabs(maxv - 311.10) < 0.01); /* reference from grib_get maximum */

    /* GribRegularInterpretor::raw: grib_get_size("values") + grib_get_double_array (line 390) */
    size_t nbp = 0;
    err = grib_get_size(msg2, "values", &nbp);
    CHECK(err == 0 && nbp == 496);
    double* values = (double*)malloc(nbp * sizeof(double));
    CHECK(values != 0);
    err = grib_get_double_array(msg2, "values", values, &nbp);
    CHECK(err == 0 && nbp == 496);
    CHECK(fabs(values[0] - firstVal) < 1e-9);
    CHECK(fabs(sum / (double)nbp - 291.585) < 0.1); /* mean value sanity (grib_get average) */

    /* TileDecoder.cc:254: codes_get_double_elements (TileDecoder passes
       &index.front() of an int vector; ecCodes indices are 0-based here) */
    int idxs[2] = { 1, 2 };
    double elems[2];
    err = codes_get_double_elements(msg2, "values", idxs, 2, elems);
    CHECK(err == 0);
    CHECK(fabs(elems[0] - values[1]) < 1e-9);
    CHECK(fabs(elems[1] - values[2]) < 1e-9);

    /* nearestGridpoints(): grib_nearest_new + codes_grib_nearest_find (line 1465) */
    grib_nearest* near = grib_nearest_new(msg2, &error);
    CHECK(near != 0 && error == 0);
    double outlats[4], outlons[4], outvals[4], outdist[4];
    int outidx[4];
    size_t len = 4;
    /* regular_ll 16x31 grid from 60N0E to 0N30E with 2 degree steps:
       query near (58N,2E) must snap to exactly that grid point */
    err = codes_grib_nearest_find(near, msg2, 57.9, 1.9, GRIB_NEAREST_SAME_GRID,
                                  outlats, outlons, outvals, outdist, outidx, &len);
    CHECK(err == 0);
    CHECK(len > 0);
    size_t i, closest = 0;
    for (i = 1; i < len; i++)
        if (outdist[i] < outdist[closest]) closest = i;
    CHECK(fabs(outlats[closest] - 58) < 1e-6);
    CHECK(fabs(outlons[closest] - 2) < 1e-6);
    /* the value found must be the grid value at the returned index:
       outidx[] indexes the values array, exactly how magics maps the nearest
       result back to the field (GribDecoder.cc:1465-1475) */
    CHECK(outidx[closest] >= 0 && (size_t)outidx[closest] < nbp);
    CHECK(fabs(outvals[closest] - values[outidx[closest]]) < 1e-9);
    grib_nearest_delete(near);
    free(values);

    codes_handle_delete(msg1);
    codes_handle_delete(msg2);
    fclose(file);
    CHECK(remove("temp.magics.grib") == 0);
    return 0;
}

/* ---- MvObsSet.cc / ObsDecoder.cc (BUFR observations) ---- */
static int test_bufr(void)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/bufr/aaen_55.bufr", data_dir);
    CHECK(copy_file(path, "temp.magics.bufr", "wb") == 0);

    FILE* file = fopen("temp.magics.bufr", "rb");
    CHECK(file != 0);

    int count = 0;
    CHECK(codes_count_in_file(0, file, &count) == 0);
    CHECK(count == 1);

    int error = 999;
    codes_handle* h = codes_handle_new_from_file(NULL, file, PRODUCT_BUFR, &error);
    CHECK(h != 0 && error == 0);
    fclose(file);

    long lval = -1;
    CHECK(codes_get_long(h, "numberOfSubsets", &lval) == 0);
    CHECK(lval == 128);

    /* MvObsSet::expand: clone + skipExtraKeyAttributes + unpack (lines 342-344) */
    codes_handle* clone = codes_handle_clone(h);
    CHECK(clone != 0);
    CHECK(codes_set_long(clone, "skipExtraKeyAttributes", 1) == 0);
    CHECK(codes_set_long(clone, "unpack", 1) == 0);

    /* full arrays are available after unpack: per-subset data (scanLineNumber,
       fieldOfViewNumber, ...) has one value per subset (numberOfSubsets=128);
       satelliteID/satelliteIdentifier stay scalar (209) */
    size_t size = 0;
    CHECK(codes_get_size(clone, "scanLineNumber", &size) == 0);
    CHECK(size == 128);
    double* ids = (double*)malloc(size * sizeof(double));
    CHECK(ids != 0);
    CHECK(codes_get_double_array(clone, "scanLineNumber", ids, &size) == 0);
    CHECK(size == 128);
    CHECK(ids[0] == 66);   /* first subset */
    CHECK(ids[127] == 70); /* last subset */

    /* MvObs::value uses codes_get_double on a scalar key of the message */
    double dval = 0;
    CHECK(codes_get_double(clone, "bufrHeaderCentre", &dval) == 0);
    CHECK(dval == 98); /* ecmwf */

    /* the keys iterator path of MvBufrElementTable.cc:102 */
    codes_bufr_keys_iterator* kiter = codes_bufr_keys_iterator_new(clone, 0);
    CHECK(kiter != 0);
    int nkeys = 0;
    int saw_satelliteID = 0;
    while (codes_bufr_keys_iterator_next(kiter)) {
        const char* name = codes_bufr_keys_iterator_get_name(kiter);
        CHECK(name != 0);
        if (strcmp(name, "satelliteID") == 0) saw_satelliteID = 1;
        nkeys++;
    }
    codes_bufr_keys_iterator_delete(kiter);
    CHECK(nkeys > 0);
    CHECK(saw_satelliteID == 1);

    /* MvObsSet::write (lines 336-360): clone + skipExtraKeyAttributes + unpack +
       extractSubset(obs->subsetNumber()) + doExtractSubsets. The extraction takes
       effect in the re-encoded buffer: codes_get_message returns a message with
       only that subset, which magics writes to disk. */
    codes_handle* sub = codes_handle_clone(h);
    CHECK(sub != 0);
    CHECK(codes_set_long(sub, "skipExtraKeyAttributes", 1) == 0);
    CHECK(codes_set_long(sub, "unpack", 1) == 0);
    CHECK(codes_set_long(sub, "extractSubset", 3) == 0);
    CHECK(codes_set_long(sub, "doExtractSubsets", 1) == 0);
    const void* msg = 0;
    size_t msglen = 0;
    CHECK(codes_get_message(sub, &msg, &msglen) == 0);
    CHECK(msglen > 8 && msglen < 5058); /* subset only, shorter than the 5058-byte original */
    CHECK(memcmp(msg, "BUFR", 4) == 0);
    codes_handle* back = codes_handle_new_from_message(0, msg, msglen);
    CHECK(back != 0);
    CHECK(codes_get_long(back, "numberOfSubsets", &lval) == 0);
    CHECK(lval == 1);
    CHECK(codes_set_long(back, "skipExtraKeyAttributes", 1) == 0);
    CHECK(codes_set_long(back, "unpack", 1) == 0);
    size_t one = 8;
    CHECK(codes_get_size(back, "scanLineNumber", &one) == 0);
    CHECK(one == 1);
    double dsub = 0;
    CHECK(codes_get_double(back, "scanLineNumber", &dsub) == 0);
    CHECK(dsub == ids[2]);                                    /* 3rd subset, compared with the full array */
    CHECK(codes_get_double(back, "satelliteID", &dsub) == 0); /* section-1 data kept */
    CHECK(dsub == 209);
    codes_handle_delete(back);
    codes_handle_delete(sub);

    /* MvObsSet::writeCompressed (lines 374-400): extractSubsetList set with
       codes_set_long_array, then the re-encoded message keeps exactly those subsets */
    codes_handle* subl = codes_handle_clone(h);
    CHECK(subl != 0);
    CHECK(codes_set_long(subl, "skipExtraKeyAttributes", 1) == 0);
    CHECK(codes_set_long(subl, "unpack", 1) == 0);
    {
        long subsetArr[2] = { 1, 5 };
        CHECK(codes_set_long_array(subl, "extractSubsetList", subsetArr, 2) == 0);
        CHECK(codes_set_long(subl, "doExtractSubsets", 1) == 0);
    }
    const void* msgl = 0;
    size_t msglenl = 0;
    CHECK(codes_get_message(subl, &msgl, &msglenl) == 0);
    CHECK(memcmp(msgl, "BUFR", 4) == 0);
    codes_handle* backl = codes_handle_new_from_message(0, msgl, msglenl);
    CHECK(backl != 0);
    CHECK(codes_get_long(backl, "numberOfSubsets", &lval) == 0);
    CHECK(lval == 2);
    CHECK(codes_set_long(backl, "skipExtraKeyAttributes", 1) == 0);
    CHECK(codes_set_long(backl, "unpack", 1) == 0);
    /* fieldOfViewNumber differs per subset (1 and 5): 2 values after extraction */
    size_t two = 8;
    CHECK(codes_get_size(backl, "fieldOfViewNumber", &two) == 0);
    CHECK(two == 2);
    double ids2[2] = { 0, 0 };
    CHECK(codes_get_double_array(backl, "fieldOfViewNumber", ids2, &two) == 0);
    CHECK(two == 2);
    CHECK(ids2[0] == 1 && ids2[1] == 5);
    /* scanLineNumber is 66 in both subsets: like satelliteIdentifier in the original,
       a value constant over all subsets of compressed data collapses to one value */
    size_t one2 = 8;
    CHECK(codes_get_size(backl, "scanLineNumber", &one2) == 0);
    CHECK(one2 == 1);
    double dsub2 = 0;
    CHECK(codes_get_double(backl, "scanLineNumber", &dsub2) == 0);
    CHECK(dsub2 == ids[0]);
    codes_handle_delete(backl);
    codes_handle_delete(subl);
    free(ids);

    codes_handle_delete(clone);
    codes_handle_delete(h);
    CHECK(remove("temp.magics.bufr") == 0);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        return 1;
    }
    data_dir = argv[1];

    /* GribDecoder::version() (line 86) */
    CHECK(grib_get_api_version() != 0);

    int rc = test_grib();
    if (rc) return rc;
    rc = test_bufr();
    return rc;
}
