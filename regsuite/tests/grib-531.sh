#!/bin/sh

# DESCRIPTION: GRIB-531: undesirable TIGGE soil moisture & temperature paramId change

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=531
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.$my_ID.grib2
tempFile=$TMPDIR/temp.$my_ID.txt
sample=$samples_dir/GRIB2.tmpl

# Read S2S data and check sm20 and st20 etc
${tools_dir}/grib_get -n parameter ${my_data}/s2s.grib2 > $tempFile
diff ${my_ref}/s2s.grib2.ref $tempFile >/dev/null

# Read TIGGE data and check it matches "sm" and "st"
TIGGE_GRIB=${my_data}/tigge.grib2
${tools_dir}/grib_get -n parameter $TIGGE_GRIB > $tempFile
diff ${my_ref}/tigge.grib2.ref $tempFile >/dev/null

# Now change the productionStatusOfProcessedData to 5 and re-test
${tools_dir}/grib_set -s productionStatusOfProcessedData=5 $TIGGE_GRIB $tempGrib
${tools_dir}/grib_get -n parameter $tempGrib > $tempFile
diff ${my_ref}/tigge.grib2.ref $tempFile >/dev/null


## Create some non-TIGGE data and check grib_set with the paramIds
## Make sure we do not CREATE the tigge-specific sm and st
#${tools_dir}/grib_set -s paramId=228039 $sample $tempGrib
#grib_check_key_equals $tempGrib productionStatusOfProcessedData 0
#grib_check_key_equals $tempGrib typeOfSecondFixedSurface 255
#grib_check_key_equals $tempGrib paramId 228039
#grib_check_key_equals $tempGrib shortName sm

rm -f $tempGrib $tempFile
