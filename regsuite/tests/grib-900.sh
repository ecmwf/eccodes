#!/bin/sh

# DESCRIPTION: GRIB-900 UERRA analysis type

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=900
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp1.${my_ID}.grib2
temp2=$TMPDIR/temp2.${my_ID}.grib2
temp3=$TMPDIR/temp3.${my_ID}.grib2

test_uerra()
{
    ufile=$1
    $tools_dir/grib_set -s type=an $ufile $temp2
    grib_check_key_equals $temp2 "typeOfProcessedData:i,mars.type" "0 an"
    $tools_dir/grib_set -s typeOfProcessedData=0 $temp2 $temp3
    grib_check_key_equals $temp3 "mars.type" "an"

}

# Oper UERRA
$tools_dir/grib_set -s tablesVersion=16,productionStatusOfProcessedData=8 $sample2 $temp
test_uerra $temp

# Test UERRA
$tools_dir/grib_set -s tablesVersion=16,productionStatusOfProcessedData=9 $sample2 $temp
test_uerra $temp

###############################
rm -f $temp $temp2 $temp3
