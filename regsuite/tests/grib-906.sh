#!/bin/sh

# DESCRIPTION: GRIB-906: GRIB-netCDF parameter mappings updates

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-906
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

check_cfName()
{
    keys=$1
    cfName=$2
    # Some are accumulated
    if [ "$keys" = "paramId=210" -o "$keys" = "paramId=211" -o "$keys" = "paramId=178" -o "$keys" = "paramId=143" ]; then
        ${tools_dir}/grib_set -s stepType=accum,$keys $sample2 $temp
    else
        ${tools_dir}/grib_set -s $keys $sample2 $temp
    fi
    grib_check_key_equals $temp cfName $cfName
}

# WMO parameters
# --------------------
check_cfName "paramId=129" geopotential
check_cfName "paramId=130" air_temperature
check_cfName "paramId=131" eastward_wind
check_cfName "paramId=132" northward_wind
check_cfName "paramId=133" specific_humidity
check_cfName "paramId=134" surface_air_pressure
check_cfName "paramId=135" lagrangian_tendency_of_air_pressure
check_cfName "paramId=138" atmosphere_relative_vorticity
check_cfName "paramId=151" air_pressure_at_mean_sea_level
check_cfName "paramId=155" divergence_of_wind
check_cfName "paramId=156" geopotential_height
check_cfName "paramId=157" relative_humidity
check_cfName "paramId=172" land_binary_mask
check_cfName "paramId=173" surface_roughness_length

# Accumulated
check_cfName "stepType=accum,paramId=145" kinetic_energy_dissipation_in_atmosphere_boundary_layer
check_cfName "stepType=accum,paramId=146" surface_upward_sensible_heat_flux
check_cfName "stepType=accum,paramId=147" surface_upward_latent_heat_flux
check_cfName "stepType=accum,paramId=169" surface_downwelling_shortwave_flux_in_air
check_cfName "stepType=accum,paramId=176" surface_net_downward_shortwave_flux
check_cfName "stepType=accum,paramId=177" surface_net_upward_longwave_flux
check_cfName "stepType=accum,paramId=179" toa_outgoing_longwave_flux

check_cfName "stepType=accum,paramId=180" surface_downward_eastward_stress
check_cfName "stepType=accum,paramId=181" surface_downward_northward_stress


# ECMWF parameters
# ---------------------
check_cfName "paramId=137" lwe_thickness_of_atmosphere_mass_content_of_water_vapor
check_cfName "paramId=139" surface_temperature
check_cfName "paramId=140" lwe_thickness_of_soil_moisture_content
check_cfName "paramId=141" lwe_thickness_of_surface_snow_amount
check_cfName "stepType=accum,paramId=142" lwe_thickness_of_stratiform_precipitation_amount

check_cfName "paramId=143" lwe_thickness_of_convective_precipitation_amount

check_cfName "stepType=accum,paramId=144" lwe_thickness_of_snowfall_amount
check_cfName "paramId=158" tendency_of_surface_air_pressure
check_cfName "paramId=164" cloud_area_fraction
check_cfName "paramId=174" surface_albedo
check_cfName "paramId=178" toa_net_upward_shortwave_flux
check_cfName "stepType=accum,paramId=182" lwe_thickness_of_water_evaporation_amount
# ECC-2358: paramId 185 has no GRIB2 encoding any more (use 231075)
check_cfName "paramId=210" surface_net_downward_shortwave_flux_assuming_clear_sky
check_cfName "paramId=211" surface_net_downward_longwave_flux_assuming_clear_sky
check_cfName "paramId=238" temperature_in_surface_snow



#--------------------
rm -f $temp
