#!/bin/sh

# DESCRIPTION: ECC-1298: GRIB2: Open Data parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1298
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

if [ -d "$defs_dir" ]; then
    # Make sure 228246 does NOT exist in the local concepts dir for ECMWF
    set +e
    grep -q -w 228246 $defs_dir/grib2/localConcepts/ecmf/paramId.def
    stat=$?
    set -e
    if [ $stat -eq 0 ]; then
        # This paramId was found in the ECMWF local concepts
        echo "Was expecting paramId=228246 to be pure WMO and not in localConcepts/ecmf!"
        exit 1
    fi
fi

test_wmo_legacy()
{
    _pid=$1
    _wmo_dcn=$2  # WMO 'discipline pcategory pnumber'
    _old_d=$3    # legacy discipline
    _old_c=$4    # legacy category
    _old_n=$5    # legacy pnumber
    _name=$6     # name

    # Now create a legacy GRIB with discipline 192
    ${tools_dir}/grib_set -s discipline=$_old_d,parameterCategory=$_old_c,parameterNumber=$_old_n $sample2 $temp
    grib_check_key_equals $temp paramId $_pid
    grib_check_key_equals $temp name "$_name"

    # Check WMO coding
    ${tools_dir}/grib_set -s paramId=$_pid $sample2 $temp
    grib_check_key_equals $temp discipline,parameterCategory,parameterNumber "$_wmo_dcn"
    ${tools_dir}/grib_set -s centre=255,paramId=$_pid $sample2 $temp
    grib_check_key_equals $temp discipline,parameterCategory,parameterNumber "$_wmo_dcn"
    grib_check_key_equals $temp name "$_name"
}

test_accum_ecmwf_legacy()
{
    _pid=$1
    _wmo_dcn=$2  # WMO 'discipline pcategory pnumber'
    _old_d=$3    # legacy discipline
    _old_c=$4    # legacy category
    _old_n=$5    # legacy pnumber
    _name=$6     # name

    # Now create a legacy GRIB with discipline 192
    ${tools_dir}/grib_set -s discipline=$_old_d,parameterCategory=$_old_c,parameterNumber=$_old_n $sample2 $temp
    grib_check_key_equals $temp paramId $_pid
    grib_check_key_equals $temp name "$_name"

    # Check new coding
    ${tools_dir}/grib_set -s stepType=accum,paramId=$_pid $sample2 $temp
    grib_check_key_equals $temp discipline,parameterCategory,parameterNumber "$_wmo_dcn"
    grib_check_key_equals $temp localTablesVersion 1
    grib_check_key_equals $temp name "$_name"
}


test_accum_ecmwf_legacy 205   '2 0 201' 192 128 205 'Runoff'
test_wmo_legacy         137   '0 1 64'  192 128 137 'Total column vertically-integrated water vapour'

# UERRA 260057
# -------------
${tools_dir}/grib_set -s \
  productionStatusOfProcessedData=8,discipline=0,parameterCategory=1,parameterNumber=64,typeOfSecondFixedSurface=8\
  $sample2 $temp
grib_check_key_equals $temp paramId,shortName '260057 tciwv'


${tools_dir}/grib_set -s discipline=0,parameterCategory=1,parameterNumber=64,typeOfSecondFixedSurface=8 $sample2 $temp
grib_check_key_equals $temp paramId,shortName '137 tcwv'


rm -f $temp
