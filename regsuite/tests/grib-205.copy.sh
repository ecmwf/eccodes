#!/bin/sh

# DESCRIPTION: GRIB-205 mars.type is changed during grib1->grib2 conversion using TIGGE
# Also see GRIB-476


# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=205
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp.1.${my_ID}
temp2=$TMPDIR/temp.2.${my_ID}

# From grib1 to grib2
##########################
input=${my_data}/t129.grib1
${tools_dir}/grib_set -s edition=2,productionStatusOfProcessedData=4 $input $temp1
grib_check_key_equals $temp1 type,marsType  "cf cf"

# GRIB2 file from UKMO
##########################
input=${my_data}/mogreps.small.grib2
${tools_dir}/grib_set -s productionStatusOfProcessedData=5 $input $temp1
grib_check_key_equals $temp1 type,typeOfProcessedData "pf pf"

# Go back
${tools_dir}/grib_set -s productionStatusOfProcessedData=4 $temp1 $temp2
${tools_dir}/grib_compare $input $temp2


rm -f $temp1 $temp2
