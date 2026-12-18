#!/bin/sh

# DESCRIPTION: Deal with legacy GRIB2 with discipline=192

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB_DISC192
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

test_legacy()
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
    set +e
    ${tools_dir}/grib_set -s paramId=$_pid $sample2 $temp 2>/dev/null
    status=$?
    set -e
    if [ $status -ne 0 ]; then
        ${tools_dir}/grib_set -s stepType=accum,paramId=$_pid $sample2 $temp
    fi
    grib_check_key_equals $temp discipline,parameterCategory,parameterNumber "$_wmo_dcn"
}

# Sometimes we deprecate the discipline 192 encoding in favour of another local ECMWF
# encoding which is closer to the WMO version
test_ecmwf_legacy()
{
    _pid=$1
    _new_dcn=$2  # New 'discipline pcategory pnumber'
    _old_d=$3    # legacy discipline
    _old_c=$4    # legacy category
    _old_n=$5    # legacy pnumber
    _name=$6     # name

    # Now create a legacy GRIB with discipline 192
    ${tools_dir}/grib_set -s discipline=$_old_d,parameterCategory=$_old_c,parameterNumber=$_old_n $sample2 $temp
    grib_check_key_equals $temp paramId $_pid
    grib_check_key_equals $temp name "$_name"

    # Check new coding
    set +e
    ${tools_dir}/grib_set -s paramId=$_pid $sample2 $temp 2>/dev/null
    status=$?
    set -e
    if [ $status -ne 0 ]; then
        ${tools_dir}/grib_set -s stepType=accum,paramId=$_pid $sample2 $temp
    fi
    grib_check_key_equals $temp discipline,parameterCategory,parameterNumber "$_new_dcn"
    grib_check_key_equals $temp localTablesVersion 1

}

# ECC-1645
# -----------
#test_ecmwf_legacy 210192  192 131 85 'Total precipitation of at least 100 mm'


# ECC-1436: Duplicated WMO/192 definitions in localConcepts/ecmf
# --------------------------------------------------------------
test_legacy 131085 '0 1 52'  192 131 85 'Total precipitation of at least 100 mm'
test_legacy 140221 '10 0 28' 192 140 221 'Mean zero-crossing wave period'
test_legacy 140231 '10 0 34' 192 140 231 'Peak wave period'
test_legacy 228050 '0 17 4'  192 228 50  'Instantaneous total lightning flash density'
test_legacy 228051 '0 17 4'  192 228 51  'Averaged total lightning flash density in the last hour'
test_legacy 228052 '0 17 2'  192 228 52  'Instantaneous cloud-to-ground lightning flash density'
test_legacy 228053 '0 17 2'  192 228 53  'Averaged cloud-to-ground lightning flash density in the last hour'
test_legacy 228057 '0 17 4'  192 228 57  'Averaged total lightning flash density in the last 3 hours'
test_legacy 228058 '0 17 4'  192 228 58  'Averaged total lightning flash density in the last 6 hours'
test_legacy 228059 '0 17 2'  192 228 59  'Averaged cloud-to-ground lightning flash density in the last 3 hours'
test_legacy 228060 '0 17 2'  192 228 60  'Averaged cloud-to-ground lightning flash density in the last 6 hours'

# ECC-1299: Add WMO encodings for 3 CAMS parameters
# ---------------------------------------------------------
test_legacy 210072 '0 20 0' 192 210 72 'Particulate matter d <= 1 um'
test_legacy 210073 '0 20 0' 192 210 73 'Particulate matter d <= 2.5 um'
test_legacy 210074 '0 20 0' 192 210 74 'Particulate matter d <= 10 um'

# ECC-1249: Update CAMS parameters required for ADS, task 3
# ---------------------------------------------------------
test_legacy 210203 '0 20 2' 192 210 203 'Ozone mass mixing ratio (full chemistry scheme)'
test_legacy 211203 '0 20 2' 192 211 203 'Ozone mass mixing ratio difference (full chemistry scheme)'
test_legacy 210123 '0 20 2' 192 210 123 'Carbon monoxide mass mixing ratio'
test_legacy 211123 '0 20 2' 192 211 123 'Carbon monoxide mass mixing ratio difference'
test_legacy 210121 '0 20 2' 192 210 121 'Nitrogen dioxide mass mixing ratio'
test_legacy 211121 '0 20 2' 192 211 121 'Nitrogen dioxide mass mixing ratio difference'
test_legacy 210122 '0 20 2' 192 210 122 'Sulphur dioxide mass mixing ratio'
test_legacy 211122 '0 20 2' 192 211 122 'Sulphur dioxide mass mixing ratio difference'
test_legacy 217019 '0 20 2' 192 217  19 'Ammonia mass mixing ratio'
test_legacy 217027 '0 20 2' 192 217  27 'Nitrogen monoxide mass mixing ratio'


# ECC-1213: New and updated parameters for CARRA/CERRA, bunch 3
# ------------------------------------------------------------
test_legacy 228007 '1 2 0'  192 228 7  'Lake total depth'
test_legacy 228008 '1 2 1'  192 228 8  'Lake mix-layer temperature'
test_legacy 228009 '1 2 0'  192 228 9  'Lake mix-layer depth'
test_legacy 228010 '1 2 1'  192 228 10 'Lake bottom temperature'
test_legacy 228011 '1 2 1'  192 228 11 'Lake total layer temperature'
test_legacy 228012 '1 2 10' 192 228 12 'Lake shape factor'
test_legacy 228013 '1 2 6'  192 228 13 'Lake ice surface temperature'
test_legacy 228014 '1 2 5'  192 228 14 'Lake ice total depth'

# ECC-1590
# -------------
test_legacy   244 '2 0 1'  192 128 244  'Forecast surface roughness'



# ECC-1209: Check we have a replacement WMO coding for param 47
# ------------------------------------------------------------
${tools_dir}/grib_set -s stepType=accum,paramId=47 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '0 4 54'

# Now create a legacy GRIB with discipline 192
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=47 $sample2 $temp
grib_check_key_equals $temp paramId 47
grib_check_key_equals $temp name 'Surface direct normal short-wave (solar) radiation'
grib_check_key_equals $temp shortName,units 'dsrp J m**-2'



# Check we have a replacement WMO coding for param 228246
# --------------------------------------------------------
${tools_dir}/grib_set -s paramId=228246 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '0 2 2'

# Now create a legacy GRIB with discipline 192
${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=246 $sample2 $temp
grib_check_key_equals $temp paramId 228246
grib_check_key_equals $temp name '100 metre U wind component'
grib_check_key_equals $temp shortName,units '100u m s**-1'


# Check we have a replacement WMO coding for param 238 (ECC-1177)
# ----------------------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=238 $sample2 $temp
grib_check_key_equals $temp paramId 238
grib_check_key_equals $temp name 'Temperature of snow layer'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'tsn K temperature_in_surface_snow tsn'

${tools_dir}/grib_set -s paramId=238 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '2 3 28'


# Check we have a replacement WMO coding for param 78
# -----------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=78 $sample2 $temp
grib_check_key_equals $temp paramId 78
grib_check_key_equals $temp name 'Total column cloud liquid water'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'tclw kg m**-2 unknown tclw'

${tools_dir}/grib_set -s paramId=78 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '0 1 69'



# Check we have a replacement WMO coding for param 79
# -----------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=79 $sample2 $temp
grib_check_key_equals $temp paramId 79
grib_check_key_equals $temp name 'Total column cloud ice water'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'tciw kg m**-2 unknown tciw'

${tools_dir}/grib_set -s paramId=79 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber '0 1 70'


# Check we have a replacement WMO coding for param 178
# -----------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=178 $sample2 $temp
grib_check_key_equals $temp paramId 178
grib_check_key_equals $temp name 'Top net short-wave (solar) radiation'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'tsr J m**-2 toa_net_upward_shortwave_flux tsr'

${tools_dir}/grib_set -s stepType=accum,paramId=178 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory '0 4'


# Local parameters deleted as a result of GRIB-441
# These existed in grib_api v1.11.0 and were removed in v1.12.x
# Check old codings for params 31,33,34,169 ...
# ---------------------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=31 $sample2 $temp
grib_check_key_equals $temp paramId 31
grib_check_key_equals $temp name 'Sea ice area fraction'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'ci (0 - 1) unknown siconc'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=33 $sample2 $temp
grib_check_key_equals $temp paramId 33
grib_check_key_equals $temp name 'Snow density'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'rsn kg m**-3 unknown rsn'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=34 $sample2 $temp
grib_check_key_equals $temp paramId 34
grib_check_key_equals $temp name 'Sea surface temperature'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'sst K unknown sst'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=169 $sample2 $temp
grib_check_key_equals $temp paramId 169
grib_check_key_equals $temp name 'Surface short-wave (solar) radiation downwards'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'ssrd J m**-2 unknown ssrd'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=175 $sample2 $temp
grib_check_key_equals $temp paramId 175
grib_check_key_equals $temp name 'Surface long-wave (thermal) radiation downwards'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'strd J m**-2 unknown strd'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=180 $sample2 $temp
grib_check_key_equals $temp paramId 180
grib_check_key_equals $temp name 'Time-integrated eastward turbulent surface stress'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'ewss N m**-2 s unknown ewss'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=181 $sample2 $temp
grib_check_key_equals $temp paramId 181
grib_check_key_equals $temp name 'Time-integrated northward turbulent surface stress'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'nsss N m**-2 s unknown nsss'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=8 $sample2 $temp
grib_check_key_equals $temp paramId 174008
grib_check_key_equals $temp name 'Surface runoff'
grib_check_key_equals $temp shortName,units,cfName,cfVarName 'sro kg m**-2 unknown sro'


# ECC-1592: Add correct GRIB2 definitions to discipline 192 definitions from WMO FT2023-1
# ------------------------------------------------------------
# test_legacy 162084 '0 1 165' 192 162 84  'Vertically integrated moisture divergence flux'
test_legacy 228131 '0 2 56'  192 228 131 '10 metre u-component of neutral wind'
test_legacy 228017 '0 19 41' 192 228 17  'Duct base height'

test_ecmwf_legacy 198 '2 0 205' 192 128 198 'Skin reservoir content'


# ECC-1588: GRIB2: Modification of albedo parameters
# ------------------------------------------------------------
test_ecmwf_legacy 243 '0 19 193'  192 128 243 'Forecast albedo'

# ECC-1587: GRIB2: Updating climatological discipline 192 encodings
# ------------------------------------------------------------
test_ecmwf_legacy  174    '0 19 193'  192 128 174 'Albedo (climatological)'
test_ecmwf_legacy  15     '0 4 193'   192 128 15  'UV visible albedo for direct radiation (climatological)'
test_ecmwf_legacy  16     '0 4 192'   192 128 16  'UV visible albedo for diffuse radiation (climatological)'
test_ecmwf_legacy  17     '0 5 193'   192 128 17  'Near IR albedo for direct radiation (climatological)'
test_ecmwf_legacy  18     '0 5 192'   192 128 18  'Near IR albedo for diffuse radiation (climatological)'
test_ecmwf_legacy  210186 '0 4 195'   192 210 186 'UV visible albedo for direct radiation, isotropic component (climatological)'
test_ecmwf_legacy  210187 '0 4 196'   192 210 187 'UV visible albedo for direct radiation, volumetric component (climatological)'
test_ecmwf_legacy  210188 '0 4 194'   192 210 188 'UV visible albedo for direct radiation, geometric component (climatological)'
test_ecmwf_legacy  210189 '0 5 195'   192 210 189 'Near IR albedo for direct radiation, isotropic component (climatological)'
test_ecmwf_legacy  210190 '0 5 196'   192 210 190 'Near IR albedo for direct radiation, volumetric component (climatological)'
test_ecmwf_legacy  210191 '0 5 194'   192 210 191 'Near IR albedo for direct radiation, geometric component (climatological)'

test_legacy  74 '0 3 38' 192 128 74 'Standard deviation of filtered subgrid orography (climatological)'
test_legacy 234 '0 2 54' 192 128 234 'Logarithm of surface roughness length for heat (climatological)'

# These ones do NOT have WMO encodings but have legacy ECMWF ones
# So we should just check decoding
# ------------------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=55 $sample2 $temp
grib_check_key_equals $temp paramId,shortName,name '162055 viwv Total column vertically-integrated water vapour'


${tools_dir}/grib_set -s discipline=192,parameterCategory=190,parameterNumber=141 $sample2 $temp
grib_check_key_equals $temp paramId,shortName,name '190141 sdsien Snow depth'


# Clean up
rm -f $temp
