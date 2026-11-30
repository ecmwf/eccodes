#!/bin/sh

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

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Equivalent potential temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Saturated equivalent potential temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Soil sand fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Soil clay fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=11 $sample $tempGrib
check $tempGrib 'U component of divergent wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=12 $sample $tempGrib
check $tempGrib 'V component of divergent wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=13 $sample $tempGrib
check $tempGrib 'U component of rotational wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=14 $sample $tempGrib
check $tempGrib 'V component of rotational wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Clear sky surface UV'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Reserved for future unbalanced components'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Reserved for future unbalanced components'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Ice temperature layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Ice temperature layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Ice temperature layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Ice temperature layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Solar duration'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Observation count'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Start time for skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Finish time for skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Biome cover, low vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Biome cover, high vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=123 $sample $tempGrib
check $tempGrib 'Maximum 10 metre wind gust in the last 6 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Vertically integrated total energy'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Generic parameter for sensitive area prediction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Atmospheric tide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Budget values'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Soil temperature level 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Soil wetness level 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Short-wave heating rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Long-wave heating rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Tendency of surface pressure'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Soil temperature level 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Soil wetness level 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Soil temperature level 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Soil wetness level 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Convective cloud cover'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=190 $sample $tempGrib
check $tempGrib 'East-West component of sub-gridscale orographic variance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=191 $sample $tempGrib
check $tempGrib 'North-South component of sub-gridscale orographic variance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=192 $sample $tempGrib
check $tempGrib 'North-West/South-East component of sub-gridscale orographic variance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=193 $sample $tempGrib
check $tempGrib 'North-East/South-West component of sub-gridscale orographic variance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Vegetation fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Variance of sub-gridscale orography'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Precipitation analysis weights'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Diabatic heating by radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Diabatic heating by vertical diffusion'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Diabatic heating by cumulus convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Diabatic heating large-scale condensation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Vertical diffusion of zonal wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Vertical diffusion of meridional wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=220 $sample $tempGrib
check $tempGrib 'East-West gravity wave drag tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=221 $sample $tempGrib
check $tempGrib 'North-South gravity wave drag tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=222 $sample $tempGrib
check $tempGrib 'Convective tendency of zonal wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=223 $sample $tempGrib
check $tempGrib 'Convective tendency of meridional wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Vertical diffusion of humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Humidity tendency by cumulus convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=226 $sample $tempGrib
check $tempGrib 'Humidity tendency by large-scale condensation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=227 $sample $tempGrib
check $tempGrib 'Tendency due to removal of negative humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=233 $sample $tempGrib
check $tempGrib 'Apparent surface humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=236 $sample $tempGrib
check $tempGrib 'Soil temperature level 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=237 $sample $tempGrib
check $tempGrib 'Soil wetness level 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=241 $sample $tempGrib
check $tempGrib 'Accumulated cloud fraction tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=242 $sample $tempGrib
check $tempGrib 'Accumulated liquid water tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=249 $sample $tempGrib
check $tempGrib 'Accumulated ice water tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=250 $sample $tempGrib
check $tempGrib 'Ice age'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=251 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=252 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=253 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of zonal wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=128,parameterNumber=254 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of meridional wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Stream function difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Velocity potential difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Potential temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Equivalent potential temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Saturated equivalent potential temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=11 $sample $tempGrib
check $tempGrib 'U component of divergent wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=12 $sample $tempGrib
check $tempGrib 'V component of divergent wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=13 $sample $tempGrib
check $tempGrib 'U component of rotational wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=14 $sample $tempGrib
check $tempGrib 'V component of rotational wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Unbalanced component of temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Unbalanced component of logarithm of surface pressure difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Unbalanced component of divergence difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Reserved for future unbalanced components'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Reserved for future unbalanced components'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Lake cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Low vegetation cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=28 $sample $tempGrib
check $tempGrib 'High vegetation cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Type of low vegetation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Type of high vegetation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Sea-ice cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Snow albedo difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Snow density difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Sea surface temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 1 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 2 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 3 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 4 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 1 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 2 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 3 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 4 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Soil type difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Snow evaporation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Snowmelt difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Solar duration difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Direct solar radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Magnitude of turbulent surface stress difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=49 $sample $tempGrib
check $tempGrib '10 metre wind gust difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Large-scale precipitation fraction difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Montgomery potential difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Pressure difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=55 $sample $tempGrib
check $tempGrib 'Mean 2 metre temperature in the last 24 hours difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Mean 2 metre dewpoint temperature in the last 24 hours difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Downward UV radiation at the surface difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Photosynthetically active radiation at the surface difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Convective available potential energy difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Potential vorticity difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Total precipitation from observations difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Observation count difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Start time for skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Finish time for skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Leaf area index, low vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Leaf area index, high vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Biome cover, low vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Biome cover, high vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Total column liquid water'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Total column ice water'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Maximum temperature at 2 metres difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Minimum temperature at 2 metres difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=123 $sample $tempGrib
check $tempGrib '10 metre wind gust in the last 6 hours difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Vertically integrated total energy'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Generic parameter for sensitive area prediction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Atmospheric tide difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Budget values difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Geopotential difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=131 $sample $tempGrib
check $tempGrib 'U component of wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=132 $sample $tempGrib
check $tempGrib 'V component of wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Specific humidity difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Surface pressure difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Vertical velocity (pressure) difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Total column water difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Total column water vapour difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Vorticity (relative) difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Soil temperature level 1 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Soil wetness level 1 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Snow depth difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Stratiform precipitation (Large-scale precipitation) difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Convective precipitation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Snowfall (convective + stratiform) difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Boundary layer dissipation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Surface sensible heat flux difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Surface latent heat flux difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Charnock difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Surface net radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Top net radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Mean sea level pressure difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Logarithm of surface pressure difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Short-wave heating rate difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Long-wave heating rate difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Divergence difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Height difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Relative humidity difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Tendency of surface pressure difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Boundary layer height difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Standard deviation of orography difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Anisotropy of sub-gridscale orography difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Angle of sub-gridscale orography difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Slope of sub-gridscale orography difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Total cloud cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=165 $sample $tempGrib
check $tempGrib '10 metre U wind component difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=166 $sample $tempGrib
check $tempGrib '10 metre V wind component difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=167 $sample $tempGrib
check $tempGrib '2 metre temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Surface solar radiation downwards difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Soil temperature level 2 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Soil wetness level 2 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Land-sea mask difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Surface roughness difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Albedo difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Surface thermal radiation downwards difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Surface net solar radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Top net solar radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Top net thermal radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=180 $sample $tempGrib
check $tempGrib 'East-West surface stress difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=181 $sample $tempGrib
check $tempGrib 'North-South surface stress difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Evaporation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Soil temperature level 3 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Soil wetness level 3 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Convective cloud cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Low cloud cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Medium cloud cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=188 $sample $tempGrib
check $tempGrib 'High cloud cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Sunshine duration difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=190 $sample $tempGrib
check $tempGrib 'East-West component of sub-gridscale orographic variance difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=191 $sample $tempGrib
check $tempGrib 'North-South component of sub-gridscale orographic variance difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=192 $sample $tempGrib
check $tempGrib 'North-West/South-East component of sub-gridscale orographic variance difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=193 $sample $tempGrib
check $tempGrib 'North-East/South-West component of sub-gridscale orographic variance difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Brightness temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Longitudinal component of gravity wave stress difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Meridional component of gravity wave stress difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Gravity wave dissipation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Skin reservoir content difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Vegetation fraction difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Variance of sub-gridscale orography difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Maximum temperature at 2 metres since previous post-processing difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Minimum temperature at 2 metres since previous post-processing difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Ozone mass mixing ratio difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Precipitation analysis weights difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Runoff difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Total column ozone difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=207 $sample $tempGrib
check $tempGrib '10 metre wind speed difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Top net solar radiation, clear sky difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Top net thermal radiation, clear sky difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Surface net solar radiation, clear sky difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation, clear sky difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=212 $sample $tempGrib
check $tempGrib 'TOA incident solar radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Diabatic heating by radiation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Diabatic heating by vertical diffusion difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Diabatic heating by cumulus convection difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Diabatic heating large-scale condensation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Vertical diffusion of zonal wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Vertical diffusion of meridional wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=220 $sample $tempGrib
check $tempGrib 'East-West gravity wave drag tendency difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=221 $sample $tempGrib
check $tempGrib 'North-South gravity wave drag tendency difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=222 $sample $tempGrib
check $tempGrib 'Convective tendency of zonal wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=223 $sample $tempGrib
check $tempGrib 'Convective tendency of meridional wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Vertical diffusion of humidity difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Humidity tendency by cumulus convection difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=226 $sample $tempGrib
check $tempGrib 'Humidity tendency by large-scale condensation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=227 $sample $tempGrib
check $tempGrib 'Change from removal of negative humidity difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total precipitation difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Instantaneous X surface stress difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=230 $sample $tempGrib
check $tempGrib 'Instantaneous Y surface stress difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=231 $sample $tempGrib
check $tempGrib 'Instantaneous surface heat flux difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=232 $sample $tempGrib
check $tempGrib 'Instantaneous moisture flux difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=233 $sample $tempGrib
check $tempGrib 'Apparent surface humidity difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=234 $sample $tempGrib
check $tempGrib 'Logarithm of surface roughness length for heat difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=235 $sample $tempGrib
check $tempGrib 'Skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=236 $sample $tempGrib
check $tempGrib 'Soil temperature level 4 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=237 $sample $tempGrib
check $tempGrib 'Soil wetness level 4 difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=238 $sample $tempGrib
check $tempGrib 'Temperature of snow layer difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=239 $sample $tempGrib
check $tempGrib 'Convective snowfall difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=240 $sample $tempGrib
check $tempGrib 'Large scale snowfall difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=241 $sample $tempGrib
check $tempGrib 'Accumulated cloud fraction tendency difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=242 $sample $tempGrib
check $tempGrib 'Accumulated liquid water tendency difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=243 $sample $tempGrib
check $tempGrib 'Forecast albedo difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=244 $sample $tempGrib
check $tempGrib 'Forecast surface roughness difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=245 $sample $tempGrib
check $tempGrib 'Forecast logarithm of surface roughness for heat difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=246 $sample $tempGrib
check $tempGrib 'Specific cloud liquid water content difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=247 $sample $tempGrib
check $tempGrib 'Specific cloud ice water content difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=248 $sample $tempGrib
check $tempGrib 'Cloud cover difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=249 $sample $tempGrib
check $tempGrib 'Accumulated ice water tendency difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=250 $sample $tempGrib
check $tempGrib 'Ice age difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=251 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=252 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of humidity difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=253 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of zonal wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=254 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of meridional wind difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=193 $sample $tempGrib
check $tempGrib 'Reserved'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=114 $sample $tempGrib
check $tempGrib 'U-tendency from dynamics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=115 $sample $tempGrib
check $tempGrib 'V-tendency from dynamics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=116 $sample $tempGrib
check $tempGrib 'T-tendency from dynamics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=117 $sample $tempGrib
check $tempGrib 'q-tendency from dynamics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=118 $sample $tempGrib
check $tempGrib 'T-tendency from radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=119 $sample $tempGrib
check $tempGrib 'U-tendency from turbulent diffusion + subgrid orography'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=120 $sample $tempGrib
check $tempGrib 'V-tendency from turbulent diffusion + subgrid orography'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=121 $sample $tempGrib
check $tempGrib 'T-tendency from turbulent diffusion + subgrid orography'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=122 $sample $tempGrib
check $tempGrib 'q-tendency from turbulent diffusion'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=123 $sample $tempGrib
check $tempGrib 'U-tendency from subgrid orography'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=124 $sample $tempGrib
check $tempGrib 'V-tendency from subgrid orography'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=125 $sample $tempGrib
check $tempGrib 'T-tendency from subgrid orography'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=126 $sample $tempGrib
check $tempGrib 'U-tendency from convection (deep+shallow)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=127 $sample $tempGrib
check $tempGrib 'V-tendency from convection (deep+shallow)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=128 $sample $tempGrib
check $tempGrib 'T-tendency from convection (deep+shallow)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=129 $sample $tempGrib
check $tempGrib 'q-tendency from convection (deep+shallow)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Liquid Precipitation flux from convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Ice Precipitation flux from convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=132 $sample $tempGrib
check $tempGrib 'T-tendency from cloud scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=133 $sample $tempGrib
check $tempGrib 'q-tendency from cloud scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=134 $sample $tempGrib
check $tempGrib 'ql-tendency from cloud scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=135 $sample $tempGrib
check $tempGrib 'qi-tendency from cloud scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Liquid Precip flux from cloud scheme (stratiform)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Ice Precip flux from cloud scheme (stratiform)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=138 $sample $tempGrib
check $tempGrib 'U-tendency from shallow convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=139 $sample $tempGrib
check $tempGrib 'V-tendency from shallow convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=140 $sample $tempGrib
check $tempGrib 'T-tendency from shallow convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=141 $sample $tempGrib
check $tempGrib 'q-tendency from shallow convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=6 $sample $tempGrib
check $tempGrib '100 metre U wind component anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=7 $sample $tempGrib
check $tempGrib '100 metre V wind component anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Maximum temperature at 2 metres in the last 6 hours anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Minimum temperature at 2 metres in the last 6 hours anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Volcanic ash aerosol mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Volcanic sulphate aerosol mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Volcanic SO2 precursor mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=28 $sample $tempGrib
check $tempGrib 'SO4 aerosol precursor mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=43 $sample $tempGrib
check $tempGrib 'DMS surface emission'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Mixing ration of organic carbon aerosol, nucleation mode'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Monoterpene precursor mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Secondary organic precursor mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Injection height (from IS4FIRES)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Wildfire viewing angle of observation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=118 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Ethane (C2H6)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Mean height of maximum injection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Plume top height above surface'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=167 $sample $tempGrib
check $tempGrib 'Wildfire day-time radiative power'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Wildfire night-time radiative power'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Wildfire day-time inverse variance of radiative power'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Wildfire night-time inverse variance of radiative power'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 340 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 355 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 380 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=220 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 400 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=221 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 440 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=222 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 500 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=223 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 645 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 800 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=226 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 858 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=227 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 1020 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 1064 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 1640 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=230 $sample $tempGrib
check $tempGrib 'Total aerosol optical depth at 2130 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=231 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Toluene (C7H8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=232 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Benzene (C6H6)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=233 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Xylene (C8H10)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=234 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Butenes (C4H8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=235 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Pentenes (C5H10)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=236 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Hexene (C6H12)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=237 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Octene (C8H16)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=238 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Butanes (C4H10)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=239 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Pentanes (C5H12)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=240 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Hexanes (C6H14)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=241 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Heptane (C7H16)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=242 $sample $tempGrib
check $tempGrib 'Plume bottom height above surface'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=243 $sample $tempGrib
check $tempGrib 'Volcanic sulphate aerosol optical depth at 550 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=244 $sample $tempGrib
check $tempGrib 'Volcanic ash optical depth at 550 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=245 $sample $tempGrib
check $tempGrib 'Profile of total aerosol dry extinction coefficient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=246 $sample $tempGrib
check $tempGrib 'Profile of total aerosol dry absorption coefficient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Aerosol type 13 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Aerosol type 14 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Aerosol type 15 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=28 $sample $tempGrib
check $tempGrib 'SO4 aerosol precursor mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=43 $sample $tempGrib
check $tempGrib 'DMS surface emission'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Water vapour mixing ratio for hydrophilic aerosols in mode 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Altitude of emitter'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Altitude of plume top'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Random pattern 1 for sppt'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Random pattern 2 for sppt'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Random pattern 3 for sppt'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Random pattern 4 for sppt'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Random pattern 5 for sppt'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Random pattern 1 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Random pattern 2 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Random pattern 3 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=104 $sample $tempGrib
check $tempGrib 'Random pattern 4 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=105 $sample $tempGrib
check $tempGrib 'Random pattern 5 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=106 $sample $tempGrib
check $tempGrib 'Random pattern 6 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=107 $sample $tempGrib
check $tempGrib 'Random pattern 7 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=108 $sample $tempGrib
check $tempGrib 'Random pattern 8 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=109 $sample $tempGrib
check $tempGrib 'Random pattern 9 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Random pattern 10 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Random pattern 11 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=112 $sample $tempGrib
check $tempGrib 'Random pattern 12 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=113 $sample $tempGrib
check $tempGrib 'Random pattern 13 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=114 $sample $tempGrib
check $tempGrib 'Random pattern 14 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=115 $sample $tempGrib
check $tempGrib 'Random pattern 15 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=116 $sample $tempGrib
check $tempGrib 'Random pattern 16 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=117 $sample $tempGrib
check $tempGrib 'Random pattern 17 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=118 $sample $tempGrib
check $tempGrib 'Random pattern 18 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Random pattern 19 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Random pattern 20 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Random pattern 21 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Random pattern 22 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=123 $sample $tempGrib
check $tempGrib 'Random pattern 23 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Random pattern 24 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Random pattern 25 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Random pattern 26 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Random pattern 27 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Random pattern 28 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Random pattern 29 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Random pattern 30 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Random pattern 31 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Random pattern 32 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Random pattern 33 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Random pattern 34 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Random pattern 35 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Random pattern 36 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Random pattern 37 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Random pattern 38 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Random pattern 39 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Random pattern 40 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Random pattern 41 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Random pattern 42 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Random pattern 43 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Random pattern 44 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Random pattern 45 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Random pattern 46 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Random pattern 47 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Random pattern 48 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Random pattern 49 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Random pattern 50 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Random pattern 51 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Random pattern 52 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Random pattern 53 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Random pattern 54 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Random pattern 55 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Random pattern 56 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Random pattern 57 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Random pattern 58 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Random pattern 59 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Random pattern 60 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Random pattern 61 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Random pattern 62 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Random pattern 63 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Random pattern 64 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Random pattern 65 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Random pattern 66 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=167 $sample $tempGrib
check $tempGrib 'Random pattern 67 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=168 $sample $tempGrib
check $tempGrib 'Random pattern 68 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Random pattern 69 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Random pattern 70 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Random pattern 71 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Random pattern 72 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Random pattern 73 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Random pattern 74 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Random pattern 75 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Random pattern 76 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Random pattern 77 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Random pattern 78 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Random pattern 79 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Random pattern 80 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Random pattern 81 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Random pattern 82 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Random pattern 83 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Random pattern 84 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Random pattern 85 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Random pattern 86 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Random pattern 87 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=188 $sample $tempGrib
check $tempGrib 'Random pattern 88 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Random pattern 89 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=190 $sample $tempGrib
check $tempGrib 'Random pattern 90 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=191 $sample $tempGrib
check $tempGrib 'Random pattern 91 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=192 $sample $tempGrib
check $tempGrib 'Random pattern 92 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=193 $sample $tempGrib
check $tempGrib 'Random pattern 93 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Random pattern 94 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Random pattern 95 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Random pattern 96 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Random pattern 97 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Random pattern 98 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Random pattern 99 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Random pattern 100 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Random pattern 101 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Random pattern 102 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Random pattern 103 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Random pattern 104 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Random pattern 105 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Random pattern 106 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=207 $sample $tempGrib
check $tempGrib 'Random pattern 107 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Random pattern 108 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Random pattern 109 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Random pattern 110 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Random pattern 111 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Random pattern 112 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=213 $sample $tempGrib
check $tempGrib 'Random pattern 113 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Random pattern 114 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Random pattern 115 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Random pattern 116 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Random pattern 117 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Random pattern 118 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Random pattern 119 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=220 $sample $tempGrib
check $tempGrib 'Random pattern 120 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=213,parameterNumber=221 $sample $tempGrib
check $tempGrib 'Random pattern 121 for SPP scheme'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=2 $sample $tempGrib
check $tempGrib 'UV biologically effective dose'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=3 $sample $tempGrib
check $tempGrib 'UV biologically effective dose clear-sky'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (280-285 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (285-290 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (290-295 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (295-300 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=8 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (300-305 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (305-310 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (310-315 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (315-320 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (320-325 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (325-330 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (330-335 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (335-340 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (340-345 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (345-350 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (350-355 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (355-360 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (360-365 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (365-370 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (370-375 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (375-380 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (380-385 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (385-390 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (390-395 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Total surface UV spectral flux (395-400 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=28 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (280-285 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (285-290 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (290-295 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (295-300 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (300-305 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (305-310 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (310-315 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (315-320 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (320-325 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (325-330 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (330-335 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (335-340 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (340-345 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (345-350 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (350-355 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (355-360 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (360-365 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (365-370 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (370-375 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (375-380 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (380-385 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (385-390 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (390-395 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Clear-sky surface UV spectral flux (395-400 nm)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=214,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Profile of optical thickness at 340 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Source/gain of sea salt aerosol (0.03 - 0.5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Source/gain of sea salt aerosol (0.5 - 5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Source/gain of sea salt aerosol (5 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Dry deposition of sea salt aerosol (0.03 - 0.5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Dry deposition of sea salt aerosol (0.5 - 5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Dry deposition of sea salt aerosol (5 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Sedimentation of sea salt aerosol (0.03 - 0.5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=8 $sample $tempGrib
check $tempGrib 'Sedimentation of sea salt aerosol (0.5 - 5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Sedimentation of sea salt aerosol (5 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Wet deposition of sea salt aerosol (0.03 - 0.5 um) by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Wet deposition of sea salt aerosol (0.5 - 5 um) by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Wet deposition of sea salt aerosol (5 - 20 um) by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Wet deposition of sea salt aerosol (0.03 - 0.5 um) by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Wet deposition of sea salt aerosol (0.5 - 5 um) by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Wet deposition of sea salt aerosol (5 - 20 um) by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Negative fixer of sea salt aerosol (0.03 - 0.5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Negative fixer of sea salt aerosol (0.5 - 5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Negative fixer of sea salt aerosol (5 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of sea salt aerosol (0.03 - 0.5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of sea salt aerosol (0.5 - 5 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of sea salt aerosol (5 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Sea salt aerosol (0.03 - 0.5 um) optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Sea salt aerosol (0.5 - 5 um) optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Sea salt aerosol (5 - 20 um) optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Source/gain of dust aerosol (0.03 - 0.55 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Source/gain of dust aerosol (0.55 - 0.9 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Source/gain of dust aerosol (0.9 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=28 $sample $tempGrib
check $tempGrib 'Dry deposition of dust aerosol (0.03 - 0.55 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Dry deposition of dust aerosol (0.55 - 0.9 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Dry deposition of dust aerosol (0.9 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Sedimentation of dust aerosol (0.03 - 0.55 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Sedimentation of dust aerosol (0.55 - 0.9 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Sedimentation of dust aerosol (0.9 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Wet deposition of dust aerosol (0.03 - 0.55 um) by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Wet deposition of dust aerosol (0.55 - 0.9 um) by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Wet deposition of dust aerosol (0.9 - 20 um) by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Wet deposition of dust aerosol (0.03 - 0.55 um) by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Wet deposition of dust aerosol (0.55 - 0.9 um) by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Wet deposition of dust aerosol (0.9 - 20 um) by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Negative fixer of dust aerosol (0.03 - 0.55 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Negative fixer of dust aerosol (0.55 - 0.9 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Negative fixer of dust aerosol (0.9 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of dust aerosol (0.03 - 0.55 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of dust aerosol (0.55 - 0.9 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of dust aerosol (0.9 - 20 um)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Dust aerosol (0.03 - 0.55 um) optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Dust aerosol (0.55 - 0.9 um) optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Dust aerosol (0.9 - 20 um) optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Source/gain of hydrophobic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Source/gain of hydrophilic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Dry deposition of hydrophobic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Dry deposition of hydrophilic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Sedimentation of hydrophobic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Sedimentation of hydrophilic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=55 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophobic organic matter aerosol by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophilic organic matter aerosol by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophobic organic matter aerosol by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophilic organic matter aerosol by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Negative fixer of hydrophobic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Negative fixer of hydrophilic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of hydrophobic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of hydrophilic organic matter aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Hydrophobic organic matter aerosol optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Hydrophilic organic matter aerosol optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Source/gain of hydrophobic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Source/gain of hydrophilic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Dry deposition of hydrophobic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=68 $sample $tempGrib
check $tempGrib 'Dry deposition of hydrophilic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=69 $sample $tempGrib
check $tempGrib 'Sedimentation of hydrophobic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Sedimentation of hydrophilic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophobic black carbon aerosol by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=72 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophilic black carbon aerosol by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=73 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophobic black carbon aerosol by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=74 $sample $tempGrib
check $tempGrib 'Wet deposition of hydrophilic black carbon aerosol by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=75 $sample $tempGrib
check $tempGrib 'Negative fixer of hydrophobic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=76 $sample $tempGrib
check $tempGrib 'Negative fixer of hydrophilic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=77 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of hydrophobic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of hydrophilic black carbon aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Hydrophobic black carbon aerosol optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Hydrophilic black carbon aerosol optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Source/gain of sulphate aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=82 $sample $tempGrib
check $tempGrib 'Dry deposition of sulphate aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Sedimentation of sulphate aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=84 $sample $tempGrib
check $tempGrib 'Wet deposition of sulphate aerosol by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=85 $sample $tempGrib
check $tempGrib 'Wet deposition of sulphate aerosol by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=86 $sample $tempGrib
check $tempGrib 'Negative fixer of sulphate aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=87 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of sulphate aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=88 $sample $tempGrib
check $tempGrib 'Sulphate aerosol optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Accumulated total aerosol optical depth at 550 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Effective (snow effect included) UV visible albedo for direct radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=91 $sample $tempGrib
check $tempGrib '10 metre wind speed dust emission potential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=92 $sample $tempGrib
check $tempGrib '10 metre wind gustiness dust emission potential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Total aerosol optical thickness at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Natural (sea-salt and dust) aerosol optical thickness at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=95 $sample $tempGrib
check $tempGrib 'Anthropogenic (black carbon, organic matter, sulphate) aerosol optical thickness at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=96 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 340 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=97 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 355 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=98 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 380 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=99 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 400 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 440 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 469 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 500 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=104 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 550 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=105 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 645 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=106 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 670 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=107 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 800 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=108 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 858 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=109 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 865 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 1020 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 1064 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=112 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 1240 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=113 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 1640 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=114 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 340 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=115 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 355 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=116 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 380 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=117 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 400 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=118 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 440 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 469 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 500 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 550 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=123 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 645 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 670 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 800 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 858 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 865 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 1020 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 1064 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 1240 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 1640 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 340 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 355 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 380 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 400 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 440 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 469 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 500 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 550 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 645 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 670 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 800 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 858 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 865 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 1020 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 1064 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 1240 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 1640 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 340 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 355 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 380 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 400 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 440 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 469 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 500 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 550 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 645 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 670 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 800 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 858 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 865 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 1020 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 1064 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 1240 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=167 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 1640 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=168 $sample $tempGrib
check $tempGrib 'Source/gain of sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Dry deposition of sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Sedimentation of sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Wet deposition of sulphur dioxide by large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Wet deposition of sulphur dioxide by convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Negative fixer of sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Vertically integrated mass of sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Sulphur dioxide optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Total absorption aerosol optical depth at 2130 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Total fine mode (r < 0.5 um) aerosol optical depth at 2130 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Single scattering albedo at 2130 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Asymmetry factor at 2130 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Aerosol extinction coefficient at 355 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Aerosol extinction coefficient at 532 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Aerosol extinction coefficient at 1064 nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Aerosol backscatter coefficient at 355 nm (from top of atmosphere)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Aerosol backscatter coefficient at 532 nm (from top of atmosphere)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Aerosol backscatter coefficient at 1064 nm (from top of atmosphere)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Aerosol backscatter coefficient at 355 nm (from ground)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Aerosol backscatter coefficient at 532 nm (from ground)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=215,parameterNumber=188 $sample $tempGrib
check $tempGrib 'Aerosol backscatter coefficient at 1064 nm (from ground)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Hydrogen peroxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Methane (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Nitric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Methyl peroxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Paraffins'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Ethene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Olefins'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Aldehydes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Peroxyacetyl nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Peroxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Organic nitrates'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Isoprene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Dimethyl sulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Sulfate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Ammonium'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Methane sulfonic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Methyl glyoxal'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Stratospheric ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Lead'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=28 $sample $tempGrib
check $tempGrib 'Hydroperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Methylperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Hydroxyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Nitrate radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Dinitrogen pentoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Pernitric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Peroxy acetyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Organic ethers'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=37 $sample $tempGrib
check $tempGrib 'PAR budget corrector'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=38 $sample $tempGrib
check $tempGrib 'NO to NO2 operator'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=39 $sample $tempGrib
check $tempGrib 'NO to alkyl nitrate operator'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Amine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Polar stratospheric cloud'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Methanol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Formic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Methacrylic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Ethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Ethanol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Propane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Propene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Methacrolein MVK'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Acetone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Acetone product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=54 $sample $tempGrib
check $tempGrib 'IC3H7O2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=55 $sample $tempGrib
check $tempGrib 'HYPROPO2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Nitrogen oxides Transp'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Carbon dioxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Nitrous oxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Water vapour (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Singlet oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Singlet delta oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Chlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Chlorine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Hypochlorous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Chlorine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Nitryl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=68 $sample $tempGrib
check $tempGrib 'Hydrogen bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=69 $sample $tempGrib
check $tempGrib 'Dichlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Hypobromous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Trichlorofluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=72 $sample $tempGrib
check $tempGrib 'Dichlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=73 $sample $tempGrib
check $tempGrib 'Trichlorotrifluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=74 $sample $tempGrib
check $tempGrib 'Dichlorotetrafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=75 $sample $tempGrib
check $tempGrib 'Chloropentafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=76 $sample $tempGrib
check $tempGrib 'Tetrachloromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=77 $sample $tempGrib
check $tempGrib 'Methyl chloroform'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Methyl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Chlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Methyl bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Dibromodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=82 $sample $tempGrib
check $tempGrib 'Bromochlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Trifluorobromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=84 $sample $tempGrib
check $tempGrib 'Cbrf2cbrf2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=85 $sample $tempGrib
check $tempGrib 'Sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=86 $sample $tempGrib
check $tempGrib 'Nitrous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=87 $sample $tempGrib
check $tempGrib 'Alkanes low oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=88 $sample $tempGrib
check $tempGrib 'Alkanes med oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Alkanes high oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=91 $sample $tempGrib
check $tempGrib 'Internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Ethylperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Butadiene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Ethyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=95 $sample $tempGrib
check $tempGrib 'A-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=96 $sample $tempGrib
check $tempGrib 'Acetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=97 $sample $tempGrib
check $tempGrib 'D-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=98 $sample $tempGrib
check $tempGrib 'Acetaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=99 $sample $tempGrib
check $tempGrib 'Toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Glycolaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Acetaldehyde and higher'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=104 $sample $tempGrib
check $tempGrib 'Peracetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=105 $sample $tempGrib
check $tempGrib 'Ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=106 $sample $tempGrib
check $tempGrib 'Hoch2ch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=107 $sample $tempGrib
check $tempGrib 'Glyoxal'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=108 $sample $tempGrib
check $tempGrib 'Hoch2ch2o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=109 $sample $tempGrib
check $tempGrib 'Unsaturated dicarbonyls'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Methacrolein'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Unsaturated hydroxy dicarbonyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=112 $sample $tempGrib
check $tempGrib 'Isopropyldioxidanyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=113 $sample $tempGrib
check $tempGrib 'Hydroxy ketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=114 $sample $tempGrib
check $tempGrib 'Isopropyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=115 $sample $tempGrib
check $tempGrib 'C3h6oho2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=116 $sample $tempGrib
check $tempGrib 'C3h6ohooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=117 $sample $tempGrib
check $tempGrib 'Higher organic peroxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=118 $sample $tempGrib
check $tempGrib 'Hydroxyacetone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Peroxyacetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Ch3coch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Peroxy radical from c2h6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Peroxy radical from hc3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=123 $sample $tempGrib
check $tempGrib 'Peroxy radical from hc5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Lumped alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Peroxy radical from hc8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Lumped alkanes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Peroxy radical from c2h4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=128 $sample $tempGrib
check $tempGrib 'C4h8o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Peroxy radical from terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=130 $sample $tempGrib
check $tempGrib 'C4h9o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Peroxy radical from internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Ch3coch(oo)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Peroxy radical from c5h8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Ch3coch(ooh)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Peroxy radical from a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Ch2=c(ch3)co3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Peroxy radical from d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Methylvinylketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Phenoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Peroxy radical from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Ch3c(o)ch(oo)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Peroxy radical from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=143 $sample $tempGrib
check $tempGrib 'H3c(o)ch(ooh)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Peroxy radical from cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Unsaturated pans'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Unsaturated acyl peroxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Peroxy radical from ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=148 $sample $tempGrib
check $tempGrib 'C5h11o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=149 $sample $tempGrib
check $tempGrib 'No3-alkenes adduct reacting to form carbonitrates'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=150 $sample $tempGrib
check $tempGrib 'C5h11ooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=151 $sample $tempGrib
check $tempGrib 'No3-alkenes adduct reacting via decomposition'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Hoch2c(ch3)=chcho'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=153 $sample $tempGrib
check $tempGrib 'C5h6o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Trop sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Ch2chc(ch3)(oo)ch2ono2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=157 $sample $tempGrib
check $tempGrib 'C3 organic nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Chlorine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Bromine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Hoch2c(ooh)(ch3)chchoh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Hoch2c(ooh)(ch3)ch=ch2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Lumped aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Dimethyl sulfoxyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=164 $sample $tempGrib
check $tempGrib 'C7h9o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=165 $sample $tempGrib
check $tempGrib 'C7h10o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Hydrogensulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=167 $sample $tempGrib
check $tempGrib 'C7h10o6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=168 $sample $tempGrib
check $tempGrib 'All nitrogen oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Chlorine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=170 $sample $tempGrib
check $tempGrib 'C10h16(oh)(oo)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Bromine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=172 $sample $tempGrib
check $tempGrib 'C10h18o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Nitrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Chlorine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Chlorine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Bromine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Hydrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Methyl group'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Aromatic-ho from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Aromatic-ho from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Ammonium nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Aromatic-ho from csl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Secondary organic aerosol type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Secondary organic aerosol type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Secondary organic aerosol type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Condensable gas type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Condensable gas type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=188 $sample $tempGrib
check $tempGrib 'Condensable gas type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Sulfur trioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=190 $sample $tempGrib
check $tempGrib 'Carbonyl sulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=191 $sample $tempGrib
check $tempGrib 'Bromine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=192 $sample $tempGrib
check $tempGrib 'Bromine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=193 $sample $tempGrib
check $tempGrib 'Bromine monochloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Bromine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Dibromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Methoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Tribromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Asymmetric chlorine dioxide radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Hydrogen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Hydrogen chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Formyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Hydrogen fluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Excited oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Ground state oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=217,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Stratospheric aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Total column hydrogen peroxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Total column methane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Total column nitric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Total column methyl peroxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Total column paraffins'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Total column ethene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Total column olefins'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Total column aldehydes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Total column  peroxyacetyl nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Total column peroxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Total column organic nitrates'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Total column  isoprene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Total column dimethyl sulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Total column ammonia'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Total column  sulfate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Total column ammonium'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Total column  methane sulfonic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Total column methyl glyoxal'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Total column stratospheric ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Total column  lead'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Total column nitrogen monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=28 $sample $tempGrib
check $tempGrib 'Total column hydroperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Total column methylperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Total column hydroxyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Total column nitrate radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Total column dinitrogen pentoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Total column pernitric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Total column peroxy acetyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Total column  organic ethers'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Total column PAR budget corrector'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Total column NO to NO2 operator'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Total column NO to alkyl nitrate operator'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Total column amine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Total column  polar stratospheric cloud'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Total column methanol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Total column formic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Total column  methacrylic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Total column  ethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Total column ethanol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Total column propane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Total column propene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Total column terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Total column methacrolein MVK'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Total column nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Total column acetone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Total column acetone product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Total column IC3H7O2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=55 $sample $tempGrib
check $tempGrib 'Total column HYPROPO2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Total column nitrogen oxides Transp'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Total column of carbon dioxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Total column of nitrous oxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Total column of water vapour (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Total column of oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Total column of singlet oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Total column of singlet delta oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Total column of chlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Total column of chlorine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Total column of hypochlorous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Total column of chlorine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Total column of nitryl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=68 $sample $tempGrib
check $tempGrib 'Total column of hydrogen bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=69 $sample $tempGrib
check $tempGrib 'Total column of dichlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Total column of hypobromous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Total column of trichlorofluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=72 $sample $tempGrib
check $tempGrib 'Total column of dichlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=73 $sample $tempGrib
check $tempGrib 'Total column of trichlorotrifluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=74 $sample $tempGrib
check $tempGrib 'Total column of dichlorotetrafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=75 $sample $tempGrib
check $tempGrib 'Total column of chloropentafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=76 $sample $tempGrib
check $tempGrib 'Total column of tetrachloromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=77 $sample $tempGrib
check $tempGrib 'Total column of methyl chloroform'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Total column of methyl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Total column of chlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Total column of methyl bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Total column of dibromodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=82 $sample $tempGrib
check $tempGrib 'Total column of bromochlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Total column of trifluorobromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=84 $sample $tempGrib
check $tempGrib 'Total column of cbrf2cbrf2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=85 $sample $tempGrib
check $tempGrib 'Total column of sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=86 $sample $tempGrib
check $tempGrib 'Total column of nitrous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=87 $sample $tempGrib
check $tempGrib 'Total column of alkanes low oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=88 $sample $tempGrib
check $tempGrib 'Total column of alkanes med oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Total column of alkanes high oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Total column of terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=91 $sample $tempGrib
check $tempGrib 'Total column of internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Total column of ethylperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Total column of butadiene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Total column of ethyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=95 $sample $tempGrib
check $tempGrib 'Total column of a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=96 $sample $tempGrib
check $tempGrib 'Total column of acetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=97 $sample $tempGrib
check $tempGrib 'Total column of d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=98 $sample $tempGrib
check $tempGrib 'Total column of acetaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=99 $sample $tempGrib
check $tempGrib 'Total column of toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Total column of xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Total column of glycolaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Total column of cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Total column of acetaldehyde and higher'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=104 $sample $tempGrib
check $tempGrib 'Total column of peracetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=105 $sample $tempGrib
check $tempGrib 'Total column of ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=106 $sample $tempGrib
check $tempGrib 'Total column of hoch2ch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=107 $sample $tempGrib
check $tempGrib 'Total column of glyoxal'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=108 $sample $tempGrib
check $tempGrib 'Total column of hoch2ch2o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=109 $sample $tempGrib
check $tempGrib 'Total column of unsaturated dicarbonyls'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Total column of methacrolein'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Total column of unsaturated hydroxy dicarbonyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=112 $sample $tempGrib
check $tempGrib 'Total column of isopropyldioxidanyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=113 $sample $tempGrib
check $tempGrib 'Total column of hydroxy ketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=114 $sample $tempGrib
check $tempGrib 'Total column of isopropyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=115 $sample $tempGrib
check $tempGrib 'Total column of c3h6oho2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=116 $sample $tempGrib
check $tempGrib 'Total column of c3h6ohooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=117 $sample $tempGrib
check $tempGrib 'Total column of higher organic peroxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=118 $sample $tempGrib
check $tempGrib 'Total column of hydroxyacetone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Total column of peroxyacetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Total column of ch3coch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from c2h6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from hc3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=123 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from hc5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Total column of lumped alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from hc8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Total column of lumped alkanes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from c2h4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Total column of c4h8o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Total column of c4h9o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Total column of ch3coch(oo)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from c5h8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Total column of ch3coch(ooh)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Total column of ch2=c(ch3)co3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Total column of methylvinylketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Total column of phenoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Total column of ch3c(o)ch(oo)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Total column of h3c(o)ch(ooh)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Total column of unsaturated pans'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Total column of unsaturated acyl peroxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Total column of peroxy radical from ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Total column of c5h11o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Total column of no3-alkenes adduct reacting to form carbonitrates'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Total column of c5h11ooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Total column of no3-alkenes adduct reacting via decomposition'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Total column of hoch2c(ch3)=chcho'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Total column of c5h6o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Total column of trop sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Total column of oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Total column of ch2chc(ch3)(oo)ch2ono2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Total column of c3 organic nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Total column of chlorine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Total column of bromine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Total column of hoch2c(ooh)(ch3)chchoh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Total column of hoch2c(ooh)(ch3)ch=ch2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Total column of lumped aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Total column of dimethyl sulfoxyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Total column of c7h9o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Total column of c7h10o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Total column of hydrogensulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=167 $sample $tempGrib
check $tempGrib 'Total column of c7h10o6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=168 $sample $tempGrib
check $tempGrib 'Total column of all nitrogen oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Total column of chlorine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Total column of c10h16(oh)(oo)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Total column of bromine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Total column of c10h18o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Total column of nitrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Total column of chlorine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Total column of chlorine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Total column of bromine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Total column of hydrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Total column of methyl group'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Total column of aromatic-ho from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Total column of aromatic-ho from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Total column of ammonium nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Total column of aromatic-ho from csl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Total column of secondary organic aerosol type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Total column of secondary organic aerosol type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Total column of secondary organic aerosol type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Total column of condensable gas type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Total column of condensable gas type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=188 $sample $tempGrib
check $tempGrib 'Total column of condensable gas type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Total column of sulfur trioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=190 $sample $tempGrib
check $tempGrib 'Total column of carbonyl sulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=191 $sample $tempGrib
check $tempGrib 'Total column of bromine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=192 $sample $tempGrib
check $tempGrib 'Total column of bromine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=193 $sample $tempGrib
check $tempGrib 'Total column of bromine monochloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Total column of bromine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Total column of dibromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Total column of methoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Total column of tribromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Total column of asymmetric chlorine dioxide radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Total column of hydrogen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Total column of hydrogen chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Total column of formyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Total column of hydrogen fluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Total column of oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Total column of excited oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Total column of ground state oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=218,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Total column of stratospheric aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Ozone emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Nitrogen oxides emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Hydrogen peroxide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Methane emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Carbon monoxide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Nitric acid emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Methyl peroxide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=8 $sample $tempGrib
check $tempGrib 'Formaldehyde emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Paraffins emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Ethene emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Olefins emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Aldehydes emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Peroxyacetyl nitrate emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Peroxides emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Organic nitrates emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Isoprene emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Sulfur dioxide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Dimethyl sulfide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Ammonia emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Sulfate emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Ammonium emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Methane sulfonic acid emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Methyl glyoxal emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Stratospheric ozone emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Radon emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Lead emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Nitrogen monoxide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=28 $sample $tempGrib
check $tempGrib 'Hydroperoxy radical emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Methylperoxy radical emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Hydroxyl radical emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Nitrogen dioxide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Nitrate radical emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Dinitrogen pentoxide emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Pernitric acid emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Peroxy acetyl radical emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Organic ethers emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=37 $sample $tempGrib
check $tempGrib 'PAR budget corrector emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=38 $sample $tempGrib
check $tempGrib 'NO to NO2 operator emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=39 $sample $tempGrib
check $tempGrib 'NO to alkyl nitrate operator emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Amine emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Polar stratospheric cloud emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Methanol emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Formic acid emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Methacrylic acid emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Ethane emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Ethanol emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Propane emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Propene emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Terpenes emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Methacrolein MVK  emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Nitrate emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Acetone emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Acetone product emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=54 $sample $tempGrib
check $tempGrib 'IC3H7O2 emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=55 $sample $tempGrib
check $tempGrib 'HYPROPO2 emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Nitrogen oxides Transp emissions'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Emissions of carbon dioxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Emissions of nitrous oxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Emissions of water vapour (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Emissions of oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Emissions of singlet oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Emissions of singlet delta oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Emissions of chlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Emissions of chlorine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Emissions of hypochlorous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Emissions of chlorine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Emissions of nitryl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=68 $sample $tempGrib
check $tempGrib 'Emissions of hydrogen bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=69 $sample $tempGrib
check $tempGrib 'Emissions of dichlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Emissions of hypobromous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Emissions of trichlorofluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=72 $sample $tempGrib
check $tempGrib 'Emissions of dichlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=73 $sample $tempGrib
check $tempGrib 'Emissions of trichlorotrifluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=74 $sample $tempGrib
check $tempGrib 'Emissions of dichlorotetrafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=75 $sample $tempGrib
check $tempGrib 'Emissions of chloropentafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=76 $sample $tempGrib
check $tempGrib 'Emissions of tetrachloromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=77 $sample $tempGrib
check $tempGrib 'Emissions of methyl chloroform'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Emissions of methyl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Emissions of chlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Emissions of methyl bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Emissions of dibromodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=82 $sample $tempGrib
check $tempGrib 'Emissions of bromochlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Emissions of trifluorobromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=84 $sample $tempGrib
check $tempGrib 'Emissions of cbrf2cbrf2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=85 $sample $tempGrib
check $tempGrib 'Emissions of sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=86 $sample $tempGrib
check $tempGrib 'Emissions of nitrous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=87 $sample $tempGrib
check $tempGrib 'Emissions of alkanes low oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=88 $sample $tempGrib
check $tempGrib 'Emissions of alkanes med oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Emissions of alkanes high oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Emissions of terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=91 $sample $tempGrib
check $tempGrib 'Emissions of internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Emissions of ethylperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Emissions of butadiene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Emissions of ethyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=95 $sample $tempGrib
check $tempGrib 'Emissions of a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=96 $sample $tempGrib
check $tempGrib 'Emissions of acetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=97 $sample $tempGrib
check $tempGrib 'Emissions of d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=98 $sample $tempGrib
check $tempGrib 'Emissions of acetaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=99 $sample $tempGrib
check $tempGrib 'Emissions of toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Emissions of xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Emissions of glycolaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Emissions of cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Emissions of acetaldehyde and higher'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=104 $sample $tempGrib
check $tempGrib 'Emissions of peracetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=105 $sample $tempGrib
check $tempGrib 'Emissions of ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=106 $sample $tempGrib
check $tempGrib 'Emissions of hoch2ch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=107 $sample $tempGrib
check $tempGrib 'Emissions of glyoxal'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=108 $sample $tempGrib
check $tempGrib 'Emissions of hoch2ch2o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=109 $sample $tempGrib
check $tempGrib 'Emissions of unsaturated dicarbonyls'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Emissions of methacrolein'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Emissions of unsaturated hydroxy dicarbonyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=112 $sample $tempGrib
check $tempGrib 'Emissions of isopropyldioxidanyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=113 $sample $tempGrib
check $tempGrib 'Emissions of hydroxy ketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=114 $sample $tempGrib
check $tempGrib 'Emissions of isopropyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=115 $sample $tempGrib
check $tempGrib 'Emissions of c3h6oho2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=116 $sample $tempGrib
check $tempGrib 'Emissions of c3h6ohooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=117 $sample $tempGrib
check $tempGrib 'Emissions of higher organic peroxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=118 $sample $tempGrib
check $tempGrib 'Emissions of hydroxyacetone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Emissions of peroxyacetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Emissions of ch3coch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from c2h6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from hc3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=123 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from hc5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Emissions of lumped alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from hc8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Emissions of lumped alkanes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from c2h4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Emissions of c4h8o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Emissions of c4h9o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Emissions of ch3coch(oo)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from c5h8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Emissions of ch3coch(ooh)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Emissions of ch2=c(ch3)co3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Emissions of methylvinylketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Emissions of phenoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Emissions of ch3c(o)ch(oo)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Emissions of h3c(o)ch(ooh)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Emissions of unsaturated pans'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Emissions of unsaturated acyl peroxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Emissions of peroxy radical from ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Emissions of c5h11o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Emissions of no3-alkenes adduct reacting to form carbonitrates'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Emissions of c5h11ooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Emissions of no3-alkenes adduct reacting via decomposition'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Emissions of hoch2c(ch3)=chcho'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Emissions of c5h6o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Emissions of trop sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Emissions of oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Emissions of ch2chc(ch3)(oo)ch2ono2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Emissions of c3 organic nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Emissions of chlorine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Emissions of bromine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Emissions of hoch2c(ooh)(ch3)chchoh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Emissions of hoch2c(ooh)(ch3)ch=ch2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Emissions of lumped aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Emissions of dimethyl sulfoxyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Emissions of c7h9o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Emissions of c7h10o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Emissions of hydrogensulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=167 $sample $tempGrib
check $tempGrib 'Emissions of c7h10o6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=168 $sample $tempGrib
check $tempGrib 'Emissions of all nitrogen oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Emissions of chlorine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Emissions of c10h16(oh)(oo)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Emissions of bromine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Emissions of c10h18o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Emissions of nitrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Emissions of chlorine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Emissions of chlorine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Emissions of bromine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Emissions of hydrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Emissions of methyl group'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Emissions of aromatic-ho from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Emissions of aromatic-ho from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Emissions of ammonium nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Emissions of aromatic-ho from csl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Emissions of secondary organic aerosol type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Emissions of secondary organic aerosol type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Emissions of secondary organic aerosol type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Emissions of condensable gas type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Emissions of condensable gas type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=188 $sample $tempGrib
check $tempGrib 'Emissions of condensable gas type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Emissions of sulfur trioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=190 $sample $tempGrib
check $tempGrib 'Emissions of carbonyl sulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=191 $sample $tempGrib
check $tempGrib 'Emissions of bromine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=192 $sample $tempGrib
check $tempGrib 'Emissions of bromine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=193 $sample $tempGrib
check $tempGrib 'Emissions of bromine monochloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Emissions of bromine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Emissions of dibromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Emissions of methoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Emissions of tribromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Emissions of asymmetric chlorine dioxide radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Emissions of hydrogen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Emissions of hydrogen chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Emissions of formyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Emissions of hydrogen fluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Emissions of oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Emissions of excited oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Emissions of ground state oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Emissions of stratospheric aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=207 $sample $tempGrib
check $tempGrib 'Wildfire flux of paraffins'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Wildfire flux of olefines'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Wildfire flux of aldehydes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Wildfire flux of ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Wildfire flux of f a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Wildfire flux of  toluene less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=213 $sample $tempGrib
check $tempGrib 'Wildfire flux of xylene more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Wildfire flux of d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Wildfire flux of  terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Wildfire flux of  alkanes low oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Wildfire flux of alkanes med oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Wildfire flux of alkanes high oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Wildfire flux of hydrogen cyanide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=219,parameterNumber=220 $sample $tempGrib
check $tempGrib 'Wildfire flux of acetonitrile'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Ozone deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Nitrogen oxides deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Hydrogen peroxide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Methane deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Carbon monoxide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Nitric acid deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Methyl peroxide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=8 $sample $tempGrib
check $tempGrib 'Formaldehyde deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Paraffins deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Ethene deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Olefins deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Aldehydes deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Peroxyacetyl nitrate deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Peroxides deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Organic nitrates deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Isoprene deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Sulfur dioxide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Dimethyl sulfide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Ammonia deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Sulfate deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Ammonium deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Methane sulfonic acid deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Methyl glyoxal deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Stratospheric ozone deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Radon deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Lead deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Nitrogen monoxide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=28 $sample $tempGrib
check $tempGrib 'Hydroperoxy radical deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Methylperoxy radical deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Hydroxyl radical deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Nitrogen dioxide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Nitrate radical deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Dinitrogen pentoxide deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Pernitric acid deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Peroxy acetyl radical deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Organic ethers deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=37 $sample $tempGrib
check $tempGrib 'PAR budget corrector deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=38 $sample $tempGrib
check $tempGrib 'NO to NO2 operator deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=39 $sample $tempGrib
check $tempGrib 'NO to alkyl nitrate operator deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Amine deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Polar stratospheric cloud deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Methanol deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Formic acid deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Methacrylic acid deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Ethane deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Ethanol deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Propane deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Propene deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Terpenes deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Methacrolein MVK  deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Nitrate deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Acetone deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Acetone product deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=54 $sample $tempGrib
check $tempGrib 'IC3H7O2 deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=55 $sample $tempGrib
check $tempGrib 'HYPROPO2 deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Nitrogen oxides Transp deposition velocity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of carbon dioxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of nitrous oxide (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of water vapour (chemistry)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of singlet oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of singlet delta oxygen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hypochlorous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of nitryl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=68 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydrogen bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=69 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of dichlorine dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hypobromous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of trichlorofluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=72 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of dichlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=73 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of trichlorotrifluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=74 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of dichlorotetrafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=75 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chloropentafluoroethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=76 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of tetrachloromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=77 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of methyl chloroform'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of methyl chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of methyl bromide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of dibromodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=82 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromochlorodifluoromethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of trifluorobromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=84 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of cbrf2cbrf2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=85 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=86 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of nitrous acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=87 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of alkanes low oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=88 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of alkanes med oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of alkanes high oh rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=91 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ethylperoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of butadiene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ethyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=95 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=96 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of acetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=97 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=98 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of acetaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=99 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of glycolaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of acetaldehyde and higher'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=104 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peracetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=105 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=106 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hoch2ch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=107 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of glyoxal'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=108 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hoch2ch2o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=109 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of unsaturated dicarbonyls'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of methacrolein'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of unsaturated hydroxy dicarbonyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=112 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of isopropyldioxidanyl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=113 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydroxy ketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=114 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of isopropyl hydroperoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=115 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c3h6oho2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=116 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c3h6ohooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=117 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of higher organic peroxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=118 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydroxyacetone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=119 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxyacetic acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=120 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ch3coch2o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from c2h6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from hc3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=123 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from hc5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of lumped alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from hc8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of lumped alkanes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from c2h4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c4h8o'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from terminal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c4h9o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from internal alkenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ch3coch(oo)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from c5h8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ch3coch(ooh)ch3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from a-pinene cyclic terpenes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ch2=c(ch3)co3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from d-limonene cyclic diene'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of methylvinylketone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of phenoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ch3c(o)ch(oo)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of h3c(o)ch(ooh)ch2oh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from cresol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of unsaturated pans'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of unsaturated acyl peroxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of peroxy radical from ketones'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c5h11o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of no3-alkenes adduct reacting to form carbonitrates'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c5h11ooh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of no3-alkenes adduct reacting via decomposition'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hoch2c(ch3)=chcho'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c5h6o2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of trop sulfuric acid'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ch2chc(ch3)(oo)ch2ono2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c3 organic nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromine oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hoch2c(ooh)(ch3)chchoh'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hoch2c(ooh)(ch3)ch=ch2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of lumped aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of dimethyl sulfoxyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c7h9o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c7h10o5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydrogensulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=167 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c7h10o6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=168 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of all nitrogen oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c10h16(oh)(oo)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromine family'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of c10h18o3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of nitrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of chlorine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromine monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydrogen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of methyl group'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of aromatic-ho from toluene and less reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of aromatic-ho from xylene and more reactive aromatics'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ammonium nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of aromatic-ho from csl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of secondary organic aerosol type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of secondary organic aerosol type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of secondary organic aerosol type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of condensable gas type 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of condensable gas type 2a'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=188 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of condensable gas type 2b'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of sulfur trioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=190 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of carbonyl sulfide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=191 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromine atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=192 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromine'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=193 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromine monochloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of bromine nitrate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of dibromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of methoxy radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of tribromomethane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of asymmetric chlorine dioxide radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydrogen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydrogen chloride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of formyl radical'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of hydrogen fluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of excited oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of ground state oxygen atom'

${tools_dir}/grib_set -s discipline=192,parameterCategory=221,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Dry deposition velocity of stratospheric aerosol'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Horizontal visibility'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Soil wetness index in layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Soil wetness index in layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Soil wetness index in layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Soil wetness index in layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=91 $sample $tempGrib
check $tempGrib 'Canopy cover fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Soil texture fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Volumetric soil moisture'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Evaporation from the top of canopy'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Evaporation from bare soil'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Evaporation from open water surfaces excluding oceans'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Evaporation from vegetation transpiration'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=248 $sample $tempGrib
check $tempGrib 'Surface short wave-effective total cloudiness'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=250 $sample $tempGrib
check $tempGrib 'Irrigation fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=252 $sample $tempGrib
check $tempGrib 'Irrigation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Surface long wave-effective total cloudiness'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Stream function gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Velocity potential gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Potential temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Equivalent potential temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Saturated equivalent potential temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=11 $sample $tempGrib
check $tempGrib 'U component of divergent wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=12 $sample $tempGrib
check $tempGrib 'V component of divergent wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=13 $sample $tempGrib
check $tempGrib 'U component of rotational wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=14 $sample $tempGrib
check $tempGrib 'V component of rotational wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Unbalanced component of temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Unbalanced component of logarithm of surface pressure gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Unbalanced component of divergence gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Reserved for future unbalanced components'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Reserved for future unbalanced components'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Lake cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Low vegetation cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=28 $sample $tempGrib
check $tempGrib 'High vegetation cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Type of low vegetation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Type of high vegetation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Sea-ice cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Snow albedo gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Snow density gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Sea surface temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 1 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 2 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 3 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Ice surface temperature layer 4 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 1 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 2 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 3 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 4 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Soil type gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Snow evaporation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Snowmelt gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Solar duration gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Direct solar radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Magnitude of turbulent surface stress gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=49 $sample $tempGrib
check $tempGrib '10 metre wind gust gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Large-scale precipitation fraction gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Montgomery potential gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Pressure gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Downward UV radiation at the surface gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Photosynthetically active radiation at the surface gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Convective available potential energy gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Potential vorticity gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Total precipitation from observations gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Observation count gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Start time for skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Finish time for skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Skin temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Leaf area index, low vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Leaf area index, high vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Biome cover, low vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Biome cover, high vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Total column liquid water'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Total column ice water'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=121 $sample $tempGrib
check $tempGrib 'Maximum temperature at 2 metres gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=122 $sample $tempGrib
check $tempGrib 'Minimum temperature at 2 metres gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=123 $sample $tempGrib
check $tempGrib '10 metre wind gust in the last 6 hours gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Vertically integrated total energy'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Generic parameter for sensitive area prediction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Atmospheric tide gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Budget values gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Geopotential gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=131 $sample $tempGrib
check $tempGrib 'U component of wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=132 $sample $tempGrib
check $tempGrib 'V component of wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Specific humidity gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Surface pressure gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=135 $sample $tempGrib
check $tempGrib 'vertical velocity (pressure) gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Total column water gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Total column water vapour gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Vorticity (relative) gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Soil temperature level 1 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Soil wetness level 1 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Snow depth gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Stratiform precipitation (Large-scale precipitation) gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Convective precipitation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Snowfall (convective + stratiform) gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Boundary layer dissipation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Surface sensible heat flux gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Surface latent heat flux gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Charnock gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Surface net radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Top net radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Mean sea level pressure gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Logarithm of surface pressure gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Short-wave heating rate gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Long-wave heating rate gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Divergence gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Height gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Relative humidity gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Tendency of surface pressure gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Boundary layer height gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Standard deviation of orography gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Anisotropy of sub-gridscale orography gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Angle of sub-gridscale orography gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Slope of sub-gridscale orography gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Total cloud cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=165 $sample $tempGrib
check $tempGrib '10 metre U wind component gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=166 $sample $tempGrib
check $tempGrib '10 metre V wind component gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=167 $sample $tempGrib
check $tempGrib '2 metre temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=168 $sample $tempGrib
check $tempGrib '2 metre dewpoint temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Surface solar radiation downwards gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Soil temperature level 2 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Soil wetness level 2 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Land-sea mask gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Surface roughness gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Albedo gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Surface thermal radiation downwards gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Surface net solar radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Top net solar radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Top net thermal radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=180 $sample $tempGrib
check $tempGrib 'East-West surface stress gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=181 $sample $tempGrib
check $tempGrib 'North-South surface stress gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Evaporation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Soil temperature level 3 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Soil wetness level 3 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Convective cloud cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Low cloud cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Medium cloud cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=188 $sample $tempGrib
check $tempGrib 'High cloud cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Sunshine duration gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=190 $sample $tempGrib
check $tempGrib 'East-West component of sub-gridscale orographic variance gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=191 $sample $tempGrib
check $tempGrib 'North-South component of sub-gridscale orographic variance gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=192 $sample $tempGrib
check $tempGrib 'North-West/South-East component of sub-gridscale orographic variance gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=193 $sample $tempGrib
check $tempGrib 'North-East/South-West component of sub-gridscale orographic variance gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Brightness temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Longitudinal component of gravity wave stress gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Meridional component of gravity wave stress gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Gravity wave dissipation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Skin reservoir content gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Vegetation fraction gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Variance of sub-gridscale orography gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Maximum temperature at 2 metres since previous post-processing gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Minimum temperature at 2 metres since previous post-processing gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Ozone mass mixing ratio gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Precipitation analysis weights gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Runoff gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Total column ozone gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=207 $sample $tempGrib
check $tempGrib '10 metre wind speed gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Top net solar radiation, clear sky gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Top net thermal radiation, clear sky gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Surface net solar radiation, clear sky gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation, clear sky gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=212 $sample $tempGrib
check $tempGrib 'TOA incident solar radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Diabatic heating by radiation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Diabatic heating by vertical diffusion gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Diabatic heating by cumulus convection gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Diabatic heating large-scale condensation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Vertical diffusion of zonal wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Vertical diffusion of meridional wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=220 $sample $tempGrib
check $tempGrib 'East-West gravity wave drag tendency gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=221 $sample $tempGrib
check $tempGrib 'North-South gravity wave drag tendency gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=222 $sample $tempGrib
check $tempGrib 'Convective tendency of zonal wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=223 $sample $tempGrib
check $tempGrib 'Convective tendency of meridional wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Vertical diffusion of humidity gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Humidity tendency by cumulus convection gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=226 $sample $tempGrib
check $tempGrib 'Humidity tendency by large-scale condensation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=227 $sample $tempGrib
check $tempGrib 'Change from removal of negative humidity gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total precipitation gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Instantaneous X surface stress gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=230 $sample $tempGrib
check $tempGrib 'Instantaneous Y surface stress gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=231 $sample $tempGrib
check $tempGrib 'Instantaneous surface heat flux gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=232 $sample $tempGrib
check $tempGrib 'Instantaneous moisture flux gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=233 $sample $tempGrib
check $tempGrib 'Apparent surface humidity gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=234 $sample $tempGrib
check $tempGrib 'Logarithm of surface roughness length for heat gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=235 $sample $tempGrib
check $tempGrib 'Skin temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=236 $sample $tempGrib
check $tempGrib 'Soil temperature level 4 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=237 $sample $tempGrib
check $tempGrib 'Soil wetness level 4 gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=238 $sample $tempGrib
check $tempGrib 'Temperature of snow layer gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=239 $sample $tempGrib
check $tempGrib 'Convective snowfall gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=240 $sample $tempGrib
check $tempGrib 'Large scale snowfall gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=241 $sample $tempGrib
check $tempGrib 'Accumulated cloud fraction tendency gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=242 $sample $tempGrib
check $tempGrib 'Accumulated liquid water tendency gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=243 $sample $tempGrib
check $tempGrib 'Forecast albedo gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=244 $sample $tempGrib
check $tempGrib 'Forecast surface roughness gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=245 $sample $tempGrib
check $tempGrib 'Forecast logarithm of surface roughness for heat gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=246 $sample $tempGrib
check $tempGrib 'Specific cloud liquid water content gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=247 $sample $tempGrib
check $tempGrib 'Specific cloud ice water content gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=248 $sample $tempGrib
check $tempGrib 'Cloud cover gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=249 $sample $tempGrib
check $tempGrib 'Accumulated ice water tendency gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=250 $sample $tempGrib
check $tempGrib 'Ice age gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=251 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of temperature gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=252 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of humidity gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=253 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of zonal wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=254 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of meridional wind gradient'

${tools_dir}/grib_set -s discipline=192,parameterCategory=129,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Top solar radiation upward'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Top thermal radiation upward'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Top solar radiation upward, clear sky'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Top thermal radiation upward, clear sky'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Cloud liquid water'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=213 $sample $tempGrib
check $tempGrib 'Cloud fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Diabatic heating by radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Diabatic heating by vertical diffusion'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Diabatic heating by cumulus convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Diabatic heating by large-scale condensation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Vertical diffusion of zonal wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Vertical diffusion of meridional wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=220 $sample $tempGrib
check $tempGrib 'East-West gravity wave drag'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=221 $sample $tempGrib
check $tempGrib 'North-South gravity wave drag'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Vertical diffusion of humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Humidity tendency by cumulus convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=226 $sample $tempGrib
check $tempGrib 'Humidity tendency by large-scale condensation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=230 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of zonal wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=130,parameterNumber=231 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of meridional wind'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=1 $sample $tempGrib
check $tempGrib '2m temperature anomaly of at least +2K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=2 $sample $tempGrib
check $tempGrib '2m temperature anomaly of at least +1K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=3 $sample $tempGrib
check $tempGrib '2m temperature anomaly of at least 0K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=4 $sample $tempGrib
check $tempGrib '2m temperature anomaly of at most -1K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=5 $sample $tempGrib
check $tempGrib '2m temperature anomaly of at most -2K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Total precipitation anomaly of at least 20 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Total precipitation anomaly of at least 10 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=8 $sample $tempGrib
check $tempGrib 'Total precipitation anomaly of at least 0 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Surface temperature anomaly of at least 0K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Mean sea level pressure anomaly of at least 0 Pa'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Height of 0 degree isotherm probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Height of snowfall limit probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Showalter index probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Whiting index probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Temperature anomaly less than -2 K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Temperature anomaly of at least +2 K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Temperature anomaly less than -8 K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Temperature anomaly less than -4 K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Temperature anomaly greater than +4 K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Temperature anomaly greater than +8 K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=49 $sample $tempGrib
check $tempGrib '10 metre wind gust probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Convective available potential energy probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Total precipitation less than 0.1 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Total precipitation rate less than 1 mm/day'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Total precipitation rate of at least 3 mm/day'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Total precipitation rate of at least 5 mm/day'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=68 $sample $tempGrib
check $tempGrib '10 metre Wind speed of at least 10 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=69 $sample $tempGrib
check $tempGrib '10 metre Wind speed of at least 15 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=73 $sample $tempGrib
check $tempGrib '2 metre temperature less than 273.15 K'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Mean wave period of at least 8 s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Mean wave period of at least 10 s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Mean wave period of at least 12 s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Mean wave period of at least 15 s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Geopotential probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Temperature anomaly probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Soil temperature level 1 probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Snowfall (convective + stratiform) probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Mean sea level pressure probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Total cloud cover probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=165 $sample $tempGrib
check $tempGrib '10 metre speed probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=167 $sample $tempGrib
check $tempGrib '2 metre temperature probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total precipitation probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Significant wave height probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=232 $sample $tempGrib
check $tempGrib 'Mean wave period probability'

${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=1 $sample $tempGrib
check $tempGrib '2m temperature probability less than -10 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=2 $sample $tempGrib
check $tempGrib '2m temperature probability less than -5 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=3 $sample $tempGrib
check $tempGrib '2m temperature probability less than 0 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=4 $sample $tempGrib
check $tempGrib '2m temperature probability less than 5 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=5 $sample $tempGrib
check $tempGrib '2m temperature probability less than 10 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=6 $sample $tempGrib
check $tempGrib '2m temperature probability greater than 25 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=7 $sample $tempGrib
check $tempGrib '2m temperature probability greater than 30 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=8 $sample $tempGrib
check $tempGrib '2m temperature probability greater than 35 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=9 $sample $tempGrib
check $tempGrib '2m temperature probability greater than 40 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=10 $sample $tempGrib
check $tempGrib '2m temperature probability greater than 45 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature probability less than -10 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature probability less than -5 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=13 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature probability less than 0 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=14 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature probability less than 5 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=15 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature probability less than 10 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature probability greater than 25 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature probability greater than 30 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature probability greater than 35 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature probability greater than 40 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature probability greater than 45 C'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=21 $sample $tempGrib
check $tempGrib '10 metre wind speed probability of at least 10 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=22 $sample $tempGrib
check $tempGrib '10 metre wind speed probability of at least 15 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=23 $sample $tempGrib
check $tempGrib '10 metre wind speed probability of at least 20 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=24 $sample $tempGrib
check $tempGrib '10 metre wind speed probability of at least 35 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=25 $sample $tempGrib
check $tempGrib '10 metre wind speed probability of at least 50 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=26 $sample $tempGrib
check $tempGrib '10 metre wind gust probability of at least 20 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=27 $sample $tempGrib
check $tempGrib '10 metre wind gust probability of at least 35 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=28 $sample $tempGrib
check $tempGrib '10 metre wind gust probability of at least 50 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=29 $sample $tempGrib
check $tempGrib '10 metre wind gust probability of at least 75 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=30 $sample $tempGrib
check $tempGrib '10 metre wind gust probability of at least 100 m/s'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 1 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 5 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 10 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 20 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 40 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 60 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 80 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 100 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 150 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 200 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Total precipitation probability of at least 300 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 1 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 5 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 10 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 20 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 40 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 60 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 80 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 100 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 150 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 200 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Snowfall probability of at least 300 mm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 10%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 20%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=55 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 30%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 40%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 50%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 60%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 70%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 80%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 90%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Total Cloud Cover probability greater than 99%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=63 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 10%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=64 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 20%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=65 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 30%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=66 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 40%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=67 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 50%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=68 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 60%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=69 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 70%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=70 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 80%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=71 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 90%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=72 $sample $tempGrib
check $tempGrib 'High Cloud Cover probability greater than 99%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=73 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 10%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=74 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 20%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=75 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 30%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=76 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 40%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=77 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 50%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 60%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 70%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 80%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 90%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=82 $sample $tempGrib
check $tempGrib 'Medium Cloud Cover probability greater than 99%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 10%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=84 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 20%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=85 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 30%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=86 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 40%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=87 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 50%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=88 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 60%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 70%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 80%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=91 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 90%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=133,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Low Cloud Cover probability greater than 99%'

${tools_dir}/grib_set -s discipline=192,parameterCategory=140,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Maximum of significant wave height'

${tools_dir}/grib_set -s discipline=192,parameterCategory=140,parameterNumber=250 $sample $tempGrib
check $tempGrib '2D wave spectra (multiple)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=140,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Ocean potential temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Ocean salinity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Ocean potential density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Ocean U wind component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Ocean V wind component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Ocean W wind component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Richardson number'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=139 $sample $tempGrib
check $tempGrib 'U*V product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=140 $sample $tempGrib
check $tempGrib 'U*T product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=141 $sample $tempGrib
check $tempGrib 'V*T product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=142 $sample $tempGrib
check $tempGrib 'U*U product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=143 $sample $tempGrib
check $tempGrib 'V*V product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=144 $sample $tempGrib
check $tempGrib 'UV - U~V~'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=145 $sample $tempGrib
check $tempGrib 'UT - U~T~'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=146 $sample $tempGrib
check $tempGrib 'VT - V~T~'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=147 $sample $tempGrib
check $tempGrib 'UU - U~U~'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=148 $sample $tempGrib
check $tempGrib 'VV - V~V~'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Sea level'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Barotropic stream function'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Mixed layer depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=168 $sample $tempGrib
check $tempGrib 'U stress'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=169 $sample $tempGrib
check $tempGrib 'V stress'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Turbulent kinetic energy input'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Net surface heat flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=172 $sample $tempGrib
check $tempGrib 'Surface solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=173 $sample $tempGrib
check $tempGrib 'P-E'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Diagnosed sea surface temperature error'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Heat flux correction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Observed sea surface temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Observed heat flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=150,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=128 $sample $tempGrib
check $tempGrib 'In situ Temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Modulus of strain rate tensor'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Vertical viscosity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Vertical diffusivity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Bottom level Depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Richardson number'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=140 $sample $tempGrib
check $tempGrib 'UV product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=141 $sample $tempGrib
check $tempGrib 'UT product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=142 $sample $tempGrib
check $tempGrib 'VT product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=143 $sample $tempGrib
check $tempGrib 'UU product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=144 $sample $tempGrib
check $tempGrib 'VV product'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Sea level previous timestep'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Ocean barotropic stream function'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Mixed layer depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Steric height'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Curl of Wind Stress'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Divergence of wind stress'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Turbulent kinetic energy input'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Net surface heat flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Absorbed solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Precipitation - evaporation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Specified sea surface temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Specified surface heat flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Diagnosed sea surface temperature error'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Heat flux correction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Average potential temperature in the upper 300m'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Vertically integrated zonal velocity (previous time step)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Vertically Integrated meridional velocity (previous time step)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=167 $sample $tempGrib
check $tempGrib 'Vertically integrated zonal volume transport'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=168 $sample $tempGrib
check $tempGrib 'Vertically integrated meridional volume transport'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Vertically integrated zonal heat transport'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Vertically integrated meridional heat transport'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Layer Thickness at scalar points'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Layer Thickness at vector points'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Potential temperature increment'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Potential temperature analysis error'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Background potential temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Analysed potential temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Potential temperature background error'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Analysed salinity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Salinity increment'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Estimated Bias in Temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Estimated Bias in Salinity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Zonal Velocity increment (from balance operator)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=188 $sample $tempGrib
check $tempGrib 'Meridional Velocity increment (from balance operator)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=190 $sample $tempGrib
check $tempGrib 'Salinity increment (from salinity data)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=191 $sample $tempGrib
check $tempGrib 'Salinity analysis error'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=192 $sample $tempGrib
check $tempGrib 'Background Salinity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Salinity background error'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Estimated temperature bias from assimilation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Estimated salinity bias from assimilation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Temperature increment from relaxation term'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Salinity increment from relaxation term'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Bias in the zonal pressure gradient (applied)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Bias in the meridional pressure gradient (applied)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Estimated temperature bias from relaxation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Estimated salinity bias from relaxation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=207 $sample $tempGrib
check $tempGrib 'First guess bias in temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=208 $sample $tempGrib
check $tempGrib 'First guess bias in salinity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Applied bias in pressure'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=210 $sample $tempGrib
check $tempGrib 'FG bias in pressure'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Bias in temperature(applied)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Bias in salinity (applied)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=151,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=49 $sample $tempGrib
check $tempGrib '10 metre wind gust during averaging time'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=135 $sample $tempGrib
check $tempGrib 'vertical velocity (pressure)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Precipitable water content'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Soil wetness level 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Large-scale precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Convective precipitation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Snowfall'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Height'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Relative humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Soil wetness level 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=180 $sample $tempGrib
check $tempGrib 'East-West surface stress'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=181 $sample $tempGrib
check $tempGrib 'North-South surface stress'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Evaporation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Soil wetness level 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Percentage of vegetation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Runoff'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=207 $sample $tempGrib
check $tempGrib 'Covariance of temperature and geopotential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Covariance of specific humidity and geopotential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Covariance of specific humidity and temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Covariance of U component and geopotential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=213 $sample $tempGrib
check $tempGrib 'Covariance of U component and temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Covariance of U component and specific humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Covariance of V component and geopotential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Covariance of V component and temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Covariance of V component and specific humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Covariance of V component and U component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=221 $sample $tempGrib
check $tempGrib 'Covariance of W component and geopotential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=222 $sample $tempGrib
check $tempGrib 'Covariance of W component and temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=223 $sample $tempGrib
check $tempGrib 'Covariance of W component and specific humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Covariance of W component and U component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Covariance of W component and V component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=231 $sample $tempGrib
check $tempGrib 'Instantaneous surface heat flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=239 $sample $tempGrib
check $tempGrib 'Convective snowfall'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=240 $sample $tempGrib
check $tempGrib 'Large scale snowfall'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=241 $sample $tempGrib
check $tempGrib 'Cloud liquid water content'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=242 $sample $tempGrib
check $tempGrib 'Cloud cover'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=243 $sample $tempGrib
check $tempGrib 'Forecast albedo'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=246 $sample $tempGrib
check $tempGrib '10 metre wind speed'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=247 $sample $tempGrib
check $tempGrib 'Momentum flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=249 $sample $tempGrib
check $tempGrib 'Gravity wave dissipation flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=160,parameterNumber=254 $sample $tempGrib
check $tempGrib 'Heaviside beta function'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Covariance of v component/geopotential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Covariance of v component/temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Covariance of v component/specific humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Covariance of v component/u component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=220 $sample $tempGrib
check $tempGrib 'Variance of v component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=221 $sample $tempGrib
check $tempGrib 'Covariance of omega/geopotential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=222 $sample $tempGrib
check $tempGrib 'Covariance of omega/temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=223 $sample $tempGrib
check $tempGrib 'Covariance of omega/specific humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Covariance of omega/u component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Covariance of omega/v component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=226 $sample $tempGrib
check $tempGrib 'Variance of omega'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=227 $sample $tempGrib
check $tempGrib 'Variance of surface pressure'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Variance of relative humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=230 $sample $tempGrib
check $tempGrib 'Covariance of u component/ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=231 $sample $tempGrib
check $tempGrib 'Covariance of v component/ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=232 $sample $tempGrib
check $tempGrib 'Covariance of omega/ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=233 $sample $tempGrib
check $tempGrib 'Variance of ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=162,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=170,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Total soil moisture'

${tools_dir}/grib_set -s discipline=192,parameterCategory=170,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Soil wetness level 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=170,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Top net thermal radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Stream function anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Velocity potential anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Potential temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Equivalent potential temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Saturated equivalent potential temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=11 $sample $tempGrib
check $tempGrib 'U component of divergent wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=12 $sample $tempGrib
check $tempGrib 'V component of divergent wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=13 $sample $tempGrib
check $tempGrib 'U component of rotational wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=14 $sample $tempGrib
check $tempGrib 'V component of rotational wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Unbalanced component of temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Unbalanced component of logarithm of surface pressure anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Unbalanced component of divergence anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Lake cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Low vegetation cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=28 $sample $tempGrib
check $tempGrib 'High vegetation cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=29 $sample $tempGrib
check $tempGrib 'Type of low vegetation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=30 $sample $tempGrib
check $tempGrib 'Type of high vegetation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Sea-ice cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Snow albedo anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Snow density anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Sea surface temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Ice surface temperature anomaly layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Ice surface temperature anomaly layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Ice surface temperature anomaly layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Ice surface temperature anomaly layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Volumetric soil water anomaly layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Volumetric soil water anomaly layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Volumetric soil water anomaly layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Volumetric soil water anomaly layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=43 $sample $tempGrib
check $tempGrib 'Soil type anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Snow evaporation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Snowmelt anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Solar duration anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Direct solar radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Magnitude of turbulent surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=49 $sample $tempGrib
check $tempGrib '10 metre wind gust anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Large-scale precipitation fraction anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Maximum 2 metre temperature in the last 24 hours anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Minimum 2 metre temperature in the last 24 hours anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Montgomery potential anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Pressure anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=55 $sample $tempGrib
check $tempGrib 'Mean 2 metre temperature in the last 24 hours anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=56 $sample $tempGrib
check $tempGrib 'Mean 2 metre dewpoint temperature in the last 24 hours anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=57 $sample $tempGrib
check $tempGrib 'Downward UV radiation at the surface anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=58 $sample $tempGrib
check $tempGrib 'Photosynthetically active radiation at the surface anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=59 $sample $tempGrib
check $tempGrib 'Convective available potential energy anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=60 $sample $tempGrib
check $tempGrib 'Potential vorticity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Total precipitation from observations anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Observation count anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Start time for skin temperature difference anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Finish time for skin temperature difference anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Skin temperature difference anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=78 $sample $tempGrib
check $tempGrib 'Total column liquid water anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=79 $sample $tempGrib
check $tempGrib 'Total column ice water anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Vertically integrated total energy anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Generic parameter for sensitive area prediction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Atmospheric tide anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Budget values anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Geopotential anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=131 $sample $tempGrib
check $tempGrib 'U component of wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=132 $sample $tempGrib
check $tempGrib 'V component of wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Specific humidity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Surface pressure anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Vertical velocity (pressure) anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Total column water anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Total column water vapour anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Relative vorticity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Soil temperature anomaly level 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Soil wetness anomaly level 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Snow depth anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Stratiform precipitation (Large-scale precipitation) anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Convective precipitation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Snowfall (convective + stratiform) anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Boundary layer dissipation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Surface sensible heat flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Surface latent heat flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Charnock anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Surface net radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Top net radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Mean sea level pressure anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Logarithm of surface pressure anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Short-wave heating rate anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Long-wave heating rate anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Relative divergence anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Height anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Relative humidity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Tendency of surface pressure anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Boundary layer height anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Standard deviation of orography anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Anisotropy of sub-gridscale orography anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Angle of sub-gridscale orography anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Slope of sub-gridscale orography anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Total cloud cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=165 $sample $tempGrib
check $tempGrib '10 metre U wind component anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=166 $sample $tempGrib
check $tempGrib '10 metre V wind component anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=167 $sample $tempGrib
check $tempGrib '2 metre temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=168 $sample $tempGrib
check $tempGrib '2 metre dewpoint temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Surface solar radiation downwards anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Soil temperature anomaly level 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Soil wetness anomaly level 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Surface roughness anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=174 $sample $tempGrib
check $tempGrib 'Albedo anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Surface thermal radiation downwards anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Surface net solar radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Top net solar radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Top net thermal radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=180 $sample $tempGrib
check $tempGrib 'East-West surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=181 $sample $tempGrib
check $tempGrib 'North-South surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Evaporation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Soil temperature anomaly level 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Soil wetness anomaly level 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Convective cloud cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=186 $sample $tempGrib
check $tempGrib 'Low cloud cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=187 $sample $tempGrib
check $tempGrib 'Medium cloud cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=188 $sample $tempGrib
check $tempGrib 'High cloud cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Sunshine duration anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=190 $sample $tempGrib
check $tempGrib 'East-West component of sub-gridscale orographic variance anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=191 $sample $tempGrib
check $tempGrib 'North-South component of sub-gridscale orographic variance anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=192 $sample $tempGrib
check $tempGrib 'North-West/South-East component of sub-gridscale orographic variance anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=193 $sample $tempGrib
check $tempGrib 'North-East/South-West component of sub-gridscale orographic variance anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=194 $sample $tempGrib
check $tempGrib 'Brightness temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Longitudinal component of gravity wave stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Meridional component of gravity wave stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Gravity wave dissipation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=198 $sample $tempGrib
check $tempGrib 'Skin reservoir content anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=199 $sample $tempGrib
check $tempGrib 'Vegetation fraction anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=200 $sample $tempGrib
check $tempGrib 'Variance of sub-gridscale orography anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=201 $sample $tempGrib
check $tempGrib 'Maximum temperature at 2 metres anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=202 $sample $tempGrib
check $tempGrib 'Minimum temperature at 2 metres anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=203 $sample $tempGrib
check $tempGrib 'Ozone mass mixing ratio anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=204 $sample $tempGrib
check $tempGrib 'Precipitation analysis weights anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Runoff anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=206 $sample $tempGrib
check $tempGrib 'Total column ozone anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=207 $sample $tempGrib
check $tempGrib '10 metre wind speed anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Top net solar radiation clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Top net thermal radiation clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Surface net solar radiation clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation, clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Solar insolation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Diabatic heating by radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Diabatic heating by vertical diffusion anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Diabatic heating by cumulus convection anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=217 $sample $tempGrib
check $tempGrib 'Diabatic heating by large-scale condensation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=218 $sample $tempGrib
check $tempGrib 'Vertical diffusion of zonal wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=219 $sample $tempGrib
check $tempGrib 'Vertical diffusion of meridional wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=220 $sample $tempGrib
check $tempGrib 'East-West gravity wave drag tendency anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=221 $sample $tempGrib
check $tempGrib 'North-South gravity wave drag tendency anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=222 $sample $tempGrib
check $tempGrib 'Convective tendency of zonal wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=223 $sample $tempGrib
check $tempGrib 'Convective tendency of meridional wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=224 $sample $tempGrib
check $tempGrib 'Vertical diffusion of humidity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=225 $sample $tempGrib
check $tempGrib 'Humidity tendency by cumulus convection anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=226 $sample $tempGrib
check $tempGrib 'Humidity tendency by large-scale condensation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=227 $sample $tempGrib
check $tempGrib 'Change from removal of negative humidity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total precipitation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Instantaneous X surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=230 $sample $tempGrib
check $tempGrib 'Instantaneous Y surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=231 $sample $tempGrib
check $tempGrib 'Instantaneous surface heat flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=232 $sample $tempGrib
check $tempGrib 'Instantaneous moisture flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=233 $sample $tempGrib
check $tempGrib 'Apparent surface humidity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=234 $sample $tempGrib
check $tempGrib 'Logarithm of surface roughness length for heat anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=235 $sample $tempGrib
check $tempGrib 'Skin temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=236 $sample $tempGrib
check $tempGrib 'Soil temperature level 4 anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=237 $sample $tempGrib
check $tempGrib 'Soil wetness level 4 anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=238 $sample $tempGrib
check $tempGrib 'Temperature of snow layer anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=239 $sample $tempGrib
check $tempGrib 'Convective snowfall anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=240 $sample $tempGrib
check $tempGrib 'Large scale snowfall anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=241 $sample $tempGrib
check $tempGrib 'Accumulated cloud fraction tendency anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=242 $sample $tempGrib
check $tempGrib 'Accumulated liquid water tendency anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=243 $sample $tempGrib
check $tempGrib 'Forecast albedo anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=244 $sample $tempGrib
check $tempGrib 'Forecast surface roughness anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=245 $sample $tempGrib
check $tempGrib 'Forecast logarithm of surface roughness for heat anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=246 $sample $tempGrib
check $tempGrib 'Cloud liquid water content anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=247 $sample $tempGrib
check $tempGrib 'Cloud ice water content anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=248 $sample $tempGrib
check $tempGrib 'Cloud cover anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=249 $sample $tempGrib
check $tempGrib 'Accumulated ice water tendency anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=250 $sample $tempGrib
check $tempGrib 'Ice age anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=251 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of temperature anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=252 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of humidity anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=253 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of zonal wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=254 $sample $tempGrib
check $tempGrib 'Adiabatic tendency of meridional wind anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=171,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=172,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Time-mean snow evaporation rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=172,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Time-mean snowmelt rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=172,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Time-mean short-wave (solar) heating rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=172,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Time-mean long-wave (thermal) heating rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=172,parameterNumber=239 $sample $tempGrib
check $tempGrib 'Time-mean convective snowfall rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=172,parameterNumber=240 $sample $tempGrib
check $tempGrib 'Time-mean large-scale snowfall rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=172,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=44 $sample $tempGrib
check $tempGrib 'Time-mean snow evaporation anomalous rate of accumulation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=45 $sample $tempGrib
check $tempGrib 'Time-mean snowmelt anomalous rate of accumulation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Magnitude of turbulent surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Large-scale precipitation fraction anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Stratiform precipitation (Large-scale precipitation) anomalous rate of accumulation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Mean convective precipitation rate anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Snowfall (convective + stratiform) anomalous rate of accumulation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Boundary layer dissipation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Time-mean surface sensible heat flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Time-mean surface latent heat flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Surface net radiation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Short-wave heating rate anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Long-wave heating rate anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=169 $sample $tempGrib
check $tempGrib 'Time-mean surface short-wave (solar) radiation downward flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Time-mean surface long-wave (thermal) radiation downward flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Time-mean surface short-wave (solar) radiation flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Time-mean surface long-wave (thermal) radiation flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Time-mean top short-wave (solar) radiation flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Time-mean top long-wave (thermal) radiation flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=180 $sample $tempGrib
check $tempGrib 'Time-mean east-west surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Time-mean north-south surface stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Time-mean evaporation anomalous rate of accumulation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=189 $sample $tempGrib
check $tempGrib 'Time-mean sunshine duration anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=195 $sample $tempGrib
check $tempGrib 'Longitudinal component of gravity wave stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=196 $sample $tempGrib
check $tempGrib 'Meridional component of gravity wave stress anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=197 $sample $tempGrib
check $tempGrib 'Gravity wave dissipation anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=205 $sample $tempGrib
check $tempGrib 'Runoff anomalous rate of accumulation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Top net solar radiation, clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Top net thermal radiation, clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Surface net solar radiation, clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation, clear sky anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Time-mean solar insolation flux anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total precipitation anomalous rate of accumulation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=239 $sample $tempGrib
check $tempGrib 'Convective snowfall anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=240 $sample $tempGrib
check $tempGrib 'Large scale snowfall anomaly'

${tools_dir}/grib_set -s discipline=192,parameterCategory=173,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Total soil moisture'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Fraction of sea-ice in sea'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Open-sea surface temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=49 $sample $tempGrib
check $tempGrib '10 metre wind gust in the last 24 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=55 $sample $tempGrib
check $tempGrib '1.5m temperature - mean in the last 24 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Net primary productivity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=85 $sample $tempGrib
check $tempGrib '10m U wind over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=86 $sample $tempGrib
check $tempGrib '10m V wind over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=87 $sample $tempGrib
check $tempGrib '1.5m temperature over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=88 $sample $tempGrib
check $tempGrib '1.5m dewpoint temperature over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Top incoming solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Top outgoing solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Mean sea surface temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=95 $sample $tempGrib
check $tempGrib '1.5m specific humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=99 $sample $tempGrib
check $tempGrib 'Liquid water potential temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Ocean ice concentration'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Ocean mean ice depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Soil temperature layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Average potential temperature in upper 293.4m'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=167 $sample $tempGrib
check $tempGrib '1.5m temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=168 $sample $tempGrib
check $tempGrib '1.5m dewpoint temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Soil temperature layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Average salinity in upper 293.4m'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Soil temperature layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=236 $sample $tempGrib
check $tempGrib 'Soil temperature layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=174,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Total soil moisture'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Fraction of sea-ice in sea'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Open-sea surface temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Volumetric soil water layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=49 $sample $tempGrib
check $tempGrib '10m wind gust in the last 24 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=55 $sample $tempGrib
check $tempGrib '1.5m temperature - mean in the last 24 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Net primary productivity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=85 $sample $tempGrib
check $tempGrib '10m U wind over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=86 $sample $tempGrib
check $tempGrib '10m V wind over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=87 $sample $tempGrib
check $tempGrib '1.5m temperature over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=88 $sample $tempGrib
check $tempGrib '1.5m dewpoint temperature over land'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Top incoming solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Top outgoing solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Ocean ice concentration'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Ocean mean ice depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Soil temperature layer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Average potential temperature in upper 293.4m'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=167 $sample $tempGrib
check $tempGrib '1.5m temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=168 $sample $tempGrib
check $tempGrib '1.5m dewpoint temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Soil temperature layer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=175 $sample $tempGrib
check $tempGrib 'Average salinity in upper 293.4m'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Soil temperature layer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=236 $sample $tempGrib
check $tempGrib 'Soil temperature layer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=175,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=180,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Total soil wetness'

${tools_dir}/grib_set -s discipline=192,parameterCategory=180,parameterNumber=176 $sample $tempGrib
check $tempGrib 'Surface net solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=180,parameterNumber=177 $sample $tempGrib
check $tempGrib 'Surface net thermal radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=180,parameterNumber=178 $sample $tempGrib
check $tempGrib 'Top net solar radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=180,parameterNumber=179 $sample $tempGrib
check $tempGrib 'Top net thermal radiation'

${tools_dir}/grib_set -s discipline=192,parameterCategory=190,parameterNumber=170 $sample $tempGrib
check $tempGrib 'Field capacity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=190,parameterNumber=171 $sample $tempGrib
check $tempGrib 'Wilting point'

${tools_dir}/grib_set -s discipline=192,parameterCategory=190,parameterNumber=173 $sample $tempGrib
check $tempGrib 'Roughness length'

${tools_dir}/grib_set -s discipline=192,parameterCategory=190,parameterNumber=229 $sample $tempGrib
check $tempGrib 'Total soil moisture'

${tools_dir}/grib_set -s discipline=192,parameterCategory=200,parameterNumber=168 $sample $tempGrib
check $tempGrib '2 metre dewpoint temperature difference'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=1 $sample $tempGrib
check $tempGrib 'downward shortwave radiant flux density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=2 $sample $tempGrib
check $tempGrib 'upward shortwave radiant flux density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=3 $sample $tempGrib
check $tempGrib 'downward longwave radiant flux density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=4 $sample $tempGrib
check $tempGrib 'upward longwave radiant flux density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=5 $sample $tempGrib
check $tempGrib 'downwd photosynthetic active radiant flux density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=6 $sample $tempGrib
check $tempGrib 'net shortwave flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=7 $sample $tempGrib
check $tempGrib 'net longwave flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=8 $sample $tempGrib
check $tempGrib 'total net radiative flux density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=9 $sample $tempGrib
check $tempGrib 'downw shortw radiant flux density, cloudfree part'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=10 $sample $tempGrib
check $tempGrib 'upw shortw radiant flux density, cloudy part'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=11 $sample $tempGrib
check $tempGrib 'downw longw radiant flux density, cloudfree part'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=12 $sample $tempGrib
check $tempGrib 'upw longw radiant flux density, cloudy part'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=13 $sample $tempGrib
check $tempGrib 'shortwave radiative heating rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=14 $sample $tempGrib
check $tempGrib 'longwave radiative heating rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=15 $sample $tempGrib
check $tempGrib 'total radiative heating rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=16 $sample $tempGrib
check $tempGrib 'soil heat flux, surface'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=17 $sample $tempGrib
check $tempGrib 'soil heat flux, bottom of layer'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=29 $sample $tempGrib
check $tempGrib 'fractional cloud cover'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=30 $sample $tempGrib
check $tempGrib 'cloud cover, grid scale'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=31 $sample $tempGrib
check $tempGrib 'specific cloud water content'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=32 $sample $tempGrib
check $tempGrib 'cloud water content, grid scale, vert integrated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=33 $sample $tempGrib
check $tempGrib 'specific cloud ice content, grid scale'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=34 $sample $tempGrib
check $tempGrib 'cloud ice content, grid scale, vert integrated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=35 $sample $tempGrib
check $tempGrib 'specific rainwater content, grid scale'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=36 $sample $tempGrib
check $tempGrib 'specific snow content, grid scale'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=37 $sample $tempGrib
check $tempGrib 'specific rainwater content, gs, vert. integrated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=38 $sample $tempGrib
check $tempGrib 'specific snow content, gs, vert. integrated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=41 $sample $tempGrib
check $tempGrib 'total column water'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=42 $sample $tempGrib
check $tempGrib 'vert. integral of divergence of tot. water content'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=50 $sample $tempGrib
check $tempGrib 'cloud covers CH_CM_CL (000...888)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=51 $sample $tempGrib
check $tempGrib 'cloud cover CH (0..8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=52 $sample $tempGrib
check $tempGrib 'cloud cover CM (0..8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=53 $sample $tempGrib
check $tempGrib 'cloud cover CL (0..8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=54 $sample $tempGrib
check $tempGrib 'total cloud cover (0..8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=55 $sample $tempGrib
check $tempGrib 'fog (0..8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=56 $sample $tempGrib
check $tempGrib 'fog'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=60 $sample $tempGrib
check $tempGrib 'cloud cover, convective cirrus'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=61 $sample $tempGrib
check $tempGrib 'specific cloud water content, convective clouds'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=62 $sample $tempGrib
check $tempGrib 'cloud water content, conv clouds, vert integrated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=63 $sample $tempGrib
check $tempGrib 'specific cloud ice content, convective clouds'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=64 $sample $tempGrib
check $tempGrib 'cloud ice content, conv clouds, vert integrated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=65 $sample $tempGrib
check $tempGrib 'convective mass flux'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Updraft velocity, convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=67 $sample $tempGrib
check $tempGrib 'entrainment parameter, convection'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=68 $sample $tempGrib
check $tempGrib 'cloud base, convective clouds (above msl)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=69 $sample $tempGrib
check $tempGrib 'cloud top, convective clouds (above msl)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=70 $sample $tempGrib
check $tempGrib 'convective layers (00...77)  (BKE)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=71 $sample $tempGrib
check $tempGrib 'KO-index'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=72 $sample $tempGrib
check $tempGrib 'convection base index'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=73 $sample $tempGrib
check $tempGrib 'convection top index'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=74 $sample $tempGrib
check $tempGrib 'convective temperature tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=75 $sample $tempGrib
check $tempGrib 'convective tendency of specific humidity'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=76 $sample $tempGrib
check $tempGrib 'convective tendency of total heat'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=77 $sample $tempGrib
check $tempGrib 'convective tendency of total water'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=78 $sample $tempGrib
check $tempGrib 'convective momentum tendency (X-component)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=79 $sample $tempGrib
check $tempGrib 'convective momentum tendency (Y-component)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=80 $sample $tempGrib
check $tempGrib 'convective vorticity tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=81 $sample $tempGrib
check $tempGrib 'convective divergence tendency'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=82 $sample $tempGrib
check $tempGrib 'top of dry convection (above msl)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=83 $sample $tempGrib
check $tempGrib 'dry convection top index'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=84 $sample $tempGrib
check $tempGrib 'height of 0 degree Celsius isotherm above msl'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=85 $sample $tempGrib
check $tempGrib 'height of snow-fall limit'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=99 $sample $tempGrib
check $tempGrib 'spec. content of precip. particles'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=100 $sample $tempGrib
check $tempGrib 'surface precipitation rate, rain, grid scale'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=101 $sample $tempGrib
check $tempGrib 'surface precipitation rate, snow, grid scale'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=102 $sample $tempGrib
check $tempGrib 'surface precipitation amount, rain, grid scale'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=111 $sample $tempGrib
check $tempGrib 'surface precipitation rate, rain, convective'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=112 $sample $tempGrib
check $tempGrib 'surface precipitation rate, snow, convective'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=113 $sample $tempGrib
check $tempGrib 'surface precipitation amount, rain, convective'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=150 $sample $tempGrib
check $tempGrib 'coefficient of horizontal diffusion'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=200 $sample $tempGrib
check $tempGrib 'water content of interception store'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=203 $sample $tempGrib
check $tempGrib 'snow temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=215 $sample $tempGrib
check $tempGrib 'ice surface temperature'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=241 $sample $tempGrib
check $tempGrib 'convective available potential energy'

${tools_dir}/grib_set -s discipline=192,parameterCategory=201,parameterNumber=255 $sample $tempGrib
check $tempGrib 'Indicates a missing value'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol (0.03 - 0.5 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol (0.5 - 5 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol (5 - 20 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Dust Aerosol (0.03 - 0.55 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Dust Aerosol (0.55 - 0.9 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Dust Aerosol (0.9 - 20 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Hydrophilic Organic Matter Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=8 $sample $tempGrib
check $tempGrib 'Hydrophobic Organic Matter Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Hydrophilic Black Carbon Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Hydrophobic Black Carbon Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Sulphate Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=12 $sample $tempGrib
check $tempGrib 'SO2 precursor mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Aerosol type 1 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Aerosol type 2 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Aerosol type 3 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Aerosol type 4 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Aerosol type 5 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Aerosol type 6 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Aerosol type 7 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Aerosol type 8 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Aerosol type 9 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Aerosol type 10 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Aerosol type 11 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Aerosol type 12 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Aerosol type 1 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Aerosol type 2 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Aerosol type 3 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Aerosol type 4 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Aerosol type 5 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Aerosol type 6 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Aerosol type 7 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Aerosol type 8 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Aerosol type 9 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Aerosol type 10 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Aerosol type 11 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Aerosol type 12 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Aerosol precursor mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Aerosol small mode mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Aerosol large mode mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Aerosol precursor optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Aerosol small mode optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Aerosol large mode optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Dust emission potential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Lifting threshold speed'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Soil clay content'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Carbon dioxide mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Methane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Nitrous oxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=64 $sample $tempGrib
check $tempGrib 'CO2 column-mean molar fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=65 $sample $tempGrib
check $tempGrib 'CH4 column-mean molar fraction'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Total column Nitrous oxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Ocean flux of Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=68 $sample $tempGrib
check $tempGrib 'Natural biosphere flux of Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=69 $sample $tempGrib
check $tempGrib 'Anthropogenic emissions of Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Methane Surface Fluxes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Methane loss rate due to radical hydroxyl (OH)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=80 $sample $tempGrib
check $tempGrib 'Wildfire flux of Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=81 $sample $tempGrib
check $tempGrib 'Wildfire flux of Carbon Monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=82 $sample $tempGrib
check $tempGrib 'Wildfire flux of Methane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=83 $sample $tempGrib
check $tempGrib 'Wildfire flux of Non-Methane Hydro-Carbons'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=84 $sample $tempGrib
check $tempGrib 'Wildfire flux of Hydrogen'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=85 $sample $tempGrib
check $tempGrib 'Wildfire flux of Nitrogen Oxides NOx'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=86 $sample $tempGrib
check $tempGrib 'Wildfire flux of Nitrous Oxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=87 $sample $tempGrib
check $tempGrib 'Wildfire flux of Particulate Matter PM2.5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=88 $sample $tempGrib
check $tempGrib 'Wildfire flux of Total Particulate Matter'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=89 $sample $tempGrib
check $tempGrib 'Wildfire flux of Total Carbon in Aerosols'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=90 $sample $tempGrib
check $tempGrib 'Wildfire flux of Organic Carbon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=91 $sample $tempGrib
check $tempGrib 'Wildfire flux of Black Carbon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Wildfire overall flux of burnt Carbon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Wildfire fraction of C4 plants'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Wildfire vegetation map index'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=95 $sample $tempGrib
check $tempGrib 'Wildfire Combustion Completeness'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=96 $sample $tempGrib
check $tempGrib 'Wildfire Fuel Load: Carbon per unit area'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=97 $sample $tempGrib
check $tempGrib 'Wildfire fraction of area observed'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=98 $sample $tempGrib
check $tempGrib 'Number of positive FRP pixels per grid cell'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=99 $sample $tempGrib
# check $tempGrib 'Wildfire radiative power'
check $tempGrib 'Wildfire radiative power density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Wildfire combustion rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Formaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Total column Nitrogen dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Total column Sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Total column Carbon monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Total column Formaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Nitrogen Oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Total Column Nitrogen Oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Reactive tracer 1 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Reactive tracer 2 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Reactive tracer 3 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Reactive tracer 4 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Reactive tracer 5 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Reactive tracer 6 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Reactive tracer 7 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 7'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Reactive tracer 8 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Reactive tracer 9 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 9'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Reactive tracer 10 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 10'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Surface flux Nitrogen oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Surface flux Nitrogen dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Surface flux Sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Surface flux Carbon monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Surface flux Formaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Surface flux GEMS Ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 7'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 9'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 10'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Radon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Sulphur Hexafluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Total column Radon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Total column Sulphur Hexafluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Anthropogenic Emissions of Sulphur Hexafluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=206 $sample $tempGrib
check $tempGrib 'GEMS Total column ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=207 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Dust Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Organic Matter Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Black Carbon Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Sulphate Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=213 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 469nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 670nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 865nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 1240nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=1 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol (0.03 - 0.5 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=2 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol (0.5 - 5 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=3 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol (5 - 20 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=4 $sample $tempGrib
check $tempGrib 'Dust Aerosol (0.03 - 0.55 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=5 $sample $tempGrib
check $tempGrib 'Dust Aerosol (0.55 - 0.9 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=6 $sample $tempGrib
check $tempGrib 'Dust Aerosol (0.9 - 20 um) Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=7 $sample $tempGrib
check $tempGrib 'Hydrophilic Organic Matter Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=8 $sample $tempGrib
check $tempGrib 'Hydrophobic Organic Matter Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=9 $sample $tempGrib
check $tempGrib 'Hydrophilic Black Carbon Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=10 $sample $tempGrib
check $tempGrib 'Hydrophobic Black Carbon Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=11 $sample $tempGrib
check $tempGrib 'Sulphate Aerosol Mixing Ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=12 $sample $tempGrib
check $tempGrib 'Aerosol type 12 mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=16 $sample $tempGrib
check $tempGrib 'Aerosol type 1 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=17 $sample $tempGrib
check $tempGrib 'Aerosol type 2 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=18 $sample $tempGrib
check $tempGrib 'Aerosol type 3 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=19 $sample $tempGrib
check $tempGrib 'Aerosol type 4 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=20 $sample $tempGrib
check $tempGrib 'Aerosol type 5 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=21 $sample $tempGrib
check $tempGrib 'Aerosol type 6 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=22 $sample $tempGrib
check $tempGrib 'Aerosol type 7 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=23 $sample $tempGrib
check $tempGrib 'Aerosol type 8 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=24 $sample $tempGrib
check $tempGrib 'Aerosol type 9 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=25 $sample $tempGrib
check $tempGrib 'Aerosol type 10 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=26 $sample $tempGrib
check $tempGrib 'Aerosol type 11 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=27 $sample $tempGrib
check $tempGrib 'Aerosol type 12 source/gain accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=31 $sample $tempGrib
check $tempGrib 'Aerosol type 1 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=32 $sample $tempGrib
check $tempGrib 'Aerosol type 2 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=33 $sample $tempGrib
check $tempGrib 'Aerosol type 3 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=34 $sample $tempGrib
check $tempGrib 'Aerosol type 4 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=35 $sample $tempGrib
check $tempGrib 'Aerosol type 5 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=36 $sample $tempGrib
check $tempGrib 'Aerosol type 6 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=37 $sample $tempGrib
check $tempGrib 'Aerosol type 7 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=38 $sample $tempGrib
check $tempGrib 'Aerosol type 8 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=39 $sample $tempGrib
check $tempGrib 'Aerosol type 9 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=40 $sample $tempGrib
check $tempGrib 'Aerosol type 10 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=41 $sample $tempGrib
check $tempGrib 'Aerosol type 11 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=42 $sample $tempGrib
check $tempGrib 'Aerosol type 12 sink/loss accumulated'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=46 $sample $tempGrib
check $tempGrib 'Aerosol precursor mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=47 $sample $tempGrib
check $tempGrib 'Aerosol small mode mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=48 $sample $tempGrib
check $tempGrib 'Aerosol large mode mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=49 $sample $tempGrib
check $tempGrib 'Aerosol precursor optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=50 $sample $tempGrib
check $tempGrib 'Aerosol small mode optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=51 $sample $tempGrib
check $tempGrib 'Aerosol large mode optical depth'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=52 $sample $tempGrib
check $tempGrib 'Dust emission potential'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=53 $sample $tempGrib
check $tempGrib 'Lifting threshold speed'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=54 $sample $tempGrib
check $tempGrib 'Soil clay content'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=61 $sample $tempGrib
check $tempGrib 'Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=62 $sample $tempGrib
check $tempGrib 'Methane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=63 $sample $tempGrib
check $tempGrib 'Nitrous oxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=64 $sample $tempGrib
check $tempGrib 'Total column Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=65 $sample $tempGrib
check $tempGrib 'Total column Methane'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=66 $sample $tempGrib
check $tempGrib 'Total column Nitrous oxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=67 $sample $tempGrib
check $tempGrib 'Ocean flux of Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=68 $sample $tempGrib
check $tempGrib 'Natural biosphere flux of Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=69 $sample $tempGrib
check $tempGrib 'Anthropogenic emissions of Carbon Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=70 $sample $tempGrib
check $tempGrib 'Methane Surface Fluxes'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=71 $sample $tempGrib
check $tempGrib 'Methane loss rate due to radical hydroxyl (OH)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=92 $sample $tempGrib
check $tempGrib 'Wildfire overall flux of burnt Carbon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=93 $sample $tempGrib
check $tempGrib 'Wildfire fraction of C4 plants'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=94 $sample $tempGrib
check $tempGrib 'Wildfire vegetation map index'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=95 $sample $tempGrib
check $tempGrib 'Wildfire Combustion Completeness'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=96 $sample $tempGrib
check $tempGrib 'Wildfire Fuel Load: Carbon per unit area'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=97 $sample $tempGrib
check $tempGrib 'Wildfire fraction of area observed'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=98 $sample $tempGrib
check $tempGrib 'Wildfire observed area'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=99 $sample $tempGrib
check $tempGrib 'Wildfire radiative power'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=100 $sample $tempGrib
check $tempGrib 'Wildfire combustion rate'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=124 $sample $tempGrib
check $tempGrib 'Formaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=125 $sample $tempGrib
check $tempGrib 'Total column Nitrogen dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=126 $sample $tempGrib
check $tempGrib 'Total column Sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=127 $sample $tempGrib
check $tempGrib 'Total column Carbon monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=128 $sample $tempGrib
check $tempGrib 'Total column Formaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=129 $sample $tempGrib
check $tempGrib 'Nitrogen Oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=130 $sample $tempGrib
check $tempGrib 'Total Column Nitrogen Oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=131 $sample $tempGrib
check $tempGrib 'Reactive tracer 1 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=132 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=133 $sample $tempGrib
check $tempGrib 'Reactive tracer 2 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=134 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=135 $sample $tempGrib
check $tempGrib 'Reactive tracer 3 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=136 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=137 $sample $tempGrib
check $tempGrib 'Reactive tracer 4 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=138 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Reactive tracer 5 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=140 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=141 $sample $tempGrib
check $tempGrib 'Reactive tracer 6 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=142 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=143 $sample $tempGrib
check $tempGrib 'Reactive tracer 7 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=144 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 7'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=145 $sample $tempGrib
check $tempGrib 'Reactive tracer 8 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=146 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=147 $sample $tempGrib
check $tempGrib 'Reactive tracer 9 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=148 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 9'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=149 $sample $tempGrib
check $tempGrib 'Reactive tracer 10 mass mixing ratio'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=150 $sample $tempGrib
check $tempGrib 'Total column GRG tracer 10'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Surface flux Nitrogen oxides'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=152 $sample $tempGrib
check $tempGrib 'Surface flux Nitrogen dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=153 $sample $tempGrib
check $tempGrib 'Surface flux Sulphur dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=154 $sample $tempGrib
check $tempGrib 'Surface flux Carbon monoxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=155 $sample $tempGrib
check $tempGrib 'Surface flux Formaldehyde'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=156 $sample $tempGrib
check $tempGrib 'Surface flux GEMS Ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=157 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 1'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=158 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 2'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=159 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 3'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=160 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 4'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=161 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 5'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=162 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 6'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=163 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 7'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=164 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 8'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=165 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 9'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=166 $sample $tempGrib
check $tempGrib 'Surface flux reactive tracer 10'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=181 $sample $tempGrib
check $tempGrib 'Radon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=182 $sample $tempGrib
check $tempGrib 'Sulphur Hexafluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=183 $sample $tempGrib
check $tempGrib 'Total column Radon'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=184 $sample $tempGrib
check $tempGrib 'Total column Sulphur Hexafluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=185 $sample $tempGrib
check $tempGrib 'Anthropogenic Emissions of Sulphur Hexafluoride'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=206 $sample $tempGrib
check $tempGrib 'GEMS Total column ozone'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=207 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=208 $sample $tempGrib
check $tempGrib 'Sea Salt Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=209 $sample $tempGrib
check $tempGrib 'Dust Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=210 $sample $tempGrib
check $tempGrib 'Organic Matter Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=211 $sample $tempGrib
check $tempGrib 'Black Carbon Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=212 $sample $tempGrib
check $tempGrib 'Sulphate Aerosol Optical Depth at 550nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=213 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 469nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=214 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 670nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=215 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 865nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=216 $sample $tempGrib
check $tempGrib 'Total Aerosol Optical Depth at 1240nm'

${tools_dir}/grib_set -s discipline=192,parameterCategory=220,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total precipitation observation count'

${tools_dir}/grib_set -s discipline=192,parameterCategory=234,parameterNumber=139 $sample $tempGrib
check $tempGrib 'Surface temperature significance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=234,parameterNumber=151 $sample $tempGrib
check $tempGrib 'Mean sea level pressure significance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=234,parameterNumber=167 $sample $tempGrib
check $tempGrib '2 metre temperature significance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=234,parameterNumber=228 $sample $tempGrib
check $tempGrib 'Total precipitation significance'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Wildfire radiative power maximum'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=102 $sample $tempGrib
check $tempGrib 'Wildfire flux of Sulfur Dioxide'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=103 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Methanol (CH3OH)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=104 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Ethanol (C2H5OH)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=105 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Propane (C3H8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=106 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Ethene (C2H4)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=107 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Propene (C3H6)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=108 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Isoprene (C5H8)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=109 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Terpenes (C5H8)n'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=110 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Toluene_lump (C7H8+ C6H6 + C8H10)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=111 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Higher Alkenes (CnH2n, C>=4)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=112 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Higher Alkanes (CnH2n+2, C>=4)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=113 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Formaldehyde (CH2O)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=114 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Acetaldehyde (C2H4O)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=115 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Acetone (C3H6O)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=116 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Ammonia (NH3)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=210,parameterNumber=117 $sample $tempGrib
check $tempGrib 'Wildfire Flux of Dimethyl Sulfide (DMS) (C2H6S)'

${tools_dir}/grib_set -s discipline=192,parameterCategory=211,parameterNumber=101 $sample $tempGrib
check $tempGrib 'Wildfire radiative power maximum'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=253 $sample $tempGrib
check $tempGrib 'ASCAT first soil moisture CDF matching parameter'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=254 $sample $tempGrib
check $tempGrib 'ASCAT second soil moisture CDF matching parameter'

echo "Checked $count parameters"

rm  $tempGrib
