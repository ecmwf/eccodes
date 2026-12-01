#!/bin/sh

# DESCRIPTION: Check cfNames for all parameters

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=Grib_cfNames
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample_g1=$samples_dir/GRIB1.tmpl
sample_g2=$samples_dir/GRIB2.tmpl
sample1=$TMPDIR/temp.sample1.${my_ID}
sample2=$TMPDIR/temp.sample2.${my_ID}

export ECCODES_FAIL_IF_LOG_MESSAGE=1

check()
{
    _infile=$1
    _cfName=$2
    grib_check_key_equals $_infile cfName $_cfName
}


# ---------------------
echo "GRIB1: WMO..."
# ---------------------
${tools_dir}/grib_set -s centre=0 $sample_g1 $sample1

${tools_dir}/grib_set -s indicatorOfParameter=6,table2Version=3 $sample1 $temp; check $temp 'geopotential'
${tools_dir}/grib_set -s indicatorOfParameter=11,table2Version=3 $sample1 $temp; check $temp 'air_temperature'
${tools_dir}/grib_set -s indicatorOfParameter=33,table2Version=3 $sample1 $temp; check $temp 'eastward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=34,table2Version=3 $sample1 $temp; check $temp 'northward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=51,table2Version=3 $sample1 $temp; check $temp 'specific_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=1,table2Version=3,indicatorOfTypeOfLevel=1 $sample1 $temp; check $temp 'surface_air_pressure'
#${tools_dir}/grib_set -s indicatorOfParameter=40,table2Version=3 $sample1 $temp; check $temp 'lagrangian_tendency_of_air_pressure'
${tools_dir}/grib_set -s indicatorOfParameter=43,table2Version=3 $sample1 $temp; check $temp 'atmosphere_relative_vorticity'
${tools_dir}/grib_set -s indicatorOfParameter=123,table2Version=3 $sample1 $temp; check $temp 'kinetic_energy_dissipation_in_atmosphere_boundary_layer'
${tools_dir}/grib_set -s indicatorOfParameter=122,table2Version=3 $sample1 $temp; check $temp 'surface_upward_sensible_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=121,table2Version=3 $sample1 $temp; check $temp 'surface_upward_latent_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=2,table2Version=3,indicatorOfTypeOfLevel=1,level=0 $sample1 $temp; check $temp 'air_pressure_at_mean_sea_level'
${tools_dir}/grib_set -s indicatorOfParameter=44,table2Version=3 $sample1 $temp; check $temp 'divergence_of_wind'
${tools_dir}/grib_set -s indicatorOfParameter=7,table2Version=3 $sample1 $temp; check $temp 'geopotential_height'
${tools_dir}/grib_set -s indicatorOfParameter=52,table2Version=3 $sample1 $temp; check $temp 'relative_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=81,table2Version=3 $sample1 $temp; check $temp 'land_binary_mask'
${tools_dir}/grib_set -s indicatorOfParameter=83,table2Version=3 $sample1 $temp; check $temp 'surface_roughness_length'
${tools_dir}/grib_set -s indicatorOfParameter=84,table2Version=3 $sample1 $temp; check $temp 'surface_albedo'
${tools_dir}/grib_set -s indicatorOfParameter=57,table2Version=3 $sample1 $temp; check $temp 'lwe_thickness_of_water_evaporation_amount'
${tools_dir}/grib_set -s indicatorOfParameter=72,table2Version=3 $sample1 $temp; check $temp 'convective_cloud_area_fraction'
${tools_dir}/grib_set -s indicatorOfParameter=6,table2Version=2 $sample1 $temp; check $temp 'geopotential'
${tools_dir}/grib_set -s indicatorOfParameter=11,table2Version=2 $sample1 $temp; check $temp 'air_temperature'
${tools_dir}/grib_set -s indicatorOfParameter=33,table2Version=2 $sample1 $temp; check $temp 'eastward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=34,table2Version=2 $sample1 $temp; check $temp 'northward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=51,table2Version=2 $sample1 $temp; check $temp 'specific_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=1,table2Version=2,indicatorOfTypeOfLevel=1 $sample1 $temp; check $temp 'surface_air_pressure'
#${tools_dir}/grib_set -s indicatorOfParameter=40,table2Version=2 $sample1 $temp; check $temp 'lagrangian_tendency_of_air_pressure'
${tools_dir}/grib_set -s indicatorOfParameter=43,table2Version=2 $sample1 $temp; check $temp 'atmosphere_relative_vorticity'
${tools_dir}/grib_set -s indicatorOfParameter=123,table2Version=2 $sample1 $temp; check $temp 'kinetic_energy_dissipation_in_atmosphere_boundary_layer'
${tools_dir}/grib_set -s indicatorOfParameter=122,table2Version=2 $sample1 $temp; check $temp 'surface_upward_sensible_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=121,table2Version=2 $sample1 $temp; check $temp 'surface_upward_latent_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=2,table2Version=2,indicatorOfTypeOfLevel=1,level=0 $sample1 $temp; check $temp 'air_pressure_at_mean_sea_level'
${tools_dir}/grib_set -s indicatorOfParameter=44,table2Version=2 $sample1 $temp; check $temp 'divergence_of_wind'
${tools_dir}/grib_set -s indicatorOfParameter=7,table2Version=2 $sample1 $temp; check $temp 'geopotential_height'
${tools_dir}/grib_set -s indicatorOfParameter=52,table2Version=2 $sample1 $temp; check $temp 'relative_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=81,table2Version=2 $sample1 $temp; check $temp 'land_binary_mask'
${tools_dir}/grib_set -s indicatorOfParameter=83,table2Version=2 $sample1 $temp; check $temp 'surface_roughness_length'
${tools_dir}/grib_set -s indicatorOfParameter=84,table2Version=2 $sample1 $temp; check $temp 'surface_albedo'
${tools_dir}/grib_set -s indicatorOfParameter=57,table2Version=2 $sample1 $temp; check $temp 'lwe_thickness_of_water_evaporation_amount'
${tools_dir}/grib_set -s indicatorOfParameter=72,table2Version=2 $sample1 $temp; check $temp 'convective_cloud_area_fraction'
${tools_dir}/grib_set -s indicatorOfParameter=6,table2Version=1 $sample1 $temp; check $temp 'geopotential'
${tools_dir}/grib_set -s indicatorOfParameter=11,table2Version=1 $sample1 $temp; check $temp 'air_temperature'
${tools_dir}/grib_set -s indicatorOfParameter=33,table2Version=1 $sample1 $temp; check $temp 'eastward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=34,table2Version=1 $sample1 $temp; check $temp 'northward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=51,table2Version=1 $sample1 $temp; check $temp 'specific_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=1,table2Version=1,indicatorOfTypeOfLevel=1 $sample1 $temp; check $temp 'surface_air_pressure'
#${tools_dir}/grib_set -s indicatorOfParameter=40,table2Version=1 $sample1 $temp; check $temp 'lagrangian_tendency_of_air_pressure'
${tools_dir}/grib_set -s indicatorOfParameter=43,table2Version=1 $sample1 $temp; check $temp 'atmosphere_relative_vorticity'
${tools_dir}/grib_set -s indicatorOfParameter=123,table2Version=1 $sample1 $temp; check $temp 'kinetic_energy_dissipation_in_atmosphere_boundary_layer'
${tools_dir}/grib_set -s indicatorOfParameter=122,table2Version=1 $sample1 $temp; check $temp 'surface_upward_sensible_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=121,table2Version=1 $sample1 $temp; check $temp 'surface_upward_latent_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=2,table2Version=1,indicatorOfTypeOfLevel=1,level=0 $sample1 $temp; check $temp 'air_pressure_at_mean_sea_level'
${tools_dir}/grib_set -s indicatorOfParameter=44,table2Version=1 $sample1 $temp; check $temp 'divergence_of_wind'
${tools_dir}/grib_set -s indicatorOfParameter=7,table2Version=1 $sample1 $temp; check $temp 'geopotential_height'
${tools_dir}/grib_set -s indicatorOfParameter=52,table2Version=1 $sample1 $temp; check $temp 'relative_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=81,table2Version=1 $sample1 $temp; check $temp 'land_binary_mask'
${tools_dir}/grib_set -s indicatorOfParameter=83,table2Version=1 $sample1 $temp; check $temp 'surface_roughness_length'
${tools_dir}/grib_set -s indicatorOfParameter=84,table2Version=1 $sample1 $temp; check $temp 'surface_albedo'
${tools_dir}/grib_set -s indicatorOfParameter=57,table2Version=1 $sample1 $temp; check $temp 'lwe_thickness_of_water_evaporation_amount'
${tools_dir}/grib_set -s indicatorOfParameter=72,table2Version=1 $sample1 $temp; check $temp 'convective_cloud_area_fraction'

rm -f $temp $sample1


# ---------------------------
echo "GRIB1: local ECMWF..."
# ---------------------------
sample1=$sample_g1 # centre = ECMWF

${tools_dir}/grib_set -s indicatorOfParameter=129,table2Version=128 $sample1 $temp; check $temp 'geopotential'
grib_check_key_equals $temp centre ecmf
${tools_dir}/grib_set -s indicatorOfParameter=130,table2Version=128 $sample1 $temp; check $temp 'air_temperature'
${tools_dir}/grib_set -s indicatorOfParameter=131,table2Version=128 $sample1 $temp; check $temp 'eastward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=132,table2Version=128 $sample1 $temp; check $temp 'northward_wind'
${tools_dir}/grib_set -s indicatorOfParameter=133,table2Version=128 $sample1 $temp; check $temp 'specific_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=134,table2Version=128 $sample1 $temp; check $temp 'surface_air_pressure'
${tools_dir}/grib_set -s indicatorOfParameter=135,table2Version=128 $sample1 $temp; check $temp 'lagrangian_tendency_of_air_pressure'
${tools_dir}/grib_set -s indicatorOfParameter=137,table2Version=128 $sample1 $temp; check $temp 'lwe_thickness_of_atmosphere_mass_content_of_water_vapor'
${tools_dir}/grib_set -s indicatorOfParameter=138,table2Version=128 $sample1 $temp; check $temp 'atmosphere_relative_vorticity'
${tools_dir}/grib_set -s indicatorOfParameter=139,table2Version=128 $sample1 $temp; check $temp 'surface_temperature'
${tools_dir}/grib_set -s indicatorOfParameter=140,table2Version=128 $sample1 $temp; check $temp 'lwe_thickness_of_soil_moisture_content'
${tools_dir}/grib_set -s indicatorOfParameter=141,table2Version=128 $sample1 $temp; check $temp 'lwe_thickness_of_surface_snow_amount'
${tools_dir}/grib_set -s indicatorOfParameter=142,table2Version=128 $sample1 $temp; check $temp 'lwe_thickness_of_stratiform_precipitation_amount'
${tools_dir}/grib_set -s indicatorOfParameter=143,table2Version=128 $sample1 $temp; check $temp 'lwe_thickness_of_convective_precipitation_amount'
${tools_dir}/grib_set -s indicatorOfParameter=144,table2Version=128 $sample1 $temp; check $temp 'lwe_thickness_of_snowfall_amount'
${tools_dir}/grib_set -s indicatorOfParameter=145,table2Version=128 $sample1 $temp; check $temp 'kinetic_energy_dissipation_in_atmosphere_boundary_layer'
${tools_dir}/grib_set -s indicatorOfParameter=146,table2Version=128 $sample1 $temp; check $temp 'surface_upward_sensible_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=147,table2Version=128 $sample1 $temp; check $temp 'surface_upward_latent_heat_flux'
${tools_dir}/grib_set -s indicatorOfParameter=151,table2Version=128 $sample1 $temp; check $temp 'air_pressure_at_mean_sea_level'
${tools_dir}/grib_set -s indicatorOfParameter=155,table2Version=128 $sample1 $temp; check $temp 'divergence_of_wind'
${tools_dir}/grib_set -s indicatorOfParameter=156,table2Version=128 $sample1 $temp; check $temp 'geopotential_height'
${tools_dir}/grib_set -s indicatorOfParameter=157,table2Version=128 $sample1 $temp; check $temp 'relative_humidity'
${tools_dir}/grib_set -s indicatorOfParameter=158,table2Version=128 $sample1 $temp; check $temp 'tendency_of_surface_air_pressure'
${tools_dir}/grib_set -s indicatorOfParameter=164,table2Version=128 $sample1 $temp; check $temp 'cloud_area_fraction'
${tools_dir}/grib_set -s indicatorOfParameter=169,table2Version=128 $sample1 $temp; check $temp 'surface_downwelling_shortwave_flux_in_air'
${tools_dir}/grib_set -s indicatorOfParameter=172,table2Version=128 $sample1 $temp; check $temp 'land_binary_mask'
${tools_dir}/grib_set -s indicatorOfParameter=173,table2Version=128 $sample1 $temp; check $temp 'surface_roughness_length'
${tools_dir}/grib_set -s indicatorOfParameter=174,table2Version=128 $sample1 $temp; check $temp 'surface_albedo'
${tools_dir}/grib_set -s indicatorOfParameter=176,table2Version=128 $sample1 $temp; check $temp 'surface_net_downward_shortwave_flux'
${tools_dir}/grib_set -s indicatorOfParameter=177,table2Version=128 $sample1 $temp; check $temp 'surface_net_upward_longwave_flux'
${tools_dir}/grib_set -s indicatorOfParameter=178,table2Version=128 $sample1 $temp; check $temp 'toa_net_upward_shortwave_flux'
${tools_dir}/grib_set -s indicatorOfParameter=179,table2Version=128 $sample1 $temp; check $temp 'toa_outgoing_longwave_flux'
${tools_dir}/grib_set -s indicatorOfParameter=180,table2Version=128 $sample1 $temp; check $temp 'surface_downward_eastward_stress'
${tools_dir}/grib_set -s indicatorOfParameter=181,table2Version=128 $sample1 $temp; check $temp 'surface_downward_northward_stress'
${tools_dir}/grib_set -s indicatorOfParameter=182,table2Version=128 $sample1 $temp; check $temp 'lwe_thickness_of_water_evaporation_amount'
${tools_dir}/grib_set -s indicatorOfParameter=185,table2Version=128 $sample1 $temp; check $temp 'convective_cloud_area_fraction'
${tools_dir}/grib_set -s indicatorOfParameter=210,table2Version=128 $sample1 $temp; check $temp 'surface_net_downward_shortwave_flux_assuming_clear_sky'
${tools_dir}/grib_set -s indicatorOfParameter=211,table2Version=128 $sample1 $temp; check $temp 'surface_net_downward_longwave_flux_assuming_clear_sky'
${tools_dir}/grib_set -s indicatorOfParameter=238,table2Version=128 $sample1 $temp; check $temp 'temperature_in_surface_snow'
${tools_dir}/grib_set -s table2Version=174,indicatorOfParameter=98 $sample1 $temp; check $temp 'sea_ice_thickness'
${tools_dir}/grib_set -s table2Version=128,indicatorOfParameter=31 $sample1 $temp; check $temp 'sea_ice_area_fraction'
${tools_dir}/grib_set -s table2Version=174,indicatorOfParameter=97 $sample1 $temp; check $temp 'surface_snow_thickness'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=163 $sample1 $temp; check $temp 'depth_of_isosurface_of_sea_water_potential_temperature'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=147 $sample1 $temp; check $temp 'ocean_barotropic_streamfunction'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=154 $sample1 $temp; check $temp 'surface_downward_northward_stress'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=153 $sample1 $temp; check $temp 'surface_downward_eastward_stress'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=145 $sample1 $temp; check $temp 'sea_surface_height_above_geoid'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=130 $sample1 $temp; check $temp 'sea_water_practical_salinity'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=129 $sample1 $temp; check $temp 'sea_water_potential_temperature'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=138 $sample1 $temp; check $temp 'sea_water_sigma_theta'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=132 $sample1 $temp; check $temp 'northward_sea_water_velocity'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=131 $sample1 $temp; check $temp 'eastward_sea_water_velocity'
${tools_dir}/grib_set -s table2Version=151,indicatorOfParameter=133 $sample1 $temp; check $temp 'upward_sea_water_velocity'


# ------------------
echo "GRIB2: WMO..."
# ------------------
${tools_dir}/grib_set -s centre=0 $sample_g2 $sample2

${tools_dir}/grib_set -s discipline=0,parameterNumber=4,parameterCategory=3 $sample2 $temp; check $temp 'geopotential'
${tools_dir}/grib_set -s discipline=0,parameterNumber=0,parameterCategory=0 $sample2 $temp; check $temp 'air_temperature'
${tools_dir}/grib_set -s discipline=0,parameterNumber=2,parameterCategory=2 $sample2 $temp; check $temp 'eastward_wind'
${tools_dir}/grib_set -s discipline=0,parameterNumber=3,parameterCategory=2 $sample2 $temp; check $temp 'northward_wind'
${tools_dir}/grib_set -s discipline=0,parameterNumber=0,parameterCategory=1 $sample2 $temp; check $temp 'specific_humidity'
${tools_dir}/grib_set -s discipline=0,parameterNumber=0,typeOfFirstFixedSurface=1,parameterCategory=3 $sample2 $temp; check $temp 'surface_air_pressure'
${tools_dir}/grib_set -s discipline=0,parameterNumber=8,parameterCategory=2 $sample2 $temp; check $temp 'lagrangian_tendency_of_air_pressure'
${tools_dir}/grib_set -s discipline=0,parameterNumber=12,parameterCategory=2 $sample2 $temp; check $temp 'atmosphere_relative_vorticity'

${tools_dir}/grib_set -s stepType=accum,discipline=0,parameterNumber=20,parameterCategory=2 $sample2 $temp; check $temp 'kinetic_energy_dissipation_in_atmosphere_boundary_layer'
${tools_dir}/grib_set -s discipline=0,parameterNumber=0,typeOfFirstFixedSurface=101,parameterCategory=3 $sample2 $temp; check $temp 'air_pressure_at_mean_sea_level'
${tools_dir}/grib_set -s discipline=0,parameterNumber=13,parameterCategory=2 $sample2 $temp; check $temp 'divergence_of_wind'
${tools_dir}/grib_set -s discipline=0,parameterNumber=5,parameterCategory=3 $sample2 $temp; check $temp 'geopotential_height'
${tools_dir}/grib_set -s discipline=0,parameterNumber=1,parameterCategory=1 $sample2 $temp; check $temp 'relative_humidity'
${tools_dir}/grib_set -s discipline=2,parameterNumber=0,typeOfFirstFixedSurface=1,parameterCategory=0 $sample2 $temp; check $temp 'land_binary_mask'

# ECC-1587
${tools_dir}/grib_set -s discipline=2,parameterNumber=1,parameterCategory=0,typeOfGeneratingProcess=9 $sample2 $temp
check $temp 'surface_roughness_length'

# ${tools_dir}/grib_set -s stepType=accum,discipline=0,parameterCategory=2,parameterNumber=38 $sample2 $temp; check $temp 'surface_downward_eastward_stress'
#${tools_dir}/grib_set -s stepType=accum,discipline=0,parameterCategory=2,parameterNumber=37 $sample2 $temp; check $temp 'surface_downward_northward_stress'
${tools_dir}/grib_set -s discipline=10,parameterCategory=2,parameterNumber=0 $sample2 $temp; check $temp 'sea_ice_area_fraction'
${tools_dir}/grib_set -s discipline=10,parameterCategory=4,parameterNumber=14,typeOfFirstFixedSurface=20,typeOfSecondFixedSurface=255,scaleFactorOfFirstFixedSurface=2,scaledValueOfFirstFixedSurface=29315 $sample2 $temp; check $temp 'depth_of_isosurface_of_sea_water_potential_temperature'
${tools_dir}/grib_set -s discipline=10,parameterCategory=4,parameterNumber=14,typeOfSecondFixedSurface=255,scaleFactorOfFirstFixedSurface=2,typeOfFirstFixedSurface=169,scaledValueOfFirstFixedSurface=1 $sample2 $temp; check $temp 'ocean_mixed_layer_thickness_defined_by_sigma_theta'
${tools_dir}/grib_set -s discipline=10,parameterCategory=3,parameterNumber=3,typeOfFirstFixedSurface=160,typeOfSecondFixedSurface=255,scaledValueOfFirstFixedSurface=0,scaleFactorOfFirstFixedSurface=0 $sample2 $temp; check $temp 'sea_surface_salinity'

#${tools_dir}/grib_set -s discipline=10,parameterCategory=1,parameterNumber=2,typeOfFirstFixedSurface=160 $sample2 $temp; check $temp 'eastward_sea_water_velocity'

# ${tools_dir}/grib_set -s discipline=10,parameterCategory=1,parameterNumber=3,typeOfFirstFixedSurface=160 $sample2 $temp; check $temp 'northward_sea_water_velocity'
#${tools_dir}/grib_set -s discipline=10,parameterCategory=2,parameterNumber=1,typeOfFirstFixedSurface=160,typeOfSecondFixedSurface=255,scaledValueOfFirstFixedSurface=0,scaleFactorOfFirstFixedSurface=0 $sample2 $temp; check $temp 'sea_ice_thickness'
${tools_dir}/grib_set -s discipline=10,parameterCategory=3,parameterNumber=1,typeOfFirstFixedSurface=160,typeOfSecondFixedSurface=255,scaledValueOfFirstFixedSurface=0,scaleFactorOfFirstFixedSurface=0 $sample2 $temp; check $temp 'sea_surface_height_above_geoid'
rm -f $sample2

# Accum etc
# ----------
${tools_dir}/grib_set -s centre=0,stepType=accum $sample_g2 $sample2

${tools_dir}/grib_set -s discipline=0,parameterNumber=5,typeOfFirstFixedSurface=1,parameterCategory=5,typeOfStatisticalProcessing=1 $sample2 $temp
check $temp 'surface_net_upward_longwave_flux'

${tools_dir}/grib_set -s discipline=0,parameterNumber=5,typeOfFirstFixedSurface=8,parameterCategory=5,typeOfStatisticalProcessing=1 $sample2 $temp
check $temp 'toa_outgoing_longwave_flux'

${tools_dir}/grib_set -s discipline=0,parameterCategory=4,parameterNumber=7,typeOfStatisticalProcessing=1,typeOfFirstFixedSurface=1 $sample2 $temp
check $temp 'surface_downwelling_shortwave_flux_in_air'

${tools_dir}/grib_set -s discipline=0,parameterCategory=4,parameterNumber=9,typeOfStatisticalProcessing=1,typeOfFirstFixedSurface=1 $sample2 $temp
check $temp 'surface_net_downward_shortwave_flux'

${tools_dir}/grib_set -s discipline=0,parameterNumber=11,typeOfFirstFixedSurface=1,parameterCategory=0,typeOfStatisticalProcessing=1 $sample2 $temp
check $temp 'surface_upward_sensible_heat_flux'

${tools_dir}/grib_set -s discipline=0,parameterNumber=10,typeOfFirstFixedSurface=1,parameterCategory=0,typeOfStatisticalProcessing=1 $sample2 $temp
check $temp 'surface_upward_latent_heat_flux'

${tools_dir}/grib_set -s discipline=0,parameterCategory=4,parameterNumber=11,typeOfFirstFixedSurface=1,typeOfStatisticalProcessing=1 $sample2 $temp
check $temp 'surface_net_downward_shortwave_flux_assuming_clear_sky'

${tools_dir}/grib_set -s discipline=0,parameterCategory=5,parameterNumber=6,typeOfFirstFixedSurface=1,typeOfStatisticalProcessing=1 $sample2 $temp
check $temp 'surface_net_downward_longwave_flux_assuming_clear_sky'

${tools_dir}/grib_set -s discipline=0,parameterCategory=4,parameterNumber=9,typeOfFirstFixedSurface=8,typeOfStatisticalProcessing=1 $sample2 $temp
check $temp 'toa_net_upward_shortwave_flux'

rm -f $sample2



# ---------------------------
echo "GRIB2: Local ECMWF..."
# ---------------------------
sample2=$sample_g2
${tools_dir}/grib_set -s discipline=0,parameterNumber=4,parameterCategory=3 $sample2 $temp;
check $temp 'geopotential'
grib_check_key_equals $temp centre ecmf

${tools_dir}/grib_set -s discipline=0,parameterNumber=12,parameterCategory=2 $sample2 $temp; check $temp 'atmosphere_relative_vorticity'
${tools_dir}/grib_set -s localTablesVersion=1,discipline=0,parameterCategory=1,parameterNumber=254 $sample2 $temp; check $temp 'lwe_thickness_of_surface_snow_amount'
${tools_dir}/grib_set -s discipline=0,parameterNumber=10,parameterCategory=1,unitsFactor=1000 $sample2 $temp; check $temp 'lwe_thickness_of_convective_precipitation_amount'
${tools_dir}/grib_set -s stepType=accum,discipline=0,parameterNumber=20,parameterCategory=2 $sample2 $temp; check $temp 'kinetic_energy_dissipation_in_atmosphere_boundary_layer'
${tools_dir}/grib_set -s discipline=0,parameterNumber=13,parameterCategory=2 $sample2 $temp; check $temp 'divergence_of_wind'
${tools_dir}/grib_set -s discipline=0,parameterNumber=1,parameterCategory=1 $sample2 $temp; check $temp 'relative_humidity'
# ${tools_dir}/grib_set -s discipline=2,parameterNumber=1,parameterCategory=0 $sample2 $temp; check $temp 'surface_roughness_length'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=137 $sample2 $temp; check $temp 'lwe_thickness_of_atmosphere_mass_content_of_water_vapor'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=139 $sample2 $temp; check $temp 'surface_temperature'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=140 $sample2 $temp; check $temp 'lwe_thickness_of_soil_moisture_content'
${tools_dir}/grib_set -s discipline=0,parameterCategory=1,parameterNumber=11 $sample2 $temp; check $temp 'lwe_thickness_of_surface_snow_amount'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=142 $sample2 $temp; check $temp 'lwe_thickness_of_stratiform_precipitation_amount'
${tools_dir}/grib_set -s discipline=0,parameterCategory=1,parameterNumber=10 $sample2 $temp; check $temp 'lwe_thickness_of_convective_precipitation_amount'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=144 $sample2 $temp; check $temp 'lwe_thickness_of_snowfall_amount'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=158 $sample2 $temp; check $temp 'tendency_of_surface_air_pressure'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=164 $sample2 $temp; check $temp 'cloud_area_fraction'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=174 $sample2 $temp; check $temp 'surface_albedo'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=182 $sample2 $temp; check $temp 'lwe_thickness_of_water_evaporation_amount'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=185 $sample2 $temp; check $temp 'convective_cloud_area_fraction'
${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=238 $sample2 $temp; check $temp 'temperature_in_surface_snow'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=163 $sample2 $temp; check $temp 'depth_of_isosurface_of_sea_water_potential_temperature'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=147 $sample2 $temp; check $temp 'ocean_barotropic_streamfunction'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=154 $sample2 $temp; check $temp 'surface_downward_northward_stress'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=153 $sample2 $temp; check $temp 'surface_downward_eastward_stress'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=130 $sample2 $temp; check $temp 'sea_water_practical_salinity'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=129 $sample2 $temp; check $temp 'sea_water_potential_temperature'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=138 $sample2 $temp; check $temp 'sea_water_sigma_theta'
${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=133 $sample2 $temp; check $temp 'upward_sea_water_velocity'




rm -f $temp
