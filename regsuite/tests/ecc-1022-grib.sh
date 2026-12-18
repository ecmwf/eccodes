#!/bin/sh

# DESCRIPTION: ECC-1022: parameterUnits are displayed incorrectly if it includes parentheses

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1022
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl
sample_latest=$TMPDIR/temp.samples.${my_ID}

# Use latest GRIB2 tables version
latest_wmo_version=`${tools_dir}/grib_get -p tablesVersionLatest $sample2`
${tools_dir}/grib_set -s tablesVersion=$latest_wmo_version $sample2 $sample_latest

for i in 9 19 30 32 33 34 35 36 47 51 75 78 91 92; do
    ${tools_dir}/grib_set -s discipline=0,parameterCategory=1,parameterNumber=$i $sample_latest $temp
    u=`${tools_dir}/grib_get -p parameterUnits $temp`
    [ "$u" = 'kg m-2' -o \
      "$u" = 'Code table 4.201' -o \
      "$u" = 'Code table 4.202' -o \
      "$u" = 'kg/kg' -o \
      "$u" = 'Code table 4.222' -o \
      "$u" = 'kg m-2 s-1' -o \
      "$u" = 'kg kg-1 m s-1'  ]
done

###
#for tv in `seq 4 10`; do
#    for i in 9 19 30 32 33 34 35 36 47 51 75 78 91 92; do
#        ${tools_dir}/grib_set -s tablesVersion=$tv,discipline=0,parameterCategory=1,parameterNumber=$i $sample2 $temp
#        u=`${tools_dir}/grib_get -p parameterUnits $temp`
#        [ "$u" = 'kg kg-1' -o "$u" = 'kg m-2' -o "$u" = 'Code table 4.201' -o "$u" = 'Code table 4.202' -o "$u" = 'kg/kg' -o "$u" = 'Code table 4.222' \
#            -o "$u" = 'kg m-2 s-1' -o "$u" = 'kg kg-1 m s-1'  ]
#    done
#done

rm -f $temp $sample_latest
