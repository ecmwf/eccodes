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
 * Repository: plume (https://github.com/ecmwf/plume)
 *
 * Replicates the GRIB reader of the nwp_emulator component:
 *   src/nwp_emulator/grib_file_reader.cc
 *     - GRIBFileReader::openGribFile()      -> fopen() + codes_count_in_file(nullptr, FILE*, &count)
 *                                              (count_ is an int, see src/nwp_emulator/data_reader.h)
 *                                              + codes_handle_new_from_file(nullptr, FILE*, PRODUCT_GRIB, &err)
 *     - GRIBFileReader::resetGribHandle()   -> next message handle; on failure the app prints the raw
 *                                              error code, so the end-of-file error code matters
 *     - GRIBFileReader::readMsgMetadata()   -> codes_get_string() with a 64 byte stack buffer and
 *                                              size = sizeof(buffer) for keys "gridName", "shortName",
 *                                              "levtype" and "level"; the app only tests the returned
 *                                              code for "gridName" (== GRIB_NOT_FOUND means "unsupported
 *                                              grid type" and aborts the emulator) and ignores the code
 *                                              for the other three keys, and it builds the parameter
 *                                              identity as the string "<shortName>,<levtype>,<level>",
 *                                              i.e. the numeric key "level" must be readable as a string
 *     - GRIBFileReader::nextMessage()       -> codes_get_size(handle, "values", &n) followed by
 *                                              codes_get_double_array() (default) or
 *                                              codes_get_float_array() (WITH_NWP_EMULATOR_SINGLE_PRECISION,
 *                                              see src/nwp_emulator/nwp_definitions.h)
 *     - GRIBFileReader::validateSrcFiles()  -> all source files of a run must give the same gridName and
 *                                              the same sorted set of "<shortName>,<levtype>,<level>"
 *     - codesHandleDeleter / fileDeleter    -> codes_handle_delete() and fclose()
 *   src/pynwp_emulator/_internal/__init__.py only dlopens libeccodes for the python bindings
 *   (findlibs.load("eccodes")), no additional API is used.
 *
 * The emulator reads a *directory* of GRIB files (one file per model step), so the test creates the
 * second step file from the first message of a data file with codes_get_message()/fwrite().
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <string>

#include "apps_test.h"

/* plume sorts the file names of the source directory and treats each file as one model step */
static const char* stepFile0 = "temp.apps_plume_test_step0.grib2";
static const char* stepFile1 = "temp.apps_plume_test_step1.grib2";

/*
 * GRIBFileReader::openGribFile + resetGribHandle: the app keeps the FILE* open and repeatedly calls
 * codes_handle_new_from_file() on it, counting the messages beforehand with codes_count_in_file().
 */
static int openAndCount(const char* path, int* count)
{
    int err = 0;
    FILE* file = fopen(path, "rb");
    CHECK(file != 0);

    *count = 0;
    CHECK(codes_count_in_file(0, file, count) == 0);
    CHECK(*count > 0);

    codes_handle* h = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &err);
    CHECK(h != 0);
    CHECK(err == 0);
    ProductKind kind = PRODUCT_ANY;
    CHECK(codes_get_product_kind(h, &kind) == 0);
    CHECK(kind == PRODUCT_GRIB);

    /* nextMessage() over all messages, exactly as the emulator loop does */
    long seen = 1;
    while (seen < *count) {
        codes_handle_delete(h);
        h = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &err);
        CHECK(h != 0);
        ++seen;
    }
    codes_handle_delete(h);

    /*
     * Reading past the last message must give a NULL handle (that is how the emulator detects a broken
     * source file: resetGribHandle() returns false and setupReader() aborts). The loop itself is
     * bounded by count_, so it never gets here. resetGribHandle() prints the raw error code together
     * with the NULL handle, so codes_get_error_message() must stay callable for that code.
     */
    h = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &err);
    CHECK(h == 0);
    CHECK(codes_get_error_message(err) != 0);

    fclose(file);
    return 0;
}

/* GRIBFileReader::readMsgMetadata with the app's 64 byte buffer and sizeof() as the size argument */
static int readMsgMetadata(codes_handle* h, std::string* gridName, std::string* paramMd)
{
    char buffer[64];
    size_t size = sizeof(buffer);
    memset(buffer, 0, sizeof(buffer));

    int gridStatus = codes_get_string(h, "gridName", buffer, &size);
    /* unsupported grid type: the emulator aborts when "gridName" is not found */
    CHECK(gridStatus == 0 || gridStatus == GRIB_NOT_FOUND);

    gridName->clear();
    if (gridStatus != GRIB_NOT_FOUND) {
        *gridName = std::string(buffer);
    }
    CHECK(!gridName->empty());

    /* the codes_get_string() return code is ignored by the app for these three keys */
    static const char* keywords[] = { "shortName", "levtype", "level" };
    paramMd->clear();
    for (int i = 0; i < 3; ++i) {
        memset(buffer, 0, sizeof(buffer));
        size = sizeof(buffer);
        codes_get_string(h, keywords[i], buffer, &size);
        paramMd->append(buffer);
        if (i < 2) {
            paramMd->append(",");
        }
    }
    return 0;
}

/* GRIBFileReader::nextMessage: values size + decoded values in double and float precision */
static int decodeValues(codes_handle* h, double* sum)
{
    size_t nbOfValues = 0;
    CHECK(codes_get_size(h, "values", &nbOfValues) == 0);
    CHECK(nbOfValues > 0);

    double* data = (double*)malloc(nbOfValues * sizeof(double));
    CHECK(data != 0);
    size_t count = nbOfValues;
    CHECK(codes_get_double_array(h, "values", data, &count) == 0);
    CHECK(count == nbOfValues);

    *sum = 0;
    size_t i = 0;
    for (i = 0; i < count; ++i) {
        *sum += data[i];
    }

    /* WITH_NWP_EMULATOR_SINGLE_PRECISION: FIELD_TYPE_REAL is float (src/nwp_emulator/nwp_definitions.h) */
    float* fdata = (float*)malloc(nbOfValues * sizeof(float));
    CHECK(fdata != 0);
    count = nbOfValues;
    CHECK(codes_get_float_array(h, "values", fdata, &count) == 0);
    CHECK(count == nbOfValues);

    /* the emulator feeds the raw values straight into the model: single precision must stay close */
    for (i = 0; i < count; ++i) {
        CHECK(fabs((double)fdata[i] - data[i]) <= 1e-4 * (fabs(data[i]) + 1.0));
    }

    free(data);
    free(fdata);
    return 0;
}

static int testReader(const char* data_dir)
{
    /*
     * Build the emulator input directory: each file holds one model step. The first file is the
     * message of ${data_dir}/reduced_gaussian_surface.grib2 (a GRIB2 reduced Gaussian field with
     * MARS metadata: gridName=N32, shortName=2t, levtype=sfc, level=2), the second one is a copy of
     * that message written with codes_get_message(), as a multio/plume sink would do.
     */
    char input[1024];
    snprintf(input, sizeof(input), "%s/reduced_gaussian_surface.grib2", data_dir);

    int err = 0;
    FILE* file = fopen(input, "rb");
    CHECK(file != 0);
    codes_handle* src = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &err);
    CHECK(src != 0);
    fclose(file);

    const void* buffer = 0;
    size_t size = 0;
    CHECK(codes_get_message(src, &buffer, &size) == 0);
    CHECK(size > 0);

    FILE* out = fopen(stepFile0, "wb");
    CHECK(out != 0);
    CHECK(fwrite(buffer, size, 1, out) == 1);
    CHECK(fclose(out) == 0);

    out = fopen(stepFile1, "wb");
    CHECK(out != 0);
    CHECK(fwrite(buffer, size, 1, out) == 1);
    CHECK(fclose(out) == 0);
    codes_handle_delete(src);

    /* setupReader(): message count and metadata of the first file */
    int count = 0;
    CHECK(openAndCount(stepFile0, &count) == 0);

    file = fopen(stepFile0, "rb");
    CHECK(file != 0);
    codes_handle* h = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &err);
    CHECK(h != 0);

    std::string gridName, paramMd;
    CHECK(readMsgMetadata(h, &gridName, &paramMd) == 0);
    /* the emulator logs "Grid identifier : N32" and uses it to build the Atlas grid */
    CHECK(gridName == "N32");
    /* params are identified by "<shortName>,<levtype>,<level>", level being a numeric key */
    CHECK(paramMd == "2t,sfc,2");

    double sum = 0;
    CHECK(decodeValues(h, &sum) == 0);
    codes_handle_delete(h);
    fclose(file);

    /* validateSrcFiles(): every source file must offer the same grid and the same parameters */
    std::string grid2, param2;
    file = fopen(stepFile1, "rb");
    CHECK(file != 0);
    h = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &err);
    CHECK(h != 0);
    CHECK(readMsgMetadata(h, &grid2, &param2) == 0);
    CHECK(grid2 == gridName);
    CHECK(param2 == paramMd);

    double sum2 = 0;
    CHECK(decodeValues(h, &sum2) == 0);
    /* the two steps are identical fields, the decoded values must be bit-identical */
    CHECK(sum2 == sum);
    codes_handle_delete(h);
    fclose(file);

    CHECK(remove(stepFile0) == 0);
    CHECK(remove(stepFile1) == 0);
    return 0;
}

/*
 * readMsgMetadata() ignores the status of "gridName" only in the second call site; setupReader()
 * aborts the emulator when it is GRIB_NOT_FOUND. Regular lat-lon GRIB2 has no "gridName" in
 * ecCodes, which is why the emulator cannot be started from such input: protect that.
 */
static int testUnsupportedGrid(const char* data_dir)
{
    char input[1024];
    snprintf(input, sizeof(input), "%s/regular_latlon_surface.grib2", data_dir);

    int err = 0;
    FILE* file = fopen(input, "rb");
    CHECK(file != 0);
    codes_handle* h = codes_handle_new_from_file(0, file, PRODUCT_GRIB, &err);
    CHECK(h != 0);
    fclose(file);

    char buffer[64];
    size_t size = sizeof(buffer);
    memset(buffer, 0, sizeof(buffer));
    CHECK(codes_get_string(h, "gridName", buffer, &size) == GRIB_NOT_FOUND);

    /* the other keys the reader uses are all available on that message */
    size = sizeof(buffer);
    memset(buffer, 0, sizeof(buffer));
    CHECK(codes_get_string(h, "shortName", buffer, &size) == 0);
    CHECK(strcmp(buffer, "2t") == 0);

    codes_handle_delete(h);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <data_dir>\n", argv[0]);
        return 1;
    }

    if (testReader(argv[1]) != 0) return 1;
    if (testUnsupportedGrid(argv[1]) != 0) return 1;

    return 0;
}
