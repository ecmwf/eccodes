#!/bin/sh

# DESCRIPTION: ECC-993: GRIB: Support for Copernicus regional reanalysis (CARRA/CERRA)

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-993
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/enmi.an.20150412.0300.hl.grib2

${tools_dir}/grib_set -s tablesVersion=23,productionStatusOfProcessedData=10,grib2LocalSectionPresent=1,suiteName=no-ar-ce $input $temp
grib_check_key_equals $temp mars.origin:s,mars.class,mars.levtype "no-ar-ce rr hl"

set +e
${tools_dir}/grib_get -p mars.model $temp 2>/dev/null
status=$?
set -e
[ $status -ne 0 ]

rm -f $temp
