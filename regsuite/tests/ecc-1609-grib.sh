#!/bin/sh

# DESCRIPTION: ECC-1609: GRIB2: Bug in conversion from grid_simple to ccsds packing

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1609
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp_cp=$TMPDIR/temp.cp.test.${my_ID}
temp_ccsds=$TMPDIR/temp.ccsds.test.${my_ID}
temp_lsm=$TMPDIR/temp.lsm.test.${my_ID}
temp_2t=$TMPDIR/temp.2t.test.${my_ID}

sample2=$samples_dir/GRIB2.tmpl

input=$my_data/ALA2ESH20+0012.grb.simple

# LSM field
# -------------
${tools_dir}/grib_copy -w shortName=lsm $input $temp_lsm
grib_check_key_equals $temp_lsm binaryScaleFactor,decimalScaleFactor,bitsPerValue "-6 3 16"
${tools_dir}/grib_set -r -s packingType=grid_ccsds $temp_lsm $temp_ccsds
${tools_dir}/grib_compare -c data:n $temp_lsm  $temp_ccsds > /dev/null

# 2m temperature
# ---------------
${tools_dir}/grib_copy -w shortName=2t $input $temp_2t
grib_check_key_equals $temp_2t binaryScaleFactor,decimalScaleFactor,bitsPerValue "-57 -15 12"
${tools_dir}/grib_set -r -s packingType=grid_ccsds $temp_2t $temp_ccsds
# ${tools_dir}/grib_ls -j -p min,max,avg $temp_2t  $temp_ccsds
${tools_dir}/grib_compare -P -c data:n $temp_2t  $temp_ccsds > /dev/null


# Clean up
rm -f $temp_cp $temp_ccsds $temp_lsm $temp_2t
