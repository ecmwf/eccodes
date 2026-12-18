#!/bin/sh

# DESCRIPTION: Decoding of PNG grib2 data
# REQUIRES: png

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB_PNG
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp.test1.${my_ID}
temp2=$TMPDIR/temp.test2.${my_ID}


# Decoding
# -----------------------------------
input=$my_data/MRMS2.PNG.grib2
stats=`${tools_dir}/grib_get -p max,min,avg $input`
[ "$stats" = "58.5 -999 -899.711" ]

# Conversion to/from simple packing
# -----------------------------------
${tools_dir}/grib_set -r -s packingType=grid_simple $input $temp1
stats2=`${tools_dir}/grib_get -p max,min,avg $temp1`
[ "$stats" = "$stats2" ]

${tools_dir}/grib_set -r -s packingType=grid_png $temp1 $temp2
stats3=`${tools_dir}/grib_get -p max,min,avg $temp2`
[ "$stats3" = "$stats" ]


rm -f $temp1 $temp2
