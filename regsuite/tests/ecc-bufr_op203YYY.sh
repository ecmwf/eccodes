#!/bin/sh

# DESCRIPTION: ECCODES: BUFR operator 203YYY

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=BUFR_op203YYY
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.dump


input=$my_data/change_refval.bufr
$tools_dir/bufr_dump -p $input > $temp
grep -q "#1#meteorologicalResidualTidalElevationSurgeOrOffset=16" $temp
grep -q "#2#meteorologicalResidualTidalElevationSurgeOrOffset=14" $temp


input=$my_data/azelext.op203.bufr
$tools_dir/bufr_dump -p $input > /dev/null
result=`$tools_dir/bufr_get -s unpack=1 -p text $input`
[ "$result" = "AKATS" ]


rm -f $temp
