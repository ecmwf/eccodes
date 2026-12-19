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
 * Usage of ecCodes by https://github.com/ecmwf/acacia-s2s-toolkit (Python bindings), replicated
 * with the C API: src/acacia_s2s_toolkit/ecdsAPI_requests.py
 *   - set_cf_to_pf (l.369-375): codes_grib_new_from_file until None, codes_set(gid, 'type', 'pf'),
 *     codes_write, codes_release: a control forecast relabelled as a perturbed member
 *   - add_zero_time (l.385-409): the messages of the first endStep are cloned, their values set
 *     to 0 (codes_get_values/codes_set_values), startStep and endStep set to 0, and written:
 *     a synthetic 0-0 field for accumulations
 * The input is a MARS GRIB of the test data: its messages have the MARS key "type".
 */

#include "apps_test.h"

// set_cf_to_pf: every message becomes type=pf, nothing else changes
static int test_set_cf_to_pf(const char* input)
{
    std::vector<codes_handle*> in;
    RUN(apps_read_all(input, PRODUCT_GRIB, in));
    CHECK(!in.empty());
    FILE* out = fopen("acacia_s2s_toolkit_pf.grib", "wb");
    CHECK(out != NULL);
    for (codes_handle* h : in) {
        size_t len = strlen("pf");
        CHECK_ERR(codes_set_string(h, "type", "pf", &len));
        RUN(apps_write_message(h, out));
    }
    fclose(out);

    std::vector<codes_handle*> pf;
    RUN(apps_read_all("acacia_s2s_toolkit_pf.grib", PRODUCT_GRIB, pf));
    CHECK_EQ(pf.size(), in.size());
    for (size_t i = 0; i < pf.size(); ++i) {
        char type[32];
        size_t len = sizeof(type);
        CHECK_ERR(codes_get_string(pf[i], "type", type, &len));
        CHECK_STR(type, "pf");
        long step_in = 0, step_pf = 0;
        CHECK_ERR(codes_get_long(in[i], "endStep", &step_in));
        CHECK_ERR(codes_get_long(pf[i], "endStep", &step_pf));
        CHECK_EQ(step_pf, step_in);
    }
    apps_delete_all(in);
    apps_delete_all(pf);
    CHECK(remove("acacia_s2s_toolkit_pf.grib") == 0);
    return 0;
}

// add_zero_time: clones of the first step with zero values and the step range 0-0
static int test_add_zero_time(const char* input)
{
    std::vector<codes_handle*> in;
    RUN(apps_read_all(input, PRODUCT_GRIB, in));
    CHECK(!in.empty());
    long first_step = 0;
    CHECK_ERR(codes_get_long(in[0], "endStep", &first_step));

    FILE* out = fopen("acacia_s2s_toolkit_zero.grib", "wb");
    CHECK(out != NULL);
    size_t nclones = 0;
    for (codes_handle* h : in) {
        long step = 0;
        CHECK_ERR(codes_get_long(h, "endStep", &step));
        if (step != first_step)
            continue;
        codes_handle* clone = codes_handle_clone(h);
        CHECK(clone != NULL);
        size_t n = 0;
        CHECK_ERR(codes_get_size(clone, "values", &n));
        std::vector<double> zeros(n, 0.0);
        CHECK_ERR(codes_set_double_array(clone, "values", zeros.data(), n));
        CHECK_ERR(codes_set_long(clone, "startStep", 0));
        CHECK_ERR(codes_set_long(clone, "endStep", 0));
        RUN(apps_write_message(clone, out));
        codes_handle_delete(clone);
        nclones++;
    }
    fclose(out);

    std::vector<codes_handle*> zero;
    RUN(apps_read_all("acacia_s2s_toolkit_zero.grib", PRODUCT_GRIB, zero));
    CHECK_EQ(zero.size(), nclones);
    for (codes_handle* h : zero) {
        long start = -1, end = -1;
        CHECK_ERR(codes_get_long(h, "startStep", &start));
        CHECK_ERR(codes_get_long(h, "endStep", &end));
        CHECK_EQ(start, 0);
        CHECK_EQ(end, 0);
        double max = -1;
        CHECK_ERR(codes_get_double(h, "max", &max));
        CHECK_CLOSE(max, 0.0, 0.0);
    }
    apps_delete_all(in);
    apps_delete_all(zero);
    CHECK(remove("acacia_s2s_toolkit_zero.grib") == 0);
    return 0;
}

int main(int argc, char** argv)
{
    CHECK(argc == 2);  // data directory
    const std::string input = std::string(argv[1]) + "/high_level_api.grib2";
    RUN(test_set_cf_to_pf(input.c_str()));
    RUN(test_add_zero_time(input.c_str()));
    return 0;
}
