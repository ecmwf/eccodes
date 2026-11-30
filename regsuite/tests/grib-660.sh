#!/bin/sh

# DESCRIPTION: GRIB-660: TimeRangeIndicator=132 is interpreted incorrectly for JRA-55 data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=660
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.nc
input=$my_data/anl_column_var.msg01.201205.grib1

grib_check_key_equals $input "centre,stepRange,startStep,endStep,timeRangeIndicator,mars.step" "rjtd 0 0 0 132 0"

# Clean up
rm -f $temp
