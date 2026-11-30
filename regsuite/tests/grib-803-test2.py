###############################################
# Python grib index release bug
#  Second issue of CRASH!!
###############################################
import gribapi as gr
import os
import sys

# print gr.grib_get_api_version()

file_name = sys.argv[1]

iid = gr.grib_index_new_from_file(file_name, ['shortName'])
gr.grib_index_release(iid)
#print('Created new grib index and released it')
 
# Try again to load in the handle
iid = gr.grib_index_new_from_file(file_name, ['shortName']) 
#print('Successful')
# should not crash

# optional
gr.grib_index_release(iid)
