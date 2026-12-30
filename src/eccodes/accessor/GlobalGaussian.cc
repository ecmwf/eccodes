/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "GlobalGaussian.h"

namespace eccodes::accessor
{

void GlobalGaussian::init(const long l, grib_arguments* c)
{
    Long::init(l, c);
    int n = 0;

    N_ = c->get_name(n++);
    Ni_ = c->get_name(n++);
    di_ = c->get_name(n++);
    latfirst_ = c->get_name(n++);
    lonfirst_ = c->get_name(n++);
    latlast_ = c->get_name(n++);
    lonlast_ = c->get_name(n++);
    plpresent_ = c->get_name(n++);
    pl_ = c->get_name(n++);
    basic_angle_ = c->get_name(n++);
    subdivision_ = c->get_name(n++);
}

int GlobalGaussian::unpack_long(long* val, size_t* /*len*/)
{
    int ret = GRIB_SUCCESS;
    long latfirst, latlast, lonfirst, lonlast, basic_angle, subdivision, N, Ni;
    double dlatfirst, dlatlast, dlonfirst, dlonlast;
    double angular_precision = 0;
    double* lats = NULL;
    long factor = 1000, plpresent = 0;
    long max_pl = 0; /* max. element of pl array */
    grib_context* c = context_;
    grib_handle* h = get_enclosing_handle();

    if (basic_angle_ && subdivision_) {
        factor = 1000000;
        if ((ret = grib_get_long_internal(h, basic_angle_, &basic_angle)) != GRIB_SUCCESS)
            return ret;

        if ((ret = grib_get_long_internal(h, subdivision_, &subdivision)) != GRIB_SUCCESS)
            return ret;

        if ((basic_angle != 0 && basic_angle != GRIB_MISSING_LONG) ||
            (subdivision != 0 && subdivision != GRIB_MISSING_LONG)) {
            *val = 0;
            return ret;
        }
    }
    else {
        factor = 1000;
    }
    angular_precision = 1.0 / factor;

    if ((ret = grib_get_long_internal(h, N_, &N)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(h, Ni_, &Ni)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(h, latfirst_, &latfirst)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(h, lonfirst_, &lonfirst)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(h, latlast_, &latlast)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(h, lonlast_, &lonlast)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(h, plpresent_, &plpresent)) != GRIB_SUCCESS)
        return ret;

    dlatfirst = ((double)latfirst) / factor;
    dlatlast = ((double)latlast) / factor;
    dlonfirst = ((double)lonfirst) / factor;
    dlonlast = ((double)lonlast) / factor;

    if (N <= 0 || N > MAX_GAUSSIAN_N) {
        grib_context_log(c, GRIB_LOG_ERROR, "Key %s (unpack_long): N=%ld should be between 1 and %ld!",
                         name_, N, MAX_GAUSSIAN_N);
        return GRIB_WRONG_GRID;
    }

    lats = (double*)grib_context_malloc(c, sizeof(double) * N * 2);
    if (!lats) {
        grib_context_log(c, GRIB_LOG_ERROR,
                         "Key %s (unpack_long): Memory allocation error: %zu bytes", name_, sizeof(double) * N * 2);
        return GRIB_OUT_OF_MEMORY;
    }
    if ((ret = grib_get_gaussian_latitudes(N, lats)) != GRIB_SUCCESS)
        return ret;

    /* GRIB-704: Work out the maximum element in pl array, if present */
    max_pl = 4 * N; /* default */
    if (plpresent) {
        size_t plsize = 0, i = 0;
        long* pl = NULL; /* pl array */
        if ((ret = grib_get_size(h, pl_, &plsize)) != GRIB_SUCCESS)
            return ret;
        if (plsize == 0) {
            grib_context_log(c, GRIB_LOG_ERROR, "Key %s (unpack_long): pl array cannot be empty!", name_);
            grib_context_free(c, lats);
            return GRIB_WRONG_GRID;
        }
        pl = (long*)grib_context_malloc_clear(c, sizeof(long) * plsize);
        grib_get_long_array_internal(h, pl_, pl, &plsize);

        max_pl = pl[0];
        for (i = 1; i < plsize; i++) {
            if (pl[i] > max_pl)
                max_pl = pl[i];
        }
        grib_context_free(c, pl);
    }

    /* If Ni is missing, then this is a reduced gaussian grid */
    if (Ni == GRIB_MISSING_LONG)
        Ni = max_pl;

    if (is_gaussian_global(dlatfirst, dlatlast, dlonfirst, dlonlast, Ni, lats, angular_precision)) {
        *val = 1; /* global */
    }
    else {
        *val = 0; /* not global */
    }

    grib_context_free(c, lats);

    return ret;
}

int GlobalGaussian::pack_long(const long* val, size_t* /*len*/)
{
    int ret = GRIB_SUCCESS;
    long latfirst, latlast, lonfirst, lonlast, di, diold, basic_angle = 0, N, Ni;
    long factor;
    double* lats;
    double ddi, dlonlast;
    double dfactor, dNi;
    long plpresent = 0;
    grib_context* c = context_;
    grib_handle* h = get_enclosing_handle();

    if (*val == 0)
        return ret;

    if (basic_angle_) {
        factor = 1000000;
        if ((ret = grib_set_missing(h, subdivision_)) != GRIB_SUCCESS)
            return ret;

        if ((ret = grib_set_long_internal(h, basic_angle_, basic_angle)) != GRIB_SUCCESS)
            return ret;
    }
    else
        factor = 1000;

    if ((ret = grib_get_long_internal(h, N_, &N)) != GRIB_SUCCESS)
        return ret;
    if (N == 0)
        return ret;
    if (N < 0 || N > MAX_GAUSSIAN_N) {
        grib_context_log(c, GRIB_LOG_ERROR, "Key %s (pack_long): N=%ld should be between 1 and %ld!",
                         name_, N, MAX_GAUSSIAN_N);
        return GRIB_WRONG_GRID;
    }

    if ((ret = grib_get_long_internal(h, Ni_, &Ni)) != GRIB_SUCCESS)
        return ret;
    if (Ni == GRIB_MISSING_LONG)
        Ni = N * 4;
    if (Ni == 0)
        return ret;

    if ((ret = grib_get_long_internal(h, di_, &diold)) != GRIB_SUCCESS)
        return ret;

    lats = (double*)grib_context_malloc(c, sizeof(double) * N * 2);
    if (!lats) {
        grib_context_log(c, GRIB_LOG_ERROR,
                         "Key %s (pack_long): Memory allocation error: %zu bytes", name_, sizeof(double) * N * 2);
        return GRIB_OUT_OF_MEMORY;
    }
    if ((ret = grib_get_gaussian_latitudes(N, lats)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_get_long_internal(h, plpresent_, &plpresent)) != GRIB_SUCCESS)
        return ret;

    /* GRIB-854: For octahedral grids, get max of pl array */
    if (plpresent) {
        size_t plsize = 0, i = 0;
        long* pl = NULL; /* pl array */
        long max_pl = 0; /* max. element of pl array */

        if ((ret = grib_get_size(h, pl_, &plsize)) != GRIB_SUCCESS)
            return ret;
        if (plsize == 0) {
            grib_context_log(c, GRIB_LOG_ERROR, "Key %s (pack_long): pl array cannot be empty!", name_);
            grib_context_free(c, lats);
            return GRIB_WRONG_GRID;
        }
        pl = (long*)grib_context_malloc_clear(c, sizeof(long) * plsize);
        grib_get_long_array_internal(h, pl_, pl, &plsize);

        max_pl = pl[0];
        for (i = 1; i < plsize; i++) {
            ECCODES_ASSERT(pl[i] > 0);
            if (pl[i] > max_pl)
                max_pl = pl[i];
        }
        grib_context_free(c, pl);
        Ni = max_pl;
    }

    /* rounding */
    latfirst = (long)(lats[0] * factor + 0.5);
    latlast = -latfirst;
    lonfirst = 0;
    dfactor = (double)factor;
    dNi = (double)Ni;
    ddi = (360.0 * dfactor) / dNi;
    dlonlast = (360.0 * dfactor) - ddi + 0.5;
    ddi = ddi + 0.5;
    di = (long)ddi;
    lonlast = (long)dlonlast;

    grib_context_free(c, lats);

    if ((ret = grib_set_long_internal(h, latfirst_, latfirst)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_set_long_internal(h, lonfirst_, lonfirst)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_set_long_internal(h, latlast_, latlast)) != GRIB_SUCCESS)
        return ret;

    if ((ret = grib_set_long_internal(h, lonlast_, lonlast)) != GRIB_SUCCESS)
        return ret;

    if (diold != GRIB_MISSING_LONG)
        if ((ret = grib_set_long_internal(h, di_, di)) != GRIB_SUCCESS)
            return ret;

    return GRIB_SUCCESS;
}

}  // namespace eccodes::accessor
