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
 * A missing definition file does not end the process. From then on every public function fails with
 * CODES_NO_DEFINITIONS (or gives NULL, or 0 where it answers yes or no), so nothing which was made
 * without the file reaches the program. Syntax errors, and files which are missing altogether and
 * which the library can do without, behave as before.
 *
 * Usage: codes_missing_definitions mode null|handle|syntax definitions_path grib2_file [log] [samples_path]
 *
 *   mode              what is done
 *   null              a definition file is missing: it must be reported
 *   handle            nothing is missing: success
 *   syntax            an error which is not a missing definition file
 *   definitions_path  replaces the whole definitions path, so nothing else is searched
 *   log               install a logging procedure
 *   samples_path      replaces the whole samples path
 *
 * Each case runs in its own process. What a case needs is made before the missing file is met,
 * and most things are done twice: the second call must give the same result as the first.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <atomic>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#ifdef HAVE_ECCODES_CONFIG_H
    #include "eccodes_config.h" /* HAVE_GEOGRAPHY */
#endif
#include "eccodes.h"

#define CHECK(condition)                                                            \
    do {                                                                            \
        if (!(condition)) {                                                         \
            fprintf(stderr, "Check failed at line %d: %s\n", __LINE__, #condition); \
            return 1;                                                               \
        }                                                                           \
    } while (0)

#define REFUSED(call) CHECK((call) == CODES_NO_DEFINITIONS)

enum class Expected
{
    Missing,
    Success,
    OtherError
};

/* Does an error code say what is expected? */
static bool is_expected(Expected expected, int err)
{
    if (expected == Expected::Success)
        return err == CODES_SUCCESS;
    if (expected == Expected::Missing)
        return err == CODES_NO_DEFINITIONS;
    return err != CODES_SUCCESS && err != CODES_NO_DEFINITIONS;
}

static int num_errors = 0;
static int num_fatals = 0;

static void logging_procedure(const codes_context* /*c*/, int level, const char* message)
{
    if (level == CODES_LOG_ERROR)
        num_errors++;
    if (level == CODES_LOG_FATAL)
        num_fatals++;
    if (level != CODES_LOG_DEBUG)
        fprintf(stderr, "logging procedure (level %d): %s\n", level, message);
}

static long read_stream(void* stream, void* buffer, long len)
{
    FILE* f = (FILE*)stream;
    const size_t n = fread(buffer, 1, len, f);
    if (n != (size_t)len && ferror(f))
        return -2;
    return n ? (long)n : -1;
}

static std::vector<unsigned char> read_file(const char* path)
{
    std::vector<unsigned char> data;
    FILE* f = fopen(path, "rb");
    if (!f) {
        perror(path);
        exit(1);
    }
    unsigned char buffer[4096];
    size_t n = 0;
    while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
        data.insert(data.end(), buffer, buffer + n);
    fclose(f);
    return data;
}

/* Two fields in one GRIB2 message: sections 4 to 7 are repeated */
static std::vector<unsigned char> make_multi_field(const std::vector<unsigned char>& message)
{
    size_t offset = 16; /* Length of section 0 */
    while (offset + 5 < message.size() && message[offset + 4] != 4) {
        size_t length = 0;
        for (int i = 0; i < 4; i++)
            length = (length << 8) | message[offset + i];
        offset += length;
    }

    const std::vector<unsigned char> fields(message.begin() + offset, message.end() - 4);
    std::vector<unsigned char> result(message.begin(), message.end() - 4);
    result.insert(result.end(), fields.begin(), fields.end());
    result.insert(result.end(), 4, '7');

    for (int i = 0; i < 8; i++)
        result[8 + i] = (unsigned char)((unsigned long long)result.size() >> (8 * (7 - i)));

    return result;
}

/* The ways to make a handle */
static int check_constructor(const std::string& mode, Expected expected, std::vector<unsigned char> message)
{
    const bool multi_field = mode.find("multi_field") != std::string::npos;
    const bool multi = mode.find("file_multi") == 0 || mode.find("multi_message_multi") == 0;

    if (multi_field)
        message = make_multi_field(message);
    if (multi)
        codes_grib_multi_support_on(NULL);

    /* The file read by the file and stream modes */
    FILE* f = NULL;
    if (mode.find("file") == 0 || mode == "stream") {
        const std::string path = "codes_missing_definitions." + mode + ".grib";
        f = fopen(path.c_str(), "w+b");
        CHECK(f);
        if (mode == "file_gts") {
            codes_gts_header_on(NULL);
            const char header[] = "\001\r\r\n123\r\r\nHTXX01 ECMF 010000\r\r\n";
            CHECK(fwrite(header, 1, strlen(header), f) == strlen(header));
        }
        CHECK(fwrite(message.data(), 1, message.size(), f) == message.size());
        rewind(f);
    }

    void* memory = message.data();
    size_t memory_size = message.size();

    for (int call = 1; call <= 2; call++) {
        codes_handle* h = NULL;
        int err = CODES_SUCCESS;
        bool has_error_code = false;
        fprintf(stderr, "Call %d\n", call);

        /* The second call reads the same input again, except for the second field of a message */
        if (call == 2 && !multi_field) {
            if (f) {
                rewind(f);
                codes_grib_multi_support_reset_file(NULL, f);
            }
            memory = message.data();
            memory_size = message.size();
        }

        if (mode == "file" || mode == "file_gts" || mode == "file_multi" || mode == "file_multi_field") {
            h = codes_handle_new_from_file(NULL, f, PRODUCT_GRIB, &err);
            has_error_code = true;
        }
        else if (mode == "file_headers_only") {
            h = grib_new_from_file(NULL, f, /*headers_only=*/1, &err);
            has_error_code = true;
        }
        else if (mode == "file_any") {
            h = codes_handle_new_from_file(NULL, f, PRODUCT_ANY, &err);
            has_error_code = true;
        }
        else if (mode == "stream") {
            h = codes_handle_new_from_stream(NULL, f, read_stream, &err);
            has_error_code = true;
        }
        else if (mode == "multi_message" || mode == "multi_message_multi" || mode == "multi_message_multi_field") {
            h = codes_grib_handle_new_from_multi_message(NULL, &memory, &memory_size, &err);
            has_error_code = true;
        }
        else if (mode == "message") {
            h = codes_handle_new_from_message(NULL, message.data(), message.size());
        }
        else if (mode == "message_copy") {
            h = codes_handle_new_from_message_copy(NULL, message.data(), message.size());
        }
        else if (mode == "partial_message") {
            h = codes_handle_new_from_partial_message(NULL, message.data(), message.size());
        }
        else if (mode == "partial_message_copy") {
            h = codes_handle_new_from_partial_message_copy(NULL, message.data(), message.size());
        }
        else if (mode == "grib_samples") {
            h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
        }
        else if (mode == "samples") {
            h = codes_handle_new_from_samples(NULL, "GRIB2");
        }
        else {
            fprintf(stderr, "Unknown mode %s\n", mode.c_str());
            return 1;
        }

        fprintf(stderr, "Result: handle=%s err=%d (%s)\n", h ? "yes" : "NULL", err, codes_get_error_message(err));

        CHECK((h != NULL) == (expected == Expected::Success));
        if (has_error_code)
            CHECK(is_expected(expected, err));
        codes_handle_delete(h);
    }

    if (f)
        fclose(f);
    return 0;
}

/* Change the template with the key which selects it, then clone */
static int check_template_change(Expected expected)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    CHECK(h);

    const long numbers[] = { 8, 8, 9 };
    for (long number : numbers) {
        CHECK(is_expected(expected, codes_set_long(h, "productDefinitionTemplateNumber", number)));
        codes_handle* clone = codes_handle_clone(h);
        CHECK((clone != NULL) == (expected == Expected::Success));
        codes_handle_delete(clone);
    }

    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    return 0;
}

/* The setters which change other keys, and with them the templates */
static int check_setter(const std::string& key, Expected expected)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    CHECK(h);
    if (key == "localDefinitionNumber")
        CHECK(codes_set_long(h, "setLocalDefinition", 1) == CODES_SUCCESS);
    const long value = key == "localDefinitionNumber" ? 15 : 1;

    for (int call = 1; call <= 2; call++) {
        const int err = codes_set_long(h, key.c_str(), value);
        long got = 0;
        const int get_err = codes_get_long(h, "productDefinitionTemplateNumber", &got);
        fprintf(stderr, "Result: err=%d (%s)\n", err, codes_get_error_message(err));
        CHECK(is_expected(expected, err));
        /* An error which is not a missing file leaves the handle usable */
        CHECK(get_err == (expected == Expected::Missing ? CODES_NO_DEFINITIONS : CODES_SUCCESS));
        codes_handle* clone = codes_handle_clone(h);
        CHECK((clone != NULL) == (expected != Expected::Missing));
        codes_handle_delete(clone);
    }

    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    return 0;
}

static codes_handle* set_regular_ll(codes_handle* h, bool second_order, const char* extra_key, int* err)
{
    codes_util_grid_spec grid_spec = {};
    grib_util_packing_spec packing_spec = {};
    double values[16];
    for (int i = 0; i < 16; i++)
        values[i] = 1.5 + i * i;

    grid_spec.grid_type = GRIB_UTIL_GRID_SPEC_REGULAR_LL;
    grid_spec.Ni = grid_spec.Nj = 4;
    grid_spec.iDirectionIncrementInDegrees = 1;
    grid_spec.jDirectionIncrementInDegrees = 1;
    grid_spec.latitudeOfFirstGridPointInDegrees = 3;
    grid_spec.longitudeOfLastGridPointInDegrees = 3;

    if (second_order) {
        packing_spec.packing = GRIB_UTIL_PACKING_USE_PROVIDED;
        packing_spec.packing_type = GRIB_UTIL_PACKING_TYPE_GRID_SECOND_ORDER;
        packing_spec.accuracy = GRIB_UTIL_ACCURACY_USE_PROVIDED_BITS_PER_VALUES;
        packing_spec.bitsPerValue = 16;
    }
    if (extra_key) {
        packing_spec.extra_settings[0].name = extra_key;
        packing_spec.extra_settings[0].type = CODES_TYPE_LONG;
        packing_spec.extra_settings[0].long_value = 1;
        packing_spec.extra_settings_count = 1;
    }

    return codes_grib_util_set_spec(h, &grid_spec, &packing_spec, 0, values, 16, err);
}

/*
 * codes_grib_util_set_spec, when a step of it cannot load what it needs:
 * set_spec*     a sample which it loads
 * second_order* the definitions of the second order packing
 * spec:<key>    a key set on the way, as one of the setters
 */
static int check_set_spec(const std::string& mode, Expected expected, const std::vector<unsigned char>& message)
{
    const bool grib1 = mode.find("grib1") != std::string::npos;
    const bool second_order = mode.find("second_order") == 0;
    const std::string key = mode.find("spec:") == 0 ? mode.substr(5) : "";

    codes_handle* h = mode == "set_spec"
                        ? codes_handle_new_from_message_copy(NULL, message.data(), message.size())
                        : codes_grib_handle_new_from_samples(NULL, grib1 ? "regular_ll_pl_grib1" : "regular_ll_pl_grib2");
    CHECK(h);

    for (int call = 1; call <= 2; call++) {
        int err = CODES_SUCCESS;
        codes_handle* result = set_regular_ll(h, second_order, key.empty() ? NULL : key.c_str(), &err);
        fprintf(stderr, "Result: handle=%s err=%d (%s)\n", result ? "yes" : "NULL", err, codes_get_error_message(err));
        CHECK((result != NULL) == (expected == Expected::Success));
        CHECK(is_expected(expected, err));
        if (result && second_order) {
            char packing_type[128] = "";
            size_t len = sizeof(packing_type);
            codes_handle* clone = codes_handle_clone(result);
            CHECK(clone);
            CHECK(codes_get_string(clone, "packingType", packing_type, &len) == CODES_SUCCESS);
            CHECK(strcmp(packing_type, "grid_second_order") == 0);
            codes_handle_delete(clone);
        }
        codes_handle_delete(result);
    }

    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    return 0;
}

/* Copy the local section into a message of another centre, whose local definitions are only then needed */
static int check_sections_copy(Expected expected)
{
    codes_handle* hfrom = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    codes_handle* hto = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    CHECK(hfrom && hto);
    CHECK(codes_set_long(hfrom, "setLocalDefinition", 1) == CODES_SUCCESS);
    CHECK(codes_set_long(hto, "centre", 85) == CODES_SUCCESS);

    for (int call = 1; call <= 2; call++) {
        int err = CODES_SUCCESS;
        codes_handle* h = codes_grib_util_sections_copy(hfrom, hto, GRIB_SECTION_LOCAL, &err);
        fprintf(stderr, "Result: handle=%s err=%d (%s)\n", h ? "yes" : "NULL", err, codes_get_error_message(err));
        CHECK((h != NULL) == (expected == Expected::Success));
        CHECK(is_expected(expected, err));
        codes_handle_delete(h);
    }

    CHECK(codes_handle_delete(hfrom) == CODES_SUCCESS);
    CHECK(codes_handle_delete(hto) == CODES_SUCCESS);
    return 0;
}

/* A handle whose template could not be changed is used to make another one */
static int check_changed_handle(const std::string& mode, Expected expected)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    codes_handle* hto = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    CHECK(h && hto);

    /* Without values, a headers-only clone is a plain clone */
    std::vector<double> values(496);
    for (size_t i = 0; i < values.size(); i++)
        values[i] = (double)i;
    CHECK(codes_set_long(h, "bitsPerValue", 16) == CODES_SUCCESS);
    CHECK(codes_set_double_array(h, "values", values.data(), values.size()) == CODES_SUCCESS);

    CHECK(is_expected(expected, codes_set_long(h, "productDefinitionTemplateNumber", 8)));

    for (int call = 1; call <= 2; call++) {
        codes_handle* result = NULL;
        int err = CODES_SUCCESS;
        if (mode == "sections_copy_changed") {
            result = codes_grib_util_sections_copy(h, hto, GRIB_SECTION_PRODUCT, &err);
            CHECK(is_expected(expected, err));
        }
        else if (mode == "set_spec_changed") {
            result = set_regular_ll(h, false, NULL, &err);
            CHECK(is_expected(expected, err));
        }
        else {
            result = codes_handle_clone_headers_only(h);
        }
        fprintf(stderr, "Result: handle=%s err=%d (%s)\n", result ? "yes" : "NULL", err, codes_get_error_message(err));
        CHECK((result != NULL) == (expected == Expected::Success));
        codes_handle_delete(result);
    }

    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    CHECK(codes_handle_delete(hto) == CODES_SUCCESS);
    return 0;
}

/* A concept file which includes a missing file, or has a syntax error: none of its entries are used */
static int check_broken_concept(Expected expected, const char* key)
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    /* The concepts which are needed to make the handle are met here */
    if (!h && expected == Expected::Missing && strcmp(key, "typeOfLevel") == 0)
        return 0;
    CHECK(h);

    for (int call = 1; call <= 2; call++) {
        char name[128] = "";
        size_t len = sizeof(name);
        const int err = codes_get_string(h, key, name, &len);
        fprintf(stderr, "Result: %s=%s err=%d\n", key, name, err);
        if (expected == Expected::Missing)
            CHECK(err == CODES_NO_DEFINITIONS);
        else
            CHECK(err != CODES_NO_DEFINITIONS && strcmp(name, "partial") != 0);
    }

    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    return 0;
}

/* BUFR sequences are a hash array */
static int check_hash_array(Expected expected)
{
    codes_handle* h = codes_bufr_handle_new_from_samples(NULL, "BUFR4");
    CHECK(h);

    for (int call = 1; call <= 3; call++) {
        size_t size = 0;
        int err = codes_set_long(h, "unexpandedDescriptors", 301011);
        if (!err)
            err = codes_get_size(h, "expandedDescriptors", &size);
        fprintf(stderr, "Result: err=%d (%s) size=%zu\n", err, codes_get_error_message(err), size);
        CHECK(is_expected(expected, err));
        if (expected == Expected::Success)
            CHECK(size == 3);
    }

    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    return 0;
}

/* The missing file is met while an index or a fieldset is filled: the caller gets an error and no object */
static int check_collection(const std::string& mode, Expected expected, const char* path)
{
    for (int call = 1; call <= 2; call++) {
        int err = CODES_SUCCESS;
        if (mode == "index_of_concept") {
            codes_index* index = codes_index_new_from_file(NULL, path, "typeOfLevel", &err);
            CHECK((index != NULL) == (expected == Expected::Success));
            if (index)
                codes_index_delete(index);
        }
        else {
            const char* files[] = { path };
            const char* columns[] = { "typeOfLevel" };
            codes_fieldset* set = codes_fieldset_new_from_files(NULL, files, 1, columns, 1, NULL, NULL, &err);
            CHECK((set != NULL) == (expected == Expected::Success));
            if (set)
                codes_fieldset_delete(set);
        }
        fprintf(stderr, "Result: err=%d (%s)\n", err, codes_get_error_message(err));
        CHECK(is_expected(expected, err));
    }
    return 0;
}

/* After a missing file has been met: every group of functions once */
static int check_after_first_error(const char* path, const std::vector<unsigned char>& message)
{
    /* Everything which needs definitions is made first */
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    codes_handle* other = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    codes_handle* bufr = codes_bufr_handle_new_from_samples(NULL, "BUFR4");
    CHECK(h && other && bufr);
    CHECK(codes_set_long(bufr, "unpack", 1) == CODES_SUCCESS);

    int err = CODES_SUCCESS;
#ifdef HAVE_GEOGRAPHY
    codes_iterator* iterator = codes_grib_iterator_new(h, 0, &err);
    CHECK(iterator);
    codes_nearest* nearest = codes_grib_nearest_new(h, &err);
    CHECK(nearest);
#endif
    codes_keys_iterator* keys = codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS, "ls");
    CHECK(keys && codes_keys_iterator_next(keys) == 1);
    codes_bufr_keys_iterator* bufr_keys = codes_bufr_keys_iterator_new(bufr, 0);
    CHECK(bufr_keys && codes_bufr_keys_iterator_next(bufr_keys) == 1);
    codes_index* index = codes_index_new_from_file(NULL, path, "shortName", &err);
    CHECK(index);
    CHECK(codes_index_select_string(index, "shortName", "t") == CODES_SUCCESS);
    const char* files[] = { path };
    const char* columns[] = { "shortName" };
    codes_fieldset* fieldset = codes_fieldset_new_from_files(NULL, files, 1, columns, 1, NULL, NULL, &err);
    CHECK(fieldset && codes_fieldset_count(fieldset) == 1);
    codes_multi_handle* multi = codes_grib_multi_handle_new(NULL);
    CHECK(multi && codes_grib_multi_handle_append(h, 0, multi) == CODES_SUCCESS);
    FILE* in = fopen(path, "rb");
    FILE* out = fopen("codes_missing_definitions.after.out", "w+b");
    CHECK(in && out);

    /* The missing file */
    REFUSED(codes_set_long(other, "setLocalDefinition", 1));

    long long_value = 0;
    double double_value = 0;
    char string_value[64] = "";
    size_t size = sizeof(string_value);
    int type = 0;
    std::vector<double> values(10000), lats(10000), lons(10000);
    size_t count = values.size();
    const void* bytes = NULL;
    std::vector<unsigned char> buffer(message.size() + 100);
    off_t offset = 0;
    ProductKind kind = PRODUCT_ANY;

    /* Get */
    REFUSED(codes_get_long(h, "centre", &long_value));
    REFUSED(codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &double_value));
    REFUSED(codes_get_string(h, "shortName", string_value, &size));
    REFUSED(codes_get_size(h, "values", &size));
    REFUSED(codes_get_length(h, "centre", &size));
    REFUSED(codes_get_offset(h, "section4Length", &size));
    REFUSED(codes_get_native_type(h, "centre", &type));
    REFUSED(codes_get_double_array(h, "values", values.data(), &count));
    REFUSED(codes_get_long_array(h, "centre", &long_value, &size));
    REFUSED(codes_get_double_element(h, "values", 0, &double_value));
    CHECK(codes_is_defined(h, "centre") == 0);
    err = CODES_SUCCESS;
    CHECK(codes_is_missing(h, "level", &err) == 0 && err == CODES_NO_DEFINITIONS);
    err = CODES_SUCCESS;
    CHECK(codes_key_is_computed(h, "centre", &err) == 0 && err == CODES_NO_DEFINITIONS);
    err = CODES_SUCCESS;
    CHECK(codes_bufr_key_is_header(bufr, "edition", &err) == 0 && err == CODES_NO_DEFINITIONS);

    /* Set */
    size = 4;
    REFUSED(codes_set_long(h, "centre", 85));
    REFUSED(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", 1));
    REFUSED(codes_set_string(h, "stepType", "accum", &size));
    REFUSED(codes_set_missing(h, "scaleFactorOfFirstFixedSurface"));
    REFUSED(codes_set_double_array(h, "values", values.data(), 496));
    codes_values value_to_set = {};
    value_to_set.name = "centre";
    value_to_set.type = CODES_TYPE_LONG;
    value_to_set.long_value = 85;
    REFUSED(codes_set_values(h, &value_to_set, 1));

    /* Message */
    size = buffer.size();
    REFUSED(codes_get_message(h, &bytes, &size));
    REFUSED(codes_get_message_size(h, &size));
    REFUSED(codes_get_message_copy(h, buffer.data(), &size));
    REFUSED(codes_get_message_offset(h, &offset));
    REFUSED(codes_get_product_kind(h, &kind));
    REFUSED(codes_write_message(h, "codes_missing_definitions.after.grib", "w"));
    REFUSED(codes_copy_key(h, other, "centre", CODES_TYPE_UNDEFINED));
    REFUSED(codes_copy_namespace(other, "ls", h));
    REFUSED(codes_grib_get_data(h, lats.data(), lons.data(), values.data()));
    int number = 0;
    REFUSED(codes_count_in_file(NULL, in, &number));

    /* New handles, copies and clones */
    CHECK(!codes_handle_clone(h));
    CHECK(!codes_handle_clone_headers_only(h));
    err = CODES_SUCCESS;
    CHECK(!codes_grib_util_sections_copy(h, h, GRIB_SECTION_PRODUCT, &err) && err == CODES_NO_DEFINITIONS);
    err = CODES_SUCCESS;
    CHECK(!set_regular_ll(h, false, NULL, &err) && err == CODES_NO_DEFINITIONS);
    const ProductKind products[] = { PRODUCT_GRIB, PRODUCT_ANY, PRODUCT_BUFR, PRODUCT_GTS, PRODUCT_METAR };
    /* The functions which read the next message still read it, so that the file advances: the error for
     * a message, and none at the end of the file, where a loop over the messages ends */
    for (ProductKind product : products) {
        rewind(in);
        err = CODES_SUCCESS;
        CHECK(!codes_handle_new_from_file(NULL, in, product, &err));
        fprintf(stderr, "Result: product=%d err=%d (%s)\n", (int)product, err, codes_get_error_message(err));
        if (product == PRODUCT_GRIB || product == PRODUCT_ANY) {
            CHECK(err == CODES_NO_DEFINITIONS);
            err = CODES_SUCCESS;
            CHECK(!codes_handle_new_from_file(NULL, in, product, &err) && err == CODES_SUCCESS); /* The end */
        }
    }
    rewind(in);
    err = CODES_SUCCESS;
    CHECK(!codes_grib_handle_new_from_file(NULL, in, &err) && err == CODES_NO_DEFINITIONS);
    err = CODES_SUCCESS;
    CHECK(!codes_grib_handle_new_from_file(NULL, in, &err) && err == CODES_SUCCESS); /* The end */
    rewind(in);
    err = CODES_SUCCESS;
    CHECK(!grib_new_from_file(NULL, in, 1, &err) && err == CODES_NO_DEFINITIONS);
    rewind(in);
    err = CODES_SUCCESS;
    CHECK(!codes_handle_new_from_stream(NULL, in, read_stream, &err) && err == CODES_NO_DEFINITIONS);
    std::vector<unsigned char> copy = message;
    void* memory = copy.data();
    size_t memory_size = copy.size();
    err = CODES_SUCCESS;
    CHECK(!codes_grib_handle_new_from_multi_message(NULL, &memory, &memory_size, &err) && err == CODES_NO_DEFINITIONS);
    CHECK(!codes_handle_new_from_message(NULL, message.data(), message.size()));
    CHECK(!codes_handle_new_from_message_copy(NULL, message.data(), message.size()));
    CHECK(!codes_handle_new_from_partial_message(NULL, message.data(), message.size()));
    CHECK(!codes_handle_new_from_partial_message_copy(NULL, message.data(), message.size()));
    CHECK(!codes_handle_new_from_samples(NULL, "GRIB2"));
    CHECK(!codes_grib_handle_new_from_samples(NULL, "GRIB2"));
    CHECK(!codes_bufr_handle_new_from_samples(NULL, "BUFR4"));

#ifdef HAVE_GEOGRAPHY
    /* Iterators */
    err = CODES_SUCCESS;
    CHECK(!codes_grib_iterator_new(h, 0, &err) && err == CODES_NO_DEFINITIONS);
    CHECK(codes_grib_iterator_has_next(iterator) == 0);
    CHECK(codes_grib_iterator_next(iterator, &lats[0], &lons[0], &values[0]) == 0);
    CHECK(codes_grib_iterator_previous(iterator, &lats[0], &lons[0], &values[0]) == 0);
    REFUSED(codes_grib_iterator_reset(iterator));
    err = CODES_SUCCESS;
    CHECK(!codes_grib_nearest_new(h, &err) && err == CODES_NO_DEFINITIONS);
    int indexes[4] = { 0 };
    size = 4;
    REFUSED(codes_grib_nearest_find(nearest, h, 0, 0, 0, lats.data(), lons.data(), values.data(), lats.data() + 4, indexes, &size));
#endif

    /* Keys iterators */
    CHECK(!codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS, "ls"));
    CHECK(codes_keys_iterator_next(keys) == 0);
    CHECK(!codes_keys_iterator_get_name(keys));
    size = 1;
    REFUSED(codes_keys_iterator_get_long(keys, &long_value, &size));
    CHECK(!codes_bufr_keys_iterator_new(bufr, 0));
    CHECK(!codes_bufr_data_section_keys_iterator_new(bufr));
    CHECK(codes_bufr_keys_iterator_next(bufr_keys) == 0);
    CHECK(!codes_bufr_keys_iterator_get_name(bufr_keys));

    /* Index */
    err = CODES_SUCCESS;
    CHECK(!codes_index_new(NULL, "shortName", &err) && err == CODES_NO_DEFINITIONS);
    err = CODES_SUCCESS;
    CHECK(!codes_index_new_from_file(NULL, path, "shortName", &err) && err == CODES_NO_DEFINITIONS);
    REFUSED(codes_index_add_file(index, path));
    REFUSED(codes_index_select_string(index, "shortName", "t"));
    REFUSED(codes_index_get_size(index, "shortName", &size));
    err = CODES_SUCCESS;
    CHECK(!codes_handle_new_from_index(index, &err) && err == CODES_NO_DEFINITIONS);
    REFUSED(codes_index_write(index, "codes_missing_definitions.after.idx"));

    /* Fieldset */
    CHECK(codes_fieldset_count(fieldset) == 0);
    err = CODES_SUCCESS;
    CHECK(!codes_fieldset_next_handle(fieldset, &err) && err == CODES_NO_DEFINITIONS);
    err = CODES_SUCCESS;
    CHECK(!codes_fieldset_new_from_files(NULL, files, 1, columns, 1, NULL, NULL, &err) && err == CODES_NO_DEFINITIONS);

    /* Multi-handle and dump: nothing is written */
    CHECK(!codes_grib_multi_handle_new(NULL));
    REFUSED(codes_grib_multi_handle_append(h, 0, multi));
    REFUSED(codes_grib_multi_handle_write(multi, out));
    codes_dump_content(h, out, "wmo", 0, NULL);
    CHECK(ftell(out) == 0);

    /* Still working */
    long npoints = 0, ilon_first = 0, ilon_last = 0;
    codes_get_reduced_row(20, 0, 359, &npoints, &ilon_first, &ilon_last);
    CHECK(npoints == 20);
    CHECK(codes_context_get_default());
    CHECK(codes_definition_path(NULL));
    CHECK(codes_get_api_version() > 0);
    CHECK(strlen(codes_get_error_message(CODES_NO_DEFINITIONS)) > 0);
    CHECK(codes_is_feature_enabled("MEMFS") >= 0);

    /* Everything can be deleted */
#ifdef HAVE_GEOGRAPHY
    CHECK(codes_grib_iterator_delete(iterator) == CODES_SUCCESS);
    CHECK(codes_grib_nearest_delete(nearest) == CODES_SUCCESS);
#endif
    CHECK(codes_keys_iterator_delete(keys) == CODES_SUCCESS);
    codes_bufr_keys_iterator_delete(bufr_keys);
    /* The fieldset first: the index frees the file which both use (also with all definitions) */
    codes_fieldset_delete(fieldset);
    codes_index_delete(index);
    CHECK(codes_grib_multi_handle_delete(multi) == CODES_SUCCESS);
    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    CHECK(codes_handle_delete(other) == CODES_SUCCESS);
    CHECK(codes_handle_delete(bufr) == CODES_SUCCESS);
    fclose(in);
    fclose(out);
    return 0;
}

#ifdef HAVE_GEOGRAPHY
/* One thread iterates over the values of a good handle while another one meets the missing file */
static int check_threads()
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    codes_handle* other = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    CHECK(h && other);
    int err = CODES_SUCCESS;
    codes_iterator* iterator = codes_grib_iterator_new(h, 0, &err);
    CHECK(iterator);
    size_t size = 0;
    CHECK(codes_get_size(h, "values", &size) == CODES_SUCCESS);

    std::atomic<int> loops{ 0 };
    std::atomic<bool> met{ false };
    std::atomic<bool> overrun{ false };
    std::atomic<bool> still_working{ false };
    std::thread reader([&]() {
        std::vector<double> values(size);
        double lat = 0, lon = 0, value = 0;
        for (;;) {
            /* Once the other thread is back, a new loop over the values must not start */
            const bool last = met;
            if (codes_grib_iterator_reset(iterator) != CODES_SUCCESS)
                return;
            if (last) {
                still_working = true;
                return;
            }
            size_t n = 0;
            while (codes_grib_iterator_next(iterator, &lat, &lon, &value)) {
                if (n >= size) {
                    overrun = true;
                    return;
                }
                values[n++] = value;
            }
            loops++;
        }
    });

    while (loops == 0)
        std::this_thread::yield();
    const int set_err = codes_set_long(other, "setLocalDefinition", 1);
    met = true;
    reader.join();

    CHECK(set_err == CODES_NO_DEFINITIONS);
    CHECK(!still_working);
    CHECK(!overrun);
    CHECK(codes_grib_iterator_delete(iterator) == CODES_SUCCESS);
    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    CHECK(codes_handle_delete(other) == CODES_SUCCESS);
    return 0;
}
#endif

/* The missing file is met while an index is made on a file which a fieldset holds: the fieldset can
 * still be deleted */
static int check_fieldset_index(const char* path)
{
    const char* files[] = { path };
    const char* columns[] = { "edition" };
    int err = CODES_SUCCESS;
    codes_fieldset* set = codes_fieldset_new_from_files(NULL, files, 1, columns, 1, NULL, NULL, &err);
    CHECK(set);
    CHECK(!codes_index_new_from_file(NULL, path, "shortName", &err) && err == CODES_NO_DEFINITIONS);
    codes_fieldset_delete(set);
    return 0;
}

/* A logging procedure which dumps the action tree: the dump must not log, or the two would call each
 * other without end */
static FILE* dump_from_log_out = NULL;
static int log_depth = 0;
static int deepest_log = 0;

static void dumping_logging_procedure(const codes_context* /*c*/, int level, const char* message)
{
    if (level == CODES_LOG_DEBUG)
        return;
    fprintf(stderr, "logging procedure (level %d): %s\n", level, message);
    if (++log_depth > deepest_log)
        deepest_log = log_depth;
    if (log_depth < 5) /* Stop the recursion which is looked for */
        codes_dump_action_tree(codes_context_get_default(), dump_from_log_out);
    log_depth--;
}

static int check_dump_from_log(Expected expected)
{
    dump_from_log_out = fopen("codes_missing_definitions.log_tree.out", "w+b");
    CHECK(dump_from_log_out);
    codes_context_set_logging_proc(NULL, dumping_logging_procedure);

    if (expected == Expected::Missing) {
        CHECK(!codes_grib_handle_new_from_samples(NULL, "GRIB2"));
        CHECK(deepest_log == 1);
    }
    codes_dump_action_tree(codes_context_get_default(), dump_from_log_out);
    /* Nothing is loaded, or a file is missing: nothing is dumped and nothing is logged */
    CHECK(deepest_log == (expected == Expected::Missing ? 1 : 0));
    CHECK(ftell(dump_from_log_out) == 0);

    codes_context_set_logging_proc(NULL, NULL);
    fclose(dump_from_log_out);
    return 0;
}

/* The functions which return nothing and take no handle can always be called */
static int check_void_functions(Expected expected)
{
    codes_context* c = codes_context_get_default();
    codes_context_set_logging_proc(c, logging_procedure);
    FILE* out = fopen("codes_missing_definitions.tree.out", "w+b");
    CHECK(out);

    if (expected == Expected::Missing)
        CHECK(!codes_grib_handle_new_from_samples(NULL, "GRIB2"));

    /* Nothing to dump: nothing was loaded, or a definition file is missing. Nothing is logged */
    const int errors_before = num_errors;
    codes_dump_action_tree(c, out);
    CHECK(ftell(out) == 0);
    CHECK(num_errors == errors_before);

    if (expected == Expected::Success) {
        codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
        CHECK(h);
        codes_dump_action_tree(c, out);
        CHECK(ftell(out) > 0);
        CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    }

    long npoints = 0, ilon_first = 0, ilon_last = 0;
    double first = 0, last = 0;
    codes_get_reduced_row(20, 0, 359, &npoints, &ilon_first, &ilon_last);
    CHECK(npoints == 20);
    codes_get_reduced_row_p(20, 0, 359, &npoints, &first, &last);
    CHECK(npoints == 20);
    codes_gts_header_on(c);
    codes_gts_header_off(c);
    codes_gribex_mode_on(c);
    codes_gribex_mode_off(c);
    codes_grib_multi_support_on(c);
    codes_grib_multi_support_reset_file(c, out);
    codes_grib_multi_support_off(c);
    codes_bufr_multi_element_constant_arrays_on(c);
    codes_bufr_multi_element_constant_arrays_off(c);
    codes_context_set_debug(c, 0);
    codes_context_set_data_quality_checks(c, 0);
    codes_context_set_print_proc(c, NULL);
    codes_context_set_logging_file(c, stderr);
    codes_context_set_logging_proc(c, NULL);
    codes_fieldset_rewind(NULL);
    codes_print_api_version(out);
    codes_context_delete(c);
    fclose(out);
    return 0;
}

/* What a callback of the user does: it meets the missing file, and goes on to use the library */
static codes_handle* callback_handle = NULL;
static codes_handle* callback_other = NULL;
static codes_bufr_header* callback_headers = NULL;
static int callback_calls = 0;
static int callback_successes = 0;

static void use_library_in_callback()
{
    static bool inside = false;
    if (inside || callback_calls || !callback_handle)
        return;
    inside = true;
    callback_calls++;

    long value = 0;
    char string_value[64] = "";
    size_t size = sizeof(string_value);
    if (codes_set_long(callback_other, "setLocalDefinition", 1) != CODES_NO_DEFINITIONS)
        callback_successes++;
    if (codes_get_long(callback_handle, "centre", &value) != CODES_NO_DEFINITIONS)
        callback_successes++;
    if (codes_bufr_header_get_string(callback_headers, "edition", string_value, &size) != CODES_NO_DEFINITIONS)
        callback_successes++;
    codes_handle* h = codes_handle_new_from_samples(NULL, "GRIB2");
    if (h)
        callback_successes++;
    codes_handle_delete(h);
    inside = false;
}

static long calling_read_stream(void* stream, void* buffer, long len)
{
    use_library_in_callback();
    return read_stream(stream, buffer, len);
}

static void calling_print_procedure(const codes_context* /*c*/, void* descriptor, const char* message)
{
    use_library_in_callback();
    fputs(message, (FILE*)descriptor);
}

static void calling_assertion_procedure(const char* message)
{
    fprintf(stderr, "assertion procedure: %s\n", message);
    use_library_in_callback();
    throw std::runtime_error(message);
}

static int check_reentrant(const std::string& mode, const char* path)
{
    const std::string bufr_path = std::string(path, strlen(path) - strlen("GRIB2.tmpl")) + "BUFR4.tmpl";
    int number = 0;
    CHECK(codes_bufr_extract_headers_malloc(NULL, bufr_path.c_str(), &callback_headers, &number, 0) == CODES_SUCCESS);
    CHECK(number == 1);
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    callback_other = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    CHECK(h && callback_other);
    FILE* in = fopen(path, "rb");
    FILE* out = fopen("codes_missing_definitions.callback.out", "w+b");
    CHECK(in && out);
    callback_handle = h;

    if (mode == "reentrant_stream") {
        int err = CODES_SUCCESS;
        CHECK(!codes_handle_new_from_stream(NULL, in, calling_read_stream, &err) && err == CODES_NO_DEFINITIONS);
    }
    else if (mode == "reentrant_print") {
        codes_context_set_print_proc(NULL, calling_print_procedure);
        codes_dump_action_tree(codes_context_get_default(), out);
    }
    else {
        codes_set_codes_assertion_failed_proc(calling_assertion_procedure);
        codes_dump_action_tree(codes_context_get_default(), NULL);
    }
    CHECK(callback_calls > 0);
    CHECK(callback_successes == 0);

    /* Also after the callback has returned */
    long value = 0;
    REFUSED(codes_get_long(h, "centre", &value));

    callback_handle = NULL;
    free(callback_headers);
    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    CHECK(codes_handle_delete(callback_other) == CODES_SUCCESS);
    fclose(in);
    fclose(out);
    return 0;
}

/* A logging procedure which calls the library */
static codes_handle* handle_for_log = NULL;
static bool missing_file_logged = false;
static int calls_from_log = 0;
static int successes_after_missing = 0;

static void calling_logging_procedure(const codes_context* /*c*/, int level, const char* message)
{
    static bool inside = false;
    if (level != CODES_LOG_DEBUG)
        fprintf(stderr, "logging procedure (level %d): %s\n", level, message);
    if (strstr(message, "not_there"))
        missing_file_logged = true;
    if (inside || level == CODES_LOG_DEBUG || !handle_for_log)
        return;

    inside = true;
    long edition = 0;
    const bool got = codes_get_long(handle_for_log, "edition", &edition) == CODES_SUCCESS;
    codes_handle* h = codes_handle_new_from_samples(NULL, "GRIB2");
    if (missing_file_logged) {
        calls_from_log++;
        if (got || h)
            successes_after_missing++;
    }
    codes_handle_delete(h);
    inside = false;
}

static int check_reentrant_log()
{
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    codes_handle* other = codes_grib_handle_new_from_samples(NULL, "GRIB2");
    CHECK(h && other);
    handle_for_log = h;
    codes_context_set_logging_proc(NULL, calling_logging_procedure);

    REFUSED(codes_set_long(other, "setLocalDefinition", 1));
    CHECK(missing_file_logged);
    CHECK(calls_from_log > 0);
    CHECK(successes_after_missing == 0);

    handle_for_log = NULL;
    CHECK(codes_handle_delete(h) == CODES_SUCCESS);
    CHECK(codes_handle_delete(other) == CODES_SUCCESS);
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 5) {
        fprintf(stderr, "Usage: %s mode null|handle|syntax definitions_path grib2_file [log] [samples_path]\n", argv[0]);
        return 1;
    }
    const std::string mode = argv[1];
    const Expected expected = strcmp(argv[2], "null") == 0   ? Expected::Missing
                            : strcmp(argv[2], "handle") == 0 ? Expected::Success
                                                             : Expected::OtherError;
    bool with_log = false;

    codes_context_set_definitions_path(NULL, argv[3]);
    for (int i = 5; i < argc; i++) {
        if (strcmp(argv[i], "log") == 0)
            with_log = true;
        else
            codes_context_set_samples_path(NULL, argv[i]);
    }
    if (with_log)
        codes_context_set_logging_proc(NULL, logging_procedure);

    const char* path = argv[4];
    int result = 0;

    if (mode == "template_change")
        result = check_template_change(expected);
    else if (mode.find("set:") == 0)
        result = check_setter(mode.substr(4), expected);
    else if (mode.find("spec:") == 0 || mode.find("set_spec") == 0 || mode.find("second_order") == 0) {
        if (mode == "set_spec_changed")
            result = check_changed_handle(mode, expected);
        else
            result = check_set_spec(mode, expected, read_file(path));
    }
    else if (mode == "sections_copy")
        result = check_sections_copy(expected);
    else if (mode == "sections_copy_changed" || mode == "headers_only_changed")
        result = check_changed_handle(mode, expected);
    else if (mode.find("concept:") == 0)
        result = check_broken_concept(expected, mode.substr(8).c_str());
    else if (mode == "hash_array")
        result = check_hash_array(expected);
    else if (mode == "index_of_concept" || mode == "fieldset_of_concept")
        result = check_collection(mode, expected, path);
    else if (mode == "after_first_error")
        result = check_after_first_error(path, read_file(path));
#ifdef HAVE_GEOGRAPHY
    else if (mode == "threads")
        result = check_threads();
#endif
    else if (mode == "reentrant_log")
        result = check_reentrant_log();
    else if (mode.find("reentrant_") == 0)
        result = check_reentrant(mode, path);
    else if (mode == "fieldset_index")
        result = check_fieldset_index(path);
    else if (mode == "dump_from_log")
        result = check_dump_from_log(expected);
    else if (mode == "void_functions")
        result = check_void_functions(expected);
    else
        result = check_constructor(mode, expected, read_file(path));

    /* A missing file is logged as an error, never as fatal */
    if (result == 0 && with_log && expected == Expected::Missing) {
        CHECK(num_errors > 0);
        CHECK(num_fatals == 0);
    }
    return result;
}
