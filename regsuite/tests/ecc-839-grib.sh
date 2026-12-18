#!/bin/sh

# DESCRIPTION: ECC-839: Add WMO GRIB2 definition to S2S ocean parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-839
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

if [ ! -d "$defs_dir" ]; then
    regsuite_skip "No definitions dir found (perhaps MEMFS)"
fi

# -------------------
# Parameter 151131
# -------------------
# Make sure it does NOT exist in the local grib2 concepts dir for ECMWF
#set +e
#grep -q -w 151131 $defs_dir/grib2/localConcepts/ecmf/paramId.def
#stat=$?
#set -e
#if [ $stat -eq 0 ]; then
#    # This paramId was found in the ECMWF local concepts
#    echo "Was expecting paramId=151131 to be pure grib2 WMO and not in localConcepts/ecmf!"
#    exit 1
#fi
#
## Backward compatibility. Local codes should still be recognized
#${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=131 $sample2 $temp
#grib_check_key_equals $temp 'centre,paramId,shortName,name' 'ecmf 151131 ocu Eastward sea water velocity'
#grib_check_key_equals $temp cfVarName,cfName 'uoe eastward_sea_water_velocity'
#
## Newly created GRIB must use WMO codes
#${tools_dir}/grib_set -s paramId=151131 $sample2 $temp
#grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface" "10 1 2 160"
#
## Decode with other centre
#${tools_dir}/grib_set -s \
#  centre=0,discipline=10,parameterCategory=1,parameterNumber=2,typeOfFirstFixedSurface=160 $sample2 $temp
#grib_check_key_equals $temp paramId 151131
#
## Newly created GRIB with another centre must use WMO codes
#${tools_dir}/grib_set -s centre=0,paramId=151131 $sample2 $temp
#grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface" "10 1 2 160"





# -------------------
# Parameter 151132
# -------------------
## Make sure it does NOT exist in the local grib2 concepts dir for ECMWF
#set +e
#grep -q -w 151132 $defs_dir/grib2/localConcepts/ecmf/paramId.def
#stat=$?
#set -e
#if [ $stat -eq 0 ]; then
#    # This paramId was found in the ECMWF local concepts
#    echo "Was expecting paramId=151132 to be pure grib2 WMO and not in localConcepts/ecmf!"
#    exit 1
#fi
#
## Backward compatibility. Local codes should still be recognized
#${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=132 $sample2 $temp
#grib_check_key_equals $temp 'centre,paramId,shortName,name' 'ecmf 151132 ocv Northward sea water velocity'
#grib_check_key_equals $temp cfVarName,cfName 'von northward_sea_water_velocity'
#
## Newly created GRIB must use WMO codes
#${tools_dir}/grib_set -s paramId=151132 $sample2 $temp
#grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface" "10 1 3 160"
#
## Decode with other centre
#${tools_dir}/grib_set -s \
#  centre=0,discipline=10,parameterCategory=1,parameterNumber=3,typeOfFirstFixedSurface=160 $sample2 $temp
#grib_check_key_equals $temp paramId 151132
#
## Newly created GRIB with another centre must use WMO codes
#${tools_dir}/grib_set -s centre=0,paramId=151132 $sample2 $temp
#grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface" "10 1 3 160"



# -------------------
# Parameter 174098
# -------------------
tempS2SSample=$TMPDIR/temp.test.${my_ID}.s2s.tmpl
${tools_dir}/grib_set -s productionStatusOfProcessedData=6,centre=255 $sample2 $tempS2SSample

# Make sure it does NOT exist in the local grib2 concepts dir for ECMWF
set +e
grep -q -w 174098 $defs_dir/grib2/localConcepts/ecmf/paramId.def
stat=$?
set -e
if [ $stat -eq 0 ]; then
    # This paramId was found in the ECMWF local concepts
    echo "Was expecting paramId=174098 to be pure grib2 WMO and not in localConcepts/ecmf!"
    exit 1
fi

# Backward compatibility. Local codes should still be recognized
${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=98 $sample2 $temp
grib_check_key_equals $temp 'centre,paramId,shortName,name' 'ecmf 174098 sithick Sea-ice thickness'
grib_check_key_equals $temp cfVarName,cfName 'sithick sea_ice_thickness'

# Newly created S2S GRIB must use WMO codes
${tools_dir}/grib_set -s stepType=avg,paramId=174098 $tempS2SSample $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface" "10 2 1 160"



# -------------------
# Parameter 151145
# -------------------
# Make sure it does NOT exist in the local grib2 concepts dir for ECMWF
set +e
grep -q -w 151145 $defs_dir/grib2/localConcepts/ecmf/paramId.def
stat=$?
set -e
if [ $stat -eq 0 ]; then
    # This paramId was found in the ECMWF local concepts
    echo "Was expecting paramId=151145 to be pure grib2 WMO and not in localConcepts/ecmf!"
    exit 1
fi

# Backward compatibility. Local codes should still be recognized
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=145 $sample2 $temp
grib_check_key_equals $temp 'centre,paramId,shortName,name' 'ecmf 151145 zos Sea surface height'
grib_check_key_equals $temp cfVarName,cfName 'zos sea_surface_height_above_geoid'

# Newly created S2S GRIB must use WMO codes
${tools_dir}/grib_set -s stepType=avg,paramId=151145 $tempS2SSample $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface" "10 3 1 160"


# ------------------
# Test actual data
# ------------------
for gfile in $my_data/*.grib2; do
    gf=`basename $gfile`
    ${tools_dir}/grib_get -P typeOfLevel -n parameter $gfile > $temp
    ref=$my_ref/$gf.grib_get.parameter.ref
    diff $ref $temp

    ${tools_dir}/grib_get -m $gfile > $temp
    ref=$my_ref/$gf.grib_get.mars.ref
    diff $ref $temp
done


# Clean up
# ----------
rm -f $temp $tempS2SSample
