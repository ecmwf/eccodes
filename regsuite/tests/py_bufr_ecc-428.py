import traceback
import sys

from eccodes import *

VERBOSE = 1  # verbose error reporting

# mode is one of:
#  multi_element_constant_arrays
#  single_element_constant_arrays
def example(INPUT, mode):

    if mode == 'single_element_constant_arrays':
        codes_bufr_multi_element_constant_arrays_off()
    elif mode == 'multi_element_constant_arrays':
        codes_bufr_multi_element_constant_arrays_on()

    f = open(INPUT, 'rb')

    while 1:
        bufrh = codes_bufr_new_from_file(f)
        if bufrh is None:
            break

        codes_set(bufrh, 'unpack', 1)
        
        if mode == 'single_element_constant_arrays' or mode == 'default':
            satID = codes_get(bufrh, 'satelliteIdentifier')
            #print('single_element_constant_arrays, satID=',satID)
            assert satID == 784
        elif mode == 'multi_element_constant_arrays':
            satID = codes_get_array(bufrh, 'satelliteIdentifier')
            #print('multi_element_constant_arrays, satID=',satID)
            assert len(satID) == 15
            assert True == all(x == 784 for x in satID) 
        
        codes_release(bufrh)

    f.close()


def main():
    try:
        example(sys.argv[1], sys.argv[2])
    except CodesInternalError as err:
        if VERBOSE:
            traceback.print_exc(file=sys.stderr)
        else:
            sys.stderr.write(err.msg + '\n')

        return 1


if __name__ == "__main__":
    sys.exit(main())
