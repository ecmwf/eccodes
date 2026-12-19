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
 * Replicates the ecCodes usage of https://github.com/ecmwf/land-verification
 *   landver/interactive_dashboard.py:
 *     - _grib_grid_resolution(): codes_grib_new_from_file on a raw model GRIB,
 *       checks `if gid is None` (also for non-GRIB files), then
 *       codes_get(gid, "N") and codes_get(gid, "isOctahedral") to locate the
 *       climate orography directory f"{n-1}{'_4' if octahedral else 'l_2'}/lsmoro"
 *     - _orography_field() / _build_orography_image(): loop over all messages of a
 *       file until codes_grib_new_from_file returns None, codes_get(gid, "shortName")
 *       selects "z" (geopotential) and "lsm" (land-sea mask), and for those
 *       codes_get_array(gid, "latitudes" / "longitudes" / "values"); elevations are
 *       values / 9.81
 * Depends on: file iteration until NULL handle, shortName selection, array keys
 * latitudes/longitudes/values, N and isOctahedral on reduced Gaussian grids.
 * Input: two messages built from the reduced_gg_pl_32_grib2 sample with paramId
 * 129 ("z") and 172 ("lsm"), standing in for the model orography file.
 * The app also reads files that are not GRIB and expects no message (None).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apps_test.h"

static int append_message_bytes(codes_handle* h, const char* path)
{
    const void* msg = NULL;
    size_t len = 0;
    CHECK_ERR(codes_get_message(h, &msg, &len));
    FILE* f = fopen(path, "ab");
    CHECK(f != NULL);
    CHECK(fwrite(msg, 1, len, f) == len);
    fclose(f);
    return 0;
}

int main()
{
    /* Stand-in for the model orography GRIB: "z" + "lsm" on a reduced Gaussian grid */
    const long params[] = { 129, 172 }; /* z, lsm */
    codes_handle* src[2] = { NULL, NULL };
    for (int i = 0; i < 2; ++i) {
        src[i] = codes_grib_handle_new_from_samples(NULL, "reduced_gg_pl_32_grib2");
        CHECK(src[i]);
        CHECK_ERR(codes_set_long(src[i], "paramId", params[i]));
        CHECK(append_message_bytes(src[i], "landver_orog.grib") == 0);
        codes_handle_delete(src[i]);
    }

    /* _grib_grid_resolution: read only the grid definition of a sample file */
    FILE* gf = fopen("landver_orog.grib", "rb");
    CHECK(gf);
    int err = 0;
    codes_handle* gid = codes_grib_handle_new_from_file(NULL, gf, &err);
    CHECK(gid != NULL); /* app: `if gid is None: return None` */
    long N = 0, octa = 0;
    CHECK_ERR(codes_get_long(gid, "N", &N));
    CHECK_ERR(codes_get_long(gid, "isOctahedral", &octa));
    CHECK(N == 32 && octa == 0); /* classic reduced Gaussian */
    /* app: suffix = "_4" if is_octahedral else "l_2"; directory f"{n - 1}{suffix}" */
    char climdir[32];
    snprintf(climdir, sizeof(climdir), "%ld%s", N - 1, octa ? "_4" : "l_2");
    CHECK(strcmp(climdir, "31l_2") == 0);
    codes_handle_delete(gid);

    /* app: the file loop keeps going through the second message ... */
    gid = codes_grib_handle_new_from_file(NULL, gf, &err);
    CHECK(gid != NULL);
    codes_handle_delete(gid);
    /* app: ... and stops when codes_grib_new_from_file returns None at EOF */
    gid = codes_grib_handle_new_from_file(NULL, gf, &err);
    CHECK(gid == NULL); /* EOF */
    codes_handle_delete(gid);
    fclose(gf);

    /* app: a file that is not GRIB yields None (the caller falls back) */
    {
        FILE* tf = fopen("land_verification.txt", "w");
        CHECK(tf != NULL);
        CHECK(fputs("orography as plain text\n", tf) >= 0);
        fclose(tf);
        tf = fopen("land_verification.txt", "rb");
        CHECK(tf != NULL);
        int terr = 0;
        codes_handle* none = codes_grib_handle_new_from_file(NULL, tf, &terr);
        CHECK(none == NULL);
        CHECK_ERR(terr);
        fclose(tf);
        CHECK(remove("land_verification.txt") == 0);
    }

    /* _orography_field / _build_orography_image: scan the file for shortName
     * "z" and "lsm", keep latitudes/longitudes/values of each */
    FILE* sf = fopen("landver_orog.grib", "rb");
    CHECK(sf);
    int have_z = 0, have_lsm = 0;
    size_t zlat_n = 0, zlon_n = 0, zval_n = 0, lsm_n = 0;
    double z_first = 0, elev_first = 0, lsm0 = 0;
    while (1) {
        codes_handle* m = codes_grib_handle_new_from_file(NULL, sf, &err);
        if (m == NULL)
            break; /* app: `if gid is None: break` */
        char shortName[8];
        size_t ssize = sizeof(shortName);
        CHECK_ERR(codes_get_string(m, "shortName", shortName, &ssize));
        if (strcmp(shortName, "z") == 0) {
            size_t ln = 0, lon = 0, vn = 0;
            CHECK_ERR(codes_get_size(m, "latitudes", &ln));
            CHECK_ERR(codes_get_size(m, "longitudes", &lon));
            CHECK_ERR(codes_get_size(m, "values", &vn));
            CHECK(ln == 6114 && lon == 6114); /* reduced_gg N32 sample size */
            CHECK(vn == ln);                  /* app divides every value by 9.81 */
            double* vals = (double*)malloc(vn * sizeof(double));
            CHECK(vals);
            CHECK_ERR(codes_get_double_array(m, "values", vals, &vn));
            zlat_n = ln;
            zlon_n = lon;
            zval_n = vn;
            z_first = vals[0];
            elev_first = vals[0] / 9.81; /* app: elev = values / 9.81 */
            have_z = 1;
            free(vals);
        }
        else if (strcmp(shortName, "lsm") == 0) {
            size_t vn = 0;
            CHECK_ERR(codes_get_size(m, "values", &vn));
            CHECK(vn == 6114);
            double* vals = (double*)malloc(vn * sizeof(double));
            CHECK(vals);
            CHECK_ERR(codes_get_double_array(m, "values", vals, &vn));
            lsm_n = vn;
            lsm0 = vals[0];
            CHECK(lsm0 == 0.0 || lsm0 == 1.0); /* land-sea mask is binary */
            have_lsm = 1;
            free(vals);
        }
        codes_handle_delete(m);
    }
    CHECK(have_z && have_lsm); /* both fields found by shortName */
    CHECK(zlat_n == 6114 && zlon_n == 6114 && zval_n == 6114 && lsm_n == 6114);
    CHECK(elev_first == z_first / 9.81);
    fclose(sf);

    CHECK(remove("landver_orog.grib") == 0);
    return 0;
}
