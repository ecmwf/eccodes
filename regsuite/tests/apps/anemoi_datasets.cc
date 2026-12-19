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
 * Usage of ecCodes by https://github.com/ecmwf/anemoi-datasets (Python bindings), replicated with
 * the C API: the BUFR source, src/anemoi/datasets/create/sources/bufr_support/
 *   - bufr_reader.py:46-85 (BUFRReader): codes_count_in_file; codes_bufr_new_from_file with
 *     codes_get_message_offset and codes_get_message_size to index the messages of a
 *     memory-mapped file; codes_new_from_message of a slice of the file
 *   - bufr_reader.py:22-39 (BUFRMessage): codes_get, codes_get_size, codes_set and get_array:
 *     codes_get_array(bid, element, float or int), an array of one value (constant data) is
 *     repeated for every subset, an undefined element (KeyValueNotFoundError) is all missing
 *   - bufr_to_df.py (read_msg_to_df): numberOfSubsets, skipExtraKeyAttributes=1, header keys
 *     before unpack=1, then latitude and longitude as float and the date and time as int
 */

#include <stdlib.h>

#include "apps_test.h"

// BUFRMessage.get_array: the values of an element, one per subset
template <typename T>
static int get_array(codes_handle* bid, const char* element, long nsubsets, std::vector<T>& out)
{
    size_t n = 0;
    CHECK_ERR(codes_get_size(bid, element, &n));
    out.resize(n);
    if constexpr (std::is_same_v<T, double>)
        CHECK_ERR(codes_get_double_array(bid, element, out.data(), &n));
    else
        CHECK_ERR(codes_get_long_array(bid, element, out.data(), &n));
    CHECK(n == 1 || n == (size_t)nsubsets);
    out.resize(nsubsets, out[0]);  // constant data: one value
    return 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);  // data directory
    const std::string input = std::string(argv[1]) + "/bufr/207003.bufr";

    // A file of two messages
    std::vector<codes_handle*> in;
    RUN(apps_read_all(input.c_str(), PRODUCT_BUFR, in));
    CHECK_EQ(in.size(), 1);
    FILE* out = fopen("anemoi_datasets.bufr", "wb");
    CHECK(out != NULL);
    RUN(apps_write_message(in[0], out));
    RUN(apps_write_message(in[0], out));
    fclose(out);
    apps_delete_all(in);

    // BUFRReader: the count, the offsets and the sizes of the messages
    FILE* f = fopen("anemoi_datasets.bufr", "rb");
    CHECK(f != NULL);
    int count = 0;
    CHECK_ERR(codes_count_in_file(NULL, f, &count));
    CHECK_EQ(count, 2);
    off_t offsets[2];
    size_t sizes[2];
    for (int i = 0; i < count; ++i) {
        int err = 0;
        codes_handle* h = codes_bufr_handle_new_from_file(NULL, f, &err);
        CHECK_ERR(err);
        CHECK(h != NULL);
        CHECK_ERR(codes_get_message_offset(h, &offsets[i]));
        CHECK_ERR(codes_get_message_size(h, &sizes[i]));
        codes_handle_delete(h);
    }
    CHECK_EQ(offsets[0], 0);
    CHECK_EQ(offsets[1], sizes[0]);
    CHECK_EQ(sizes[1], sizes[0]);

    // BUFRReader.get_message: a handle on the second message, sliced out of the file
    std::vector<unsigned char> file(offsets[1] + sizes[1]);
    rewind(f);
    CHECK(fread(file.data(), 1, file.size(), f) == file.size());
    fclose(f);
    codes_handle* bid = codes_handle_new_from_message(NULL, file.data() + offsets[1], sizes[1]);
    CHECK(bid != NULL);

    // read_msg_to_df: the header, before unpacking
    long nsubsets = 0, category = 0;
    CHECK_ERR(codes_get_long(bid, "numberOfSubsets", &nsubsets));
    CHECK_EQ(nsubsets, 2);
    CHECK_ERR(codes_set_long(bid, "skipExtraKeyAttributes", 1));
    CHECK_ERR(codes_get_long(bid, "dataCategory", &category));
    CHECK_EQ(category, 21);

    // The data: the selection key, the positions as float, the date and time as int
    CHECK_ERR(codes_set_long(bid, "unpack", 1));
    long satellite = 0;
    CHECK_ERR(codes_get_long(bid, "satelliteIdentifier", &satellite));
    CHECK_EQ(satellite, 224);
    std::vector<double> lat, lon;
    RUN(get_array(bid, "latitude", nsubsets, lat));
    RUN(get_array(bid, "longitude", nsubsets, lon));
    CHECK_CLOSE(lat[0], 4.96669, 1e-5);
    CHECK_CLOSE(lat[1], 5.05004, 1e-5);
    CHECK_CLOSE(lon[0], 24.5414, 1e-4);
    CHECK_CLOSE(lon[1], 24.3926, 1e-4);
    const struct
    {
        const char* key;
        long value;
    } datetime[] = {
        { "year", 2012 }, { "month", 11 }, { "day", 2 }, { "hour", 0 }, { "minute", 0 }, { "second", 27 }
    };
    for (auto& dt : datetime) {
        std::vector<long> v;
        RUN(get_array(bid, dt.key, nsubsets, v));
        CHECK_EQ(v[0], dt.value);
        CHECK_EQ(v[1], dt.value);
    }

    // get_array: an element that is not in the message is KeyValueNotFoundError
    size_t n = 0;
    CHECK_ERR_IS(codes_get_size(bid, "nonExistingElement", &n), CODES_NOT_FOUND);

    codes_handle_delete(bid);
    CHECK(remove("anemoi_datasets.bufr") == 0);
    return 0;
}
