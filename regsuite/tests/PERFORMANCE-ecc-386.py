from eccodes import *
import os
import numpy
import sys
import inspect
import traceback

COUNT = 1000
EXPECTED_MIN = -4.97482e-05
EXPECTED_MAX =  4.56249e-05

def decode(input_file):
    f = open(input_file)
    gid = codes_grib_new_from_file(f)
    for i in range(COUNT):
        values = codes_get_double_array(gid, 'values')
        #minVal = codes_get(gid, "min")
        #maxVal = codes_get(gid, "max")
        #assert numpy.isclose(minVal, EXPECTED_MIN, rtol=1e-05, atol=1e-08, equal_nan=False)
        #assert numpy.isclose(maxVal, EXPECTED_MAX, rtol=1e-05, atol=1e-08, equal_nan=False)
        #assert numpy.amin(values) == minVal
        #assert numpy.amax(values) == maxVal
    print ('ALL Fine')
    codes_release(gid)
    f.close()

def main():
    if len(sys.argv) < 2:
        return 1
    try:
        input_file = sys.argv[1]
        decode(input_file)
    except CodesInternalError:
        traceback.print_exc(file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())
