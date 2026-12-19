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
 * apps_capture <file>
 *
 * Prints the behaviour of ecCodes on the GRIB and BUFR messages of a file, as a text that can be
 * compared with a reference: the keys the applications read, and hashes of the decoded data and
 * of the messages that ecCodes encodes. A change of the text shows a change of what the
 * applications get, also when the change is only in the last bit of a value or of an encoded
 * message.
 *
 * GRIB, for each message:
 *   - the keys of the namespaces mars, ls, parameter, time, geography and vertical, with their
 *     native types (what codes_get of the Python bindings returns)
 *   - the decoded values as doubles and as floats, the coordinates (hashes of the bits) and the
 *     statistics computed by ecCodes
 *   - the messages ecCodes encodes from it: a clone, the decoded values packed again, the same
 *     with 12 bits per value, the conversion to the other edition, CCSDS packing and back (GRIB2)
 * BUFR, for each message:
 *   - the header keys, then all keys after unpacking (names, types and values)
 *   - the message packed again
 * For the first three messages, edge cases of reading: the message truncated at several lengths,
 * a clone of the headers only, a string buffer that is too short, the nearest point of the first
 * grid point.
 * Errors are printed as the ecCodes error messages, so that a changed error is visible too.
 * The hash is FNV-1a (64 bits) of the bytes, or of the bits of the numbers in memory (so the
 * output depends on the byte order and on the size of long). Of a file with many messages, only
 * the first 500 are captured.
 */

#include <inttypes.h>
#include <stdlib.h>

#include "../apps/apps_test.h"

static const int MAX_MESSAGES = 500;
static std::string error(int err)
{
    return std::string("<") + codes_get_error_message(err) + ">";
}

static std::string hashed(const char* type, size_t n, uint64_t hash)
{
    char buf[80];
    snprintf(buf, sizeof(buf), "%s[%zu] %016" PRIx64, type, n, hash);
    return buf;
}

// One number as text, or the size and hash of an array of numbers
template <typename T>
static std::string numbers(codes_handle* h, const char* key, size_t n, const char* type, const char* format,
                           int (*get)(const codes_handle*, const char*, T*),
                           int (*get_array)(const codes_handle*, const char*, T*, size_t*))
{
    std::vector<T> v(n > 1 ? n : 1);
    const int err = n > 1 ? get_array(h, key, v.data(), &n) : get(h, key, v.data());
    if (err)
        return error(err);
    if (n > 1)
        return hashed(type, n, apps_hash(v.data(), n * sizeof(T)));
    char buf[80];
    snprintf(buf, sizeof(buf), format, v[0]);
    return buf;
}

// The value of a key as the Python bindings get it: by its native type
static std::string value_of(codes_handle* h, const char* key)
{
    int type = 0;
    size_t n = 0;
    int err = codes_get_native_type(h, key, &type);
    if (!err && (type == CODES_TYPE_LONG || type == CODES_TYPE_DOUBLE))
        err = codes_get_size(h, key, &n);
    if (err)
        return error(err);
    if (type == CODES_TYPE_LONG)
        return numbers<long>(h, key, n, "long", "%ld", codes_get_long, codes_get_long_array);
    if (type == CODES_TYPE_DOUBLE)
        return numbers<double>(h, key, n, "double", "%.17g", codes_get_double, codes_get_double_array);

    size_t len = 0;
    if ((err = codes_get_length(h, key, &len)))
        return error(err);
    std::vector<char> s(len + 1, 0);
    len = s.size();
    err = codes_get_string(h, key, s.data(), &len);
    if (!err)
        return std::string("\"") + s.data() + "\"";
    // The strings of an array (BUFR): allocated by ecCodes, freed here
    if ((err != CODES_ARRAY_TOO_SMALL && err != CODES_BUFFER_TOO_SMALL) || codes_get_size(h, key, &n) || n < 2)
        return error(err);
    std::vector<char*> strings(n, nullptr);
    if ((err = codes_get_string_array(h, key, strings.data(), &n)))
        return error(err);
    uint64_t hash = APPS_HASH_START;
    for (size_t i = 0; i < n; ++i) {
        hash = apps_hash(strings[i], strlen(strings[i]) + 1, hash);
        free(strings[i]);
    }
    return hashed("string", n, hash);
}

// The length and hash of the message of a handle
static std::string message_of(codes_handle* h)
{
    const void* msg = nullptr;
    size_t len = 0;
    const int err = codes_get_message(h, &msg, &len);
    if (err)
        return error(err);
    char buf[80];
    snprintf(buf, sizeof(buf), "%zu %016" PRIx64, len, apps_hash(msg, len));
    return buf;
}

static void print_namespace(codes_handle* h, const char* name_space)
{
    printf("  %s:", name_space);
    codes_keys_iterator* it = codes_keys_iterator_new(h, 0, name_space);
    while (it && codes_keys_iterator_next(it)) {
        const char* name = codes_keys_iterator_get_name(it);
        printf(" %s=%s", name, value_of(h, name).c_str());
    }
    printf("\n");
    if (it)
        codes_keys_iterator_delete(it);
}

// An array decoded as doubles and as floats
static void print_array(codes_handle* h, const char* key)
{
    size_t n = 0;
    int err = codes_get_size(h, key, &n);
    std::vector<double> d(n);
    if (!err)
        err = codes_get_double_array(h, key, d.data(), &n);
    if (err) {
        printf("  %s: %s\n", key, error(err).c_str());
        return;
    }
    std::vector<float> f(n);
    size_t nf = n;
    err = codes_get_float_array(h, key, f.data(), &nf);
    printf("  %s: %s %s\n", key, hashed("double", n, apps_hash(d.data(), n * sizeof(double))).c_str(),
           err ? error(err).c_str() : hashed("float", nf, apps_hash(f.data(), nf * sizeof(float))).c_str());
}

// The changes of a message whose encoding is captured

// The decoded values packed again, with other bits per value if given. The values are read
// first: bitsPerValue alone does not pack the values of a GRIB2 message again
static int repack_with(codes_handle* c, long bits)
{
    size_t n = 0;
    int err = codes_get_size(c, "values", &n);
    std::vector<double> v(n);
    if (!err)
        err = codes_get_double_array(c, "values", v.data(), &n);
    if (!err && bits)
        err = codes_set_long(c, "bitsPerValue", bits);
    return err ? err : codes_set_double_array(c, "values", v.data(), n);
}

static int repack(codes_handle* c)
{
    return repack_with(c, 0);
}

static int repack_12_bits(codes_handle* c)
{
    return repack_with(c, 12);
}

static int other_edition(codes_handle* c)
{
    long edition = 0;
    const int err = codes_get_long(c, "edition", &edition);
    return err ? err : codes_set_long(c, "edition", edition == 1 ? 2 : 1);
}

static int ccsds(codes_handle* c)
{
    return apps_set_string(c, "packingType", "grid_ccsds");
}

static int ccsds_and_back(codes_handle* c)
{
    const int err = ccsds(c);
    return err ? err : apps_set_string(c, "packingType", "grid_simple");
}

// The message ecCodes encodes from a clone of the handle, after a change (or none)
static void print_encoding(codes_handle* h, const char* what, int (*change)(codes_handle*))
{
    codes_handle* c = codes_handle_clone(h);
    const int err = !c ? CODES_INTERNAL_ERROR : change ? change(c)
                                                       : 0;
    printf("  encode %s: %s\n", what, err ? error(err).c_str() : message_of(c).c_str());
    if (c)
        codes_handle_delete(c);
}

// Edge cases of reading: the message truncated, a clone of the headers only, a short string
// buffer, the nearest point of the first grid point
static void capture_edges(codes_handle* h, bool grib)
{
    const void* msg = nullptr;
    size_t len = 0;
    if (codes_get_message(h, &msg, &len))
        return;
    printf("  truncated:");
    const size_t cuts[] = { len - 4, len / 2, 16 };
    for (size_t cut : cuts) {
        if (cut >= len)
            continue;
        codes_handle* t = codes_handle_new_from_message_copy(NULL, msg, cut);
        if (!t) {
            printf(" %zu=<no handle>", cut);
            continue;
        }
        size_t n = 0;
        int err = grib ? codes_get_size(t, "values", &n) : codes_set_long(t, "unpack", 1);
        std::vector<double> v(n);
        if (!err && grib)
            err = codes_get_double_array(t, "values", v.data(), &n);
        printf(" %zu=%s", cut, err ? error(err).c_str() : "ok");
        codes_handle_delete(t);
    }
    printf("\n");

    codes_handle* headers = codes_handle_clone_headers_only(h);
    printf("  headers only: %s\n", headers ? message_of(headers).c_str() : "<no handle>");
    if (headers)
        codes_handle_delete(headers);

    char small[2];
    size_t small_len = sizeof(small);
    const int err = codes_get_string(h, grib ? "shortName" : "typicalDate", small, &small_len);
    printf("  short buffer: %s length=%zu\n", err ? error(err).c_str() : "ok", small_len);

    double lat = 0, lon = 0;
    if (grib && codes_get_double(h, "latitudeOfFirstGridPointInDegrees", &lat) == 0 &&
        codes_get_double(h, "longitudeOfFirstGridPointInDegrees", &lon) == 0) {
        double olat = 0, olon = 0, value = 0, distance = 0;
        int index = -1;
        const int nerr = codes_grib_nearest_find_multiple(h, 0, &lat, &lon, 1, &olat, &olon, &value, &distance, &index);
        if (nerr)
            printf("  nearest: %s\n", error(nerr).c_str());
        else
            printf("  nearest: index=%d lat=%.17g lon=%.17g value=%.17g distance=%.17g\n", index, olat, olon, value, distance);
    }
}

static void capture_grib(codes_handle* h)
{
    for (const char* name_space : { "mars", "ls", "parameter", "time", "geography", "vertical" })
        print_namespace(h, name_space);
    printf(" ");
    for (const char* key : { "packingType", "bitsPerValue", "numberOfValues", "numberOfMissing", "min", "max", "average",
                             "standardDeviation" })
        printf(" %s=%s", key, value_of(h, key).c_str());
    printf("\n");
    print_array(h, "values");
    if (codes_is_defined(h, "latitudeOfFirstGridPointInDegrees")) {
        print_array(h, "latitudes");
        print_array(h, "longitudes");
    }
    print_encoding(h, "clone", nullptr);
    print_encoding(h, "repack", repack);
    print_encoding(h, "repack with 12 bits", repack_12_bits);
    print_encoding(h, "other edition", other_edition);
    if (ECCODES_APPS_HAVE_AEC && value_of(h, "edition") == "2" && value_of(h, "packingType") == "\"grid_simple\"") {
        print_encoding(h, "ccsds", ccsds);
        print_encoding(h, "ccsds and back", ccsds_and_back);
    }
}

static void capture_bufr(codes_handle* h)
{
    // The header keys, then (unpacked) all keys: their count and the hash of the names and values
    for (const bool unpacked : { false, true }) {
        const int err = unpacked ? codes_set_long(h, "unpack", 1) : 0;
        if (err) {
            printf("  unpack: %s\n", error(err).c_str());
            return;
        }
        printf(unpacked ? "  unpacked:" : "  header:");
        size_t count = 0;
        uint64_t hash = APPS_HASH_START;
        codes_bufr_keys_iterator* it = codes_bufr_keys_iterator_new(h, 0);
        while (it && codes_bufr_keys_iterator_next(it)) {
            const char* name = codes_bufr_keys_iterator_get_name(it);
            const std::string value = value_of(h, name);
            if (!unpacked)
                printf(" %s=%s", name, value.c_str());
            hash = apps_hash(name, strlen(name) + 1, hash);
            hash = apps_hash(value.c_str(), value.size() + 1, hash);
            count++;
        }
        if (it)
            codes_bufr_keys_iterator_delete(it);
        if (unpacked)
            printf(" %zu keys %016" PRIx64, count, hash);
        printf("\n");
    }
    printf("  data:");
    for (const char* key : { "numberOfSubsets", "compressedData", "unexpandedDescriptors", "latitude", "longitude",
                             "airTemperature", "pressure" })
        printf(" %s=%s", key, value_of(h, key).c_str());
    printf("\n");
    const int err = codes_set_long(h, "pack", 1);
    printf("  encode pack: %s\n", err ? error(err).c_str() : message_of(h).c_str());
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);
    FILE* f = fopen(argv[1], "rb");
    CHECK(f != NULL);
    int err = 0, count = 0;
    while (codes_handle* any = codes_handle_new_from_file(NULL, f, PRODUCT_ANY, &err)) {
        if (++count <= MAX_MESSAGES) {
            off_t offset = 0;
            const void* msg = nullptr;
            size_t len = 0;
            CHECK_ERR(codes_get_message_offset(any, &offset));
            CHECK_ERR(codes_get_message(any, &msg, &len));
            const bool grib = len >= 4 && memcmp(msg, "GRIB", 4) == 0;
            const bool bufr = len >= 4 && memcmp(msg, "BUFR", 4) == 0;
            // A handle of the product of the message: one read as PRODUCT_ANY decodes no float
            // arrays and has no BUFR keys iterator
            codes_handle* h = codes_handle_new_from_message_copy(NULL, msg, len);
            CHECK(h != NULL);
            printf("message %d offset=%lld %s edition=%s message=%s\n", count, (long long)offset,
                   grib ? "GRIB" : bufr ? "BUFR"
                                        : "other",
                   value_of(h, "edition").c_str(), message_of(h).c_str());
            if (count <= 3 && (grib || bufr))
                capture_edges(h, grib);
            if (grib)
                capture_grib(h);
            if (bufr)
                capture_bufr(h);
            codes_handle_delete(h);
        }
        codes_handle_delete(any);
    }
    printf("messages %d end %s\n", count, err ? error(err).c_str() : "<ok>");
    fclose(f);
    return 0;
}
