from eccodes import *
import os
import sys
import inspect
import traceback

# ----------------------------------------------------------
def test_KeyValueNotFoundError(grib_file):
    sys.stdout.write('Test %s: ' % (inspect.stack()[0][3]))
    retval = 1 # Fail
    f = open(grib_file)
    gid = codes_grib_new_from_file(f)
    try:
        key = "Grift Sytner"
        codes_get(gid, key)
    except KeyValueNotFoundError:
        print('OK. Caught bad key name as expected')
        retval = 0
    else:
        print('Error: Should have failed and exception caught!')
    f.close()
    return retval

# ----------------------------------------------------------
def test_WrongLengthError(grib_file):
    sys.stdout.write('Test %s: ' % (inspect.stack()[0][3]))
    retval = 1 # Fail
    f = open(grib_file)
    try:
        codes_grib_new_from_file(f)
    except WrongLengthError:
        print('OK. Caught wrong length as expected')
        retval = 0
    else:
        print('Error: Should have failed and exception caught!')
    f.close()
    return retval

# ----------------------------------------------------------
def test_EndOfFileError(grib_file):
    sys.stdout.write('Test %s: ' % (inspect.stack()[0][3]))
    retval = 1 # Fail
    try:
        codes_index_new_from_file(grib_file, ['level'])
    except EndOfFileError:
        print('OK. Caught end of file error as expected')
        retval = 0
    else:
        print('Error: Should have failed and exception caught!')
    return retval

# ----------------------------------------------------------
def test_IOProblemError(grib_file):
    sys.stdout.write('Test %s: ' % (inspect.stack()[0][3]))
    retval = 1 # Fail
    try:
        codes_index_new_from_file(grib_file, ['level'])
    except IOProblemError:
        print('OK. Caught IO problem error as expected')
        retval = 0
    else:
        print('Error: Should have failed and exception caught!')
    return retval

# ----------------------------------------------------------
# ----------------------------------------------------------
def main():
    if len(sys.argv) < 2:
        return 1
    try:
        test_case = sys.argv[1]
        input_file= sys.argv[2]
        # Turn the input string 'test_case' into a callable function
        func = eval(test_case)
        ret = func(input_file)
        return ret
    except CodesInternalError:
        traceback.print_exc(file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())
