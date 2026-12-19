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
 * Repository: https://github.com/ecmwf/cfgrib
 * Python application: it uses the ecCodes Python bindings ("eccodes", a thin wrapper of the
 * C API), which are replicated here with their C equivalents.
 *
 * Replicated call sites (paths relative to the repo root), all in cfgrib/messages.py unless
 * stated otherwise:
 *   - line 35: eccodes.codes_get_api_version() captured at import time and reported by
 *     cfgrib/__main__.py ("Found: ecCodes v%s") and in the dataset "history" attribute
 *     (cfgrib/dataset.py:659).
 *   - line 43: eccodes.codes_grib_multi_support_off() at import time; lines 49/55/61/59:
 *     codes_grib_multi_support_on() / codes_grib_multi_support_reset_file() /
 *     codes_grib_multi_support_off() in the multi_enabled() context manager used when reading
 *     additional fields of a message (Message.from_file with field_in_message > 0, line 100).
 *   - line 97: eccodes.codes_grib_new_from_file(file) for sequential/offset random access:
 *     FileStream.__getitem__ (messages.py:339) opens the file, seeks to a stored byte offset and
 *     decodes the message found there; offsets come from the "offset" key read with
 *     message_get("offset", int) (messages.py:293). EOF is signalled by the binding returning
 *     None (GRIB_END_OF_FILE), which from_file turns into EOFError (line 104).
 *   - line 111: eccodes.codes_new_from_samples(sample_name, CODES_PRODUCT_GRIB) in
 *     Message.from_sample_name; sample names follow the "{geography}_{vertical}_grib{edition}"
 *     template of cfgrib/xarray_to_grib.py:132 (e.g. "regular_ll_sfc_grib2").
 *   - line 117: eccodes.codes_clone(message.codes_id) in Message.from_message (used by
 *     cfgrib/xarray_to_grib.py to build messages from a template).
 *   - line 125: eccodes.codes_release(self.codes_id) in Message.__del__.
 *   - lines 128-156: Message.message_get/message_set: codes_get_size decides scalar vs array;
 *     codes_get/codes_get_array with key_type None -> the type reported by
 *     codes_get_native_type, "int" -> codes_get_long, "float" -> codes_get_double, "str" ->
 *     codes_get_string; arrays -> codes_get_long_array/codes_get_double_array/
 *     codes_get_string_array; codes_set/codes_set_array; KeyValueNotFoundError (GRIB_NOT_FOUND)
 *     is caught and re-raised as KeyError or mapped to a default; GribInternalError with
 *     ReadOnlyError (GRIB_READ_ONLY) silently ignored in __setitem__ (computed/read-only keys).
 *   - line 158: eccodes.codes_keys_iterator_{new,next,get_name,delete} in
 *     Message.message_grib_keys, called with namespace=None by __iter__/__len__.
 *   - line 197: eccodes.codes_write(self.codes_id, file) in Message.write (the binding
 *     implements it as codes_get_message + fwrite).
 *   - line 28 (MISSING_VAUE_INDICATOR) + __attrs_post_init__ (line 88): every message gets
 *     "missingValue" = np.finfo(np.float32).max == FLT_MAX set on it.
 *   - cfgrib/dataset.py:35-60: edition-independent keys read from every message
 *     (GLOBAL_ATTRIBUTES_KEYS/DATA_ATTRIBUTES_KEYS/EXTRA_DATA_ATTRIBUTES_KEYS), e.g. "edition",
 *     "centre", "centreDescription", "subCentre", "paramId", "dataType", "numberOfPoints",
 *     "typeOfLevel", "stepUnits", "stepType", "gridType", "uvRelativeToGrid", "shortName",
 *     "units", "name", "cfName", "cfVarName".
 *   - cfgrib/xarray_to_grib.py:84-96: keys set when encoding a regular_ll field: "Ni", "Nj",
 *     "longitudeOfFirstGridPointInDegrees", "longitudeOfLastGridPointInDegrees",
 *     "latitudeOfFirstGridPointInDegrees", "latitudeOfLastGridPointInDegrees",
 *     "iDirectionIncrementInDegrees", "jDirectionIncrementInDegrees", "gridType" (as a concept
 *     value, "regular_ll"), "typeOfLevel", "productDefinitionTemplateNumber", then the data via
 *     message_set("values") (codes_set_double_array).
 *
 * Aspects protected: the key names and native types cfgrib reads and writes, the
 * scalar-vs-array get logic, the error-code handling (missing key, read-only key), the "offset"
 * computed key plus byte-offset random access, MULTI-FIELD support toggling with
 * codes_grib_multi_support_reset_file, sample names, clone independence and message writing.
 */

#include <float.h>
#include <stdlib.h>

#include "apps_test.h"

// messages.py:128 Message.message_get of a scalar: codes_get with the native type of the key,
// or codes_get_long for key_type int
static int message_get(codes_handle* h, const char* key, bool as_int, double* value)
{
    size_t size = 0;
    CHECK_ERR(codes_get_size(h, key, &size));
    CHECK_EQ(size, 1);
    int type = CODES_TYPE_LONG;
    if (!as_int)
        CHECK_ERR(codes_get_native_type(h, key, &type));
    if (type == CODES_TYPE_LONG) {
        long l = 0;
        CHECK_ERR(codes_get_long(h, key, &l));
        *value = l;
    }
    else {
        CHECK_ERR(codes_get_double(h, key, value));
    }
    return 0;
}

static int check_string(codes_handle* h, const char* key, const char* expected)
{
    char value[128];
    size_t len = sizeof(value);
    CHECK_ERR(codes_get_string(h, key, value, &len));
    if (expected)
        CHECK_STR(value, expected);
    else
        CHECK(strlen(value) > 0);
    return 0;
}

// dataset.py: the attributes read from every message, messages.py: the errors cfgrib handles
static int test_attributes(codes_handle* h)
{
    double v = 0;
    CHECK_ERR(codes_set_double(h, "missingValue", FLT_MAX));  // messages.py:88
    RUN(message_get(h, "missingValue", false, &v));
    CHECK(v == FLT_MAX);

    RUN(message_get(h, "edition", true, &v));
    CHECK_EQ(v, 2);
    RUN(check_string(h, "centre", "ecmf"));  // native type string, also readable as int
    long centre = 0;
    CHECK_ERR(codes_get_long(h, "centre", &centre));
    CHECK_EQ(centre, 98);
    RUN(message_get(h, "paramId", true, &v));
    CHECK_EQ(v, 130);
    RUN(message_get(h, "numberOfPoints", true, &v));
    CHECK_EQ(v, 496);
    RUN(message_get(h, "uvRelativeToGrid", true, &v));
    CHECK_EQ(v, 0);
    const struct
    {
        const char* key;
        const char* value;
    } attributes[] = {
        { "paramId", "130" }, { "typeOfLevel", "surface" }, { "stepType", "instant" }, { "gridType", "regular_ll" }, { "shortName", "t" }, { "units", "K" }, { "cfVarName", "t" }, { "centreDescription", NULL }, { "dataType", NULL }, { "stepUnits", NULL }, { "name", NULL }, { "cfName", NULL }
    };
    for (auto& a : attributes)
        RUN(check_string(h, a.key, a.value));

    long l = 0;
    CHECK_ERR_IS(codes_get_long(h, "noSuchKey", &l), CODES_NOT_FOUND);  // KeyError
    CHECK_ERR_IS(codes_set_long(h, "offset", 0), CODES_READ_ONLY);      // ignored by __setitem__
    return 0;
}

// xarray_to_grib.py:84-96: a regular_ll field encoded from a DataArray
static int test_encode(codes_handle* h)
{
    RUN(apps_set_string(h, "gridType", "regular_ll"));
    long ni = 0, nj = 0;
    CHECK_ERR(codes_get_long(h, "Ni", &ni));
    CHECK_ERR(codes_get_long(h, "Nj", &nj));
    const double lon_first = 10, lon_last = 345, lat_first = 50, lat_last = -50;
    const double dlon = (lon_last - lon_first) / (ni - 1), dlat = (lat_first - lat_last) / (nj - 1);
    CHECK_ERR(codes_set_double(h, "longitudeOfFirstGridPointInDegrees", lon_first));
    CHECK_ERR(codes_set_double(h, "longitudeOfLastGridPointInDegrees", lon_last));
    CHECK_ERR(codes_set_double(h, "iDirectionIncrementInDegrees", dlon));
    CHECK_ERR(codes_set_double(h, "latitudeOfFirstGridPointInDegrees", lat_first));
    CHECK_ERR(codes_set_double(h, "latitudeOfLastGridPointInDegrees", lat_last));
    CHECK_ERR(codes_set_double(h, "jDirectionIncrementInDegrees", dlat));
    CHECK_ERR(codes_set_long(h, "jScansPositively", 0));
    double v = 0;
    RUN(message_get(h, "longitudeOfFirstGridPointInDegrees", false, &v));
    CHECK_CLOSE(v, lon_first, 1e-6);
    RUN(message_get(h, "iDirectionIncrementInDegrees", false, &v));
    CHECK_CLOSE(v, dlon, 1e-5);  // coded in millionths of a degree
    RUN(message_get(h, "jDirectionIncrementInDegrees", false, &v));
    CHECK_CLOSE(v, dlat, 1e-5);

    // message_set of an array: codes_set_array
    std::vector<double> values(ni * nj), back(ni * nj);
    for (size_t i = 0; i < values.size(); ++i)
        values[i] = 280.0 + i % 10;
    CHECK_ERR(codes_set_double_array(h, "values", values.data(), values.size()));
    size_t n = back.size();
    CHECK_ERR(codes_get_double_array(h, "values", back.data(), &n));
    CHECK_EQ(n, values.size());
    for (size_t i = 0; i < n; ++i)
        CHECK_CLOSE(back[i], values[i], 1e-4);
    return 0;
}

int main()
{
    // messages.py:35, __main__.py: "Found: ecCodes v..."
    CHECK(codes_get_api_version() > 0);
    // messages.py:43: random access needs MULTI-FIELD support off
    codes_grib_multi_support_off(NULL);

    // messages.py:111 Message.from_sample_name, xarray_to_grib.py:132 sample names
    codes_handle* h = codes_grib_handle_new_from_samples(NULL, "regular_ll_sfc_grib2");
    CHECK(h != NULL);
    RUN(test_attributes(h));
    RUN(test_encode(h));

    // messages.py:117 Message.from_message: a clone, changed without changing the template
    codes_handle* clone = codes_handle_clone(h);
    CHECK(clone != NULL);
    RUN(apps_set_string(clone, "centre", "kwbc"));
    RUN(check_string(clone, "centre", "kwbc"));
    RUN(check_string(h, "centre", "ecmf"));

    // messages.py:158 message_grib_keys(namespace=None)
    codes_keys_iterator* it = codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_ALL_KEYS, NULL);
    CHECK(it != NULL);
    bool found = false;
    while (codes_keys_iterator_next(it))
        found = found || strcmp(codes_keys_iterator_get_name(it), "shortName") == 0;
    CHECK_ERR(codes_keys_iterator_delete(it));
    CHECK(found);

    // messages.py:197 Message.write of two messages
    FILE* out = fopen("cfgrib.grib", "wb");
    CHECK(out != NULL);
    RUN(apps_write_message(h, out));
    long offset_second = ftell(out);
    RUN(apps_write_message(clone, out));
    fclose(out);
    codes_handle_delete(clone);
    codes_handle_delete(h);

    // messages.py:97-104 sequential reading: the "offset" key of each message, then EOFError
    const long offsets[] = { 0, offset_second };
    FILE* in = fopen("cfgrib.grib", "rb");
    CHECK(in != NULL);
    for (long expected : offsets) {
        int err = 0;
        codes_handle* m = codes_grib_handle_new_from_file(NULL, in, &err);
        CHECK_ERR(err);
        CHECK(m != NULL);
        double offset = -1;
        RUN(message_get(m, "offset", true, &offset));
        CHECK_EQ(offset, expected);
        codes_handle_delete(m);
    }
    int err = 0;
    CHECK(codes_grib_handle_new_from_file(NULL, in, &err) == NULL);
    CHECK_ERR(err);

    // messages.py:339 FileStream.__getitem__: random access at a stored offset
    CHECK(fseek(in, offset_second, SEEK_SET) == 0);
    codes_handle* m = codes_grib_handle_new_from_file(NULL, in, &err);
    CHECK(m != NULL);
    RUN(check_string(m, "centre", "kwbc"));
    codes_handle_delete(m);

    // messages.py:46-62 multi_enabled: the same messages with MULTI-FIELD support on
    rewind(in);
    codes_grib_multi_support_on(NULL);
    codes_grib_multi_support_reset_file(NULL, in);
    int count = 0;
    while ((m = codes_grib_handle_new_from_file(NULL, in, &err)) != NULL) {
        count++;
        codes_handle_delete(m);
    }
    codes_grib_multi_support_off(NULL);
    fclose(in);
    CHECK_EQ(count, 2);
    CHECK(remove("cfgrib.grib") == 0);
    return 0;
}
