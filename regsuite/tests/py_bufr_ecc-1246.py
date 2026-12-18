import traceback
import sys

from eccodes import *

VERBOSE = 1  # verbose error reporting


def example(dimension, INPUT):
    f = open(INPUT, 'rb')

    cnt = 0

    while 1:
        bufr = codes_bufr_new_from_file(f)
        if bufr is None:
            break

        print("message: %s" % cnt)
        codes_set(bufr, 'unpack', 1)

        key = 'stationOrSiteName'

        if dimension == "array":
            num = codes_get_size(bufr, key)
            print('  size of %s is: %s' % (key, num))

            values = codes_get_string_array(bufr, key)
            for i in range(len(values)):
                print(" %d '%s'" % (i + 1, values[i]))
        else:
            assert dimension == "scalar"
            print("  %s: '%s'" % (key, codes_get(bufr, key)))

        cnt += 1

        codes_release(bufr)

    f.close()


def main():
    try:
        dimension = sys.argv[1]
        bufr_file = sys.argv[2]
        example(dimension, bufr_file)
    except CodesInternalError as err:
        if VERBOSE:
            traceback.print_exc(file=sys.stderr)
        else:
            sys.stderr.write(err.msg + '\n')

        return 1


if __name__ == "__main__":
    sys.exit(main())
