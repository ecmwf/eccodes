#!/bin/sh

# DESCRIPTION: GRIB-488 Step Calculation for GRIB2

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=488
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB2.tmpl
temp1=$TMPDIR/temp1.$my_ID.grib2
temp2=$TMPDIR/temp2.$my_ID.grib2

input=$my_data/Tt_ml_edmm_em.normal.grb
res=`$tools_dir/grib_get -p startStep,endStep,mars.step,validityDate $input`
[ "$res" = "0 0 0 19000101" ]

# Special hack for expver 1605
input=$my_data/Tt_ml_edmm_em.1605.grb
res=`$tools_dir/grib_get -p startStep,endStep,mars.step,validityDate $input`
[ "$res" = "0 3 3 19000101" ]


input=$my_data/example_us3.grb
res=`$tools_dir/grib_get -p startStep,endStep,mars.step,validityDate $input`
[ "$res" = "0 3 3 19000101" ]


# Clean up
rm -f $temp1
