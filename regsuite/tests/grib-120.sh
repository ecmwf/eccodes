#!/bin/sh

# DESCRIPTION: GRIB-120: Complex spectral data packing and unpacking seems to be broken

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-120
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/temperature.grib2
stats=`$tools_dir/grib_get -F%.3f -p max,min,avg $input`
[ "$stats" = "308.100 255.400 290.696" ]

# Also test grib_get_data
# Default option: skip missing values. Remove first line which is "Latitude, Longitude, Value"
# Total num points = 739297
# Missing values   = 370306
# Defined values   = 739297 - 370306 = 368991
count_defined=`$tools_dir/grib_get_data $input | sed 1d | wc -l`
[ $count_defined -eq 368991 ]

count_missing=`$tools_dir/grib_get_data -mXXX $input | sed 1d | grep -c XXX`
[ $count_missing -eq 370306 ]

# Change the missing value used
count_missing=`$tools_dir/grib_get_data -m55555 $input | sed 1d | grep -c 55555`
[ $count_missing -eq 370306 ]

# Other GFS Data
# ------------------
# This one does not use missingValueManagement. NCEP/GFS data before July 2017
input=$my_data/gfs.t00z.pgrb2.0p25_before_gfs_update.f360
stats=`$tools_dir/grib_get -F%.3f -p missingValueManagementUsed,max,min,avg $input`
[ "$stats" = "0 318.900 217.400 272.088" ]

# This one does use missingValueManagement. NCEP/GFS data after July 2017
input=$my_data/gfs.t00z.pgrb2.0p25_after_gfs_update.f360
stats=`$tools_dir/grib_get -F%.3f -p missingValueManagementUsed,max,min,avg $input`
[ "$stats" = "1 319.900 213.900 271.818" ]

#####
rm -f $temp
