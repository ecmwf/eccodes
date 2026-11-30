#!/bin/sh

# DESCRIPTION: GRIB-547: Setting key creates unreadable GRIB

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=547
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGribA=$TMPDIR/tempA.$my_ID.grib2
tempGribB=$TMPDIR/tempB.$my_ID.grib2
sample=$samples_dir/regular_gg_ml_grib2.tmpl


# Check grib_set detects problems with corrupt gribs
corrupt=${my_data}/DWD_LocalSection.grib2
# Changing this file SHOULD FAIL
set +e
${tools_dir}/grib_set -s productionStatusOfProcessedData=0 $corrupt $tempGribB 2>/dev/null
status=$?
set -e
if [ $status = 0 ]; then
   echo "ERROR: $this_test: grib_set should have failed!" 1>&2
   exit 1
fi



# Function to carry out tests on the newly created GRIB2 file
test_new_grib()
{
   file=$1
   # Section4 length should be short
   grib_check_key_equals $file section4Length 34
   
   # Changing a key like productionStatusOfProcessedData
   # should cause no corruption. This makes the file TIGGE
   ${tools_dir}/grib_set -s productionStatusOfProcessedData=4 $file $tempGribB
   grib_check_key_equals $tempGribB marsClass ti
   ${tools_dir}/grib_compare -b productionStatusOfProcessedData $file $tempGribB
   rm -f $tempGribB
}


#
# The sample has pv array, NV>0
# Remove the pv array with two different orderings of keys
#
${tools_dir}/grib_set -s  NV=0,PVPresent=0  $sample $tempGribA
test_new_grib $tempGribA

${tools_dir}/grib_set -s  PVPresent=0,NV=0  $sample $tempGribA
test_new_grib $tempGribA

rm -f $tempGribA $tempGribB
