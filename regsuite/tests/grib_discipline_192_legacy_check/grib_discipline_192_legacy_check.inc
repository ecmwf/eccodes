#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Check all discipline=192 ECMWF grib2 legacy parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB_CHECK_ECMWF_LEGACY
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.test.${my_ID}.grib
sample=$samples_dir/GRIB2.tmpl

count=0
check()
{
    _gfile=$1
    _expected=$2
    _actual=$(${tools_dir}/grib_get -p name $_gfile)
    #echo "Check $_expected"
    if [ "$_expected" != "$_actual" ]; then
        echo "ERROR: GRIB file has name='$_actual' but we expected '$_expected'"
        ${tools_dir}/grib_ls -p discipline,parameterCategory,parameterNumber $tempGrib
        exit 1
    fi
    count=$((count + 1))
}

# Set the parameter and check its name (if it belongs to this part)
set_and_check()
{
    regsuite_next || return 0
    ${tools_dir}/grib_set -s $1 $sample $tempGrib
    check $tempGrib "$2"
}

set_and_check discipline=192,parameterCategory=128,parameterNumber=4 'Equivalent potential temperature'

set_and_check discipline=192,parameterCategory=128,parameterNumber=5 'Saturated equivalent potential temperature'

set_and_check discipline=192,parameterCategory=128,parameterNumber=6 'Soil sand fraction'

set_and_check discipline=192,parameterCategory=128,parameterNumber=7 'Soil clay fraction'

set_and_check discipline=192,parameterCategory=128,parameterNumber=11 'U component of divergent wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=12 'V component of divergent wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=13 'U component of rotational wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=14 'V component of rotational wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=19 'Clear sky surface UV'

set_and_check discipline=192,parameterCategory=128,parameterNumber=24 'Reserved for future unbalanced components'

set_and_check discipline=192,parameterCategory=128,parameterNumber=25 'Reserved for future unbalanced components'

set_and_check discipline=192,parameterCategory=128,parameterNumber=35 'Ice temperature layer 1'

set_and_check discipline=192,parameterCategory=128,parameterNumber=36 'Ice temperature layer 2'

set_and_check discipline=192,parameterCategory=128,parameterNumber=37 'Ice temperature layer 3'

set_and_check discipline=192,parameterCategory=128,parameterNumber=38 'Ice temperature layer 4'

set_and_check discipline=192,parameterCategory=128,parameterNumber=39 'Volumetric soil water layer 1'

set_and_check discipline=192,parameterCategory=128,parameterNumber=40 'Volumetric soil water layer 2'

set_and_check discipline=192,parameterCategory=128,parameterNumber=41 'Volumetric soil water layer 3'

set_and_check discipline=192,parameterCategory=128,parameterNumber=42 'Volumetric soil water layer 4'

set_and_check discipline=192,parameterCategory=128,parameterNumber=46 'Solar duration'

set_and_check discipline=192,parameterCategory=128,parameterNumber=62 'Observation count'

set_and_check discipline=192,parameterCategory=128,parameterNumber=63 'Start time for skin temperature difference'

set_and_check discipline=192,parameterCategory=128,parameterNumber=64 'Finish time for skin temperature difference'

set_and_check discipline=192,parameterCategory=128,parameterNumber=65 'Skin temperature difference'

set_and_check discipline=192,parameterCategory=128,parameterNumber=70 'Biome cover, low vegetation'

set_and_check discipline=192,parameterCategory=128,parameterNumber=71 'Biome cover, high vegetation'

set_and_check discipline=192,parameterCategory=128,parameterNumber=123 'Maximum 10 metre wind gust in the last 6 hours'

set_and_check discipline=192,parameterCategory=128,parameterNumber=125 'Vertically integrated total energy'

set_and_check discipline=192,parameterCategory=128,parameterNumber=126 'Generic parameter for sensitive area prediction'

set_and_check discipline=192,parameterCategory=128,parameterNumber=127 'Atmospheric tide'

set_and_check discipline=192,parameterCategory=128,parameterNumber=128 'Budget values'

set_and_check discipline=192,parameterCategory=128,parameterNumber=139 'Soil temperature level 1'

set_and_check discipline=192,parameterCategory=128,parameterNumber=140 'Soil wetness level 1'

set_and_check discipline=192,parameterCategory=128,parameterNumber=153 'Short-wave heating rate'

set_and_check discipline=192,parameterCategory=128,parameterNumber=154 'Long-wave heating rate'

set_and_check discipline=192,parameterCategory=128,parameterNumber=158 'Tendency of surface pressure'

set_and_check discipline=192,parameterCategory=128,parameterNumber=170 'Soil temperature level 2'

set_and_check discipline=192,parameterCategory=128,parameterNumber=171 'Soil wetness level 2'

set_and_check discipline=192,parameterCategory=128,parameterNumber=183 'Soil temperature level 3'

set_and_check discipline=192,parameterCategory=128,parameterNumber=184 'Soil wetness level 3'

set_and_check discipline=192,parameterCategory=128,parameterNumber=185 'Convective cloud cover'

set_and_check discipline=192,parameterCategory=128,parameterNumber=190 'East-West component of sub-gridscale orographic variance'

set_and_check discipline=192,parameterCategory=128,parameterNumber=191 'North-South component of sub-gridscale orographic variance'

set_and_check discipline=192,parameterCategory=128,parameterNumber=192 'North-West/South-East component of sub-gridscale orographic variance'

set_and_check discipline=192,parameterCategory=128,parameterNumber=193 'North-East/South-West component of sub-gridscale orographic variance'

set_and_check discipline=192,parameterCategory=128,parameterNumber=199 'Vegetation fraction'

set_and_check discipline=192,parameterCategory=128,parameterNumber=200 'Variance of sub-gridscale orography'

set_and_check discipline=192,parameterCategory=128,parameterNumber=204 'Precipitation analysis weights'

set_and_check discipline=192,parameterCategory=128,parameterNumber=214 'Diabatic heating by radiation'

set_and_check discipline=192,parameterCategory=128,parameterNumber=215 'Diabatic heating by vertical diffusion'

set_and_check discipline=192,parameterCategory=128,parameterNumber=216 'Diabatic heating by cumulus convection'

set_and_check discipline=192,parameterCategory=128,parameterNumber=217 'Diabatic heating large-scale condensation'

set_and_check discipline=192,parameterCategory=128,parameterNumber=218 'Vertical diffusion of zonal wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=219 'Vertical diffusion of meridional wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=220 'East-West gravity wave drag tendency'

set_and_check discipline=192,parameterCategory=128,parameterNumber=221 'North-South gravity wave drag tendency'

set_and_check discipline=192,parameterCategory=128,parameterNumber=222 'Convective tendency of zonal wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=223 'Convective tendency of meridional wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=224 'Vertical diffusion of humidity'

set_and_check discipline=192,parameterCategory=128,parameterNumber=225 'Humidity tendency by cumulus convection'

set_and_check discipline=192,parameterCategory=128,parameterNumber=226 'Humidity tendency by large-scale condensation'

set_and_check discipline=192,parameterCategory=128,parameterNumber=227 'Tendency due to removal of negative humidity'

set_and_check discipline=192,parameterCategory=128,parameterNumber=233 'Apparent surface humidity'

set_and_check discipline=192,parameterCategory=128,parameterNumber=236 'Soil temperature level 4'

set_and_check discipline=192,parameterCategory=128,parameterNumber=237 'Soil wetness level 4'

set_and_check discipline=192,parameterCategory=128,parameterNumber=241 'Accumulated cloud fraction tendency'

set_and_check discipline=192,parameterCategory=128,parameterNumber=242 'Accumulated liquid water tendency'

set_and_check discipline=192,parameterCategory=128,parameterNumber=249 'Accumulated ice water tendency'

set_and_check discipline=192,parameterCategory=128,parameterNumber=250 'Ice age'

set_and_check discipline=192,parameterCategory=128,parameterNumber=251 'Adiabatic tendency of temperature'

set_and_check discipline=192,parameterCategory=128,parameterNumber=252 'Adiabatic tendency of humidity'

set_and_check discipline=192,parameterCategory=128,parameterNumber=253 'Adiabatic tendency of zonal wind'

set_and_check discipline=192,parameterCategory=128,parameterNumber=254 'Adiabatic tendency of meridional wind'

set_and_check discipline=192,parameterCategory=200,parameterNumber=1 'Stream function difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=2 'Velocity potential difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=3 'Potential temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=4 'Equivalent potential temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=5 'Saturated equivalent potential temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=11 'U component of divergent wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=12 'V component of divergent wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=13 'U component of rotational wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=14 'V component of rotational wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=21 'Unbalanced component of temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=22 'Unbalanced component of logarithm of surface pressure difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=23 'Unbalanced component of divergence difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=24 'Reserved for future unbalanced components'

set_and_check discipline=192,parameterCategory=200,parameterNumber=25 'Reserved for future unbalanced components'

set_and_check discipline=192,parameterCategory=200,parameterNumber=26 'Lake cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=27 'Low vegetation cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=28 'High vegetation cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=29 'Type of low vegetation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=30 'Type of high vegetation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=31 'Sea-ice cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=32 'Snow albedo difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=33 'Snow density difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=34 'Sea surface temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=35 'Ice surface temperature layer 1 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=36 'Ice surface temperature layer 2 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=37 'Ice surface temperature layer 3 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=38 'Ice surface temperature layer 4 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=39 'Volumetric soil water layer 1 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=40 'Volumetric soil water layer 2 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=41 'Volumetric soil water layer 3 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=42 'Volumetric soil water layer 4 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=43 'Soil type difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=44 'Snow evaporation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=45 'Snowmelt difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=46 'Solar duration difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=47 'Direct solar radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=48 'Magnitude of turbulent surface stress difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=49 '10 metre wind gust difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=50 'Large-scale precipitation fraction difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=51 'Maximum 2 metre temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=52 'Minimum 2 metre temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=53 'Montgomery potential difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=54 'Pressure difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=55 'Mean 2 metre temperature in the last 24 hours difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=56 'Mean 2 metre dewpoint temperature in the last 24 hours difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=57 'Downward UV radiation at the surface difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=58 'Photosynthetically active radiation at the surface difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=59 'Convective available potential energy difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=60 'Potential vorticity difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=61 'Total precipitation from observations difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=62 'Observation count difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=63 'Start time for skin temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=64 'Finish time for skin temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=65 'Skin temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=66 'Leaf area index, low vegetation'

set_and_check discipline=192,parameterCategory=200,parameterNumber=67 'Leaf area index, high vegetation'

set_and_check discipline=192,parameterCategory=200,parameterNumber=70 'Biome cover, low vegetation'

set_and_check discipline=192,parameterCategory=200,parameterNumber=71 'Biome cover, high vegetation'

set_and_check discipline=192,parameterCategory=200,parameterNumber=78 'Total column liquid water'

set_and_check discipline=192,parameterCategory=200,parameterNumber=79 'Total column ice water'

set_and_check discipline=192,parameterCategory=200,parameterNumber=121 'Maximum temperature at 2 metres difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=122 'Minimum temperature at 2 metres difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=123 '10 metre wind gust in the last 6 hours difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=125 'Vertically integrated total energy'

set_and_check discipline=192,parameterCategory=200,parameterNumber=126 'Generic parameter for sensitive area prediction'

set_and_check discipline=192,parameterCategory=200,parameterNumber=127 'Atmospheric tide difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=128 'Budget values difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=129 'Geopotential difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=130 'Temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=131 'U component of wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=132 'V component of wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=133 'Specific humidity difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=134 'Surface pressure difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=135 'Vertical velocity (pressure) difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=136 'Total column water difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=137 'Total column water vapour difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=138 'Vorticity (relative) difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=139 'Soil temperature level 1 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=140 'Soil wetness level 1 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=141 'Snow depth difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=142 'Stratiform precipitation (Large-scale precipitation) difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=143 'Convective precipitation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=144 'Snowfall (convective + stratiform) difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=145 'Boundary layer dissipation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=146 'Surface sensible heat flux difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=147 'Surface latent heat flux difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=148 'Charnock difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=149 'Surface net radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=150 'Top net radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=151 'Mean sea level pressure difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=152 'Logarithm of surface pressure difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=153 'Short-wave heating rate difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=154 'Long-wave heating rate difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=155 'Divergence difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=156 'Height difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=157 'Relative humidity difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=158 'Tendency of surface pressure difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=159 'Boundary layer height difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=160 'Standard deviation of orography difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=161 'Anisotropy of sub-gridscale orography difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=162 'Angle of sub-gridscale orography difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=163 'Slope of sub-gridscale orography difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=164 'Total cloud cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=165 '10 metre U wind component difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=166 '10 metre V wind component difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=167 '2 metre temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=169 'Surface solar radiation downwards difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=170 'Soil temperature level 2 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=171 'Soil wetness level 2 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=172 'Land-sea mask difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=173 'Surface roughness difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=174 'Albedo difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=175 'Surface thermal radiation downwards difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=176 'Surface net solar radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=177 'Surface net thermal radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=178 'Top net solar radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=179 'Top net thermal radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=180 'East-West surface stress difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=181 'North-South surface stress difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=182 'Evaporation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=183 'Soil temperature level 3 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=184 'Soil wetness level 3 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=185 'Convective cloud cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=186 'Low cloud cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=187 'Medium cloud cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=188 'High cloud cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=189 'Sunshine duration difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=190 'East-West component of sub-gridscale orographic variance difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=191 'North-South component of sub-gridscale orographic variance difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=192 'North-West/South-East component of sub-gridscale orographic variance difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=193 'North-East/South-West component of sub-gridscale orographic variance difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=194 'Brightness temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=195 'Longitudinal component of gravity wave stress difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=196 'Meridional component of gravity wave stress difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=197 'Gravity wave dissipation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=198 'Skin reservoir content difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=199 'Vegetation fraction difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=200 'Variance of sub-gridscale orography difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=201 'Maximum temperature at 2 metres since previous post-processing difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=202 'Minimum temperature at 2 metres since previous post-processing difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=203 'Ozone mass mixing ratio difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=204 'Precipitation analysis weights difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=205 'Runoff difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=206 'Total column ozone difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=207 '10 metre wind speed difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=208 'Top net solar radiation, clear sky difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=209 'Top net thermal radiation, clear sky difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=210 'Surface net solar radiation, clear sky difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=211 'Surface net thermal radiation, clear sky difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=212 'TOA incident solar radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=214 'Diabatic heating by radiation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=215 'Diabatic heating by vertical diffusion difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=216 'Diabatic heating by cumulus convection difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=217 'Diabatic heating large-scale condensation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=218 'Vertical diffusion of zonal wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=219 'Vertical diffusion of meridional wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=220 'East-West gravity wave drag tendency difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=221 'North-South gravity wave drag tendency difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=222 'Convective tendency of zonal wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=223 'Convective tendency of meridional wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=224 'Vertical diffusion of humidity difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=225 'Humidity tendency by cumulus convection difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=226 'Humidity tendency by large-scale condensation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=227 'Change from removal of negative humidity difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=228 'Total precipitation difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=229 'Instantaneous X surface stress difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=230 'Instantaneous Y surface stress difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=231 'Instantaneous surface heat flux difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=232 'Instantaneous moisture flux difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=233 'Apparent surface humidity difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=234 'Logarithm of surface roughness length for heat difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=235 'Skin temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=236 'Soil temperature level 4 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=237 'Soil wetness level 4 difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=238 'Temperature of snow layer difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=239 'Convective snowfall difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=240 'Large scale snowfall difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=241 'Accumulated cloud fraction tendency difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=242 'Accumulated liquid water tendency difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=243 'Forecast albedo difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=244 'Forecast surface roughness difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=245 'Forecast logarithm of surface roughness for heat difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=246 'Specific cloud liquid water content difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=247 'Specific cloud ice water content difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=248 'Cloud cover difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=249 'Accumulated ice water tendency difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=250 'Ice age difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=251 'Adiabatic tendency of temperature difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=252 'Adiabatic tendency of humidity difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=253 'Adiabatic tendency of zonal wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=254 'Adiabatic tendency of meridional wind difference'

set_and_check discipline=192,parameterCategory=200,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=151,parameterNumber=193 'Reserved'

set_and_check discipline=192,parameterCategory=162,parameterNumber=114 'U-tendency from dynamics'

set_and_check discipline=192,parameterCategory=162,parameterNumber=115 'V-tendency from dynamics'

set_and_check discipline=192,parameterCategory=162,parameterNumber=116 'T-tendency from dynamics'

set_and_check discipline=192,parameterCategory=162,parameterNumber=117 'q-tendency from dynamics'

set_and_check discipline=192,parameterCategory=162,parameterNumber=118 'T-tendency from radiation'

set_and_check discipline=192,parameterCategory=162,parameterNumber=119 'U-tendency from turbulent diffusion + subgrid orography'

set_and_check discipline=192,parameterCategory=162,parameterNumber=120 'V-tendency from turbulent diffusion + subgrid orography'

set_and_check discipline=192,parameterCategory=162,parameterNumber=121 'T-tendency from turbulent diffusion + subgrid orography'

set_and_check discipline=192,parameterCategory=162,parameterNumber=122 'q-tendency from turbulent diffusion'

set_and_check discipline=192,parameterCategory=162,parameterNumber=123 'U-tendency from subgrid orography'

set_and_check discipline=192,parameterCategory=162,parameterNumber=124 'V-tendency from subgrid orography'

set_and_check discipline=192,parameterCategory=162,parameterNumber=125 'T-tendency from subgrid orography'

set_and_check discipline=192,parameterCategory=162,parameterNumber=126 'U-tendency from convection (deep+shallow)'

set_and_check discipline=192,parameterCategory=162,parameterNumber=127 'V-tendency from convection (deep+shallow)'

set_and_check discipline=192,parameterCategory=162,parameterNumber=128 'T-tendency from convection (deep+shallow)'

set_and_check discipline=192,parameterCategory=162,parameterNumber=129 'q-tendency from convection (deep+shallow)'

set_and_check discipline=192,parameterCategory=162,parameterNumber=130 'Liquid Precipitation flux from convection'

set_and_check discipline=192,parameterCategory=162,parameterNumber=131 'Ice Precipitation flux from convection'

set_and_check discipline=192,parameterCategory=162,parameterNumber=132 'T-tendency from cloud scheme'

set_and_check discipline=192,parameterCategory=162,parameterNumber=133 'q-tendency from cloud scheme'

set_and_check discipline=192,parameterCategory=162,parameterNumber=134 'ql-tendency from cloud scheme'

set_and_check discipline=192,parameterCategory=162,parameterNumber=135 'qi-tendency from cloud scheme'

set_and_check discipline=192,parameterCategory=162,parameterNumber=136 'Liquid Precip flux from cloud scheme (stratiform)'

set_and_check discipline=192,parameterCategory=162,parameterNumber=137 'Ice Precip flux from cloud scheme (stratiform)'

set_and_check discipline=192,parameterCategory=162,parameterNumber=138 'U-tendency from shallow convection'

set_and_check discipline=192,parameterCategory=162,parameterNumber=139 'V-tendency from shallow convection'

set_and_check discipline=192,parameterCategory=162,parameterNumber=140 'T-tendency from shallow convection'

set_and_check discipline=192,parameterCategory=162,parameterNumber=141 'q-tendency from shallow convection'

set_and_check discipline=192,parameterCategory=171,parameterNumber=6 '100 metre U wind component anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=7 '100 metre V wind component anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=121 'Maximum temperature at 2 metres in the last 6 hours anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=122 'Minimum temperature at 2 metres in the last 6 hours anomaly'

set_and_check discipline=192,parameterCategory=210,parameterNumber=13 'Volcanic ash aerosol mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=14 'Volcanic sulphate aerosol mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=15 'Volcanic SO2 precursor mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=28 'SO4 aerosol precursor mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=29 'Water vapour mixing ratio for hydrophilic aerosols in mode 1'

set_and_check discipline=192,parameterCategory=210,parameterNumber=30 'Water vapour mixing ratio for hydrophilic aerosols in mode 2'

set_and_check discipline=192,parameterCategory=210,parameterNumber=43 'DMS surface emission'

set_and_check discipline=192,parameterCategory=210,parameterNumber=44 'Water vapour mixing ratio for hydrophilic aerosols in mode 3'

set_and_check discipline=192,parameterCategory=210,parameterNumber=45 'Water vapour mixing ratio for hydrophilic aerosols in mode 4'

set_and_check discipline=192,parameterCategory=210,parameterNumber=57 'Mixing ration of organic carbon aerosol, nucleation mode'

set_and_check discipline=192,parameterCategory=210,parameterNumber=58 'Monoterpene precursor mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=59 'Secondary organic precursor mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=60 'Injection height (from IS4FIRES)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=79 'Wildfire viewing angle of observation'

set_and_check discipline=192,parameterCategory=210,parameterNumber=118 'Wildfire Flux of Ethane (C2H6)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=119 'Mean height of maximum injection'

set_and_check discipline=192,parameterCategory=210,parameterNumber=120 'Plume top height above surface'

set_and_check discipline=192,parameterCategory=210,parameterNumber=167 'Wildfire day-time radiative power'

set_and_check discipline=192,parameterCategory=210,parameterNumber=169 'Wildfire night-time radiative power'

set_and_check discipline=192,parameterCategory=210,parameterNumber=177 'Wildfire day-time inverse variance of radiative power'

set_and_check discipline=192,parameterCategory=210,parameterNumber=179 'Wildfire night-time inverse variance of radiative power'

set_and_check discipline=192,parameterCategory=210,parameterNumber=217 'Total aerosol optical depth at 340 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=218 'Total aerosol optical depth at 355 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=219 'Total aerosol optical depth at 380 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=220 'Total aerosol optical depth at 400 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=221 'Total aerosol optical depth at 440 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=222 'Total aerosol optical depth at 500 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=223 'Total aerosol optical depth at 532 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=224 'Total aerosol optical depth at 645 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=225 'Total aerosol optical depth at 800 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=226 'Total aerosol optical depth at 858 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=227 'Total aerosol optical depth at 1020 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=228 'Total aerosol optical depth at 1064 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=229 'Total aerosol optical depth at 1640 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=230 'Total aerosol optical depth at 2130 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=231 'Wildfire Flux of Toluene (C7H8)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=232 'Wildfire Flux of Benzene (C6H6)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=233 'Wildfire Flux of Xylene (C8H10)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=234 'Wildfire Flux of Butenes (C4H8)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=235 'Wildfire Flux of Pentenes (C5H10)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=236 'Wildfire Flux of Hexene (C6H12)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=237 'Wildfire Flux of Octene (C8H16)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=238 'Wildfire Flux of Butanes (C4H10)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=239 'Wildfire Flux of Pentanes (C5H12)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=240 'Wildfire Flux of Hexanes (C6H14)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=241 'Wildfire Flux of Heptane (C7H16)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=242 'Plume bottom height above surface'

set_and_check discipline=192,parameterCategory=210,parameterNumber=243 'Volcanic sulphate aerosol optical depth at 550 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=244 'Volcanic ash optical depth at 550 nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=245 'Profile of total aerosol dry extinction coefficient'

set_and_check discipline=192,parameterCategory=210,parameterNumber=246 'Profile of total aerosol dry absorption coefficient'

set_and_check discipline=192,parameterCategory=211,parameterNumber=13 'Aerosol type 13 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=14 'Aerosol type 14 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=15 'Aerosol type 15 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=28 'SO4 aerosol precursor mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=29 'Water vapour mixing ratio for hydrophilic aerosols in mode 1'

set_and_check discipline=192,parameterCategory=211,parameterNumber=30 'Water vapour mixing ratio for hydrophilic aerosols in mode 2'

set_and_check discipline=192,parameterCategory=211,parameterNumber=43 'DMS surface emission'

set_and_check discipline=192,parameterCategory=211,parameterNumber=44 'Water vapour mixing ratio for hydrophilic aerosols in mode 3'

set_and_check discipline=192,parameterCategory=211,parameterNumber=45 'Water vapour mixing ratio for hydrophilic aerosols in mode 4'

set_and_check discipline=192,parameterCategory=211,parameterNumber=119 'Altitude of emitter'

set_and_check discipline=192,parameterCategory=211,parameterNumber=120 'Altitude of plume top'

set_and_check discipline=192,parameterCategory=213,parameterNumber=1 'Random pattern 1 for sppt'

set_and_check discipline=192,parameterCategory=213,parameterNumber=2 'Random pattern 2 for sppt'

set_and_check discipline=192,parameterCategory=213,parameterNumber=3 'Random pattern 3 for sppt'

set_and_check discipline=192,parameterCategory=213,parameterNumber=4 'Random pattern 4 for sppt'

set_and_check discipline=192,parameterCategory=213,parameterNumber=5 'Random pattern 5 for sppt'

set_and_check discipline=192,parameterCategory=213,parameterNumber=101 'Random pattern 1 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=102 'Random pattern 2 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=103 'Random pattern 3 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=104 'Random pattern 4 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=105 'Random pattern 5 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=106 'Random pattern 6 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=107 'Random pattern 7 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=108 'Random pattern 8 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=109 'Random pattern 9 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=110 'Random pattern 10 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=111 'Random pattern 11 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=112 'Random pattern 12 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=113 'Random pattern 13 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=114 'Random pattern 14 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=115 'Random pattern 15 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=116 'Random pattern 16 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=117 'Random pattern 17 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=118 'Random pattern 18 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=119 'Random pattern 19 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=120 'Random pattern 20 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=121 'Random pattern 21 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=122 'Random pattern 22 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=123 'Random pattern 23 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=124 'Random pattern 24 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=125 'Random pattern 25 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=126 'Random pattern 26 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=127 'Random pattern 27 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=128 'Random pattern 28 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=129 'Random pattern 29 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=130 'Random pattern 30 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=131 'Random pattern 31 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=132 'Random pattern 32 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=133 'Random pattern 33 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=134 'Random pattern 34 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=135 'Random pattern 35 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=136 'Random pattern 36 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=137 'Random pattern 37 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=138 'Random pattern 38 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=139 'Random pattern 39 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=140 'Random pattern 40 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=141 'Random pattern 41 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=142 'Random pattern 42 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=143 'Random pattern 43 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=144 'Random pattern 44 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=145 'Random pattern 45 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=146 'Random pattern 46 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=147 'Random pattern 47 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=148 'Random pattern 48 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=149 'Random pattern 49 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=150 'Random pattern 50 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=151 'Random pattern 51 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=152 'Random pattern 52 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=153 'Random pattern 53 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=154 'Random pattern 54 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=155 'Random pattern 55 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=156 'Random pattern 56 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=157 'Random pattern 57 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=158 'Random pattern 58 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=159 'Random pattern 59 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=160 'Random pattern 60 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=161 'Random pattern 61 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=162 'Random pattern 62 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=163 'Random pattern 63 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=164 'Random pattern 64 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=165 'Random pattern 65 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=166 'Random pattern 66 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=167 'Random pattern 67 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=168 'Random pattern 68 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=169 'Random pattern 69 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=170 'Random pattern 70 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=171 'Random pattern 71 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=172 'Random pattern 72 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=173 'Random pattern 73 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=174 'Random pattern 74 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=175 'Random pattern 75 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=176 'Random pattern 76 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=177 'Random pattern 77 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=178 'Random pattern 78 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=179 'Random pattern 79 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=180 'Random pattern 80 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=181 'Random pattern 81 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=182 'Random pattern 82 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=183 'Random pattern 83 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=184 'Random pattern 84 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=185 'Random pattern 85 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=186 'Random pattern 86 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=187 'Random pattern 87 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=188 'Random pattern 88 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=189 'Random pattern 89 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=190 'Random pattern 90 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=191 'Random pattern 91 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=192 'Random pattern 92 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=193 'Random pattern 93 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=194 'Random pattern 94 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=195 'Random pattern 95 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=196 'Random pattern 96 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=197 'Random pattern 97 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=198 'Random pattern 98 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=199 'Random pattern 99 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=200 'Random pattern 100 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=201 'Random pattern 101 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=202 'Random pattern 102 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=203 'Random pattern 103 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=204 'Random pattern 104 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=205 'Random pattern 105 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=206 'Random pattern 106 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=207 'Random pattern 107 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=208 'Random pattern 108 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=209 'Random pattern 109 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=210 'Random pattern 110 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=211 'Random pattern 111 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=212 'Random pattern 112 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=213 'Random pattern 113 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=214 'Random pattern 114 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=215 'Random pattern 115 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=216 'Random pattern 116 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=217 'Random pattern 117 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=218 'Random pattern 118 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=219 'Random pattern 119 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=220 'Random pattern 120 for SPP scheme'

set_and_check discipline=192,parameterCategory=213,parameterNumber=221 'Random pattern 121 for SPP scheme'

set_and_check discipline=192,parameterCategory=214,parameterNumber=2 'UV biologically effective dose'

set_and_check discipline=192,parameterCategory=214,parameterNumber=3 'UV biologically effective dose clear-sky'

set_and_check discipline=192,parameterCategory=214,parameterNumber=4 'Total surface UV spectral flux (280-285 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=5 'Total surface UV spectral flux (285-290 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=6 'Total surface UV spectral flux (290-295 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=7 'Total surface UV spectral flux (295-300 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=8 'Total surface UV spectral flux (300-305 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=9 'Total surface UV spectral flux (305-310 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=10 'Total surface UV spectral flux (310-315 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=11 'Total surface UV spectral flux (315-320 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=12 'Total surface UV spectral flux (320-325 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=13 'Total surface UV spectral flux (325-330 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=14 'Total surface UV spectral flux (330-335 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=15 'Total surface UV spectral flux (335-340 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=16 'Total surface UV spectral flux (340-345 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=17 'Total surface UV spectral flux (345-350 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=18 'Total surface UV spectral flux (350-355 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=19 'Total surface UV spectral flux (355-360 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=20 'Total surface UV spectral flux (360-365 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=21 'Total surface UV spectral flux (365-370 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=22 'Total surface UV spectral flux (370-375 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=23 'Total surface UV spectral flux (375-380 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=24 'Total surface UV spectral flux (380-385 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=25 'Total surface UV spectral flux (385-390 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=26 'Total surface UV spectral flux (390-395 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=27 'Total surface UV spectral flux (395-400 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=28 'Clear-sky surface UV spectral flux (280-285 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=29 'Clear-sky surface UV spectral flux (285-290 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=30 'Clear-sky surface UV spectral flux (290-295 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=31 'Clear-sky surface UV spectral flux (295-300 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=32 'Clear-sky surface UV spectral flux (300-305 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=33 'Clear-sky surface UV spectral flux (305-310 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=34 'Clear-sky surface UV spectral flux (310-315 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=35 'Clear-sky surface UV spectral flux (315-320 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=36 'Clear-sky surface UV spectral flux (320-325 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=37 'Clear-sky surface UV spectral flux (325-330 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=38 'Clear-sky surface UV spectral flux (330-335 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=39 'Clear-sky surface UV spectral flux (335-340 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=40 'Clear-sky surface UV spectral flux (340-345 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=41 'Clear-sky surface UV spectral flux (345-350 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=42 'Clear-sky surface UV spectral flux (350-355 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=43 'Clear-sky surface UV spectral flux (355-360 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=44 'Clear-sky surface UV spectral flux (360-365 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=45 'Clear-sky surface UV spectral flux (365-370 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=46 'Clear-sky surface UV spectral flux (370-375 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=47 'Clear-sky surface UV spectral flux (375-380 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=48 'Clear-sky surface UV spectral flux (380-385 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=49 'Clear-sky surface UV spectral flux (385-390 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=50 'Clear-sky surface UV spectral flux (390-395 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=51 'Clear-sky surface UV spectral flux (395-400 nm)'

set_and_check discipline=192,parameterCategory=214,parameterNumber=52 'Profile of optical thickness at 340 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=1 'Source/gain of sea salt aerosol (0.03 - 0.5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=2 'Source/gain of sea salt aerosol (0.5 - 5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=3 'Source/gain of sea salt aerosol (5 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=4 'Dry deposition of sea salt aerosol (0.03 - 0.5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=5 'Dry deposition of sea salt aerosol (0.5 - 5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=6 'Dry deposition of sea salt aerosol (5 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=7 'Sedimentation of sea salt aerosol (0.03 - 0.5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=8 'Sedimentation of sea salt aerosol (0.5 - 5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=9 'Sedimentation of sea salt aerosol (5 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=10 'Wet deposition of sea salt aerosol (0.03 - 0.5 um) by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=11 'Wet deposition of sea salt aerosol (0.5 - 5 um) by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=12 'Wet deposition of sea salt aerosol (5 - 20 um) by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=13 'Wet deposition of sea salt aerosol (0.03 - 0.5 um) by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=14 'Wet deposition of sea salt aerosol (0.5 - 5 um) by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=15 'Wet deposition of sea salt aerosol (5 - 20 um) by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=16 'Negative fixer of sea salt aerosol (0.03 - 0.5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=17 'Negative fixer of sea salt aerosol (0.5 - 5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=18 'Negative fixer of sea salt aerosol (5 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=19 'Vertically integrated mass of sea salt aerosol (0.03 - 0.5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=20 'Vertically integrated mass of sea salt aerosol (0.5 - 5 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=21 'Vertically integrated mass of sea salt aerosol (5 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=22 'Sea salt aerosol (0.03 - 0.5 um) optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=23 'Sea salt aerosol (0.5 - 5 um) optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=24 'Sea salt aerosol (5 - 20 um) optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=25 'Source/gain of dust aerosol (0.03 - 0.55 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=26 'Source/gain of dust aerosol (0.55 - 0.9 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=27 'Source/gain of dust aerosol (0.9 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=28 'Dry deposition of dust aerosol (0.03 - 0.55 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=29 'Dry deposition of dust aerosol (0.55 - 0.9 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=30 'Dry deposition of dust aerosol (0.9 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=31 'Sedimentation of dust aerosol (0.03 - 0.55 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=32 'Sedimentation of dust aerosol (0.55 - 0.9 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=33 'Sedimentation of dust aerosol (0.9 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=34 'Wet deposition of dust aerosol (0.03 - 0.55 um) by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=35 'Wet deposition of dust aerosol (0.55 - 0.9 um) by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=36 'Wet deposition of dust aerosol (0.9 - 20 um) by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=37 'Wet deposition of dust aerosol (0.03 - 0.55 um) by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=38 'Wet deposition of dust aerosol (0.55 - 0.9 um) by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=39 'Wet deposition of dust aerosol (0.9 - 20 um) by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=40 'Negative fixer of dust aerosol (0.03 - 0.55 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=41 'Negative fixer of dust aerosol (0.55 - 0.9 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=42 'Negative fixer of dust aerosol (0.9 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=43 'Vertically integrated mass of dust aerosol (0.03 - 0.55 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=44 'Vertically integrated mass of dust aerosol (0.55 - 0.9 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=45 'Vertically integrated mass of dust aerosol (0.9 - 20 um)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=46 'Dust aerosol (0.03 - 0.55 um) optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=47 'Dust aerosol (0.55 - 0.9 um) optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=48 'Dust aerosol (0.9 - 20 um) optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=49 'Source/gain of hydrophobic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=50 'Source/gain of hydrophilic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=51 'Dry deposition of hydrophobic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=52 'Dry deposition of hydrophilic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=53 'Sedimentation of hydrophobic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=54 'Sedimentation of hydrophilic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=55 'Wet deposition of hydrophobic organic matter aerosol by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=56 'Wet deposition of hydrophilic organic matter aerosol by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=57 'Wet deposition of hydrophobic organic matter aerosol by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=58 'Wet deposition of hydrophilic organic matter aerosol by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=59 'Negative fixer of hydrophobic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=60 'Negative fixer of hydrophilic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=61 'Vertically integrated mass of hydrophobic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=62 'Vertically integrated mass of hydrophilic organic matter aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=63 'Hydrophobic organic matter aerosol optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=64 'Hydrophilic organic matter aerosol optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=65 'Source/gain of hydrophobic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=66 'Source/gain of hydrophilic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=67 'Dry deposition of hydrophobic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=68 'Dry deposition of hydrophilic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=69 'Sedimentation of hydrophobic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=70 'Sedimentation of hydrophilic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=71 'Wet deposition of hydrophobic black carbon aerosol by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=72 'Wet deposition of hydrophilic black carbon aerosol by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=73 'Wet deposition of hydrophobic black carbon aerosol by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=74 'Wet deposition of hydrophilic black carbon aerosol by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=75 'Negative fixer of hydrophobic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=76 'Negative fixer of hydrophilic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=77 'Vertically integrated mass of hydrophobic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=78 'Vertically integrated mass of hydrophilic black carbon aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=79 'Hydrophobic black carbon aerosol optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=80 'Hydrophilic black carbon aerosol optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=81 'Source/gain of sulphate aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=82 'Dry deposition of sulphate aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=83 'Sedimentation of sulphate aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=84 'Wet deposition of sulphate aerosol by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=85 'Wet deposition of sulphate aerosol by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=86 'Negative fixer of sulphate aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=87 'Vertically integrated mass of sulphate aerosol'

set_and_check discipline=192,parameterCategory=215,parameterNumber=88 'Sulphate aerosol optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=89 'Accumulated total aerosol optical depth at 550 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=90 'Effective (snow effect included) UV visible albedo for direct radiation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=91 '10 metre wind speed dust emission potential'

set_and_check discipline=192,parameterCategory=215,parameterNumber=92 '10 metre wind gustiness dust emission potential'

set_and_check discipline=192,parameterCategory=215,parameterNumber=93 'Total aerosol optical thickness at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=94 'Natural (sea-salt and dust) aerosol optical thickness at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=95 'Anthropogenic (black carbon, organic matter, sulphate) aerosol optical thickness at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=96 'Total absorption aerosol optical depth at 340 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=97 'Total absorption aerosol optical depth at 355 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=98 'Total absorption aerosol optical depth at 380 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=99 'Total absorption aerosol optical depth at 400 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=100 'Total absorption aerosol optical depth at 440 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=101 'Total absorption aerosol optical depth at 469 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=102 'Total absorption aerosol optical depth at 500 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=103 'Total absorption aerosol optical depth at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=104 'Total absorption aerosol optical depth at 550 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=105 'Total absorption aerosol optical depth at 645 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=106 'Total absorption aerosol optical depth at 670 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=107 'Total absorption aerosol optical depth at 800 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=108 'Total absorption aerosol optical depth at 858 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=109 'Total absorption aerosol optical depth at 865 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=110 'Total absorption aerosol optical depth at 1020 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=111 'Total absorption aerosol optical depth at 1064 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=112 'Total absorption aerosol optical depth at 1240 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=113 'Total absorption aerosol optical depth at 1640 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=114 'Total fine mode (r < 0.5 um) aerosol optical depth at 340 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=115 'Total fine mode (r < 0.5 um) aerosol optical depth at 355 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=116 'Total fine mode (r < 0.5 um) aerosol optical depth at 380 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=117 'Total fine mode (r < 0.5 um) aerosol optical depth at 400 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=118 'Total fine mode (r < 0.5 um) aerosol optical depth at 440 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=119 'Total fine mode (r < 0.5 um) aerosol optical depth at 469 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=120 'Total fine mode (r < 0.5 um) aerosol optical depth at 500 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=121 'Total fine mode (r < 0.5 um) aerosol optical depth at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=122 'Total fine mode (r < 0.5 um) aerosol optical depth at 550 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=123 'Total fine mode (r < 0.5 um) aerosol optical depth at 645 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=124 'Total fine mode (r < 0.5 um) aerosol optical depth at 670 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=125 'Total fine mode (r < 0.5 um) aerosol optical depth at 800 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=126 'Total fine mode (r < 0.5 um) aerosol optical depth at 858 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=127 'Total fine mode (r < 0.5 um) aerosol optical depth at 865 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=128 'Total fine mode (r < 0.5 um) aerosol optical depth at 1020 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=129 'Total fine mode (r < 0.5 um) aerosol optical depth at 1064 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=130 'Total fine mode (r < 0.5 um) aerosol optical depth at 1240 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=131 'Total fine mode (r < 0.5 um) aerosol optical depth at 1640 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=132 'Single scattering albedo at 340 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=133 'Single scattering albedo at 355 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=134 'Single scattering albedo at 380 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=135 'Single scattering albedo at 400 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=136 'Single scattering albedo at 440 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=137 'Single scattering albedo at 469 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=138 'Single scattering albedo at 500 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=139 'Single scattering albedo at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=140 'Single scattering albedo at 550 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=141 'Single scattering albedo at 645 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=142 'Single scattering albedo at 670 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=143 'Single scattering albedo at 800 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=144 'Single scattering albedo at 858 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=145 'Single scattering albedo at 865 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=146 'Single scattering albedo at 1020 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=147 'Single scattering albedo at 1064 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=148 'Single scattering albedo at 1240 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=149 'Single scattering albedo at 1640 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=150 'Asymmetry factor at 340 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=151 'Asymmetry factor at 355 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=152 'Asymmetry factor at 380 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=153 'Asymmetry factor at 400 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=154 'Asymmetry factor at 440 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=155 'Asymmetry factor at 469 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=156 'Asymmetry factor at 500 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=157 'Asymmetry factor at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=158 'Asymmetry factor at 550 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=159 'Asymmetry factor at 645 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=160 'Asymmetry factor at 670 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=161 'Asymmetry factor at 800 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=162 'Asymmetry factor at 858 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=163 'Asymmetry factor at 865 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=164 'Asymmetry factor at 1020 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=165 'Asymmetry factor at 1064 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=166 'Asymmetry factor at 1240 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=167 'Asymmetry factor at 1640 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=168 'Source/gain of sulphur dioxide'

set_and_check discipline=192,parameterCategory=215,parameterNumber=169 'Dry deposition of sulphur dioxide'

set_and_check discipline=192,parameterCategory=215,parameterNumber=170 'Sedimentation of sulphur dioxide'

set_and_check discipline=192,parameterCategory=215,parameterNumber=171 'Wet deposition of sulphur dioxide by large-scale precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=172 'Wet deposition of sulphur dioxide by convective precipitation'

set_and_check discipline=192,parameterCategory=215,parameterNumber=173 'Negative fixer of sulphur dioxide'

set_and_check discipline=192,parameterCategory=215,parameterNumber=174 'Vertically integrated mass of sulphur dioxide'

set_and_check discipline=192,parameterCategory=215,parameterNumber=175 'Sulphur dioxide optical depth'

set_and_check discipline=192,parameterCategory=215,parameterNumber=176 'Total absorption aerosol optical depth at 2130 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=177 'Total fine mode (r < 0.5 um) aerosol optical depth at 2130 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=178 'Single scattering albedo at 2130 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=179 'Asymmetry factor at 2130 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=180 'Aerosol extinction coefficient at 355 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=181 'Aerosol extinction coefficient at 532 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=182 'Aerosol extinction coefficient at 1064 nm'

set_and_check discipline=192,parameterCategory=215,parameterNumber=183 'Aerosol backscatter coefficient at 355 nm (from top of atmosphere)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=184 'Aerosol backscatter coefficient at 532 nm (from top of atmosphere)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=185 'Aerosol backscatter coefficient at 1064 nm (from top of atmosphere)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=186 'Aerosol backscatter coefficient at 355 nm (from ground)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=187 'Aerosol backscatter coefficient at 532 nm (from ground)'

set_and_check discipline=192,parameterCategory=215,parameterNumber=188 'Aerosol backscatter coefficient at 1064 nm (from ground)'

set_and_check discipline=192,parameterCategory=217,parameterNumber=3 'Hydrogen peroxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=4 'Methane (chemistry)'

set_and_check discipline=192,parameterCategory=217,parameterNumber=6 'Nitric acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=7 'Methyl peroxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=9 'Paraffins'

set_and_check discipline=192,parameterCategory=217,parameterNumber=10 'Ethene'

set_and_check discipline=192,parameterCategory=217,parameterNumber=11 'Olefins'

set_and_check discipline=192,parameterCategory=217,parameterNumber=12 'Aldehydes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=13 'Peroxyacetyl nitrate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=14 'Peroxides'

set_and_check discipline=192,parameterCategory=217,parameterNumber=15 'Organic nitrates'

set_and_check discipline=192,parameterCategory=217,parameterNumber=16 'Isoprene'

set_and_check discipline=192,parameterCategory=217,parameterNumber=18 'Dimethyl sulfide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=20 'Sulfate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=21 'Ammonium'

set_and_check discipline=192,parameterCategory=217,parameterNumber=22 'Methane sulfonic acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=23 'Methyl glyoxal'

set_and_check discipline=192,parameterCategory=217,parameterNumber=24 'Stratospheric ozone'

set_and_check discipline=192,parameterCategory=217,parameterNumber=26 'Lead'

set_and_check discipline=192,parameterCategory=217,parameterNumber=28 'Hydroperoxy radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=29 'Methylperoxy radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=30 'Hydroxyl radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=32 'Nitrate radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=33 'Dinitrogen pentoxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=34 'Pernitric acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=35 'Peroxy acetyl radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=36 'Organic ethers'

set_and_check discipline=192,parameterCategory=217,parameterNumber=37 'PAR budget corrector'

set_and_check discipline=192,parameterCategory=217,parameterNumber=38 'NO to NO2 operator'

set_and_check discipline=192,parameterCategory=217,parameterNumber=39 'NO to alkyl nitrate operator'

set_and_check discipline=192,parameterCategory=217,parameterNumber=40 'Amine'

set_and_check discipline=192,parameterCategory=217,parameterNumber=41 'Polar stratospheric cloud'

set_and_check discipline=192,parameterCategory=217,parameterNumber=42 'Methanol'

set_and_check discipline=192,parameterCategory=217,parameterNumber=43 'Formic acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=44 'Methacrylic acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=45 'Ethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=46 'Ethanol'

set_and_check discipline=192,parameterCategory=217,parameterNumber=47 'Propane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=48 'Propene'

set_and_check discipline=192,parameterCategory=217,parameterNumber=49 'Terpenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=50 'Methacrolein MVK'

set_and_check discipline=192,parameterCategory=217,parameterNumber=51 'Nitrate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=52 'Acetone'

set_and_check discipline=192,parameterCategory=217,parameterNumber=53 'Acetone product'

set_and_check discipline=192,parameterCategory=217,parameterNumber=54 'IC3H7O2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=55 'HYPROPO2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=56 'Nitrogen oxides Transp'

set_and_check discipline=192,parameterCategory=217,parameterNumber=57 'Carbon dioxide (chemistry)'

set_and_check discipline=192,parameterCategory=217,parameterNumber=58 'Nitrous oxide (chemistry)'

set_and_check discipline=192,parameterCategory=217,parameterNumber=59 'Water vapour (chemistry)'

set_and_check discipline=192,parameterCategory=217,parameterNumber=60 'Oxygen'

set_and_check discipline=192,parameterCategory=217,parameterNumber=61 'Singlet oxygen'

set_and_check discipline=192,parameterCategory=217,parameterNumber=62 'Singlet delta oxygen'

set_and_check discipline=192,parameterCategory=217,parameterNumber=63 'Chlorine dioxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=64 'Chlorine nitrate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=65 'Hypochlorous acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=66 'Chlorine'

set_and_check discipline=192,parameterCategory=217,parameterNumber=67 'Nitryl chloride'

set_and_check discipline=192,parameterCategory=217,parameterNumber=68 'Hydrogen bromide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=69 'Dichlorine dioxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=70 'Hypobromous acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=71 'Trichlorofluoromethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=72 'Dichlorodifluoromethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=73 'Trichlorotrifluoroethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=74 'Dichlorotetrafluoroethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=75 'Chloropentafluoroethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=76 'Tetrachloromethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=77 'Methyl chloroform'

set_and_check discipline=192,parameterCategory=217,parameterNumber=78 'Methyl chloride'

set_and_check discipline=192,parameterCategory=217,parameterNumber=79 'Chlorodifluoromethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=80 'Methyl bromide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=81 'Dibromodifluoromethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=82 'Bromochlorodifluoromethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=83 'Trifluorobromomethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=84 'Cbrf2cbrf2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=85 'Sulfuric acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=86 'Nitrous acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=87 'Alkanes low oh rate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=88 'Alkanes med oh rate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=89 'Alkanes high oh rate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=90 'Terminal alkenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=91 'Internal alkenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=92 'Ethylperoxy radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=93 'Butadiene'

set_and_check discipline=192,parameterCategory=217,parameterNumber=94 'Ethyl hydroperoxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=95 'A-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=96 'Acetic acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=97 'D-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=217,parameterNumber=98 'Acetaldehyde'

set_and_check discipline=192,parameterCategory=217,parameterNumber=99 'Toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=217,parameterNumber=100 'Xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=217,parameterNumber=101 'Glycolaldehyde'

set_and_check discipline=192,parameterCategory=217,parameterNumber=102 'Cresol'

set_and_check discipline=192,parameterCategory=217,parameterNumber=103 'Acetaldehyde and higher'

set_and_check discipline=192,parameterCategory=217,parameterNumber=104 'Peracetic acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=105 'Ketones'

set_and_check discipline=192,parameterCategory=217,parameterNumber=106 'Hoch2ch2o2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=107 'Glyoxal'

set_and_check discipline=192,parameterCategory=217,parameterNumber=108 'Hoch2ch2o'

set_and_check discipline=192,parameterCategory=217,parameterNumber=109 'Unsaturated dicarbonyls'

set_and_check discipline=192,parameterCategory=217,parameterNumber=110 'Methacrolein'

set_and_check discipline=192,parameterCategory=217,parameterNumber=111 'Unsaturated hydroxy dicarbonyl'

set_and_check discipline=192,parameterCategory=217,parameterNumber=112 'Isopropyldioxidanyl'

set_and_check discipline=192,parameterCategory=217,parameterNumber=113 'Hydroxy ketone'

set_and_check discipline=192,parameterCategory=217,parameterNumber=114 'Isopropyl hydroperoxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=115 'C3h6oho2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=116 'C3h6ohooh'

set_and_check discipline=192,parameterCategory=217,parameterNumber=117 'Higher organic peroxides'

set_and_check discipline=192,parameterCategory=217,parameterNumber=118 'Hydroxyacetone'

set_and_check discipline=192,parameterCategory=217,parameterNumber=119 'Peroxyacetic acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=120 'Ch3coch2o2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=121 'Peroxy radical from c2h6'

set_and_check discipline=192,parameterCategory=217,parameterNumber=122 'Peroxy radical from hc3'

set_and_check discipline=192,parameterCategory=217,parameterNumber=123 'Peroxy radical from hc5'

set_and_check discipline=192,parameterCategory=217,parameterNumber=124 'Lumped alkenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=125 'Peroxy radical from hc8'

set_and_check discipline=192,parameterCategory=217,parameterNumber=126 'Lumped alkanes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=127 'Peroxy radical from c2h4'

set_and_check discipline=192,parameterCategory=217,parameterNumber=128 'C4h8o'

set_and_check discipline=192,parameterCategory=217,parameterNumber=129 'Peroxy radical from terminal alkenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=130 'C4h9o3'

set_and_check discipline=192,parameterCategory=217,parameterNumber=131 'Peroxy radical from internal alkenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=132 'Ch3coch(oo)ch3'

set_and_check discipline=192,parameterCategory=217,parameterNumber=133 'Peroxy radical from c5h8'

set_and_check discipline=192,parameterCategory=217,parameterNumber=134 'Ch3coch(ooh)ch3'

set_and_check discipline=192,parameterCategory=217,parameterNumber=135 'Peroxy radical from a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=217,parameterNumber=136 'Ch2=c(ch3)co3'

set_and_check discipline=192,parameterCategory=217,parameterNumber=137 'Peroxy radical from d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=217,parameterNumber=138 'Methylvinylketone'

set_and_check discipline=192,parameterCategory=217,parameterNumber=139 'Phenoxy radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=140 'Peroxy radical from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=217,parameterNumber=141 'Ch3c(o)ch(oo)ch2oh'

set_and_check discipline=192,parameterCategory=217,parameterNumber=142 'Peroxy radical from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=217,parameterNumber=143 'H3c(o)ch(ooh)ch2oh'

set_and_check discipline=192,parameterCategory=217,parameterNumber=144 'Peroxy radical from cresol'

set_and_check discipline=192,parameterCategory=217,parameterNumber=145 'Unsaturated pans'

set_and_check discipline=192,parameterCategory=217,parameterNumber=146 'Unsaturated acyl peroxy radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=147 'Peroxy radical from ketones'

set_and_check discipline=192,parameterCategory=217,parameterNumber=148 'C5h11o2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=149 'No3-alkenes adduct reacting to form carbonitrates'

set_and_check discipline=192,parameterCategory=217,parameterNumber=150 'C5h11ooh'

set_and_check discipline=192,parameterCategory=217,parameterNumber=151 'No3-alkenes adduct reacting via decomposition'

set_and_check discipline=192,parameterCategory=217,parameterNumber=152 'Hoch2c(ch3)=chcho'

set_and_check discipline=192,parameterCategory=217,parameterNumber=153 'C5h6o2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=154 'Trop sulfuric acid'

set_and_check discipline=192,parameterCategory=217,parameterNumber=155 'Oxides'

set_and_check discipline=192,parameterCategory=217,parameterNumber=156 'Ch2chc(ch3)(oo)ch2ono2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=157 'C3 organic nitrate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=158 'Chlorine oxides'

set_and_check discipline=192,parameterCategory=217,parameterNumber=159 'Bromine oxides'

set_and_check discipline=192,parameterCategory=217,parameterNumber=160 'Hoch2c(ooh)(ch3)chchoh'

set_and_check discipline=192,parameterCategory=217,parameterNumber=161 'Hoch2c(ooh)(ch3)ch=ch2'

set_and_check discipline=192,parameterCategory=217,parameterNumber=162 'Lumped aromatics'

set_and_check discipline=192,parameterCategory=217,parameterNumber=163 'Dimethyl sulfoxyde'

set_and_check discipline=192,parameterCategory=217,parameterNumber=164 'C7h9o5'

set_and_check discipline=192,parameterCategory=217,parameterNumber=165 'C7h10o5'

set_and_check discipline=192,parameterCategory=217,parameterNumber=166 'Hydrogensulfide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=167 'C7h10o6'

set_and_check discipline=192,parameterCategory=217,parameterNumber=168 'All nitrogen oxides'

set_and_check discipline=192,parameterCategory=217,parameterNumber=169 'Chlorine family'

set_and_check discipline=192,parameterCategory=217,parameterNumber=170 'C10h16(oh)(oo)'

set_and_check discipline=192,parameterCategory=217,parameterNumber=171 'Bromine family'

set_and_check discipline=192,parameterCategory=217,parameterNumber=172 'C10h18o3'

set_and_check discipline=192,parameterCategory=217,parameterNumber=173 'Nitrogen atom'

set_and_check discipline=192,parameterCategory=217,parameterNumber=174 'Chlorine monoxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=175 'Chlorine atom'

set_and_check discipline=192,parameterCategory=217,parameterNumber=176 'Bromine monoxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=177 'Hydrogen atom'

set_and_check discipline=192,parameterCategory=217,parameterNumber=178 'Methyl group'

set_and_check discipline=192,parameterCategory=217,parameterNumber=179 'Aromatic-ho from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=217,parameterNumber=180 'Aromatic-ho from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=217,parameterNumber=181 'Ammonium nitrate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=182 'Aromatic-ho from csl'

set_and_check discipline=192,parameterCategory=217,parameterNumber=183 'Secondary organic aerosol type 1'

set_and_check discipline=192,parameterCategory=217,parameterNumber=184 'Secondary organic aerosol type 2a'

set_and_check discipline=192,parameterCategory=217,parameterNumber=185 'Secondary organic aerosol type 2b'

set_and_check discipline=192,parameterCategory=217,parameterNumber=186 'Condensable gas type 1'

set_and_check discipline=192,parameterCategory=217,parameterNumber=187 'Condensable gas type 2a'

set_and_check discipline=192,parameterCategory=217,parameterNumber=188 'Condensable gas type 2b'

set_and_check discipline=192,parameterCategory=217,parameterNumber=189 'Sulfur trioxide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=190 'Carbonyl sulfide'

set_and_check discipline=192,parameterCategory=217,parameterNumber=191 'Bromine atom'

set_and_check discipline=192,parameterCategory=217,parameterNumber=192 'Bromine'

set_and_check discipline=192,parameterCategory=217,parameterNumber=193 'Bromine monochloride'

set_and_check discipline=192,parameterCategory=217,parameterNumber=194 'Bromine nitrate'

set_and_check discipline=192,parameterCategory=217,parameterNumber=195 'Dibromomethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=196 'Methoxy radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=197 'Tribromomethane'

set_and_check discipline=192,parameterCategory=217,parameterNumber=198 'Asymmetric chlorine dioxide radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=199 'Hydrogen'

set_and_check discipline=192,parameterCategory=217,parameterNumber=200 'Hydrogen chloride'

set_and_check discipline=192,parameterCategory=217,parameterNumber=201 'Formyl radical'

set_and_check discipline=192,parameterCategory=217,parameterNumber=202 'Hydrogen fluoride'

set_and_check discipline=192,parameterCategory=217,parameterNumber=203 'Oxygen atom'

set_and_check discipline=192,parameterCategory=217,parameterNumber=204 'Excited oxygen atom'

set_and_check discipline=192,parameterCategory=217,parameterNumber=205 'Ground state oxygen atom'

set_and_check discipline=192,parameterCategory=217,parameterNumber=206 'Stratospheric aerosol'

set_and_check discipline=192,parameterCategory=218,parameterNumber=3 'Total column hydrogen peroxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=4 'Total column methane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=6 'Total column nitric acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=7 'Total column methyl peroxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=9 'Total column paraffins'

set_and_check discipline=192,parameterCategory=218,parameterNumber=10 'Total column ethene'

set_and_check discipline=192,parameterCategory=218,parameterNumber=11 'Total column olefins'

set_and_check discipline=192,parameterCategory=218,parameterNumber=12 'Total column aldehydes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=13 'Total column  peroxyacetyl nitrate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=14 'Total column peroxides'

set_and_check discipline=192,parameterCategory=218,parameterNumber=15 'Total column organic nitrates'

set_and_check discipline=192,parameterCategory=218,parameterNumber=16 'Total column  isoprene'

set_and_check discipline=192,parameterCategory=218,parameterNumber=18 'Total column dimethyl sulfide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=19 'Total column ammonia'

set_and_check discipline=192,parameterCategory=218,parameterNumber=20 'Total column  sulfate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=21 'Total column ammonium'

set_and_check discipline=192,parameterCategory=218,parameterNumber=22 'Total column  methane sulfonic acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=23 'Total column methyl glyoxal'

set_and_check discipline=192,parameterCategory=218,parameterNumber=24 'Total column stratospheric ozone'

set_and_check discipline=192,parameterCategory=218,parameterNumber=26 'Total column  lead'

set_and_check discipline=192,parameterCategory=218,parameterNumber=27 'Total column nitrogen monoxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=28 'Total column hydroperoxy radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=29 'Total column methylperoxy radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=30 'Total column hydroxyl radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=32 'Total column nitrate radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=33 'Total column dinitrogen pentoxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=34 'Total column pernitric acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=35 'Total column peroxy acetyl radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=36 'Total column  organic ethers'

set_and_check discipline=192,parameterCategory=218,parameterNumber=37 'Total column PAR budget corrector'

set_and_check discipline=192,parameterCategory=218,parameterNumber=38 'Total column NO to NO2 operator'

set_and_check discipline=192,parameterCategory=218,parameterNumber=39 'Total column NO to alkyl nitrate operator'

set_and_check discipline=192,parameterCategory=218,parameterNumber=40 'Total column amine'

set_and_check discipline=192,parameterCategory=218,parameterNumber=41 'Total column  polar stratospheric cloud'

set_and_check discipline=192,parameterCategory=218,parameterNumber=42 'Total column methanol'

set_and_check discipline=192,parameterCategory=218,parameterNumber=43 'Total column formic acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=44 'Total column  methacrylic acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=45 'Total column  ethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=46 'Total column ethanol'

set_and_check discipline=192,parameterCategory=218,parameterNumber=47 'Total column propane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=48 'Total column propene'

set_and_check discipline=192,parameterCategory=218,parameterNumber=49 'Total column terpenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=50 'Total column methacrolein MVK'

set_and_check discipline=192,parameterCategory=218,parameterNumber=51 'Total column nitrate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=52 'Total column acetone'

set_and_check discipline=192,parameterCategory=218,parameterNumber=53 'Total column acetone product'

set_and_check discipline=192,parameterCategory=218,parameterNumber=54 'Total column IC3H7O2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=55 'Total column HYPROPO2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=56 'Total column nitrogen oxides Transp'

set_and_check discipline=192,parameterCategory=218,parameterNumber=57 'Total column of carbon dioxide (chemistry)'

set_and_check discipline=192,parameterCategory=218,parameterNumber=58 'Total column of nitrous oxide (chemistry)'

set_and_check discipline=192,parameterCategory=218,parameterNumber=59 'Total column of water vapour (chemistry)'

set_and_check discipline=192,parameterCategory=218,parameterNumber=60 'Total column of oxygen'

set_and_check discipline=192,parameterCategory=218,parameterNumber=61 'Total column of singlet oxygen'

set_and_check discipline=192,parameterCategory=218,parameterNumber=62 'Total column of singlet delta oxygen'

set_and_check discipline=192,parameterCategory=218,parameterNumber=63 'Total column of chlorine dioxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=64 'Total column of chlorine nitrate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=65 'Total column of hypochlorous acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=66 'Total column of chlorine'

set_and_check discipline=192,parameterCategory=218,parameterNumber=67 'Total column of nitryl chloride'

set_and_check discipline=192,parameterCategory=218,parameterNumber=68 'Total column of hydrogen bromide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=69 'Total column of dichlorine dioxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=70 'Total column of hypobromous acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=71 'Total column of trichlorofluoromethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=72 'Total column of dichlorodifluoromethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=73 'Total column of trichlorotrifluoroethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=74 'Total column of dichlorotetrafluoroethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=75 'Total column of chloropentafluoroethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=76 'Total column of tetrachloromethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=77 'Total column of methyl chloroform'

set_and_check discipline=192,parameterCategory=218,parameterNumber=78 'Total column of methyl chloride'

set_and_check discipline=192,parameterCategory=218,parameterNumber=79 'Total column of chlorodifluoromethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=80 'Total column of methyl bromide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=81 'Total column of dibromodifluoromethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=82 'Total column of bromochlorodifluoromethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=83 'Total column of trifluorobromomethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=84 'Total column of cbrf2cbrf2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=85 'Total column of sulfuric acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=86 'Total column of nitrous acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=87 'Total column of alkanes low oh rate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=88 'Total column of alkanes med oh rate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=89 'Total column of alkanes high oh rate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=90 'Total column of terminal alkenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=91 'Total column of internal alkenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=92 'Total column of ethylperoxy radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=93 'Total column of butadiene'

set_and_check discipline=192,parameterCategory=218,parameterNumber=94 'Total column of ethyl hydroperoxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=95 'Total column of a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=96 'Total column of acetic acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=97 'Total column of d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=218,parameterNumber=98 'Total column of acetaldehyde'

set_and_check discipline=192,parameterCategory=218,parameterNumber=99 'Total column of toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=218,parameterNumber=100 'Total column of xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=218,parameterNumber=101 'Total column of glycolaldehyde'

set_and_check discipline=192,parameterCategory=218,parameterNumber=102 'Total column of cresol'

set_and_check discipline=192,parameterCategory=218,parameterNumber=103 'Total column of acetaldehyde and higher'

set_and_check discipline=192,parameterCategory=218,parameterNumber=104 'Total column of peracetic acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=105 'Total column of ketones'

set_and_check discipline=192,parameterCategory=218,parameterNumber=106 'Total column of hoch2ch2o2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=107 'Total column of glyoxal'

set_and_check discipline=192,parameterCategory=218,parameterNumber=108 'Total column of hoch2ch2o'

set_and_check discipline=192,parameterCategory=218,parameterNumber=109 'Total column of unsaturated dicarbonyls'

set_and_check discipline=192,parameterCategory=218,parameterNumber=110 'Total column of methacrolein'

set_and_check discipline=192,parameterCategory=218,parameterNumber=111 'Total column of unsaturated hydroxy dicarbonyl'

set_and_check discipline=192,parameterCategory=218,parameterNumber=112 'Total column of isopropyldioxidanyl'

set_and_check discipline=192,parameterCategory=218,parameterNumber=113 'Total column of hydroxy ketone'

set_and_check discipline=192,parameterCategory=218,parameterNumber=114 'Total column of isopropyl hydroperoxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=115 'Total column of c3h6oho2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=116 'Total column of c3h6ohooh'

set_and_check discipline=192,parameterCategory=218,parameterNumber=117 'Total column of higher organic peroxides'

set_and_check discipline=192,parameterCategory=218,parameterNumber=118 'Total column of hydroxyacetone'

set_and_check discipline=192,parameterCategory=218,parameterNumber=119 'Total column of peroxyacetic acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=120 'Total column of ch3coch2o2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=121 'Total column of peroxy radical from c2h6'

set_and_check discipline=192,parameterCategory=218,parameterNumber=122 'Total column of peroxy radical from hc3'

set_and_check discipline=192,parameterCategory=218,parameterNumber=123 'Total column of peroxy radical from hc5'

set_and_check discipline=192,parameterCategory=218,parameterNumber=124 'Total column of lumped alkenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=125 'Total column of peroxy radical from hc8'

set_and_check discipline=192,parameterCategory=218,parameterNumber=126 'Total column of lumped alkanes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=127 'Total column of peroxy radical from c2h4'

set_and_check discipline=192,parameterCategory=218,parameterNumber=128 'Total column of c4h8o'

set_and_check discipline=192,parameterCategory=218,parameterNumber=129 'Total column of peroxy radical from terminal alkenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=130 'Total column of c4h9o3'

set_and_check discipline=192,parameterCategory=218,parameterNumber=131 'Total column of peroxy radical from internal alkenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=132 'Total column of ch3coch(oo)ch3'

set_and_check discipline=192,parameterCategory=218,parameterNumber=133 'Total column of peroxy radical from c5h8'

set_and_check discipline=192,parameterCategory=218,parameterNumber=134 'Total column of ch3coch(ooh)ch3'

set_and_check discipline=192,parameterCategory=218,parameterNumber=135 'Total column of peroxy radical from a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=218,parameterNumber=136 'Total column of ch2=c(ch3)co3'

set_and_check discipline=192,parameterCategory=218,parameterNumber=137 'Total column of peroxy radical from d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=218,parameterNumber=138 'Total column of methylvinylketone'

set_and_check discipline=192,parameterCategory=218,parameterNumber=139 'Total column of phenoxy radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=140 'Total column of peroxy radical from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=218,parameterNumber=141 'Total column of ch3c(o)ch(oo)ch2oh'

set_and_check discipline=192,parameterCategory=218,parameterNumber=142 'Total column of peroxy radical from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=218,parameterNumber=143 'Total column of h3c(o)ch(ooh)ch2oh'

set_and_check discipline=192,parameterCategory=218,parameterNumber=144 'Total column of peroxy radical from cresol'

set_and_check discipline=192,parameterCategory=218,parameterNumber=145 'Total column of unsaturated pans'

set_and_check discipline=192,parameterCategory=218,parameterNumber=146 'Total column of unsaturated acyl peroxy radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=147 'Total column of peroxy radical from ketones'

set_and_check discipline=192,parameterCategory=218,parameterNumber=148 'Total column of c5h11o2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=149 'Total column of no3-alkenes adduct reacting to form carbonitrates'

set_and_check discipline=192,parameterCategory=218,parameterNumber=150 'Total column of c5h11ooh'

set_and_check discipline=192,parameterCategory=218,parameterNumber=151 'Total column of no3-alkenes adduct reacting via decomposition'

set_and_check discipline=192,parameterCategory=218,parameterNumber=152 'Total column of hoch2c(ch3)=chcho'

set_and_check discipline=192,parameterCategory=218,parameterNumber=153 'Total column of c5h6o2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=154 'Total column of trop sulfuric acid'

set_and_check discipline=192,parameterCategory=218,parameterNumber=155 'Total column of oxides'

set_and_check discipline=192,parameterCategory=218,parameterNumber=156 'Total column of ch2chc(ch3)(oo)ch2ono2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=157 'Total column of c3 organic nitrate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=158 'Total column of chlorine oxides'

set_and_check discipline=192,parameterCategory=218,parameterNumber=159 'Total column of bromine oxides'

set_and_check discipline=192,parameterCategory=218,parameterNumber=160 'Total column of hoch2c(ooh)(ch3)chchoh'

set_and_check discipline=192,parameterCategory=218,parameterNumber=161 'Total column of hoch2c(ooh)(ch3)ch=ch2'

set_and_check discipline=192,parameterCategory=218,parameterNumber=162 'Total column of lumped aromatics'

set_and_check discipline=192,parameterCategory=218,parameterNumber=163 'Total column of dimethyl sulfoxyde'

set_and_check discipline=192,parameterCategory=218,parameterNumber=164 'Total column of c7h9o5'

set_and_check discipline=192,parameterCategory=218,parameterNumber=165 'Total column of c7h10o5'

set_and_check discipline=192,parameterCategory=218,parameterNumber=166 'Total column of hydrogensulfide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=167 'Total column of c7h10o6'

set_and_check discipline=192,parameterCategory=218,parameterNumber=168 'Total column of all nitrogen oxides'

set_and_check discipline=192,parameterCategory=218,parameterNumber=169 'Total column of chlorine family'

set_and_check discipline=192,parameterCategory=218,parameterNumber=170 'Total column of c10h16(oh)(oo)'

set_and_check discipline=192,parameterCategory=218,parameterNumber=171 'Total column of bromine family'

set_and_check discipline=192,parameterCategory=218,parameterNumber=172 'Total column of c10h18o3'

set_and_check discipline=192,parameterCategory=218,parameterNumber=173 'Total column of nitrogen atom'

set_and_check discipline=192,parameterCategory=218,parameterNumber=174 'Total column of chlorine monoxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=175 'Total column of chlorine atom'

set_and_check discipline=192,parameterCategory=218,parameterNumber=176 'Total column of bromine monoxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=177 'Total column of hydrogen atom'

set_and_check discipline=192,parameterCategory=218,parameterNumber=178 'Total column of methyl group'

set_and_check discipline=192,parameterCategory=218,parameterNumber=179 'Total column of aromatic-ho from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=218,parameterNumber=180 'Total column of aromatic-ho from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=218,parameterNumber=181 'Total column of ammonium nitrate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=182 'Total column of aromatic-ho from csl'

set_and_check discipline=192,parameterCategory=218,parameterNumber=183 'Total column of secondary organic aerosol type 1'

set_and_check discipline=192,parameterCategory=218,parameterNumber=184 'Total column of secondary organic aerosol type 2a'

set_and_check discipline=192,parameterCategory=218,parameterNumber=185 'Total column of secondary organic aerosol type 2b'

set_and_check discipline=192,parameterCategory=218,parameterNumber=186 'Total column of condensable gas type 1'

set_and_check discipline=192,parameterCategory=218,parameterNumber=187 'Total column of condensable gas type 2a'

set_and_check discipline=192,parameterCategory=218,parameterNumber=188 'Total column of condensable gas type 2b'

set_and_check discipline=192,parameterCategory=218,parameterNumber=189 'Total column of sulfur trioxide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=190 'Total column of carbonyl sulfide'

set_and_check discipline=192,parameterCategory=218,parameterNumber=191 'Total column of bromine atom'

set_and_check discipline=192,parameterCategory=218,parameterNumber=192 'Total column of bromine'

set_and_check discipline=192,parameterCategory=218,parameterNumber=193 'Total column of bromine monochloride'

set_and_check discipline=192,parameterCategory=218,parameterNumber=194 'Total column of bromine nitrate'

set_and_check discipline=192,parameterCategory=218,parameterNumber=195 'Total column of dibromomethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=196 'Total column of methoxy radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=197 'Total column of tribromomethane'

set_and_check discipline=192,parameterCategory=218,parameterNumber=198 'Total column of asymmetric chlorine dioxide radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=199 'Total column of hydrogen'

set_and_check discipline=192,parameterCategory=218,parameterNumber=200 'Total column of hydrogen chloride'

set_and_check discipline=192,parameterCategory=218,parameterNumber=201 'Total column of formyl radical'

set_and_check discipline=192,parameterCategory=218,parameterNumber=202 'Total column of hydrogen fluoride'

set_and_check discipline=192,parameterCategory=218,parameterNumber=203 'Total column of oxygen atom'

set_and_check discipline=192,parameterCategory=218,parameterNumber=204 'Total column of excited oxygen atom'

set_and_check discipline=192,parameterCategory=218,parameterNumber=205 'Total column of ground state oxygen atom'

set_and_check discipline=192,parameterCategory=218,parameterNumber=206 'Total column of stratospheric aerosol'

set_and_check discipline=192,parameterCategory=219,parameterNumber=1 'Ozone emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=2 'Nitrogen oxides emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=3 'Hydrogen peroxide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=4 'Methane emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=5 'Carbon monoxide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=6 'Nitric acid emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=7 'Methyl peroxide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=8 'Formaldehyde emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=9 'Paraffins emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=10 'Ethene emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=11 'Olefins emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=12 'Aldehydes emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=13 'Peroxyacetyl nitrate emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=14 'Peroxides emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=15 'Organic nitrates emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=16 'Isoprene emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=17 'Sulfur dioxide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=18 'Dimethyl sulfide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=19 'Ammonia emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=20 'Sulfate emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=21 'Ammonium emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=22 'Methane sulfonic acid emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=23 'Methyl glyoxal emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=24 'Stratospheric ozone emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=25 'Radon emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=26 'Lead emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=27 'Nitrogen monoxide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=28 'Hydroperoxy radical emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=29 'Methylperoxy radical emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=30 'Hydroxyl radical emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=31 'Nitrogen dioxide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=32 'Nitrate radical emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=33 'Dinitrogen pentoxide emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=34 'Pernitric acid emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=35 'Peroxy acetyl radical emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=36 'Organic ethers emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=37 'PAR budget corrector emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=38 'NO to NO2 operator emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=39 'NO to alkyl nitrate operator emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=40 'Amine emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=41 'Polar stratospheric cloud emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=42 'Methanol emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=43 'Formic acid emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=44 'Methacrylic acid emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=45 'Ethane emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=46 'Ethanol emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=47 'Propane emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=48 'Propene emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=49 'Terpenes emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=50 'Methacrolein MVK  emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=51 'Nitrate emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=52 'Acetone emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=53 'Acetone product emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=54 'IC3H7O2 emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=55 'HYPROPO2 emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=56 'Nitrogen oxides Transp emissions'

set_and_check discipline=192,parameterCategory=219,parameterNumber=57 'Emissions of carbon dioxide (chemistry)'

set_and_check discipline=192,parameterCategory=219,parameterNumber=58 'Emissions of nitrous oxide (chemistry)'

set_and_check discipline=192,parameterCategory=219,parameterNumber=59 'Emissions of water vapour (chemistry)'

set_and_check discipline=192,parameterCategory=219,parameterNumber=60 'Emissions of oxygen'

set_and_check discipline=192,parameterCategory=219,parameterNumber=61 'Emissions of singlet oxygen'

set_and_check discipline=192,parameterCategory=219,parameterNumber=62 'Emissions of singlet delta oxygen'

set_and_check discipline=192,parameterCategory=219,parameterNumber=63 'Emissions of chlorine dioxide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=64 'Emissions of chlorine nitrate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=65 'Emissions of hypochlorous acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=66 'Emissions of chlorine'

set_and_check discipline=192,parameterCategory=219,parameterNumber=67 'Emissions of nitryl chloride'

set_and_check discipline=192,parameterCategory=219,parameterNumber=68 'Emissions of hydrogen bromide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=69 'Emissions of dichlorine dioxide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=70 'Emissions of hypobromous acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=71 'Emissions of trichlorofluoromethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=72 'Emissions of dichlorodifluoromethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=73 'Emissions of trichlorotrifluoroethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=74 'Emissions of dichlorotetrafluoroethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=75 'Emissions of chloropentafluoroethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=76 'Emissions of tetrachloromethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=77 'Emissions of methyl chloroform'

set_and_check discipline=192,parameterCategory=219,parameterNumber=78 'Emissions of methyl chloride'

set_and_check discipline=192,parameterCategory=219,parameterNumber=79 'Emissions of chlorodifluoromethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=80 'Emissions of methyl bromide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=81 'Emissions of dibromodifluoromethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=82 'Emissions of bromochlorodifluoromethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=83 'Emissions of trifluorobromomethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=84 'Emissions of cbrf2cbrf2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=85 'Emissions of sulfuric acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=86 'Emissions of nitrous acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=87 'Emissions of alkanes low oh rate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=88 'Emissions of alkanes med oh rate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=89 'Emissions of alkanes high oh rate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=90 'Emissions of terminal alkenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=91 'Emissions of internal alkenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=92 'Emissions of ethylperoxy radical'

set_and_check discipline=192,parameterCategory=219,parameterNumber=93 'Emissions of butadiene'

set_and_check discipline=192,parameterCategory=219,parameterNumber=94 'Emissions of ethyl hydroperoxide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=95 'Emissions of a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=96 'Emissions of acetic acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=97 'Emissions of d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=219,parameterNumber=98 'Emissions of acetaldehyde'

set_and_check discipline=192,parameterCategory=219,parameterNumber=99 'Emissions of toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=100 'Emissions of xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=101 'Emissions of glycolaldehyde'

set_and_check discipline=192,parameterCategory=219,parameterNumber=102 'Emissions of cresol'

set_and_check discipline=192,parameterCategory=219,parameterNumber=103 'Emissions of acetaldehyde and higher'

set_and_check discipline=192,parameterCategory=219,parameterNumber=104 'Emissions of peracetic acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=105 'Emissions of ketones'

set_and_check discipline=192,parameterCategory=219,parameterNumber=106 'Emissions of hoch2ch2o2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=107 'Emissions of glyoxal'

set_and_check discipline=192,parameterCategory=219,parameterNumber=108 'Emissions of hoch2ch2o'

set_and_check discipline=192,parameterCategory=219,parameterNumber=109 'Emissions of unsaturated dicarbonyls'

set_and_check discipline=192,parameterCategory=219,parameterNumber=110 'Emissions of methacrolein'

set_and_check discipline=192,parameterCategory=219,parameterNumber=111 'Emissions of unsaturated hydroxy dicarbonyl'

set_and_check discipline=192,parameterCategory=219,parameterNumber=112 'Emissions of isopropyldioxidanyl'

set_and_check discipline=192,parameterCategory=219,parameterNumber=113 'Emissions of hydroxy ketone'

set_and_check discipline=192,parameterCategory=219,parameterNumber=114 'Emissions of isopropyl hydroperoxide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=115 'Emissions of c3h6oho2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=116 'Emissions of c3h6ohooh'

set_and_check discipline=192,parameterCategory=219,parameterNumber=117 'Emissions of higher organic peroxides'

set_and_check discipline=192,parameterCategory=219,parameterNumber=118 'Emissions of hydroxyacetone'

set_and_check discipline=192,parameterCategory=219,parameterNumber=119 'Emissions of peroxyacetic acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=120 'Emissions of ch3coch2o2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=121 'Emissions of peroxy radical from c2h6'

set_and_check discipline=192,parameterCategory=219,parameterNumber=122 'Emissions of peroxy radical from hc3'

set_and_check discipline=192,parameterCategory=219,parameterNumber=123 'Emissions of peroxy radical from hc5'

set_and_check discipline=192,parameterCategory=219,parameterNumber=124 'Emissions of lumped alkenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=125 'Emissions of peroxy radical from hc8'

set_and_check discipline=192,parameterCategory=219,parameterNumber=126 'Emissions of lumped alkanes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=127 'Emissions of peroxy radical from c2h4'

set_and_check discipline=192,parameterCategory=219,parameterNumber=128 'Emissions of c4h8o'

set_and_check discipline=192,parameterCategory=219,parameterNumber=129 'Emissions of peroxy radical from terminal alkenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=130 'Emissions of c4h9o3'

set_and_check discipline=192,parameterCategory=219,parameterNumber=131 'Emissions of peroxy radical from internal alkenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=132 'Emissions of ch3coch(oo)ch3'

set_and_check discipline=192,parameterCategory=219,parameterNumber=133 'Emissions of peroxy radical from c5h8'

set_and_check discipline=192,parameterCategory=219,parameterNumber=134 'Emissions of ch3coch(ooh)ch3'

set_and_check discipline=192,parameterCategory=219,parameterNumber=135 'Emissions of peroxy radical from a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=136 'Emissions of ch2=c(ch3)co3'

set_and_check discipline=192,parameterCategory=219,parameterNumber=137 'Emissions of peroxy radical from d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=219,parameterNumber=138 'Emissions of methylvinylketone'

set_and_check discipline=192,parameterCategory=219,parameterNumber=139 'Emissions of phenoxy radical'

set_and_check discipline=192,parameterCategory=219,parameterNumber=140 'Emissions of peroxy radical from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=141 'Emissions of ch3c(o)ch(oo)ch2oh'

set_and_check discipline=192,parameterCategory=219,parameterNumber=142 'Emissions of peroxy radical from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=143 'Emissions of h3c(o)ch(ooh)ch2oh'

set_and_check discipline=192,parameterCategory=219,parameterNumber=144 'Emissions of peroxy radical from cresol'

set_and_check discipline=192,parameterCategory=219,parameterNumber=145 'Emissions of unsaturated pans'

set_and_check discipline=192,parameterCategory=219,parameterNumber=146 'Emissions of unsaturated acyl peroxy radical'

set_and_check discipline=192,parameterCategory=219,parameterNumber=147 'Emissions of peroxy radical from ketones'

set_and_check discipline=192,parameterCategory=219,parameterNumber=148 'Emissions of c5h11o2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=149 'Emissions of no3-alkenes adduct reacting to form carbonitrates'

set_and_check discipline=192,parameterCategory=219,parameterNumber=150 'Emissions of c5h11ooh'

set_and_check discipline=192,parameterCategory=219,parameterNumber=151 'Emissions of no3-alkenes adduct reacting via decomposition'

set_and_check discipline=192,parameterCategory=219,parameterNumber=152 'Emissions of hoch2c(ch3)=chcho'

set_and_check discipline=192,parameterCategory=219,parameterNumber=153 'Emissions of c5h6o2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=154 'Emissions of trop sulfuric acid'

set_and_check discipline=192,parameterCategory=219,parameterNumber=155 'Emissions of oxides'

set_and_check discipline=192,parameterCategory=219,parameterNumber=156 'Emissions of ch2chc(ch3)(oo)ch2ono2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=157 'Emissions of c3 organic nitrate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=158 'Emissions of chlorine oxides'

set_and_check discipline=192,parameterCategory=219,parameterNumber=159 'Emissions of bromine oxides'

set_and_check discipline=192,parameterCategory=219,parameterNumber=160 'Emissions of hoch2c(ooh)(ch3)chchoh'

set_and_check discipline=192,parameterCategory=219,parameterNumber=161 'Emissions of hoch2c(ooh)(ch3)ch=ch2'

set_and_check discipline=192,parameterCategory=219,parameterNumber=162 'Emissions of lumped aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=163 'Emissions of dimethyl sulfoxyde'

set_and_check discipline=192,parameterCategory=219,parameterNumber=164 'Emissions of c7h9o5'

set_and_check discipline=192,parameterCategory=219,parameterNumber=165 'Emissions of c7h10o5'

set_and_check discipline=192,parameterCategory=219,parameterNumber=166 'Emissions of hydrogensulfide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=167 'Emissions of c7h10o6'

set_and_check discipline=192,parameterCategory=219,parameterNumber=168 'Emissions of all nitrogen oxides'

set_and_check discipline=192,parameterCategory=219,parameterNumber=169 'Emissions of chlorine family'

set_and_check discipline=192,parameterCategory=219,parameterNumber=170 'Emissions of c10h16(oh)(oo)'

set_and_check discipline=192,parameterCategory=219,parameterNumber=171 'Emissions of bromine family'

set_and_check discipline=192,parameterCategory=219,parameterNumber=172 'Emissions of c10h18o3'

set_and_check discipline=192,parameterCategory=219,parameterNumber=173 'Emissions of nitrogen atom'

set_and_check discipline=192,parameterCategory=219,parameterNumber=174 'Emissions of chlorine monoxide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=175 'Emissions of chlorine atom'

set_and_check discipline=192,parameterCategory=219,parameterNumber=176 'Emissions of bromine monoxide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=177 'Emissions of hydrogen atom'

set_and_check discipline=192,parameterCategory=219,parameterNumber=178 'Emissions of methyl group'

set_and_check discipline=192,parameterCategory=219,parameterNumber=179 'Emissions of aromatic-ho from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=180 'Emissions of aromatic-ho from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=181 'Emissions of ammonium nitrate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=182 'Emissions of aromatic-ho from csl'

set_and_check discipline=192,parameterCategory=219,parameterNumber=183 'Emissions of secondary organic aerosol type 1'

set_and_check discipline=192,parameterCategory=219,parameterNumber=184 'Emissions of secondary organic aerosol type 2a'

set_and_check discipline=192,parameterCategory=219,parameterNumber=185 'Emissions of secondary organic aerosol type 2b'

set_and_check discipline=192,parameterCategory=219,parameterNumber=186 'Emissions of condensable gas type 1'

set_and_check discipline=192,parameterCategory=219,parameterNumber=187 'Emissions of condensable gas type 2a'

set_and_check discipline=192,parameterCategory=219,parameterNumber=188 'Emissions of condensable gas type 2b'

set_and_check discipline=192,parameterCategory=219,parameterNumber=189 'Emissions of sulfur trioxide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=190 'Emissions of carbonyl sulfide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=191 'Emissions of bromine atom'

set_and_check discipline=192,parameterCategory=219,parameterNumber=192 'Emissions of bromine'

set_and_check discipline=192,parameterCategory=219,parameterNumber=193 'Emissions of bromine monochloride'

set_and_check discipline=192,parameterCategory=219,parameterNumber=194 'Emissions of bromine nitrate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=195 'Emissions of dibromomethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=196 'Emissions of methoxy radical'

set_and_check discipline=192,parameterCategory=219,parameterNumber=197 'Emissions of tribromomethane'

set_and_check discipline=192,parameterCategory=219,parameterNumber=198 'Emissions of asymmetric chlorine dioxide radical'

set_and_check discipline=192,parameterCategory=219,parameterNumber=199 'Emissions of hydrogen'

set_and_check discipline=192,parameterCategory=219,parameterNumber=200 'Emissions of hydrogen chloride'

set_and_check discipline=192,parameterCategory=219,parameterNumber=201 'Emissions of formyl radical'

set_and_check discipline=192,parameterCategory=219,parameterNumber=202 'Emissions of hydrogen fluoride'

set_and_check discipline=192,parameterCategory=219,parameterNumber=203 'Emissions of oxygen atom'

set_and_check discipline=192,parameterCategory=219,parameterNumber=204 'Emissions of excited oxygen atom'

set_and_check discipline=192,parameterCategory=219,parameterNumber=205 'Emissions of ground state oxygen atom'

set_and_check discipline=192,parameterCategory=219,parameterNumber=206 'Emissions of stratospheric aerosol'

set_and_check discipline=192,parameterCategory=219,parameterNumber=207 'Wildfire flux of paraffins'

set_and_check discipline=192,parameterCategory=219,parameterNumber=208 'Wildfire flux of olefines'

set_and_check discipline=192,parameterCategory=219,parameterNumber=209 'Wildfire flux of aldehydes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=210 'Wildfire flux of ketones'

set_and_check discipline=192,parameterCategory=219,parameterNumber=211 'Wildfire flux of f a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=212 'Wildfire flux of  toluene less reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=213 'Wildfire flux of xylene more reactive aromatics'

set_and_check discipline=192,parameterCategory=219,parameterNumber=214 'Wildfire flux of d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=219,parameterNumber=215 'Wildfire flux of  terminal alkenes'

set_and_check discipline=192,parameterCategory=219,parameterNumber=216 'Wildfire flux of  alkanes low oh rate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=217 'Wildfire flux of alkanes med oh rate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=218 'Wildfire flux of alkanes high oh rate'

set_and_check discipline=192,parameterCategory=219,parameterNumber=219 'Wildfire flux of hydrogen cyanide'

set_and_check discipline=192,parameterCategory=219,parameterNumber=220 'Wildfire flux of acetonitrile'

set_and_check discipline=192,parameterCategory=221,parameterNumber=1 'Ozone deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=2 'Nitrogen oxides deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=3 'Hydrogen peroxide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=4 'Methane deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=5 'Carbon monoxide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=6 'Nitric acid deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=7 'Methyl peroxide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=8 'Formaldehyde deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=9 'Paraffins deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=10 'Ethene deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=11 'Olefins deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=12 'Aldehydes deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=13 'Peroxyacetyl nitrate deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=14 'Peroxides deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=15 'Organic nitrates deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=16 'Isoprene deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=17 'Sulfur dioxide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=18 'Dimethyl sulfide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=19 'Ammonia deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=20 'Sulfate deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=21 'Ammonium deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=22 'Methane sulfonic acid deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=23 'Methyl glyoxal deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=24 'Stratospheric ozone deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=25 'Radon deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=26 'Lead deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=27 'Nitrogen monoxide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=28 'Hydroperoxy radical deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=29 'Methylperoxy radical deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=30 'Hydroxyl radical deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=31 'Nitrogen dioxide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=32 'Nitrate radical deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=33 'Dinitrogen pentoxide deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=34 'Pernitric acid deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=35 'Peroxy acetyl radical deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=36 'Organic ethers deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=37 'PAR budget corrector deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=38 'NO to NO2 operator deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=39 'NO to alkyl nitrate operator deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=40 'Amine deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=41 'Polar stratospheric cloud deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=42 'Methanol deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=43 'Formic acid deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=44 'Methacrylic acid deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=45 'Ethane deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=46 'Ethanol deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=47 'Propane deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=48 'Propene deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=49 'Terpenes deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=50 'Methacrolein MVK  deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=51 'Nitrate deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=52 'Acetone deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=53 'Acetone product deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=54 'IC3H7O2 deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=55 'HYPROPO2 deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=56 'Nitrogen oxides Transp deposition velocity'

set_and_check discipline=192,parameterCategory=221,parameterNumber=57 'Dry deposition velocity of carbon dioxide (chemistry)'

set_and_check discipline=192,parameterCategory=221,parameterNumber=58 'Dry deposition velocity of nitrous oxide (chemistry)'

set_and_check discipline=192,parameterCategory=221,parameterNumber=59 'Dry deposition velocity of water vapour (chemistry)'

set_and_check discipline=192,parameterCategory=221,parameterNumber=60 'Dry deposition velocity of oxygen'

set_and_check discipline=192,parameterCategory=221,parameterNumber=61 'Dry deposition velocity of singlet oxygen'

set_and_check discipline=192,parameterCategory=221,parameterNumber=62 'Dry deposition velocity of singlet delta oxygen'

set_and_check discipline=192,parameterCategory=221,parameterNumber=63 'Dry deposition velocity of chlorine dioxide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=64 'Dry deposition velocity of chlorine nitrate'

set_and_check discipline=192,parameterCategory=221,parameterNumber=65 'Dry deposition velocity of hypochlorous acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=66 'Dry deposition velocity of chlorine'

set_and_check discipline=192,parameterCategory=221,parameterNumber=67 'Dry deposition velocity of nitryl chloride'

set_and_check discipline=192,parameterCategory=221,parameterNumber=68 'Dry deposition velocity of hydrogen bromide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=69 'Dry deposition velocity of dichlorine dioxide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=70 'Dry deposition velocity of hypobromous acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=71 'Dry deposition velocity of trichlorofluoromethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=72 'Dry deposition velocity of dichlorodifluoromethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=73 'Dry deposition velocity of trichlorotrifluoroethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=74 'Dry deposition velocity of dichlorotetrafluoroethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=75 'Dry deposition velocity of chloropentafluoroethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=76 'Dry deposition velocity of tetrachloromethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=77 'Dry deposition velocity of methyl chloroform'

set_and_check discipline=192,parameterCategory=221,parameterNumber=78 'Dry deposition velocity of methyl chloride'

set_and_check discipline=192,parameterCategory=221,parameterNumber=79 'Dry deposition velocity of chlorodifluoromethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=80 'Dry deposition velocity of methyl bromide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=81 'Dry deposition velocity of dibromodifluoromethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=82 'Dry deposition velocity of bromochlorodifluoromethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=83 'Dry deposition velocity of trifluorobromomethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=84 'Dry deposition velocity of cbrf2cbrf2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=85 'Dry deposition velocity of sulfuric acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=86 'Dry deposition velocity of nitrous acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=87 'Dry deposition velocity of alkanes low oh rate'

set_and_check discipline=192,parameterCategory=221,parameterNumber=88 'Dry deposition velocity of alkanes med oh rate'

set_and_check discipline=192,parameterCategory=221,parameterNumber=89 'Dry deposition velocity of alkanes high oh rate'

set_and_check discipline=192,parameterCategory=221,parameterNumber=90 'Dry deposition velocity of terminal alkenes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=91 'Dry deposition velocity of internal alkenes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=92 'Dry deposition velocity of ethylperoxy radical'

set_and_check discipline=192,parameterCategory=221,parameterNumber=93 'Dry deposition velocity of butadiene'

set_and_check discipline=192,parameterCategory=221,parameterNumber=94 'Dry deposition velocity of ethyl hydroperoxide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=95 'Dry deposition velocity of a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=96 'Dry deposition velocity of acetic acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=97 'Dry deposition velocity of d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=221,parameterNumber=98 'Dry deposition velocity of acetaldehyde'

set_and_check discipline=192,parameterCategory=221,parameterNumber=99 'Dry deposition velocity of toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=221,parameterNumber=100 'Dry deposition velocity of xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=221,parameterNumber=101 'Dry deposition velocity of glycolaldehyde'

set_and_check discipline=192,parameterCategory=221,parameterNumber=102 'Dry deposition velocity of cresol'

set_and_check discipline=192,parameterCategory=221,parameterNumber=103 'Dry deposition velocity of acetaldehyde and higher'

set_and_check discipline=192,parameterCategory=221,parameterNumber=104 'Dry deposition velocity of peracetic acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=105 'Dry deposition velocity of ketones'

set_and_check discipline=192,parameterCategory=221,parameterNumber=106 'Dry deposition velocity of hoch2ch2o2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=107 'Dry deposition velocity of glyoxal'

set_and_check discipline=192,parameterCategory=221,parameterNumber=108 'Dry deposition velocity of hoch2ch2o'

set_and_check discipline=192,parameterCategory=221,parameterNumber=109 'Dry deposition velocity of unsaturated dicarbonyls'

set_and_check discipline=192,parameterCategory=221,parameterNumber=110 'Dry deposition velocity of methacrolein'

set_and_check discipline=192,parameterCategory=221,parameterNumber=111 'Dry deposition velocity of unsaturated hydroxy dicarbonyl'

set_and_check discipline=192,parameterCategory=221,parameterNumber=112 'Dry deposition velocity of isopropyldioxidanyl'

set_and_check discipline=192,parameterCategory=221,parameterNumber=113 'Dry deposition velocity of hydroxy ketone'

set_and_check discipline=192,parameterCategory=221,parameterNumber=114 'Dry deposition velocity of isopropyl hydroperoxide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=115 'Dry deposition velocity of c3h6oho2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=116 'Dry deposition velocity of c3h6ohooh'

set_and_check discipline=192,parameterCategory=221,parameterNumber=117 'Dry deposition velocity of higher organic peroxides'

set_and_check discipline=192,parameterCategory=221,parameterNumber=118 'Dry deposition velocity of hydroxyacetone'

set_and_check discipline=192,parameterCategory=221,parameterNumber=119 'Dry deposition velocity of peroxyacetic acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=120 'Dry deposition velocity of ch3coch2o2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=121 'Dry deposition velocity of peroxy radical from c2h6'

set_and_check discipline=192,parameterCategory=221,parameterNumber=122 'Dry deposition velocity of peroxy radical from hc3'

set_and_check discipline=192,parameterCategory=221,parameterNumber=123 'Dry deposition velocity of peroxy radical from hc5'

set_and_check discipline=192,parameterCategory=221,parameterNumber=124 'Dry deposition velocity of lumped alkenes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=125 'Dry deposition velocity of peroxy radical from hc8'

set_and_check discipline=192,parameterCategory=221,parameterNumber=126 'Dry deposition velocity of lumped alkanes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=127 'Dry deposition velocity of peroxy radical from c2h4'

set_and_check discipline=192,parameterCategory=221,parameterNumber=128 'Dry deposition velocity of c4h8o'

set_and_check discipline=192,parameterCategory=221,parameterNumber=129 'Dry deposition velocity of peroxy radical from terminal alkenes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=130 'Dry deposition velocity of c4h9o3'

set_and_check discipline=192,parameterCategory=221,parameterNumber=131 'Dry deposition velocity of peroxy radical from internal alkenes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=132 'Dry deposition velocity of ch3coch(oo)ch3'

set_and_check discipline=192,parameterCategory=221,parameterNumber=133 'Dry deposition velocity of peroxy radical from c5h8'

set_and_check discipline=192,parameterCategory=221,parameterNumber=134 'Dry deposition velocity of ch3coch(ooh)ch3'

set_and_check discipline=192,parameterCategory=221,parameterNumber=135 'Dry deposition velocity of peroxy radical from a-pinene cyclic terpenes'

set_and_check discipline=192,parameterCategory=221,parameterNumber=136 'Dry deposition velocity of ch2=c(ch3)co3'

set_and_check discipline=192,parameterCategory=221,parameterNumber=137 'Dry deposition velocity of peroxy radical from d-limonene cyclic diene'

set_and_check discipline=192,parameterCategory=221,parameterNumber=138 'Dry deposition velocity of methylvinylketone'

set_and_check discipline=192,parameterCategory=221,parameterNumber=139 'Dry deposition velocity of phenoxy radical'

set_and_check discipline=192,parameterCategory=221,parameterNumber=140 'Dry deposition velocity of peroxy radical from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=221,parameterNumber=141 'Dry deposition velocity of ch3c(o)ch(oo)ch2oh'

set_and_check discipline=192,parameterCategory=221,parameterNumber=142 'Dry deposition velocity of peroxy radical from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=221,parameterNumber=143 'Dry deposition velocity of h3c(o)ch(ooh)ch2oh'

set_and_check discipline=192,parameterCategory=221,parameterNumber=144 'Dry deposition velocity of peroxy radical from cresol'

set_and_check discipline=192,parameterCategory=221,parameterNumber=145 'Dry deposition velocity of unsaturated pans'

set_and_check discipline=192,parameterCategory=221,parameterNumber=146 'Dry deposition velocity of unsaturated acyl peroxy radical'

set_and_check discipline=192,parameterCategory=221,parameterNumber=147 'Dry deposition velocity of peroxy radical from ketones'

set_and_check discipline=192,parameterCategory=221,parameterNumber=148 'Dry deposition velocity of c5h11o2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=149 'Dry deposition velocity of no3-alkenes adduct reacting to form carbonitrates'

set_and_check discipline=192,parameterCategory=221,parameterNumber=150 'Dry deposition velocity of c5h11ooh'

set_and_check discipline=192,parameterCategory=221,parameterNumber=151 'Dry deposition velocity of no3-alkenes adduct reacting via decomposition'

set_and_check discipline=192,parameterCategory=221,parameterNumber=152 'Dry deposition velocity of hoch2c(ch3)=chcho'

set_and_check discipline=192,parameterCategory=221,parameterNumber=153 'Dry deposition velocity of c5h6o2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=154 'Dry deposition velocity of trop sulfuric acid'

set_and_check discipline=192,parameterCategory=221,parameterNumber=155 'Dry deposition velocity of oxides'

set_and_check discipline=192,parameterCategory=221,parameterNumber=156 'Dry deposition velocity of ch2chc(ch3)(oo)ch2ono2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=157 'Dry deposition velocity of c3 organic nitrate'

set_and_check discipline=192,parameterCategory=221,parameterNumber=158 'Dry deposition velocity of chlorine oxides'

set_and_check discipline=192,parameterCategory=221,parameterNumber=159 'Dry deposition velocity of bromine oxides'

set_and_check discipline=192,parameterCategory=221,parameterNumber=160 'Dry deposition velocity of hoch2c(ooh)(ch3)chchoh'

set_and_check discipline=192,parameterCategory=221,parameterNumber=161 'Dry deposition velocity of hoch2c(ooh)(ch3)ch=ch2'

set_and_check discipline=192,parameterCategory=221,parameterNumber=162 'Dry deposition velocity of lumped aromatics'

set_and_check discipline=192,parameterCategory=221,parameterNumber=163 'Dry deposition velocity of dimethyl sulfoxyde'

set_and_check discipline=192,parameterCategory=221,parameterNumber=164 'Dry deposition velocity of c7h9o5'

set_and_check discipline=192,parameterCategory=221,parameterNumber=165 'Dry deposition velocity of c7h10o5'

set_and_check discipline=192,parameterCategory=221,parameterNumber=166 'Dry deposition velocity of hydrogensulfide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=167 'Dry deposition velocity of c7h10o6'

set_and_check discipline=192,parameterCategory=221,parameterNumber=168 'Dry deposition velocity of all nitrogen oxides'

set_and_check discipline=192,parameterCategory=221,parameterNumber=169 'Dry deposition velocity of chlorine family'

set_and_check discipline=192,parameterCategory=221,parameterNumber=170 'Dry deposition velocity of c10h16(oh)(oo)'

set_and_check discipline=192,parameterCategory=221,parameterNumber=171 'Dry deposition velocity of bromine family'

set_and_check discipline=192,parameterCategory=221,parameterNumber=172 'Dry deposition velocity of c10h18o3'

set_and_check discipline=192,parameterCategory=221,parameterNumber=173 'Dry deposition velocity of nitrogen atom'

set_and_check discipline=192,parameterCategory=221,parameterNumber=174 'Dry deposition velocity of chlorine monoxide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=175 'Dry deposition velocity of chlorine atom'

set_and_check discipline=192,parameterCategory=221,parameterNumber=176 'Dry deposition velocity of bromine monoxide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=177 'Dry deposition velocity of hydrogen atom'

set_and_check discipline=192,parameterCategory=221,parameterNumber=178 'Dry deposition velocity of methyl group'

set_and_check discipline=192,parameterCategory=221,parameterNumber=179 'Dry deposition velocity of aromatic-ho from toluene and less reactive aromatics'

set_and_check discipline=192,parameterCategory=221,parameterNumber=180 'Dry deposition velocity of aromatic-ho from xylene and more reactive aromatics'

set_and_check discipline=192,parameterCategory=221,parameterNumber=181 'Dry deposition velocity of ammonium nitrate'

set_and_check discipline=192,parameterCategory=221,parameterNumber=182 'Dry deposition velocity of aromatic-ho from csl'

set_and_check discipline=192,parameterCategory=221,parameterNumber=183 'Dry deposition velocity of secondary organic aerosol type 1'

set_and_check discipline=192,parameterCategory=221,parameterNumber=184 'Dry deposition velocity of secondary organic aerosol type 2a'

set_and_check discipline=192,parameterCategory=221,parameterNumber=185 'Dry deposition velocity of secondary organic aerosol type 2b'

set_and_check discipline=192,parameterCategory=221,parameterNumber=186 'Dry deposition velocity of condensable gas type 1'

set_and_check discipline=192,parameterCategory=221,parameterNumber=187 'Dry deposition velocity of condensable gas type 2a'

set_and_check discipline=192,parameterCategory=221,parameterNumber=188 'Dry deposition velocity of condensable gas type 2b'

set_and_check discipline=192,parameterCategory=221,parameterNumber=189 'Dry deposition velocity of sulfur trioxide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=190 'Dry deposition velocity of carbonyl sulfide'

set_and_check discipline=192,parameterCategory=221,parameterNumber=191 'Dry deposition velocity of bromine atom'

set_and_check discipline=192,parameterCategory=221,parameterNumber=192 'Dry deposition velocity of bromine'

set_and_check discipline=192,parameterCategory=221,parameterNumber=193 'Dry deposition velocity of bromine monochloride'

set_and_check discipline=192,parameterCategory=221,parameterNumber=194 'Dry deposition velocity of bromine nitrate'

set_and_check discipline=192,parameterCategory=221,parameterNumber=195 'Dry deposition velocity of dibromomethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=196 'Dry deposition velocity of methoxy radical'

set_and_check discipline=192,parameterCategory=221,parameterNumber=197 'Dry deposition velocity of tribromomethane'

set_and_check discipline=192,parameterCategory=221,parameterNumber=198 'Dry deposition velocity of asymmetric chlorine dioxide radical'

set_and_check discipline=192,parameterCategory=221,parameterNumber=199 'Dry deposition velocity of hydrogen'

set_and_check discipline=192,parameterCategory=221,parameterNumber=200 'Dry deposition velocity of hydrogen chloride'

set_and_check discipline=192,parameterCategory=221,parameterNumber=201 'Dry deposition velocity of formyl radical'

set_and_check discipline=192,parameterCategory=221,parameterNumber=202 'Dry deposition velocity of hydrogen fluoride'

set_and_check discipline=192,parameterCategory=221,parameterNumber=203 'Dry deposition velocity of oxygen atom'

set_and_check discipline=192,parameterCategory=221,parameterNumber=204 'Dry deposition velocity of excited oxygen atom'

set_and_check discipline=192,parameterCategory=221,parameterNumber=205 'Dry deposition velocity of ground state oxygen atom'

set_and_check discipline=192,parameterCategory=221,parameterNumber=206 'Dry deposition velocity of stratospheric aerosol'

set_and_check discipline=192,parameterCategory=228,parameterNumber=25 'Horizontal visibility'

set_and_check discipline=192,parameterCategory=228,parameterNumber=40 'Soil wetness index in layer 1'

set_and_check discipline=192,parameterCategory=228,parameterNumber=41 'Soil wetness index in layer 2'

set_and_check discipline=192,parameterCategory=228,parameterNumber=42 'Soil wetness index in layer 3'

set_and_check discipline=192,parameterCategory=228,parameterNumber=43 'Soil wetness index in layer 4'

set_and_check discipline=192,parameterCategory=228,parameterNumber=91 'Canopy cover fraction'

set_and_check discipline=192,parameterCategory=228,parameterNumber=92 'Soil texture fraction'

set_and_check discipline=192,parameterCategory=228,parameterNumber=93 'Volumetric soil moisture'

set_and_check discipline=192,parameterCategory=228,parameterNumber=100 'Evaporation from the top of canopy'

set_and_check discipline=192,parameterCategory=228,parameterNumber=101 'Evaporation from bare soil'

set_and_check discipline=192,parameterCategory=228,parameterNumber=102 'Evaporation from open water surfaces excluding oceans'

set_and_check discipline=192,parameterCategory=228,parameterNumber=103 'Evaporation from vegetation transpiration'

set_and_check discipline=192,parameterCategory=228,parameterNumber=248 'Surface short wave-effective total cloudiness'

set_and_check discipline=192,parameterCategory=228,parameterNumber=250 'Irrigation fraction'

set_and_check discipline=192,parameterCategory=228,parameterNumber=252 'Irrigation'

set_and_check discipline=192,parameterCategory=228,parameterNumber=255 'Surface long wave-effective total cloudiness'

set_and_check discipline=192,parameterCategory=129,parameterNumber=1 'Stream function gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=2 'Velocity potential gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=3 'Potential temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=4 'Equivalent potential temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=5 'Saturated equivalent potential temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=11 'U component of divergent wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=12 'V component of divergent wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=13 'U component of rotational wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=14 'V component of rotational wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=21 'Unbalanced component of temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=22 'Unbalanced component of logarithm of surface pressure gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=23 'Unbalanced component of divergence gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=24 'Reserved for future unbalanced components'

set_and_check discipline=192,parameterCategory=129,parameterNumber=25 'Reserved for future unbalanced components'

set_and_check discipline=192,parameterCategory=129,parameterNumber=26 'Lake cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=27 'Low vegetation cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=28 'High vegetation cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=29 'Type of low vegetation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=30 'Type of high vegetation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=31 'Sea-ice cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=32 'Snow albedo gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=33 'Snow density gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=34 'Sea surface temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=35 'Ice surface temperature layer 1 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=36 'Ice surface temperature layer 2 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=37 'Ice surface temperature layer 3 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=38 'Ice surface temperature layer 4 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=39 'Volumetric soil water layer 1 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=40 'Volumetric soil water layer 2 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=41 'Volumetric soil water layer 3 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=42 'Volumetric soil water layer 4 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=43 'Soil type gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=44 'Snow evaporation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=45 'Snowmelt gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=46 'Solar duration gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=47 'Direct solar radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=48 'Magnitude of turbulent surface stress gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=49 '10 metre wind gust gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=50 'Large-scale precipitation fraction gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=51 'Maximum 2 metre temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=52 'Minimum 2 metre temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=53 'Montgomery potential gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=54 'Pressure gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=57 'Downward UV radiation at the surface gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=58 'Photosynthetically active radiation at the surface gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=59 'Convective available potential energy gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=60 'Potential vorticity gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=61 'Total precipitation from observations gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=62 'Observation count gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=63 'Start time for skin temperature difference'

set_and_check discipline=192,parameterCategory=129,parameterNumber=64 'Finish time for skin temperature difference'

set_and_check discipline=192,parameterCategory=129,parameterNumber=65 'Skin temperature difference'

set_and_check discipline=192,parameterCategory=129,parameterNumber=66 'Leaf area index, low vegetation'

set_and_check discipline=192,parameterCategory=129,parameterNumber=67 'Leaf area index, high vegetation'

set_and_check discipline=192,parameterCategory=129,parameterNumber=70 'Biome cover, low vegetation'

set_and_check discipline=192,parameterCategory=129,parameterNumber=71 'Biome cover, high vegetation'

set_and_check discipline=192,parameterCategory=129,parameterNumber=78 'Total column liquid water'

set_and_check discipline=192,parameterCategory=129,parameterNumber=79 'Total column ice water'

set_and_check discipline=192,parameterCategory=129,parameterNumber=121 'Maximum temperature at 2 metres gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=122 'Minimum temperature at 2 metres gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=123 '10 metre wind gust in the last 6 hours gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=125 'Vertically integrated total energy'

set_and_check discipline=192,parameterCategory=129,parameterNumber=126 'Generic parameter for sensitive area prediction'

set_and_check discipline=192,parameterCategory=129,parameterNumber=127 'Atmospheric tide gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=128 'Budget values gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=129 'Geopotential gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=130 'Temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=131 'U component of wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=132 'V component of wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=133 'Specific humidity gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=134 'Surface pressure gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=135 'vertical velocity (pressure) gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=136 'Total column water gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=137 'Total column water vapour gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=138 'Vorticity (relative) gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=139 'Soil temperature level 1 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=140 'Soil wetness level 1 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=141 'Snow depth gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=142 'Stratiform precipitation (Large-scale precipitation) gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=143 'Convective precipitation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=144 'Snowfall (convective + stratiform) gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=145 'Boundary layer dissipation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=146 'Surface sensible heat flux gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=147 'Surface latent heat flux gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=148 'Charnock gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=149 'Surface net radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=150 'Top net radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=151 'Mean sea level pressure gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=152 'Logarithm of surface pressure gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=153 'Short-wave heating rate gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=154 'Long-wave heating rate gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=155 'Divergence gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=156 'Height gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=157 'Relative humidity gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=158 'Tendency of surface pressure gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=159 'Boundary layer height gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=160 'Standard deviation of orography gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=161 'Anisotropy of sub-gridscale orography gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=162 'Angle of sub-gridscale orography gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=163 'Slope of sub-gridscale orography gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=164 'Total cloud cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=165 '10 metre U wind component gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=166 '10 metre V wind component gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=167 '2 metre temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=168 '2 metre dewpoint temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=169 'Surface solar radiation downwards gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=170 'Soil temperature level 2 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=171 'Soil wetness level 2 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=172 'Land-sea mask gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=173 'Surface roughness gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=174 'Albedo gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=175 'Surface thermal radiation downwards gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=176 'Surface net solar radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=177 'Surface net thermal radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=178 'Top net solar radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=179 'Top net thermal radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=180 'East-West surface stress gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=181 'North-South surface stress gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=182 'Evaporation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=183 'Soil temperature level 3 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=184 'Soil wetness level 3 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=185 'Convective cloud cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=186 'Low cloud cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=187 'Medium cloud cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=188 'High cloud cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=189 'Sunshine duration gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=190 'East-West component of sub-gridscale orographic variance gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=191 'North-South component of sub-gridscale orographic variance gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=192 'North-West/South-East component of sub-gridscale orographic variance gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=193 'North-East/South-West component of sub-gridscale orographic variance gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=194 'Brightness temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=195 'Longitudinal component of gravity wave stress gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=196 'Meridional component of gravity wave stress gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=197 'Gravity wave dissipation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=198 'Skin reservoir content gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=199 'Vegetation fraction gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=200 'Variance of sub-gridscale orography gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=201 'Maximum temperature at 2 metres since previous post-processing gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=202 'Minimum temperature at 2 metres since previous post-processing gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=203 'Ozone mass mixing ratio gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=204 'Precipitation analysis weights gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=205 'Runoff gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=206 'Total column ozone gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=207 '10 metre wind speed gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=208 'Top net solar radiation, clear sky gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=209 'Top net thermal radiation, clear sky gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=210 'Surface net solar radiation, clear sky gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=211 'Surface net thermal radiation, clear sky gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=212 'TOA incident solar radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=214 'Diabatic heating by radiation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=215 'Diabatic heating by vertical diffusion gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=216 'Diabatic heating by cumulus convection gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=217 'Diabatic heating large-scale condensation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=218 'Vertical diffusion of zonal wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=219 'Vertical diffusion of meridional wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=220 'East-West gravity wave drag tendency gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=221 'North-South gravity wave drag tendency gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=222 'Convective tendency of zonal wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=223 'Convective tendency of meridional wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=224 'Vertical diffusion of humidity gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=225 'Humidity tendency by cumulus convection gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=226 'Humidity tendency by large-scale condensation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=227 'Change from removal of negative humidity gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=228 'Total precipitation gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=229 'Instantaneous X surface stress gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=230 'Instantaneous Y surface stress gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=231 'Instantaneous surface heat flux gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=232 'Instantaneous moisture flux gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=233 'Apparent surface humidity gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=234 'Logarithm of surface roughness length for heat gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=235 'Skin temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=236 'Soil temperature level 4 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=237 'Soil wetness level 4 gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=238 'Temperature of snow layer gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=239 'Convective snowfall gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=240 'Large scale snowfall gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=241 'Accumulated cloud fraction tendency gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=242 'Accumulated liquid water tendency gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=243 'Forecast albedo gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=244 'Forecast surface roughness gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=245 'Forecast logarithm of surface roughness for heat gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=246 'Specific cloud liquid water content gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=247 'Specific cloud ice water content gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=248 'Cloud cover gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=249 'Accumulated ice water tendency gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=250 'Ice age gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=251 'Adiabatic tendency of temperature gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=252 'Adiabatic tendency of humidity gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=253 'Adiabatic tendency of zonal wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=254 'Adiabatic tendency of meridional wind gradient'

set_and_check discipline=192,parameterCategory=129,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=130,parameterNumber=208 'Top solar radiation upward'

set_and_check discipline=192,parameterCategory=130,parameterNumber=209 'Top thermal radiation upward'

set_and_check discipline=192,parameterCategory=130,parameterNumber=210 'Top solar radiation upward, clear sky'

set_and_check discipline=192,parameterCategory=130,parameterNumber=211 'Top thermal radiation upward, clear sky'

set_and_check discipline=192,parameterCategory=130,parameterNumber=212 'Cloud liquid water'

set_and_check discipline=192,parameterCategory=130,parameterNumber=213 'Cloud fraction'

set_and_check discipline=192,parameterCategory=130,parameterNumber=214 'Diabatic heating by radiation'

set_and_check discipline=192,parameterCategory=130,parameterNumber=215 'Diabatic heating by vertical diffusion'

set_and_check discipline=192,parameterCategory=130,parameterNumber=216 'Diabatic heating by cumulus convection'

set_and_check discipline=192,parameterCategory=130,parameterNumber=217 'Diabatic heating by large-scale condensation'

set_and_check discipline=192,parameterCategory=130,parameterNumber=218 'Vertical diffusion of zonal wind'

set_and_check discipline=192,parameterCategory=130,parameterNumber=219 'Vertical diffusion of meridional wind'

set_and_check discipline=192,parameterCategory=130,parameterNumber=220 'East-West gravity wave drag'

set_and_check discipline=192,parameterCategory=130,parameterNumber=221 'North-South gravity wave drag'

set_and_check discipline=192,parameterCategory=130,parameterNumber=224 'Vertical diffusion of humidity'

set_and_check discipline=192,parameterCategory=130,parameterNumber=225 'Humidity tendency by cumulus convection'

set_and_check discipline=192,parameterCategory=130,parameterNumber=226 'Humidity tendency by large-scale condensation'

set_and_check discipline=192,parameterCategory=130,parameterNumber=228 'Adiabatic tendency of temperature'

set_and_check discipline=192,parameterCategory=130,parameterNumber=229 'Adiabatic tendency of humidity'

set_and_check discipline=192,parameterCategory=130,parameterNumber=230 'Adiabatic tendency of zonal wind'

set_and_check discipline=192,parameterCategory=130,parameterNumber=231 'Adiabatic tendency of meridional wind'

set_and_check discipline=192,parameterCategory=131,parameterNumber=1 '2m temperature anomaly of at least +2K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=2 '2m temperature anomaly of at least +1K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=3 '2m temperature anomaly of at least 0K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=4 '2m temperature anomaly of at most -1K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=5 '2m temperature anomaly of at most -2K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=6 'Total precipitation anomaly of at least 20 mm'

set_and_check discipline=192,parameterCategory=131,parameterNumber=7 'Total precipitation anomaly of at least 10 mm'

set_and_check discipline=192,parameterCategory=131,parameterNumber=8 'Total precipitation anomaly of at least 0 mm'

set_and_check discipline=192,parameterCategory=131,parameterNumber=9 'Surface temperature anomaly of at least 0K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=10 'Mean sea level pressure anomaly of at least 0 Pa'

set_and_check discipline=192,parameterCategory=131,parameterNumber=15 'Height of 0 degree isotherm probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=16 'Height of snowfall limit probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=17 'Showalter index probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=18 'Whiting index probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=20 'Temperature anomaly less than -2 K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=21 'Temperature anomaly of at least +2 K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=22 'Temperature anomaly less than -8 K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=23 'Temperature anomaly less than -4 K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=24 'Temperature anomaly greater than +4 K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=25 'Temperature anomaly greater than +8 K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=49 '10 metre wind gust probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=59 'Convective available potential energy probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=64 'Total precipitation less than 0.1 mm'

set_and_check discipline=192,parameterCategory=131,parameterNumber=65 'Total precipitation rate less than 1 mm/day'

set_and_check discipline=192,parameterCategory=131,parameterNumber=66 'Total precipitation rate of at least 3 mm/day'

set_and_check discipline=192,parameterCategory=131,parameterNumber=67 'Total precipitation rate of at least 5 mm/day'

set_and_check discipline=192,parameterCategory=131,parameterNumber=68 '10 metre Wind speed of at least 10 m/s'

set_and_check discipline=192,parameterCategory=131,parameterNumber=69 '10 metre Wind speed of at least 15 m/s'

set_and_check discipline=192,parameterCategory=131,parameterNumber=73 '2 metre temperature less than 273.15 K'

set_and_check discipline=192,parameterCategory=131,parameterNumber=78 'Mean wave period of at least 8 s'

set_and_check discipline=192,parameterCategory=131,parameterNumber=79 'Mean wave period of at least 10 s'

set_and_check discipline=192,parameterCategory=131,parameterNumber=80 'Mean wave period of at least 12 s'

set_and_check discipline=192,parameterCategory=131,parameterNumber=81 'Mean wave period of at least 15 s'

set_and_check discipline=192,parameterCategory=131,parameterNumber=129 'Geopotential probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=130 'Temperature anomaly probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=139 'Soil temperature level 1 probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=144 'Snowfall (convective + stratiform) probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=151 'Mean sea level pressure probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=164 'Total cloud cover probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=165 '10 metre speed probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=167 '2 metre temperature probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=201 'Maximum 2 metre temperature probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=202 'Minimum 2 metre temperature probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=228 'Total precipitation probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=229 'Significant wave height probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=232 'Mean wave period probability'

set_and_check discipline=192,parameterCategory=131,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=133,parameterNumber=1 '2m temperature probability less than -10 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=2 '2m temperature probability less than -5 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=3 '2m temperature probability less than 0 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=4 '2m temperature probability less than 5 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=5 '2m temperature probability less than 10 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=6 '2m temperature probability greater than 25 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=7 '2m temperature probability greater than 30 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=8 '2m temperature probability greater than 35 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=9 '2m temperature probability greater than 40 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=10 '2m temperature probability greater than 45 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=11 'Minimum 2 metre temperature probability less than -10 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=12 'Minimum 2 metre temperature probability less than -5 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=13 'Minimum 2 metre temperature probability less than 0 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=14 'Minimum 2 metre temperature probability less than 5 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=15 'Minimum 2 metre temperature probability less than 10 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=16 'Maximum 2 metre temperature probability greater than 25 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=17 'Maximum 2 metre temperature probability greater than 30 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=18 'Maximum 2 metre temperature probability greater than 35 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=19 'Maximum 2 metre temperature probability greater than 40 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=20 'Maximum 2 metre temperature probability greater than 45 C'

set_and_check discipline=192,parameterCategory=133,parameterNumber=21 '10 metre wind speed probability of at least 10 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=22 '10 metre wind speed probability of at least 15 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=23 '10 metre wind speed probability of at least 20 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=24 '10 metre wind speed probability of at least 35 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=25 '10 metre wind speed probability of at least 50 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=26 '10 metre wind gust probability of at least 20 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=27 '10 metre wind gust probability of at least 35 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=28 '10 metre wind gust probability of at least 50 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=29 '10 metre wind gust probability of at least 75 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=30 '10 metre wind gust probability of at least 100 m/s'

set_and_check discipline=192,parameterCategory=133,parameterNumber=31 'Total precipitation probability of at least 1 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=32 'Total precipitation probability of at least 5 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=33 'Total precipitation probability of at least 10 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=34 'Total precipitation probability of at least 20 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=35 'Total precipitation probability of at least 40 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=36 'Total precipitation probability of at least 60 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=37 'Total precipitation probability of at least 80 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=38 'Total precipitation probability of at least 100 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=39 'Total precipitation probability of at least 150 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=40 'Total precipitation probability of at least 200 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=41 'Total precipitation probability of at least 300 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=42 'Snowfall probability of at least 1 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=43 'Snowfall probability of at least 5 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=44 'Snowfall probability of at least 10 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=45 'Snowfall probability of at least 20 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=46 'Snowfall probability of at least 40 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=47 'Snowfall probability of at least 60 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=48 'Snowfall probability of at least 80 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=49 'Snowfall probability of at least 100 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=50 'Snowfall probability of at least 150 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=51 'Snowfall probability of at least 200 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=52 'Snowfall probability of at least 300 mm'

set_and_check discipline=192,parameterCategory=133,parameterNumber=53 'Total Cloud Cover probability greater than 10%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=54 'Total Cloud Cover probability greater than 20%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=55 'Total Cloud Cover probability greater than 30%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=56 'Total Cloud Cover probability greater than 40%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=57 'Total Cloud Cover probability greater than 50%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=58 'Total Cloud Cover probability greater than 60%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=59 'Total Cloud Cover probability greater than 70%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=60 'Total Cloud Cover probability greater than 80%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=61 'Total Cloud Cover probability greater than 90%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=62 'Total Cloud Cover probability greater than 99%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=63 'High Cloud Cover probability greater than 10%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=64 'High Cloud Cover probability greater than 20%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=65 'High Cloud Cover probability greater than 30%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=66 'High Cloud Cover probability greater than 40%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=67 'High Cloud Cover probability greater than 50%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=68 'High Cloud Cover probability greater than 60%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=69 'High Cloud Cover probability greater than 70%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=70 'High Cloud Cover probability greater than 80%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=71 'High Cloud Cover probability greater than 90%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=72 'High Cloud Cover probability greater than 99%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=73 'Medium Cloud Cover probability greater than 10%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=74 'Medium Cloud Cover probability greater than 20%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=75 'Medium Cloud Cover probability greater than 30%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=76 'Medium Cloud Cover probability greater than 40%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=77 'Medium Cloud Cover probability greater than 50%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=78 'Medium Cloud Cover probability greater than 60%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=79 'Medium Cloud Cover probability greater than 70%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=80 'Medium Cloud Cover probability greater than 80%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=81 'Medium Cloud Cover probability greater than 90%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=82 'Medium Cloud Cover probability greater than 99%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=83 'Low Cloud Cover probability greater than 10%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=84 'Low Cloud Cover probability greater than 20%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=85 'Low Cloud Cover probability greater than 30%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=86 'Low Cloud Cover probability greater than 40%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=87 'Low Cloud Cover probability greater than 50%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=88 'Low Cloud Cover probability greater than 60%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=89 'Low Cloud Cover probability greater than 70%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=90 'Low Cloud Cover probability greater than 80%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=91 'Low Cloud Cover probability greater than 90%'

set_and_check discipline=192,parameterCategory=133,parameterNumber=92 'Low Cloud Cover probability greater than 99%'

set_and_check discipline=192,parameterCategory=140,parameterNumber=200 'Maximum of significant wave height'

set_and_check discipline=192,parameterCategory=140,parameterNumber=250 '2D wave spectra (multiple)'

set_and_check discipline=192,parameterCategory=140,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=150,parameterNumber=129 'Ocean potential temperature'

set_and_check discipline=192,parameterCategory=150,parameterNumber=130 'Ocean salinity'

set_and_check discipline=192,parameterCategory=150,parameterNumber=131 'Ocean potential density'

set_and_check discipline=192,parameterCategory=150,parameterNumber=133 'Ocean U wind component'

set_and_check discipline=192,parameterCategory=150,parameterNumber=134 'Ocean V wind component'

set_and_check discipline=192,parameterCategory=150,parameterNumber=135 'Ocean W wind component'

set_and_check discipline=192,parameterCategory=150,parameterNumber=137 'Richardson number'

set_and_check discipline=192,parameterCategory=150,parameterNumber=139 'U*V product'

set_and_check discipline=192,parameterCategory=150,parameterNumber=140 'U*T product'

set_and_check discipline=192,parameterCategory=150,parameterNumber=141 'V*T product'

set_and_check discipline=192,parameterCategory=150,parameterNumber=142 'U*U product'

set_and_check discipline=192,parameterCategory=150,parameterNumber=143 'V*V product'

set_and_check discipline=192,parameterCategory=150,parameterNumber=144 'UV - U~V~'

set_and_check discipline=192,parameterCategory=150,parameterNumber=145 'UT - U~T~'

set_and_check discipline=192,parameterCategory=150,parameterNumber=146 'VT - V~T~'

set_and_check discipline=192,parameterCategory=150,parameterNumber=147 'UU - U~U~'

set_and_check discipline=192,parameterCategory=150,parameterNumber=148 'VV - V~V~'

set_and_check discipline=192,parameterCategory=150,parameterNumber=152 'Sea level'

set_and_check discipline=192,parameterCategory=150,parameterNumber=153 'Barotropic stream function'

set_and_check discipline=192,parameterCategory=150,parameterNumber=154 'Mixed layer depth'

set_and_check discipline=192,parameterCategory=150,parameterNumber=155 'Depth'

set_and_check discipline=192,parameterCategory=150,parameterNumber=168 'U stress'

set_and_check discipline=192,parameterCategory=150,parameterNumber=169 'V stress'

set_and_check discipline=192,parameterCategory=150,parameterNumber=170 'Turbulent kinetic energy input'

set_and_check discipline=192,parameterCategory=150,parameterNumber=171 'Net surface heat flux'

set_and_check discipline=192,parameterCategory=150,parameterNumber=172 'Surface solar radiation'

set_and_check discipline=192,parameterCategory=150,parameterNumber=173 'P-E'

set_and_check discipline=192,parameterCategory=150,parameterNumber=180 'Diagnosed sea surface temperature error'

set_and_check discipline=192,parameterCategory=150,parameterNumber=181 'Heat flux correction'

set_and_check discipline=192,parameterCategory=150,parameterNumber=182 'Observed sea surface temperature'

set_and_check discipline=192,parameterCategory=150,parameterNumber=183 'Observed heat flux'

set_and_check discipline=192,parameterCategory=150,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=151,parameterNumber=128 'In situ Temperature'

set_and_check discipline=192,parameterCategory=151,parameterNumber=134 'Modulus of strain rate tensor'

set_and_check discipline=192,parameterCategory=151,parameterNumber=135 'Vertical viscosity'

set_and_check discipline=192,parameterCategory=151,parameterNumber=136 'Vertical diffusivity'

set_and_check discipline=192,parameterCategory=151,parameterNumber=137 'Bottom level Depth'

set_and_check discipline=192,parameterCategory=151,parameterNumber=139 'Richardson number'

set_and_check discipline=192,parameterCategory=151,parameterNumber=140 'UV product'

set_and_check discipline=192,parameterCategory=151,parameterNumber=141 'UT product'

set_and_check discipline=192,parameterCategory=151,parameterNumber=142 'VT product'

set_and_check discipline=192,parameterCategory=151,parameterNumber=143 'UU product'

set_and_check discipline=192,parameterCategory=151,parameterNumber=144 'VV product'

set_and_check discipline=192,parameterCategory=151,parameterNumber=146 'Sea level previous timestep'

set_and_check discipline=192,parameterCategory=151,parameterNumber=147 'Ocean barotropic stream function'

set_and_check discipline=192,parameterCategory=151,parameterNumber=148 'Mixed layer depth'

set_and_check discipline=192,parameterCategory=151,parameterNumber=150 'Steric height'

set_and_check discipline=192,parameterCategory=151,parameterNumber=151 'Curl of Wind Stress'

set_and_check discipline=192,parameterCategory=151,parameterNumber=152 'Divergence of wind stress'

set_and_check discipline=192,parameterCategory=151,parameterNumber=155 'Turbulent kinetic energy input'

set_and_check discipline=192,parameterCategory=151,parameterNumber=156 'Net surface heat flux'

set_and_check discipline=192,parameterCategory=151,parameterNumber=157 'Absorbed solar radiation'

set_and_check discipline=192,parameterCategory=151,parameterNumber=158 'Precipitation - evaporation'

set_and_check discipline=192,parameterCategory=151,parameterNumber=159 'Specified sea surface temperature'

set_and_check discipline=192,parameterCategory=151,parameterNumber=160 'Specified surface heat flux'

set_and_check discipline=192,parameterCategory=151,parameterNumber=161 'Diagnosed sea surface temperature error'

set_and_check discipline=192,parameterCategory=151,parameterNumber=162 'Heat flux correction'

set_and_check discipline=192,parameterCategory=151,parameterNumber=164 'Average potential temperature in the upper 300m'

set_and_check discipline=192,parameterCategory=151,parameterNumber=165 'Vertically integrated zonal velocity (previous time step)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=166 'Vertically Integrated meridional velocity (previous time step)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=167 'Vertically integrated zonal volume transport'

set_and_check discipline=192,parameterCategory=151,parameterNumber=168 'Vertically integrated meridional volume transport'

set_and_check discipline=192,parameterCategory=151,parameterNumber=169 'Vertically integrated zonal heat transport'

set_and_check discipline=192,parameterCategory=151,parameterNumber=170 'Vertically integrated meridional heat transport'

set_and_check discipline=192,parameterCategory=151,parameterNumber=176 'Layer Thickness at scalar points'

set_and_check discipline=192,parameterCategory=151,parameterNumber=177 'Layer Thickness at vector points'

set_and_check discipline=192,parameterCategory=151,parameterNumber=178 'Potential temperature increment'

set_and_check discipline=192,parameterCategory=151,parameterNumber=179 'Potential temperature analysis error'

set_and_check discipline=192,parameterCategory=151,parameterNumber=180 'Background potential temperature'

set_and_check discipline=192,parameterCategory=151,parameterNumber=181 'Analysed potential temperature'

set_and_check discipline=192,parameterCategory=151,parameterNumber=182 'Potential temperature background error'

set_and_check discipline=192,parameterCategory=151,parameterNumber=183 'Analysed salinity'

set_and_check discipline=192,parameterCategory=151,parameterNumber=184 'Salinity increment'

set_and_check discipline=192,parameterCategory=151,parameterNumber=185 'Estimated Bias in Temperature'

set_and_check discipline=192,parameterCategory=151,parameterNumber=186 'Estimated Bias in Salinity'

set_and_check discipline=192,parameterCategory=151,parameterNumber=187 'Zonal Velocity increment (from balance operator)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=188 'Meridional Velocity increment (from balance operator)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=190 'Salinity increment (from salinity data)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=191 'Salinity analysis error'

set_and_check discipline=192,parameterCategory=151,parameterNumber=192 'Background Salinity'

set_and_check discipline=192,parameterCategory=151,parameterNumber=194 'Salinity background error'

set_and_check discipline=192,parameterCategory=151,parameterNumber=199 'Estimated temperature bias from assimilation'

set_and_check discipline=192,parameterCategory=151,parameterNumber=200 'Estimated salinity bias from assimilation'

set_and_check discipline=192,parameterCategory=151,parameterNumber=201 'Temperature increment from relaxation term'

set_and_check discipline=192,parameterCategory=151,parameterNumber=202 'Salinity increment from relaxation term'

set_and_check discipline=192,parameterCategory=151,parameterNumber=203 'Bias in the zonal pressure gradient (applied)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=204 'Bias in the meridional pressure gradient (applied)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=205 'Estimated temperature bias from relaxation'

set_and_check discipline=192,parameterCategory=151,parameterNumber=206 'Estimated salinity bias from relaxation'

set_and_check discipline=192,parameterCategory=151,parameterNumber=207 'First guess bias in temperature'

set_and_check discipline=192,parameterCategory=151,parameterNumber=208 'First guess bias in salinity'

set_and_check discipline=192,parameterCategory=151,parameterNumber=209 'Applied bias in pressure'

set_and_check discipline=192,parameterCategory=151,parameterNumber=210 'FG bias in pressure'

set_and_check discipline=192,parameterCategory=151,parameterNumber=211 'Bias in temperature(applied)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=212 'Bias in salinity (applied)'

set_and_check discipline=192,parameterCategory=151,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=160,parameterNumber=49 '10 metre wind gust during averaging time'

set_and_check discipline=192,parameterCategory=160,parameterNumber=135 'vertical velocity (pressure)'

set_and_check discipline=192,parameterCategory=160,parameterNumber=137 'Precipitable water content'

set_and_check discipline=192,parameterCategory=160,parameterNumber=140 'Soil wetness level 1'

set_and_check discipline=192,parameterCategory=160,parameterNumber=142 'Large-scale precipitation'

set_and_check discipline=192,parameterCategory=160,parameterNumber=143 'Convective precipitation'

set_and_check discipline=192,parameterCategory=160,parameterNumber=144 'Snowfall'

set_and_check discipline=192,parameterCategory=160,parameterNumber=156 'Height'

set_and_check discipline=192,parameterCategory=160,parameterNumber=157 'Relative humidity'

set_and_check discipline=192,parameterCategory=160,parameterNumber=171 'Soil wetness level 2'

set_and_check discipline=192,parameterCategory=160,parameterNumber=180 'East-West surface stress'

set_and_check discipline=192,parameterCategory=160,parameterNumber=181 'North-South surface stress'

set_and_check discipline=192,parameterCategory=160,parameterNumber=182 'Evaporation'

set_and_check discipline=192,parameterCategory=160,parameterNumber=184 'Soil wetness level 3'

set_and_check discipline=192,parameterCategory=160,parameterNumber=199 'Percentage of vegetation'

set_and_check discipline=192,parameterCategory=160,parameterNumber=205 'Runoff'

set_and_check discipline=192,parameterCategory=160,parameterNumber=207 'Covariance of temperature and geopotential'

set_and_check discipline=192,parameterCategory=160,parameterNumber=209 'Covariance of specific humidity and geopotential'

set_and_check discipline=192,parameterCategory=160,parameterNumber=210 'Covariance of specific humidity and temperature'

set_and_check discipline=192,parameterCategory=160,parameterNumber=212 'Covariance of U component and geopotential'

set_and_check discipline=192,parameterCategory=160,parameterNumber=213 'Covariance of U component and temperature'

set_and_check discipline=192,parameterCategory=160,parameterNumber=214 'Covariance of U component and specific humidity'

set_and_check discipline=192,parameterCategory=160,parameterNumber=216 'Covariance of V component and geopotential'

set_and_check discipline=192,parameterCategory=160,parameterNumber=217 'Covariance of V component and temperature'

set_and_check discipline=192,parameterCategory=160,parameterNumber=218 'Covariance of V component and specific humidity'

set_and_check discipline=192,parameterCategory=160,parameterNumber=219 'Covariance of V component and U component'

set_and_check discipline=192,parameterCategory=160,parameterNumber=221 'Covariance of W component and geopotential'

set_and_check discipline=192,parameterCategory=160,parameterNumber=222 'Covariance of W component and temperature'

set_and_check discipline=192,parameterCategory=160,parameterNumber=223 'Covariance of W component and specific humidity'

set_and_check discipline=192,parameterCategory=160,parameterNumber=224 'Covariance of W component and U component'

set_and_check discipline=192,parameterCategory=160,parameterNumber=225 'Covariance of W component and V component'

set_and_check discipline=192,parameterCategory=160,parameterNumber=231 'Instantaneous surface heat flux'

set_and_check discipline=192,parameterCategory=160,parameterNumber=239 'Convective snowfall'

set_and_check discipline=192,parameterCategory=160,parameterNumber=240 'Large scale snowfall'

set_and_check discipline=192,parameterCategory=160,parameterNumber=241 'Cloud liquid water content'

set_and_check discipline=192,parameterCategory=160,parameterNumber=242 'Cloud cover'

set_and_check discipline=192,parameterCategory=160,parameterNumber=243 'Forecast albedo'

set_and_check discipline=192,parameterCategory=160,parameterNumber=246 '10 metre wind speed'

set_and_check discipline=192,parameterCategory=160,parameterNumber=247 'Momentum flux'

set_and_check discipline=192,parameterCategory=160,parameterNumber=249 'Gravity wave dissipation flux'

set_and_check discipline=192,parameterCategory=160,parameterNumber=254 'Heaviside beta function'

set_and_check discipline=192,parameterCategory=162,parameterNumber=216 'Covariance of v component/geopotential'

set_and_check discipline=192,parameterCategory=162,parameterNumber=217 'Covariance of v component/temperature'

set_and_check discipline=192,parameterCategory=162,parameterNumber=218 'Covariance of v component/specific humidity'

set_and_check discipline=192,parameterCategory=162,parameterNumber=219 'Covariance of v component/u component'

set_and_check discipline=192,parameterCategory=162,parameterNumber=220 'Variance of v component'

set_and_check discipline=192,parameterCategory=162,parameterNumber=221 'Covariance of omega/geopotential'

set_and_check discipline=192,parameterCategory=162,parameterNumber=222 'Covariance of omega/temperature'

set_and_check discipline=192,parameterCategory=162,parameterNumber=223 'Covariance of omega/specific humidity'

set_and_check discipline=192,parameterCategory=162,parameterNumber=224 'Covariance of omega/u component'

set_and_check discipline=192,parameterCategory=162,parameterNumber=225 'Covariance of omega/v component'

set_and_check discipline=192,parameterCategory=162,parameterNumber=226 'Variance of omega'

set_and_check discipline=192,parameterCategory=162,parameterNumber=227 'Variance of surface pressure'

set_and_check discipline=192,parameterCategory=162,parameterNumber=229 'Variance of relative humidity'

set_and_check discipline=192,parameterCategory=162,parameterNumber=230 'Covariance of u component/ozone'

set_and_check discipline=192,parameterCategory=162,parameterNumber=231 'Covariance of v component/ozone'

set_and_check discipline=192,parameterCategory=162,parameterNumber=232 'Covariance of omega/ozone'

set_and_check discipline=192,parameterCategory=162,parameterNumber=233 'Variance of ozone'

set_and_check discipline=192,parameterCategory=162,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=170,parameterNumber=149 'Total soil moisture'

set_and_check discipline=192,parameterCategory=170,parameterNumber=171 'Soil wetness level 2'

set_and_check discipline=192,parameterCategory=170,parameterNumber=179 'Top net thermal radiation'

set_and_check discipline=192,parameterCategory=171,parameterNumber=1 'Stream function anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=2 'Velocity potential anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=3 'Potential temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=4 'Equivalent potential temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=5 'Saturated equivalent potential temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=11 'U component of divergent wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=12 'V component of divergent wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=13 'U component of rotational wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=14 'V component of rotational wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=21 'Unbalanced component of temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=22 'Unbalanced component of logarithm of surface pressure anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=23 'Unbalanced component of divergence anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=26 'Lake cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=27 'Low vegetation cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=28 'High vegetation cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=29 'Type of low vegetation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=30 'Type of high vegetation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=31 'Sea-ice cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=32 'Snow albedo anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=33 'Snow density anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=34 'Sea surface temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=35 'Ice surface temperature anomaly layer 1'

set_and_check discipline=192,parameterCategory=171,parameterNumber=36 'Ice surface temperature anomaly layer 2'

set_and_check discipline=192,parameterCategory=171,parameterNumber=37 'Ice surface temperature anomaly layer 3'

set_and_check discipline=192,parameterCategory=171,parameterNumber=38 'Ice surface temperature anomaly layer 4'

set_and_check discipline=192,parameterCategory=171,parameterNumber=39 'Volumetric soil water anomaly layer 1'

set_and_check discipline=192,parameterCategory=171,parameterNumber=40 'Volumetric soil water anomaly layer 2'

set_and_check discipline=192,parameterCategory=171,parameterNumber=41 'Volumetric soil water anomaly layer 3'

set_and_check discipline=192,parameterCategory=171,parameterNumber=42 'Volumetric soil water anomaly layer 4'

set_and_check discipline=192,parameterCategory=171,parameterNumber=43 'Soil type anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=44 'Snow evaporation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=45 'Snowmelt anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=46 'Solar duration anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=47 'Direct solar radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=48 'Magnitude of turbulent surface stress anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=49 '10 metre wind gust anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=50 'Large-scale precipitation fraction anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=51 'Maximum 2 metre temperature in the last 24 hours anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=52 'Minimum 2 metre temperature in the last 24 hours anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=53 'Montgomery potential anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=54 'Pressure anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=55 'Mean 2 metre temperature in the last 24 hours anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=56 'Mean 2 metre dewpoint temperature in the last 24 hours anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=57 'Downward UV radiation at the surface anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=58 'Photosynthetically active radiation at the surface anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=59 'Convective available potential energy anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=60 'Potential vorticity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=61 'Total precipitation from observations anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=62 'Observation count anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=63 'Start time for skin temperature difference anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=64 'Finish time for skin temperature difference anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=65 'Skin temperature difference anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=78 'Total column liquid water anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=79 'Total column ice water anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=125 'Vertically integrated total energy anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=126 'Generic parameter for sensitive area prediction'

set_and_check discipline=192,parameterCategory=171,parameterNumber=127 'Atmospheric tide anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=128 'Budget values anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=129 'Geopotential anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=130 'Temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=131 'U component of wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=132 'V component of wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=133 'Specific humidity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=134 'Surface pressure anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=135 'Vertical velocity (pressure) anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=136 'Total column water anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=137 'Total column water vapour anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=138 'Relative vorticity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=139 'Soil temperature anomaly level 1'

set_and_check discipline=192,parameterCategory=171,parameterNumber=140 'Soil wetness anomaly level 1'

set_and_check discipline=192,parameterCategory=171,parameterNumber=141 'Snow depth anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=142 'Stratiform precipitation (Large-scale precipitation) anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=143 'Convective precipitation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=144 'Snowfall (convective + stratiform) anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=145 'Boundary layer dissipation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=146 'Surface sensible heat flux anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=147 'Surface latent heat flux anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=148 'Charnock anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=149 'Surface net radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=150 'Top net radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=151 'Mean sea level pressure anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=152 'Logarithm of surface pressure anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=153 'Short-wave heating rate anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=154 'Long-wave heating rate anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=155 'Relative divergence anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=156 'Height anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=157 'Relative humidity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=158 'Tendency of surface pressure anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=159 'Boundary layer height anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=160 'Standard deviation of orography anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=161 'Anisotropy of sub-gridscale orography anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=162 'Angle of sub-gridscale orography anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=163 'Slope of sub-gridscale orography anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=164 'Total cloud cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=165 '10 metre U wind component anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=166 '10 metre V wind component anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=167 '2 metre temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=168 '2 metre dewpoint temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=169 'Surface solar radiation downwards anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=170 'Soil temperature anomaly level 2'

set_and_check discipline=192,parameterCategory=171,parameterNumber=171 'Soil wetness anomaly level 2'

set_and_check discipline=192,parameterCategory=171,parameterNumber=173 'Surface roughness anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=174 'Albedo anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=175 'Surface thermal radiation downwards anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=176 'Surface net solar radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=177 'Surface net thermal radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=178 'Top net solar radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=179 'Top net thermal radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=180 'East-West surface stress anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=181 'North-South surface stress anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=182 'Evaporation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=183 'Soil temperature anomaly level 3'

set_and_check discipline=192,parameterCategory=171,parameterNumber=184 'Soil wetness anomaly level 3'

set_and_check discipline=192,parameterCategory=171,parameterNumber=185 'Convective cloud cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=186 'Low cloud cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=187 'Medium cloud cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=188 'High cloud cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=189 'Sunshine duration anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=190 'East-West component of sub-gridscale orographic variance anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=191 'North-South component of sub-gridscale orographic variance anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=192 'North-West/South-East component of sub-gridscale orographic variance anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=193 'North-East/South-West component of sub-gridscale orographic variance anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=194 'Brightness temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=195 'Longitudinal component of gravity wave stress anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=196 'Meridional component of gravity wave stress anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=197 'Gravity wave dissipation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=198 'Skin reservoir content anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=199 'Vegetation fraction anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=200 'Variance of sub-gridscale orography anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=201 'Maximum temperature at 2 metres anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=202 'Minimum temperature at 2 metres anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=203 'Ozone mass mixing ratio anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=204 'Precipitation analysis weights anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=205 'Runoff anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=206 'Total column ozone anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=207 '10 metre wind speed anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=208 'Top net solar radiation clear sky anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=209 'Top net thermal radiation clear sky anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=210 'Surface net solar radiation clear sky anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=211 'Surface net thermal radiation, clear sky anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=212 'Solar insolation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=214 'Diabatic heating by radiation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=215 'Diabatic heating by vertical diffusion anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=216 'Diabatic heating by cumulus convection anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=217 'Diabatic heating by large-scale condensation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=218 'Vertical diffusion of zonal wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=219 'Vertical diffusion of meridional wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=220 'East-West gravity wave drag tendency anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=221 'North-South gravity wave drag tendency anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=222 'Convective tendency of zonal wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=223 'Convective tendency of meridional wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=224 'Vertical diffusion of humidity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=225 'Humidity tendency by cumulus convection anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=226 'Humidity tendency by large-scale condensation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=227 'Change from removal of negative humidity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=228 'Total precipitation anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=229 'Instantaneous X surface stress anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=230 'Instantaneous Y surface stress anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=231 'Instantaneous surface heat flux anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=232 'Instantaneous moisture flux anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=233 'Apparent surface humidity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=234 'Logarithm of surface roughness length for heat anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=235 'Skin temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=236 'Soil temperature level 4 anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=237 'Soil wetness level 4 anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=238 'Temperature of snow layer anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=239 'Convective snowfall anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=240 'Large scale snowfall anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=241 'Accumulated cloud fraction tendency anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=242 'Accumulated liquid water tendency anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=243 'Forecast albedo anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=244 'Forecast surface roughness anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=245 'Forecast logarithm of surface roughness for heat anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=246 'Cloud liquid water content anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=247 'Cloud ice water content anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=248 'Cloud cover anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=249 'Accumulated ice water tendency anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=250 'Ice age anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=251 'Adiabatic tendency of temperature anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=252 'Adiabatic tendency of humidity anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=253 'Adiabatic tendency of zonal wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=254 'Adiabatic tendency of meridional wind anomaly'

set_and_check discipline=192,parameterCategory=171,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=172,parameterNumber=44 'Time-mean snow evaporation rate'

set_and_check discipline=192,parameterCategory=172,parameterNumber=45 'Time-mean snowmelt rate'

set_and_check discipline=192,parameterCategory=172,parameterNumber=153 'Time-mean short-wave (solar) heating rate'

set_and_check discipline=192,parameterCategory=172,parameterNumber=154 'Time-mean long-wave (thermal) heating rate'

set_and_check discipline=192,parameterCategory=172,parameterNumber=239 'Time-mean convective snowfall rate'

set_and_check discipline=192,parameterCategory=172,parameterNumber=240 'Time-mean large-scale snowfall rate'

set_and_check discipline=192,parameterCategory=172,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=173,parameterNumber=44 'Time-mean snow evaporation anomalous rate of accumulation'

set_and_check discipline=192,parameterCategory=173,parameterNumber=45 'Time-mean snowmelt anomalous rate of accumulation'

set_and_check discipline=192,parameterCategory=173,parameterNumber=48 'Magnitude of turbulent surface stress anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=50 'Large-scale precipitation fraction anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=142 'Stratiform precipitation (Large-scale precipitation) anomalous rate of accumulation'

set_and_check discipline=192,parameterCategory=173,parameterNumber=143 'Mean convective precipitation rate anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=144 'Snowfall (convective + stratiform) anomalous rate of accumulation'

set_and_check discipline=192,parameterCategory=173,parameterNumber=145 'Boundary layer dissipation anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=146 'Time-mean surface sensible heat flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=147 'Time-mean surface latent heat flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=149 'Surface net radiation anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=153 'Short-wave heating rate anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=154 'Long-wave heating rate anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=169 'Time-mean surface short-wave (solar) radiation downward flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=175 'Time-mean surface long-wave (thermal) radiation downward flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=176 'Time-mean surface short-wave (solar) radiation flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=177 'Time-mean surface long-wave (thermal) radiation flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=178 'Time-mean top short-wave (solar) radiation flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=179 'Time-mean top long-wave (thermal) radiation flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=180 'Time-mean east-west surface stress anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=181 'Time-mean north-south surface stress anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=182 'Time-mean evaporation anomalous rate of accumulation'

set_and_check discipline=192,parameterCategory=173,parameterNumber=189 'Time-mean sunshine duration anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=195 'Longitudinal component of gravity wave stress anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=196 'Meridional component of gravity wave stress anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=197 'Gravity wave dissipation anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=205 'Runoff anomalous rate of accumulation'

set_and_check discipline=192,parameterCategory=173,parameterNumber=208 'Top net solar radiation, clear sky anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=209 'Top net thermal radiation, clear sky anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=210 'Surface net solar radiation, clear sky anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=211 'Surface net thermal radiation, clear sky anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=212 'Time-mean solar insolation flux anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=228 'Total precipitation anomalous rate of accumulation'

set_and_check discipline=192,parameterCategory=173,parameterNumber=239 'Convective snowfall anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=240 'Large scale snowfall anomaly'

set_and_check discipline=192,parameterCategory=173,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=174,parameterNumber=6 'Total soil moisture'

set_and_check discipline=192,parameterCategory=174,parameterNumber=31 'Fraction of sea-ice in sea'

set_and_check discipline=192,parameterCategory=174,parameterNumber=34 'Open-sea surface temperature'

set_and_check discipline=192,parameterCategory=174,parameterNumber=39 'Volumetric soil water layer 1'

set_and_check discipline=192,parameterCategory=174,parameterNumber=40 'Volumetric soil water layer 2'

set_and_check discipline=192,parameterCategory=174,parameterNumber=41 'Volumetric soil water layer 3'

set_and_check discipline=192,parameterCategory=174,parameterNumber=42 'Volumetric soil water layer 4'

set_and_check discipline=192,parameterCategory=174,parameterNumber=49 '10 metre wind gust in the last 24 hours'

set_and_check discipline=192,parameterCategory=174,parameterNumber=55 '1.5m temperature - mean in the last 24 hours'

set_and_check discipline=192,parameterCategory=174,parameterNumber=83 'Net primary productivity'

set_and_check discipline=192,parameterCategory=174,parameterNumber=85 '10m U wind over land'

set_and_check discipline=192,parameterCategory=174,parameterNumber=86 '10m V wind over land'

set_and_check discipline=192,parameterCategory=174,parameterNumber=87 '1.5m temperature over land'

set_and_check discipline=192,parameterCategory=174,parameterNumber=88 '1.5m dewpoint temperature over land'

set_and_check discipline=192,parameterCategory=174,parameterNumber=89 'Top incoming solar radiation'

set_and_check discipline=192,parameterCategory=174,parameterNumber=90 'Top outgoing solar radiation'

set_and_check discipline=192,parameterCategory=174,parameterNumber=94 'Mean sea surface temperature'

set_and_check discipline=192,parameterCategory=174,parameterNumber=95 '1.5m specific humidity'

set_and_check discipline=192,parameterCategory=174,parameterNumber=99 'Liquid water potential temperature'

set_and_check discipline=192,parameterCategory=174,parameterNumber=110 'Ocean ice concentration'

set_and_check discipline=192,parameterCategory=174,parameterNumber=111 'Ocean mean ice depth'

set_and_check discipline=192,parameterCategory=174,parameterNumber=139 'Soil temperature layer 1'

set_and_check discipline=192,parameterCategory=174,parameterNumber=164 'Average potential temperature in upper 293.4m'

set_and_check discipline=192,parameterCategory=174,parameterNumber=167 '1.5m temperature'

set_and_check discipline=192,parameterCategory=174,parameterNumber=168 '1.5m dewpoint temperature'

set_and_check discipline=192,parameterCategory=174,parameterNumber=170 'Soil temperature layer 2'

set_and_check discipline=192,parameterCategory=174,parameterNumber=175 'Average salinity in upper 293.4m'

set_and_check discipline=192,parameterCategory=174,parameterNumber=183 'Soil temperature layer 3'

set_and_check discipline=192,parameterCategory=174,parameterNumber=236 'Soil temperature layer 4'

set_and_check discipline=192,parameterCategory=174,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=175,parameterNumber=6 'Total soil moisture'

set_and_check discipline=192,parameterCategory=175,parameterNumber=31 'Fraction of sea-ice in sea'

set_and_check discipline=192,parameterCategory=175,parameterNumber=34 'Open-sea surface temperature'

set_and_check discipline=192,parameterCategory=175,parameterNumber=39 'Volumetric soil water layer 1'

set_and_check discipline=192,parameterCategory=175,parameterNumber=40 'Volumetric soil water layer 2'

set_and_check discipline=192,parameterCategory=175,parameterNumber=41 'Volumetric soil water layer 3'

set_and_check discipline=192,parameterCategory=175,parameterNumber=42 'Volumetric soil water layer 4'

set_and_check discipline=192,parameterCategory=175,parameterNumber=49 '10m wind gust in the last 24 hours'

set_and_check discipline=192,parameterCategory=175,parameterNumber=55 '1.5m temperature - mean in the last 24 hours'

set_and_check discipline=192,parameterCategory=175,parameterNumber=83 'Net primary productivity'

set_and_check discipline=192,parameterCategory=175,parameterNumber=85 '10m U wind over land'

set_and_check discipline=192,parameterCategory=175,parameterNumber=86 '10m V wind over land'

set_and_check discipline=192,parameterCategory=175,parameterNumber=87 '1.5m temperature over land'

set_and_check discipline=192,parameterCategory=175,parameterNumber=88 '1.5m dewpoint temperature over land'

set_and_check discipline=192,parameterCategory=175,parameterNumber=89 'Top incoming solar radiation'

set_and_check discipline=192,parameterCategory=175,parameterNumber=90 'Top outgoing solar radiation'

set_and_check discipline=192,parameterCategory=175,parameterNumber=110 'Ocean ice concentration'

set_and_check discipline=192,parameterCategory=175,parameterNumber=111 'Ocean mean ice depth'

set_and_check discipline=192,parameterCategory=175,parameterNumber=139 'Soil temperature layer 1'

set_and_check discipline=192,parameterCategory=175,parameterNumber=164 'Average potential temperature in upper 293.4m'

set_and_check discipline=192,parameterCategory=175,parameterNumber=167 '1.5m temperature'

set_and_check discipline=192,parameterCategory=175,parameterNumber=168 '1.5m dewpoint temperature'

set_and_check discipline=192,parameterCategory=175,parameterNumber=170 'Soil temperature layer 2'

set_and_check discipline=192,parameterCategory=175,parameterNumber=175 'Average salinity in upper 293.4m'

set_and_check discipline=192,parameterCategory=175,parameterNumber=183 'Soil temperature layer 3'

set_and_check discipline=192,parameterCategory=175,parameterNumber=236 'Soil temperature layer 4'

set_and_check discipline=192,parameterCategory=175,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=180,parameterNumber=149 'Total soil wetness'

set_and_check discipline=192,parameterCategory=180,parameterNumber=176 'Surface net solar radiation'

set_and_check discipline=192,parameterCategory=180,parameterNumber=177 'Surface net thermal radiation'

set_and_check discipline=192,parameterCategory=180,parameterNumber=178 'Top net solar radiation'

set_and_check discipline=192,parameterCategory=180,parameterNumber=179 'Top net thermal radiation'

set_and_check discipline=192,parameterCategory=190,parameterNumber=170 'Field capacity'

set_and_check discipline=192,parameterCategory=190,parameterNumber=171 'Wilting point'

set_and_check discipline=192,parameterCategory=190,parameterNumber=173 'Roughness length'

set_and_check discipline=192,parameterCategory=190,parameterNumber=229 'Total soil moisture'

set_and_check discipline=192,parameterCategory=200,parameterNumber=168 '2 metre dewpoint temperature difference'

set_and_check discipline=192,parameterCategory=201,parameterNumber=1 'downward shortwave radiant flux density'

set_and_check discipline=192,parameterCategory=201,parameterNumber=2 'upward shortwave radiant flux density'

set_and_check discipline=192,parameterCategory=201,parameterNumber=3 'downward longwave radiant flux density'

set_and_check discipline=192,parameterCategory=201,parameterNumber=4 'upward longwave radiant flux density'

set_and_check discipline=192,parameterCategory=201,parameterNumber=5 'downwd photosynthetic active radiant flux density'

set_and_check discipline=192,parameterCategory=201,parameterNumber=6 'net shortwave flux'

set_and_check discipline=192,parameterCategory=201,parameterNumber=7 'net longwave flux'

set_and_check discipline=192,parameterCategory=201,parameterNumber=8 'total net radiative flux density'

set_and_check discipline=192,parameterCategory=201,parameterNumber=9 'downw shortw radiant flux density, cloudfree part'

set_and_check discipline=192,parameterCategory=201,parameterNumber=10 'upw shortw radiant flux density, cloudy part'

set_and_check discipline=192,parameterCategory=201,parameterNumber=11 'downw longw radiant flux density, cloudfree part'

set_and_check discipline=192,parameterCategory=201,parameterNumber=12 'upw longw radiant flux density, cloudy part'

set_and_check discipline=192,parameterCategory=201,parameterNumber=13 'shortwave radiative heating rate'

set_and_check discipline=192,parameterCategory=201,parameterNumber=14 'longwave radiative heating rate'

set_and_check discipline=192,parameterCategory=201,parameterNumber=15 'total radiative heating rate'

set_and_check discipline=192,parameterCategory=201,parameterNumber=16 'soil heat flux, surface'

set_and_check discipline=192,parameterCategory=201,parameterNumber=17 'soil heat flux, bottom of layer'

set_and_check discipline=192,parameterCategory=201,parameterNumber=29 'fractional cloud cover'

set_and_check discipline=192,parameterCategory=201,parameterNumber=30 'cloud cover, grid scale'

set_and_check discipline=192,parameterCategory=201,parameterNumber=31 'specific cloud water content'

set_and_check discipline=192,parameterCategory=201,parameterNumber=32 'cloud water content, grid scale, vert integrated'

set_and_check discipline=192,parameterCategory=201,parameterNumber=33 'specific cloud ice content, grid scale'

set_and_check discipline=192,parameterCategory=201,parameterNumber=34 'cloud ice content, grid scale, vert integrated'

set_and_check discipline=192,parameterCategory=201,parameterNumber=35 'specific rainwater content, grid scale'

set_and_check discipline=192,parameterCategory=201,parameterNumber=36 'specific snow content, grid scale'

set_and_check discipline=192,parameterCategory=201,parameterNumber=37 'specific rainwater content, gs, vert. integrated'

set_and_check discipline=192,parameterCategory=201,parameterNumber=38 'specific snow content, gs, vert. integrated'

set_and_check discipline=192,parameterCategory=201,parameterNumber=41 'total column water'

set_and_check discipline=192,parameterCategory=201,parameterNumber=42 'vert. integral of divergence of tot. water content'

set_and_check discipline=192,parameterCategory=201,parameterNumber=50 'cloud covers CH_CM_CL (000...888)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=51 'cloud cover CH (0..8)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=52 'cloud cover CM (0..8)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=53 'cloud cover CL (0..8)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=54 'total cloud cover (0..8)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=55 'fog (0..8)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=56 'fog'

set_and_check discipline=192,parameterCategory=201,parameterNumber=60 'cloud cover, convective cirrus'

set_and_check discipline=192,parameterCategory=201,parameterNumber=61 'specific cloud water content, convective clouds'

set_and_check discipline=192,parameterCategory=201,parameterNumber=62 'cloud water content, conv clouds, vert integrated'

set_and_check discipline=192,parameterCategory=201,parameterNumber=63 'specific cloud ice content, convective clouds'

set_and_check discipline=192,parameterCategory=201,parameterNumber=64 'cloud ice content, conv clouds, vert integrated'

set_and_check discipline=192,parameterCategory=201,parameterNumber=65 'convective mass flux'

set_and_check discipline=192,parameterCategory=201,parameterNumber=66 'Updraft velocity, convection'

set_and_check discipline=192,parameterCategory=201,parameterNumber=67 'entrainment parameter, convection'

set_and_check discipline=192,parameterCategory=201,parameterNumber=68 'cloud base, convective clouds (above msl)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=69 'cloud top, convective clouds (above msl)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=70 'convective layers (00...77)  (BKE)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=71 'KO-index'

set_and_check discipline=192,parameterCategory=201,parameterNumber=72 'convection base index'

set_and_check discipline=192,parameterCategory=201,parameterNumber=73 'convection top index'

set_and_check discipline=192,parameterCategory=201,parameterNumber=74 'convective temperature tendency'

set_and_check discipline=192,parameterCategory=201,parameterNumber=75 'convective tendency of specific humidity'

set_and_check discipline=192,parameterCategory=201,parameterNumber=76 'convective tendency of total heat'

set_and_check discipline=192,parameterCategory=201,parameterNumber=77 'convective tendency of total water'

set_and_check discipline=192,parameterCategory=201,parameterNumber=78 'convective momentum tendency (X-component)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=79 'convective momentum tendency (Y-component)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=80 'convective vorticity tendency'

set_and_check discipline=192,parameterCategory=201,parameterNumber=81 'convective divergence tendency'

set_and_check discipline=192,parameterCategory=201,parameterNumber=82 'top of dry convection (above msl)'

set_and_check discipline=192,parameterCategory=201,parameterNumber=83 'dry convection top index'

set_and_check discipline=192,parameterCategory=201,parameterNumber=84 'height of 0 degree Celsius isotherm above msl'

set_and_check discipline=192,parameterCategory=201,parameterNumber=85 'height of snow-fall limit'

set_and_check discipline=192,parameterCategory=201,parameterNumber=99 'spec. content of precip. particles'

set_and_check discipline=192,parameterCategory=201,parameterNumber=100 'surface precipitation rate, rain, grid scale'

set_and_check discipline=192,parameterCategory=201,parameterNumber=101 'surface precipitation rate, snow, grid scale'

set_and_check discipline=192,parameterCategory=201,parameterNumber=102 'surface precipitation amount, rain, grid scale'

set_and_check discipline=192,parameterCategory=201,parameterNumber=111 'surface precipitation rate, rain, convective'

set_and_check discipline=192,parameterCategory=201,parameterNumber=112 'surface precipitation rate, snow, convective'

set_and_check discipline=192,parameterCategory=201,parameterNumber=113 'surface precipitation amount, rain, convective'

set_and_check discipline=192,parameterCategory=201,parameterNumber=150 'coefficient of horizontal diffusion'

set_and_check discipline=192,parameterCategory=201,parameterNumber=200 'water content of interception store'

set_and_check discipline=192,parameterCategory=201,parameterNumber=203 'snow temperature'

set_and_check discipline=192,parameterCategory=201,parameterNumber=215 'ice surface temperature'

set_and_check discipline=192,parameterCategory=201,parameterNumber=241 'convective available potential energy'

set_and_check discipline=192,parameterCategory=201,parameterNumber=255 'Indicates a missing value'

set_and_check discipline=192,parameterCategory=210,parameterNumber=1 'Sea Salt Aerosol (0.03 - 0.5 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=2 'Sea Salt Aerosol (0.5 - 5 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=3 'Sea Salt Aerosol (5 - 20 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=4 'Dust Aerosol (0.03 - 0.55 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=5 'Dust Aerosol (0.55 - 0.9 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=6 'Dust Aerosol (0.9 - 20 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=7 'Hydrophilic Organic Matter Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=8 'Hydrophobic Organic Matter Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=9 'Hydrophilic Black Carbon Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=10 'Hydrophobic Black Carbon Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=11 'Sulphate Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=12 'SO2 precursor mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=16 'Aerosol type 1 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=17 'Aerosol type 2 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=18 'Aerosol type 3 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=19 'Aerosol type 4 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=20 'Aerosol type 5 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=21 'Aerosol type 6 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=22 'Aerosol type 7 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=23 'Aerosol type 8 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=24 'Aerosol type 9 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=25 'Aerosol type 10 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=26 'Aerosol type 11 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=27 'Aerosol type 12 source/gain accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=31 'Aerosol type 1 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=32 'Aerosol type 2 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=33 'Aerosol type 3 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=34 'Aerosol type 4 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=35 'Aerosol type 5 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=36 'Aerosol type 6 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=37 'Aerosol type 7 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=38 'Aerosol type 8 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=39 'Aerosol type 9 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=40 'Aerosol type 10 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=41 'Aerosol type 11 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=42 'Aerosol type 12 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=210,parameterNumber=46 'Aerosol precursor mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=47 'Aerosol small mode mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=48 'Aerosol large mode mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=49 'Aerosol precursor optical depth'

set_and_check discipline=192,parameterCategory=210,parameterNumber=50 'Aerosol small mode optical depth'

set_and_check discipline=192,parameterCategory=210,parameterNumber=51 'Aerosol large mode optical depth'

set_and_check discipline=192,parameterCategory=210,parameterNumber=52 'Dust emission potential'

set_and_check discipline=192,parameterCategory=210,parameterNumber=53 'Lifting threshold speed'

set_and_check discipline=192,parameterCategory=210,parameterNumber=54 'Soil clay content'

set_and_check discipline=192,parameterCategory=210,parameterNumber=61 'Carbon dioxide mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=62 'Methane'

set_and_check discipline=192,parameterCategory=210,parameterNumber=63 'Nitrous oxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=64 'CO2 column-mean molar fraction'

set_and_check discipline=192,parameterCategory=210,parameterNumber=65 'CH4 column-mean molar fraction'

set_and_check discipline=192,parameterCategory=210,parameterNumber=66 'Total column Nitrous oxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=67 'Ocean flux of Carbon Dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=68 'Natural biosphere flux of Carbon Dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=69 'Anthropogenic emissions of Carbon Dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=70 'Methane Surface Fluxes'

set_and_check discipline=192,parameterCategory=210,parameterNumber=71 'Methane loss rate due to radical hydroxyl (OH)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=80 'Wildfire flux of Carbon Dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=81 'Wildfire flux of Carbon Monoxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=82 'Wildfire flux of Methane'

set_and_check discipline=192,parameterCategory=210,parameterNumber=83 'Wildfire flux of Non-Methane Hydro-Carbons'

set_and_check discipline=192,parameterCategory=210,parameterNumber=84 'Wildfire flux of Hydrogen'

set_and_check discipline=192,parameterCategory=210,parameterNumber=85 'Wildfire flux of Nitrogen Oxides NOx'

set_and_check discipline=192,parameterCategory=210,parameterNumber=86 'Wildfire flux of Nitrous Oxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=87 'Wildfire flux of Particulate Matter PM2.5'

set_and_check discipline=192,parameterCategory=210,parameterNumber=88 'Wildfire flux of Total Particulate Matter'

set_and_check discipline=192,parameterCategory=210,parameterNumber=89 'Wildfire flux of Total Carbon in Aerosols'

set_and_check discipline=192,parameterCategory=210,parameterNumber=90 'Wildfire flux of Organic Carbon'

set_and_check discipline=192,parameterCategory=210,parameterNumber=91 'Wildfire flux of Black Carbon'

set_and_check discipline=192,parameterCategory=210,parameterNumber=92 'Wildfire overall flux of burnt Carbon'

set_and_check discipline=192,parameterCategory=210,parameterNumber=93 'Wildfire fraction of C4 plants'

set_and_check discipline=192,parameterCategory=210,parameterNumber=94 'Wildfire vegetation map index'

set_and_check discipline=192,parameterCategory=210,parameterNumber=95 'Wildfire Combustion Completeness'

set_and_check discipline=192,parameterCategory=210,parameterNumber=96 'Wildfire Fuel Load: Carbon per unit area'

set_and_check discipline=192,parameterCategory=210,parameterNumber=97 'Wildfire fraction of area observed'

set_and_check discipline=192,parameterCategory=210,parameterNumber=98 'Number of positive FRP pixels per grid cell'

# Old name: 'Wildfire radiative power'
set_and_check discipline=192,parameterCategory=210,parameterNumber=99 'Wildfire radiative power density'

set_and_check discipline=192,parameterCategory=210,parameterNumber=100 'Wildfire combustion rate'

set_and_check discipline=192,parameterCategory=210,parameterNumber=124 'Formaldehyde'

set_and_check discipline=192,parameterCategory=210,parameterNumber=125 'Total column Nitrogen dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=126 'Total column Sulphur dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=127 'Total column Carbon monoxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=128 'Total column Formaldehyde'

set_and_check discipline=192,parameterCategory=210,parameterNumber=129 'Nitrogen Oxides'

set_and_check discipline=192,parameterCategory=210,parameterNumber=130 'Total Column Nitrogen Oxides'

set_and_check discipline=192,parameterCategory=210,parameterNumber=131 'Reactive tracer 1 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=132 'Total column GRG tracer 1'

set_and_check discipline=192,parameterCategory=210,parameterNumber=133 'Reactive tracer 2 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=134 'Total column GRG tracer 2'

set_and_check discipline=192,parameterCategory=210,parameterNumber=135 'Reactive tracer 3 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=136 'Total column GRG tracer 3'

set_and_check discipline=192,parameterCategory=210,parameterNumber=137 'Reactive tracer 4 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=138 'Total column GRG tracer 4'

set_and_check discipline=192,parameterCategory=210,parameterNumber=139 'Reactive tracer 5 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=140 'Total column GRG tracer 5'

set_and_check discipline=192,parameterCategory=210,parameterNumber=141 'Reactive tracer 6 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=142 'Total column GRG tracer 6'

set_and_check discipline=192,parameterCategory=210,parameterNumber=143 'Reactive tracer 7 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=144 'Total column GRG tracer 7'

set_and_check discipline=192,parameterCategory=210,parameterNumber=145 'Reactive tracer 8 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=146 'Total column GRG tracer 8'

set_and_check discipline=192,parameterCategory=210,parameterNumber=147 'Reactive tracer 9 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=148 'Total column GRG tracer 9'

set_and_check discipline=192,parameterCategory=210,parameterNumber=149 'Reactive tracer 10 mass mixing ratio'

set_and_check discipline=192,parameterCategory=210,parameterNumber=150 'Total column GRG tracer 10'

set_and_check discipline=192,parameterCategory=210,parameterNumber=151 'Surface flux Nitrogen oxides'

set_and_check discipline=192,parameterCategory=210,parameterNumber=152 'Surface flux Nitrogen dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=153 'Surface flux Sulphur dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=154 'Surface flux Carbon monoxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=155 'Surface flux Formaldehyde'

set_and_check discipline=192,parameterCategory=210,parameterNumber=156 'Surface flux GEMS Ozone'

set_and_check discipline=192,parameterCategory=210,parameterNumber=157 'Surface flux reactive tracer 1'

set_and_check discipline=192,parameterCategory=210,parameterNumber=158 'Surface flux reactive tracer 2'

set_and_check discipline=192,parameterCategory=210,parameterNumber=159 'Surface flux reactive tracer 3'

set_and_check discipline=192,parameterCategory=210,parameterNumber=160 'Surface flux reactive tracer 4'

set_and_check discipline=192,parameterCategory=210,parameterNumber=161 'Surface flux reactive tracer 5'

set_and_check discipline=192,parameterCategory=210,parameterNumber=162 'Surface flux reactive tracer 6'

set_and_check discipline=192,parameterCategory=210,parameterNumber=163 'Surface flux reactive tracer 7'

set_and_check discipline=192,parameterCategory=210,parameterNumber=164 'Surface flux reactive tracer 8'

set_and_check discipline=192,parameterCategory=210,parameterNumber=165 'Surface flux reactive tracer 9'

set_and_check discipline=192,parameterCategory=210,parameterNumber=166 'Surface flux reactive tracer 10'

set_and_check discipline=192,parameterCategory=210,parameterNumber=181 'Radon'

set_and_check discipline=192,parameterCategory=210,parameterNumber=182 'Sulphur Hexafluoride'

set_and_check discipline=192,parameterCategory=210,parameterNumber=183 'Total column Radon'

set_and_check discipline=192,parameterCategory=210,parameterNumber=184 'Total column Sulphur Hexafluoride'

set_and_check discipline=192,parameterCategory=210,parameterNumber=185 'Anthropogenic Emissions of Sulphur Hexafluoride'

set_and_check discipline=192,parameterCategory=210,parameterNumber=206 'GEMS Total column ozone'

set_and_check discipline=192,parameterCategory=210,parameterNumber=207 'Total Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=208 'Sea Salt Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=209 'Dust Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=210 'Organic Matter Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=211 'Black Carbon Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=212 'Sulphate Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=213 'Total Aerosol Optical Depth at 469nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=214 'Total Aerosol Optical Depth at 670nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=215 'Total Aerosol Optical Depth at 865nm'

set_and_check discipline=192,parameterCategory=210,parameterNumber=216 'Total Aerosol Optical Depth at 1240nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=1 'Sea Salt Aerosol (0.03 - 0.5 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=2 'Sea Salt Aerosol (0.5 - 5 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=3 'Sea Salt Aerosol (5 - 20 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=4 'Dust Aerosol (0.03 - 0.55 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=5 'Dust Aerosol (0.55 - 0.9 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=6 'Dust Aerosol (0.9 - 20 um) Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=7 'Hydrophilic Organic Matter Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=8 'Hydrophobic Organic Matter Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=9 'Hydrophilic Black Carbon Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=10 'Hydrophobic Black Carbon Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=11 'Sulphate Aerosol Mixing Ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=12 'Aerosol type 12 mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=16 'Aerosol type 1 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=17 'Aerosol type 2 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=18 'Aerosol type 3 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=19 'Aerosol type 4 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=20 'Aerosol type 5 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=21 'Aerosol type 6 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=22 'Aerosol type 7 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=23 'Aerosol type 8 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=24 'Aerosol type 9 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=25 'Aerosol type 10 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=26 'Aerosol type 11 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=27 'Aerosol type 12 source/gain accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=31 'Aerosol type 1 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=32 'Aerosol type 2 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=33 'Aerosol type 3 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=34 'Aerosol type 4 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=35 'Aerosol type 5 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=36 'Aerosol type 6 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=37 'Aerosol type 7 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=38 'Aerosol type 8 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=39 'Aerosol type 9 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=40 'Aerosol type 10 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=41 'Aerosol type 11 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=42 'Aerosol type 12 sink/loss accumulated'

set_and_check discipline=192,parameterCategory=211,parameterNumber=46 'Aerosol precursor mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=47 'Aerosol small mode mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=48 'Aerosol large mode mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=49 'Aerosol precursor optical depth'

set_and_check discipline=192,parameterCategory=211,parameterNumber=50 'Aerosol small mode optical depth'

set_and_check discipline=192,parameterCategory=211,parameterNumber=51 'Aerosol large mode optical depth'

set_and_check discipline=192,parameterCategory=211,parameterNumber=52 'Dust emission potential'

set_and_check discipline=192,parameterCategory=211,parameterNumber=53 'Lifting threshold speed'

set_and_check discipline=192,parameterCategory=211,parameterNumber=54 'Soil clay content'

set_and_check discipline=192,parameterCategory=211,parameterNumber=61 'Carbon Dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=62 'Methane'

set_and_check discipline=192,parameterCategory=211,parameterNumber=63 'Nitrous oxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=64 'Total column Carbon Dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=65 'Total column Methane'

set_and_check discipline=192,parameterCategory=211,parameterNumber=66 'Total column Nitrous oxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=67 'Ocean flux of Carbon Dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=68 'Natural biosphere flux of Carbon Dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=69 'Anthropogenic emissions of Carbon Dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=70 'Methane Surface Fluxes'

set_and_check discipline=192,parameterCategory=211,parameterNumber=71 'Methane loss rate due to radical hydroxyl (OH)'

set_and_check discipline=192,parameterCategory=211,parameterNumber=92 'Wildfire overall flux of burnt Carbon'

set_and_check discipline=192,parameterCategory=211,parameterNumber=93 'Wildfire fraction of C4 plants'

set_and_check discipline=192,parameterCategory=211,parameterNumber=94 'Wildfire vegetation map index'

set_and_check discipline=192,parameterCategory=211,parameterNumber=95 'Wildfire Combustion Completeness'

set_and_check discipline=192,parameterCategory=211,parameterNumber=96 'Wildfire Fuel Load: Carbon per unit area'

set_and_check discipline=192,parameterCategory=211,parameterNumber=97 'Wildfire fraction of area observed'

set_and_check discipline=192,parameterCategory=211,parameterNumber=98 'Wildfire observed area'

set_and_check discipline=192,parameterCategory=211,parameterNumber=99 'Wildfire radiative power'

set_and_check discipline=192,parameterCategory=211,parameterNumber=100 'Wildfire combustion rate'

set_and_check discipline=192,parameterCategory=211,parameterNumber=124 'Formaldehyde'

set_and_check discipline=192,parameterCategory=211,parameterNumber=125 'Total column Nitrogen dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=126 'Total column Sulphur dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=127 'Total column Carbon monoxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=128 'Total column Formaldehyde'

set_and_check discipline=192,parameterCategory=211,parameterNumber=129 'Nitrogen Oxides'

set_and_check discipline=192,parameterCategory=211,parameterNumber=130 'Total Column Nitrogen Oxides'

set_and_check discipline=192,parameterCategory=211,parameterNumber=131 'Reactive tracer 1 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=132 'Total column GRG tracer 1'

set_and_check discipline=192,parameterCategory=211,parameterNumber=133 'Reactive tracer 2 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=134 'Total column GRG tracer 2'

set_and_check discipline=192,parameterCategory=211,parameterNumber=135 'Reactive tracer 3 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=136 'Total column GRG tracer 3'

set_and_check discipline=192,parameterCategory=211,parameterNumber=137 'Reactive tracer 4 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=138 'Total column GRG tracer 4'

set_and_check discipline=192,parameterCategory=211,parameterNumber=139 'Reactive tracer 5 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=140 'Total column GRG tracer 5'

set_and_check discipline=192,parameterCategory=211,parameterNumber=141 'Reactive tracer 6 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=142 'Total column GRG tracer 6'

set_and_check discipline=192,parameterCategory=211,parameterNumber=143 'Reactive tracer 7 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=144 'Total column GRG tracer 7'

set_and_check discipline=192,parameterCategory=211,parameterNumber=145 'Reactive tracer 8 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=146 'Total column GRG tracer 8'

set_and_check discipline=192,parameterCategory=211,parameterNumber=147 'Reactive tracer 9 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=148 'Total column GRG tracer 9'

set_and_check discipline=192,parameterCategory=211,parameterNumber=149 'Reactive tracer 10 mass mixing ratio'

set_and_check discipline=192,parameterCategory=211,parameterNumber=150 'Total column GRG tracer 10'

set_and_check discipline=192,parameterCategory=211,parameterNumber=151 'Surface flux Nitrogen oxides'

set_and_check discipline=192,parameterCategory=211,parameterNumber=152 'Surface flux Nitrogen dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=153 'Surface flux Sulphur dioxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=154 'Surface flux Carbon monoxide'

set_and_check discipline=192,parameterCategory=211,parameterNumber=155 'Surface flux Formaldehyde'

set_and_check discipline=192,parameterCategory=211,parameterNumber=156 'Surface flux GEMS Ozone'

set_and_check discipline=192,parameterCategory=211,parameterNumber=157 'Surface flux reactive tracer 1'

set_and_check discipline=192,parameterCategory=211,parameterNumber=158 'Surface flux reactive tracer 2'

set_and_check discipline=192,parameterCategory=211,parameterNumber=159 'Surface flux reactive tracer 3'

set_and_check discipline=192,parameterCategory=211,parameterNumber=160 'Surface flux reactive tracer 4'

set_and_check discipline=192,parameterCategory=211,parameterNumber=161 'Surface flux reactive tracer 5'

set_and_check discipline=192,parameterCategory=211,parameterNumber=162 'Surface flux reactive tracer 6'

set_and_check discipline=192,parameterCategory=211,parameterNumber=163 'Surface flux reactive tracer 7'

set_and_check discipline=192,parameterCategory=211,parameterNumber=164 'Surface flux reactive tracer 8'

set_and_check discipline=192,parameterCategory=211,parameterNumber=165 'Surface flux reactive tracer 9'

set_and_check discipline=192,parameterCategory=211,parameterNumber=166 'Surface flux reactive tracer 10'

set_and_check discipline=192,parameterCategory=211,parameterNumber=181 'Radon'

set_and_check discipline=192,parameterCategory=211,parameterNumber=182 'Sulphur Hexafluoride'

set_and_check discipline=192,parameterCategory=211,parameterNumber=183 'Total column Radon'

set_and_check discipline=192,parameterCategory=211,parameterNumber=184 'Total column Sulphur Hexafluoride'

set_and_check discipline=192,parameterCategory=211,parameterNumber=185 'Anthropogenic Emissions of Sulphur Hexafluoride'

set_and_check discipline=192,parameterCategory=211,parameterNumber=206 'GEMS Total column ozone'

set_and_check discipline=192,parameterCategory=211,parameterNumber=207 'Total Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=208 'Sea Salt Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=209 'Dust Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=210 'Organic Matter Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=211 'Black Carbon Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=212 'Sulphate Aerosol Optical Depth at 550nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=213 'Total Aerosol Optical Depth at 469nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=214 'Total Aerosol Optical Depth at 670nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=215 'Total Aerosol Optical Depth at 865nm'

set_and_check discipline=192,parameterCategory=211,parameterNumber=216 'Total Aerosol Optical Depth at 1240nm'

set_and_check discipline=192,parameterCategory=220,parameterNumber=228 'Total precipitation observation count'

set_and_check discipline=192,parameterCategory=234,parameterNumber=139 'Surface temperature significance'

set_and_check discipline=192,parameterCategory=234,parameterNumber=151 'Mean sea level pressure significance'

set_and_check discipline=192,parameterCategory=234,parameterNumber=167 '2 metre temperature significance'

set_and_check discipline=192,parameterCategory=234,parameterNumber=228 'Total precipitation significance'

set_and_check discipline=192,parameterCategory=210,parameterNumber=101 'Wildfire radiative power maximum'

set_and_check discipline=192,parameterCategory=210,parameterNumber=102 'Wildfire flux of Sulfur Dioxide'

set_and_check discipline=192,parameterCategory=210,parameterNumber=103 'Wildfire Flux of Methanol (CH3OH)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=104 'Wildfire Flux of Ethanol (C2H5OH)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=105 'Wildfire Flux of Propane (C3H8)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=106 'Wildfire Flux of Ethene (C2H4)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=107 'Wildfire Flux of Propene (C3H6)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=108 'Wildfire Flux of Isoprene (C5H8)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=109 'Wildfire Flux of Terpenes (C5H8)n'

set_and_check discipline=192,parameterCategory=210,parameterNumber=110 'Wildfire Flux of Toluene_lump (C7H8+ C6H6 + C8H10)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=111 'Wildfire Flux of Higher Alkenes (CnH2n, C>=4)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=112 'Wildfire Flux of Higher Alkanes (CnH2n+2, C>=4)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=113 'Wildfire Flux of Formaldehyde (CH2O)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=114 'Wildfire Flux of Acetaldehyde (C2H4O)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=115 'Wildfire Flux of Acetone (C3H6O)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=116 'Wildfire Flux of Ammonia (NH3)'

set_and_check discipline=192,parameterCategory=210,parameterNumber=117 'Wildfire Flux of Dimethyl Sulfide (DMS) (C2H6S)'

set_and_check discipline=192,parameterCategory=211,parameterNumber=101 'Wildfire radiative power maximum'

set_and_check discipline=192,parameterCategory=228,parameterNumber=253 'ASCAT first soil moisture CDF matching parameter'

set_and_check discipline=192,parameterCategory=228,parameterNumber=254 'ASCAT second soil moisture CDF matching parameter'

echo "Checked $count parameters"

rm  $tempGrib
