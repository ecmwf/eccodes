#!/bin/sh

# DESCRIPTION: GRIB-904 mars model for UERRA

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=904
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib2

# Oper
$tools_dir/grib_set -s tablesVersion=15,productionStatusOfProcessedData=8 $sample2 $temp
model=`$tools_dir/grib_get -f -p mars.model $temp`
[ "$model" = "not_found" ]

# Test
$tools_dir/grib_set -s tablesVersion=15,productionStatusOfProcessedData=9 $sample2 $temp
model=`$tools_dir/grib_get -f -p mars.model $temp`
[ "$model" = "not_found" ]


###############################
rm -f $temp
