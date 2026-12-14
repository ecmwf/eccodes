#!/bin/sh

# DESCRIPTION: Check cfName key for legacy discipline=192 parameters

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=Grib_Legacy_cfName
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample=$samples_dir/GRIB2.tmpl

export ECCODES_FAIL_IF_LOG_MESSAGE=1

# Note: these parameters are ECMWF legacy d192 stuff!
# They are not meant to have a cfName. The legacy mechanism can fail issuing an error message
# because when we do grib_set(paramId, xx) we cannot do typeOfStatisticalProcessing which occurs
# in the WMO coding! So an error message is written to the log.

# ECC-1299: GRIB2: Add WMO encodings for 3 CAMS parameters
# ---------------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=72 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'mass_concentration_of_pm1_ambient_aerosol_particles_in_air'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=73 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'mass_concentration_of_pm2p5_ambient_aerosol_particles_in_air'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=74 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'mass_concentration_of_pm10_ambient_aerosol_particles_in_air'



${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=51 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'unknown'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=53 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'unknown'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=57 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'unknown'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=58 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'unknown'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=59 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'unknown'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=60 $sample $temp
${tools_dir}/grib_ls -n parameter -P cfName,cfNameECMF,cfVarName $temp >/dev/null
grib_check_key_equals $temp cfName 'unknown'

# 210
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=210 $sample $temp
grib_check_key_equals $temp cfName 'surface_net_downward_shortwave_flux_assuming_clear_sky'
grib_check_key_equals $temp cfNameECMF 'surface_net_downward_shortwave_flux_assuming_clear_sky'

# 211
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=211 $sample $temp
grib_check_key_equals $temp cfName 'surface_net_downward_longwave_flux_assuming_clear_sky'
grib_check_key_equals $temp cfNameECMF 'surface_net_downward_longwave_flux_assuming_clear_sky'



# 238
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=238 $sample $temp
grib_check_key_equals $temp cfName 'temperature_in_surface_snow'
grib_check_key_equals $temp cfNameECMF 'temperature_in_surface_snow'

rm -f $temp
