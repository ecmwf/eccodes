/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "Gaussian.h"

eccodes::geo_iterator::Gaussian _grib_iterator_gaussian{};
eccodes::geo_iterator::Iterator* grib_iterator_gaussian = &_grib_iterator_gaussian;

namespace eccodes::geo_iterator
{

#define ITER "Regular Gaussian grid Geoiterator"

/* Largest N which can be encoded in GRIB1 (2 octets). In GRIB2 it is 4 octets */
#define MAX_GAUSSIAN_N 65535

static void binary_search_gaussian_latitudes(const double xx[], const unsigned long n, double x, long* j);

int Gaussian::init(grib_handle* h, grib_arguments* args)
{
    int ret = GRIB_SUCCESS;
    if ((ret = Regular::init(h, args)) != GRIB_SUCCESS)
        return ret;

    double* lats;
    double laf; /* latitude of first point in degrees */
    double lal; /* latitude of last point in degrees */
    long trunc; /* number of parallels between a pole and the equator */
    long lai = 0;
    long jScansPositively = 0;
    long size = 0; /* number of Gaussian latitudes */
    double start;
    long istart = 0;

    const char* latofirst = args->get_name(carg_++);
    const char* latoflast = args->get_name(carg_++);
    const char* numtrunc = args->get_name(carg_++);
    const char* s_jScansPositively = args->get_name(carg_++);

    if ((ret = grib_get_double_internal(h, latofirst, &laf)))
        return ret;
    if ((ret = grib_get_double_internal(h, latoflast, &lal)))
        return ret;
    if ((ret = grib_get_long_internal(h, numtrunc, &trunc)))
        return ret;
    if ((ret = grib_get_long_internal(h, s_jScansPositively, &jScansPositively)))
        return ret;

    start = laf;

    if (trunc <= 0 || trunc > MAX_GAUSSIAN_N) {
        grib_context_log(h->context, GRIB_LOG_ERROR, "%s: Invalid grid: %s=%ld (should be between 1 and %d)",
                         ITER, numtrunc, trunc, MAX_GAUSSIAN_N);
        return GRIB_WRONG_GRID;
    }

    size = trunc * 2;

    lats = (double*)grib_context_malloc(h->context, size * sizeof(double));
    if (!lats)
        return GRIB_OUT_OF_MEMORY;

    ret = grib_get_gaussian_latitudes(trunc, lats);

    if (ret != GRIB_SUCCESS) {
        grib_context_log(h->context, GRIB_LOG_ERROR, "Error calculating gaussian points: %s", grib_get_error_message(ret));
        return ret;
    }
    /*
     for(loi=(trunc*2)-1;loi>=0;loi--)
       if(fabs(lats[loi] - lal) < glatPrecision) break;
     for(j=(trunc*2)-1;j>0;j--) {
       if(fabs(lats[j] - laf) < glatPrecision) break;
     }
     */

    binary_search_gaussian_latitudes(lats, size - 1, start, &istart);
    if (istart < 0 || istart >= size) {
        grib_context_log(h->context, GRIB_LOG_ERROR, "Failed to find index for latitude=%g", start);
        return GRIB_GEOCALCULUS_PROBLEM;
    }

    if (jScansPositively) {
        for (lai = 0; lai < Nj_; lai++) {
            DEBUG_ASSERT(istart >= 0);
            lats_[lai] = lats[istart--];
            if (istart < 0) istart = size - 1;
        }
    }
    else {
        for (lai = 0; lai < Nj_; lai++) {
            lats_[lai] = lats[istart++];
            if (istart > size - 1)
                istart = 0;
        }
    }

    grib_context_free(h->context, lats);

    return ret;
}

#define EPSILON 1e-3
/* Note: the argument 'n' is NOT the size of the 'xx' array but its LAST index i.e. size of xx - 1 */
static void binary_search_gaussian_latitudes(const double array[], const unsigned long n, double x, long* j)
{
    /* The indexes must be signed: 'high' becomes -1 when x is greater than array[0] */
    long low = 0;
    long high = n;
    long mid;
    const int descending = (array[n] < array[0]);
    ECCODES_ASSERT(descending); /* Gaussian latitudes should be in descending order */
    while (low <= high) {
        mid = (high + low) / 2;

        if (fabs(x - array[mid]) < EPSILON) {
            *j = mid;
            return;
        }

        if (x < array[mid])
            low = mid + 1;
        else
            high = mid - 1;
    }
    *j = -1; /* Not found */
}

// static void binary_search_old(const double xx[], const unsigned long n, double x, long* j)
// {
//     /*This routine works only on descending ordered arrays*/
//     unsigned long ju, jm, jl;
//     jl = 0;
//     ju = n;
//     if (fabs(x - xx[0]) < EPSILON) {
//         *j = 0;
//         return;
//     }
//     if (fabs(x - xx[n]) < EPSILON) {
//         *j = n;
//         return;
//     }
//     while (ju - jl > 1) {
//         jm = (ju + jl) >> 1;
//         if (fabs(x - xx[jm]) < EPSILON) {
//             /* found something close enough. We're done */
//             *j = jm;
//             return;
//         }
//         if (x < xx[jm])
//             jl = jm;
//         else
//             ju = jm;
//     }
//     *j = jl;
// }

}  // namespace eccodes::geo_iterator
