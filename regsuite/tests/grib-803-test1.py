from gribapi import *

import os
import sys
import subprocess

keyname = ['shortName']
grib_file = sys.argv[1]

# print grib_get_api_version()

iid = grib_index_new_from_file(grib_file, keyname)
grib_index_release(iid)

if subprocess.call([ "lsof", '-w', str( grib_file ) ] ):
    print("*********************************************")
    print("GOOD: file %s is not opened :)" % str(grib_file))
    print("*********************************************")
else:
    print("*********************************************")
    print("BAD:  file %s is opened :(" % str(grib_file))
    print("*********************************************")
    sys.exit(os.EX_SOFTWARE)

