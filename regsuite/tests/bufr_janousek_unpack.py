import sys
import eccodes
import os

#from ecmp.BasePy.Memory import Memory

fn = "temp.bufr"

print (eccodes.codes_get_api_version())
print (os.environ.get('GRIB_DEFINITION_PATH'))

for c in range(5):

    #print ( 'pass',c )
    with open(fn, 'rb') as fin:
        gid = -1
        while gid is not None:
            gid = eccodes.codes_bufr_new_from_file(fin)
            if gid is not None:
                try:
                    eccodes.codes_set(gid,'unpack',1)
                except eccodes.CodesInternalError:
                    pass
                eccodes.codes_release(gid)
        fin.close()
    #print (Memory())
