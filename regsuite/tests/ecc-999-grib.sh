#!/bin/sh

# DESCRIPTION: ECC-999: new -10 degree celsius isothermal level

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-999
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# ---------------------
# New parameter 228020
# ---------------------
${tools_dir}/grib_set -s paramId=228020 $sample1 $temp
grib_check_key_equals $temp paramId,shortName,units '228020 degm10l m'

${tools_dir}/grib_set -s paramId=228020 $sample2 $temp
# See ECC-2031
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '0 3 34'
grib_check_key_equals $temp paramId,shortName,units,level '228020 degm10l m 263'

# --------------------------
# Existing parameter 228024
# --------------------------
if [ -d "$defs_dir" ]; then
    # Make sure it does NOT exist in the local grib2 concepts dir for ECMWF
    set +e
    grep -q -w 228024 $defs_dir/grib2/localConcepts/ecmf/paramId.def
    stat=$?
    set -e
    if [ $stat -eq 0 ]; then
        # This paramId was found in the ECMWF local concepts
        echo "Was expecting paramId=228024 to be pure grib2 WMO and not in localConcepts/ecmf!"
        exit 1
    fi
fi


# Check we have a replacement WMO coding
${tools_dir}/grib_set -s paramId=228024 $sample2 $temp
# See ECC-2031
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '0 3 34'
${tools_dir}/grib_set -s centre=255,paramId=228024 $sample2 $temp
# See ECC-2031
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '0 3 34'

# Now create a legacy GRIB with discipline 192
# The paramId should be reconstructed
${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=24 $sample2 $temp
grib_check_key_equals $temp paramId 228024
grib_check_key_equals $temp shortName,units,cfName 'deg0l m unknown'

rm -f $temp
