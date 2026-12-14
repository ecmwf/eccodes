#!/bin/sh

# DESCRIPTION: GRIB-291 grib_to_netcdf: does not work with the -R option
# REQUIRES: netcdf

# Always source the include script
. ./include



# Point to where the data is to be found and the reference files
this_test=GRIB-291
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
const1Grib=${TMPDIR}/temp.const1.$this_test.grib
const4Grib=${TMPDIR}/temp.const4.$this_test.grib
tempNc=${TMPDIR}/temp.$this_test.nc

# Create constant field gribs with all values set to 1 and 4
${tools_dir}/grib_set -d1 $sample2 $const1Grib
${tools_dir}/grib_set -d4 $sample2 $const4Grib

# The relative difference is 0.75. So this command will exit with status 1
set +e
${tools_dir}/grib_compare -R referenceValue=0.74 $const1Grib $const4Grib >/dev/null
status=$?
set -e
if [ $status != 1 ]; then
   echo "ERROR: grib_compare should have failed!" 1>&2
   exit 1
fi

# Now increase the tolerance. This time it should pass
${tools_dir}/grib_compare -R referenceValue=0.75 $const1Grib $const4Grib >/dev/null

# Invalid argument for -R switch
set +e
${tools_dir}/grib_compare -R TheTrees $const1Grib $const4Grib >/dev/null
status=$?
set -e
if [ $status != 1 ]; then
   echo "ERROR: grib_compare with bad -R should have failed!" 1>&2
   exit 1
fi


#######################################################################
# grib_to_netcdf tests
#######################################################################
# Now test -R switch for grib_to_netcdf
${tools_dir}/grib_to_netcdf -o $tempNc -R 19880102 $sample2 >/dev/null

# Pass in an invalid number as ref. date
set +e
${tools_dir}/grib_to_netcdf -o $tempNc -R bobby19880102 $sample2 1>/dev/null 2>/dev/null
status=$?
set -e
if [ $status != 1 ]; then
   echo "ERROR: grib_to_netcdf should have failed with invalid ref. date!" 1>&2
   exit 1
fi

rm -f $const1Grib $const4Grib $tempNc
