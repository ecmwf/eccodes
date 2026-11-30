#!/bin/sh

# DESCRIPTION: GRIB-460 Modify GRIB API to adapt JRA-55's grib table

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=460
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB1.tmpl
ecmf_temp=$TMPDIR/ecmf_temp.$this_test.grib1
kwbc_temp=$TMPDIR/kwbc_temp.$this_test.grib1
temp1=$TMPDIR/temp1.$this_test.grib1

convert()
{
   input=$1
   output=$2
   
   temp2=$TMPDIR/temp2.$this_test.grib1
   $tools_dir/grib_set -s deleteLocalDefinition=1 $input $temp1
   $tools_dir/grib_set -s setLocalDefinition=1    $temp1 $temp2
   $tools_dir/grib_set -s mars.class=j5           $temp2 $output
   rm -f $temp2
}


#------------- Time Range Indicator and step types ------------------------
# tri=128 and 130
input=$my_data/fcst_phy2m.201205_00
res=`$tools_dir/grib_get -p timeRangeIndicator,stepType,stepRange,startStep,endStep,mars.step $input`
[ "$res" = "128 avgas 0-3 0 3 3" ]
# [ "$res" = "128 avgas 0-3 0 3 0-3" ]

input=$my_data/fcst_phy2m125.201205
res=`$tools_dir/grib_get -p timeRangeIndicator,stepType,stepRange,startStep,endStep,mars.step $input`
[ "$res" = "130 avgad 0-6 0 6 6" ]
# [ "$res" = "130 avgad 0-6 0 6 0-6" ]

#--------------------------------------------------------------------------
# Convert JRA grib1 file to our format (with MARS local def)
input=$my_data/anl_isentrop125_pres_var.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output

KEYS="table2Version,indicatorOfParameter,localDefinitionNumber,class:s,type:s,stream:s,expver,number,paramId,shortName,name,units"

# Now check MARS keys and parameter recognition
res=`$tools_dir/grib_get -p $KEYS $output`
[ "$res" = "200 1 1 j5 an oper 0001 0 54 pres Pressure Pa" ]

# Montgomery stream function
input=$my_data/anl_isentrop125_mntsf_var.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 37 1 j5 an oper 0001 0 53 mont Montgomery potential m**2 s**-2"

# Surface Pressure
input=$my_data/anl_surf.pressure.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 1 1 j5 an oper 0001 0 134 sp Surface pressure Pa"
grib_check_key_equals $output indicatorOfTypeOfLevel:i 1

# Now create a grib1 sample for japan
sample_jap=$TMPDIR/sample.$this_test.grib1
$tools_dir/grib_set -s centre=rjtd $sample $sample_jap
# Set its parameter to be Pressure (54)
$tools_dir/grib_set -s paramId=54 $sample_jap $temp1
res=`$tools_dir/grib_get -p table2Version,indicatorOfParameter $temp1`
[ "$res" = "200 1" ]

# Vertical Velocity
input=$my_data/anl_p25_vvel_var.201205_00
convert $input $output
res=`$tools_dir/grib_get -p $KEYS $output`
[ "$res" = "200 39 1 j5 an oper 0001 0 135 w Vertical velocity Pa s**-1" ]

# Precipitable Water
input=$my_data/fcst_column.PrecipitableWater.2012050121
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 54 1 j5 an oper 0001 0 137 tcwv Total column vertically-integrated water vapour kg m**-2"

# Meridional thermal energy flux
input=$my_data/fcst_column125.MeridionalThermalEnergyFlux.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 191 1 j5 an oper 0001 0 162070 vithen Total column vertically-integrated northward heat flux W m**-1"

# Zonal thermal energy flux
input=$my_data/fcst_column125_var.ZonalThermalEnergyFlux.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 190 1 j5 an oper 0001 0 162069 vithee Total column vertically-integrated eastward heat flux W m**-1"

# Meridional water vapour flux
input=$my_data/fcst_column.MeridionalWaterVapourFlux.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 152 1 j5 an oper 0001 0 162072 viwvn Total column vertically-integrated northward water vapour flux kg m**-1 s**-1"


# Relative humidity (generic)
input=$my_data/anl_p25_rh_var.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 52 1 j5 an oper 0001 0 157 r Relative humidity %"

# 2m above ground Relative humidity
input=$my_data/anl_surf125_var.2mRelativeHumidity.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 52 1 j5 an oper 0001 0 260242 2r 2 metre relative humidity %"
grib_check_key_equals $output level,indicatorOfTypeOfLevel:i "2 105"

# Specific humidity (generic)
input=$my_data/anl_p_spfh.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 51 1 j5 an oper 0001 0 133 q Specific humidity kg kg**-1"

# 2m above ground Specific humidity
input=$my_data/anl_surf_var.2mSpecificHumidity.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 51 1 j5 an oper 0001 0 174096 2sh 2 metre specific humidity kg kg**-1"
grib_check_key_equals $output level,indicatorOfTypeOfLevel:i "2 105"

# Temperature (generic)
input=$my_data/fcst_mdl_tmp.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 11 1 j5 an oper 0001 0 130 t Temperature K"

# 2m above ground Temperature
input=$my_data/fcst_surf.2mTemperature.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 11 1 j5 an oper 0001 0 167 2t 2 metre temperature K"
grib_check_key_equals $output level,indicatorOfTypeOfLevel:i "2 105"

# Ice Cover
input=$my_data/ice125.2012050100
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 91 1 j5 an oper 0001 0 31 ci Sea ice area fraction (0 - 1)"

# u-component of wind (generic)
input=$my_data/fcst_mdl_ugrd.2012050100
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 33 1 j5 an oper 0001 0 131 u U component of wind m s**-1"

# 10m above ground u-component of wind
input=$my_data/anl_surf125.10mUCompWind.2012050100
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 33 1 j5 an oper 0001 0 165 10u 10 metre U wind component m s**-1"
grib_check_key_equals $output level,indicatorOfTypeOfLevel:i "10 105"

# v-component of wind (generic)
input=$my_data/anl_isentrop125_vgrd.2012050118
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 34 1 j5 an oper 0001 0 132 v V component of wind m s**-1"

# 10m above ground v-component of wind
input=$my_data/anl_surf125.10mVCompWind.2012050112
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 34 1 j5 an oper 0001 0 166 10v 10 metre V wind component m s**-1"
grib_check_key_equals $output level,indicatorOfTypeOfLevel:i "10 105"

# Total Ozone
input=$my_data/fcst_column125_var.TotalOzone.201205
output=$TMPDIR/temp.$this_test.output
convert $input $output
grib_check_key_equals $output "$KEYS" "200 10 1 j5 an oper 0001 0 260132 tcioz Total column integrated ozone DU"


# Level types
# -----------------
input=$my_data/anl_land.3layers.201205
convert $input $output
$tools_dir/grib_dump -O $output | grep -q 'indicatorOfTypeOfLevel = 213 \[Underground layer.*/3.table'
$tools_dir/grib_dump -O $output | grep -q 'subCentre = 241 \[Reanalysis Project (grib1/0.rjtd.table'

res=`$tools_dir/grib_get -p indicatorOfTypeOfLevel,typeOfLevel $output`
[ "$res" = "sfc threeLayers" ]

$tools_dir/grib_set -s typeOfLevel=subSurface $input $temp1
res=`$tools_dir/grib_get -p centre,typeOfLevel $temp1`
[ "$res" = "rjtd subSurface" ]
res=`$tools_dir/grib_get -p centre,indicatorOfTypeOfLevel,indicatorOfTypeOfLevel:l,typeOfLevel $temp1`
[ "$res" = "rjtd sfc 212 subSurface" ]

# Test indicatorOfTypeOfLevel=212. For us it means oceanMixedLayer but for JMA it's subSurface
$tools_dir/grib_set -s indicatorOfTypeOfLevel=212             $sample $ecmf_temp
$tools_dir/grib_set -s centre=kwbc,indicatorOfTypeOfLevel=212 $sample $kwbc_temp
res=`$tools_dir/grib_get -p centre,indicatorOfTypeOfLevel,typeOfLevel $ecmf_temp`
[ "$res" = "ecmf oml oceanMixedLayer" ]
res=`$tools_dir/grib_get -p centre,indicatorOfTypeOfLevel,typeOfLevel $kwbc_temp`
[ "$res" = "kwbc 212 oceanMixedLayer" ]


# Clean up
rm -f $temp1 $output $sample_jap $ecmf_temp $kwbc_temp
