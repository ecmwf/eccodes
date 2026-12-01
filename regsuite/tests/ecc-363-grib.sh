#!/bin/sh

# DESCRIPTION: ECC-363: Update unbalanced component parameters with WMO GRIB2 codes

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-363
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.test.${my_ID}
tempSample=$TMPDIR/temp.sample.${my_ID}

# DECODING
# Check existing GRIBs with local ecmwf coding (These are in MARS!)
# -----------------------------------------------------------------
f=$my_data/local.pid21.uctp.grib2
grib_check_key_equals $f "paramId,shortName,name" "21 uctp Unbalanced component of temperature"

f=$my_data/local.pid22.ucln.grib2
grib_check_key_equals $f "paramId,shortName,name" "22 ucln Unbalanced component of logarithm of surface pressure"

f=$my_data/local.pid23.ucdv.grib2
grib_check_key_equals $f "paramId,shortName,name" "23 ucdv Unbalanced component of divergence"

# Check existing GRIBs with WMO codes
# -----------------------------------------------------------------
${tools_dir}/grib_set -s discipline=0,parameterCategory=0,parameterNumber=28 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,name" "21 uctp Unbalanced component of temperature"

${tools_dir}/grib_set -s centre=255,discipline=0,parameterCategory=0,parameterNumber=28 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,name" "21 uctp Unbalanced component of temperature"

# DECODING
# Create new ones using ECMWF sample file
# -----------------------------------------------------------------
${tools_dir}/grib_set -s paramId=21 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,name" "21 uctp Unbalanced component of temperature"
# See ECC-1495 parameter is no longer a pure ECMWF local code
# grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber" "192 128 21"
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber" "0 0 28"


# Create new ones using generic sample file (WMO)
# -----------------------------------------------------------------
${tools_dir}/grib_set -s centre=0 $sample2 $tempSample
${tools_dir}/grib_set -s paramId=21 $tempSample $temp
grib_check_key_equals $temp "paramId,shortName,name" "21 uctp Unbalanced component of temperature"
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber" "0 0 28"

rm -f $temp $tempSample
