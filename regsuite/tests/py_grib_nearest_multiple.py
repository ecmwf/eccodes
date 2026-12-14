#
# Copyright 2005-2019 ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities
# granted to it by virtue of its status as an intergovernmental organisation
# nor does it submit to any jurisdiction.
#

import os
import traceback
import sys
import numpy

from eccodes import *

INPUT = os.path.join(os.environ['ECCODES_REGSUITE_ROOT'], 'DATA', 'py_examples/data/reduced_gaussian_lsm.grib1')
VERBOSE = 1  # verbose error reporting


def example():
    f = open(INPUT, 'rb')
    gid = codes_grib_new_from_file(f)

    inlats = (30, 13)
    inlons = (-20, 234)
    is_lsm = False
    nearest = codes_grib_find_nearest_multiple(gid, is_lsm, inlats, inlons)
    #print(nearest)

    dist_actual = nearest[0].distance
    dist_expected = 83.302
    assert numpy.isclose(dist_actual, dist_expected, rtol=1e-05, atol=1e-03, equal_nan=False)

    dist_actual = nearest[1].distance
    dist_expected = 78.308
    assert numpy.isclose(dist_actual, dist_expected, rtol=1e-05, atol=1e-03, equal_nan=False)

    assert nearest[0].index == 1770
    assert nearest[1].index == 2500

    codes_release(gid)
    f.close()


def main():
    if sys.version_info.major < 3:
        print('THIS TEST HAS BEEN DISABLED. You are not using Python3')
        return 0
    try:
        example()
    except CodesInternalError as err:
        if VERBOSE:
            traceback.print_exc(file=sys.stderr)
        else:
            sys.stderr.write(err.msg + '\n')

        return 1


if __name__ == "__main__":
    sys.exit(main())
