import sys
import traceback
from eccodes import *

KEY = 'encryptedShipOrMobileLandStationIdentifier'

infile = sys.argv[1]
newpath = sys.argv[2]

f = open(infile, "rb")
bufr = codes_bufr_new_from_file(f)
#print('Phase 1')

failed = False
try:
    codes_set(bufr, "unpack", 1)
    codes_get(bufr, KEY)
except CodesInternalError:
    print(f'Could not get {KEY}')
    failed = True
codes_release(bufr)
assert failed

# -------------
#print('Phase 2')
df = codes_definition_path()
newpath = newpath + ":" + df
codes_context_delete()
codes_set_definitions_path(newpath)

# ------------
#print('Phase 3')
f.seek(0)
bufr = codes_bufr_new_from_file(f)
codes_set(bufr, "unpack", 1)
x = codes_get(bufr, KEY)

assert x == 'ABCDEFHIJ0123456789ABCDEFGHIJ0123456789ABCD'
codes_release(bufr)

f.close()
