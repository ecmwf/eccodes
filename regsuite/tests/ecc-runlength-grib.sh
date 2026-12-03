#!/bin/sh

# DESCRIPTION: GRIB2 Run Length Packing

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=RunLengthPacking
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.grib

gfile=$my_data/Z__C_RJTD_20210817090000_NOWC_GPV_Ggis10km_Pphw10_FH0000-0100_grib2.bin

${tools_dir}/grib_copy -w count=1 $gfile $temp

stats=$(${tools_dir}/grib_get -F%.5f -p packingType,min,max,avg $temp)
[ "$stats" = "grid_run_length 1.00000 3.00000 1.00303" ]

grib_check_key_equals $temp numberOfMissing 71493
grib_check_key_equals $temp missingValuesPresent 1

rm -f $temp
