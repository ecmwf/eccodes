#!/bin/sh
# DESCRIPTION: Test Lambert Conformal Projection

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_data=${data_dir}/LambertConformal
my_ref=${ref_dir}/LambertConformal

temp=$TMPDIR/temp.lamb.data
tempGrib=$TMPDIR/temp.lamb-conf.grib
tempRef=$TMPDIR/lamb.temp.ref
rm -f $temp

###############################################
# Nearest Neighbour functionality
###############################################
# GRIB-259
# GRIB-814
${tools_dir}/grib_copy -w count=1 ${my_data}/metie_lambert_example.grib1 $tempGrib
${tools_dir}/grib_ls -l 30,15 $tempGrib | grep -q "Grid Point chosen #1 index=528 .*distance=2315"

gribs="
  alad24.grib1
  fc2012022300+006.grib1
  lambertConfExample.grib1
  lambert_arome_example.grib2
  metie_lambert_example.grib1
  lambert_harmonie_example.grib1
"

for g in $gribs; do
  POINT=10,20
  ${tools_dir}/grib_ls -l $POINT ${my_data}/$g > /dev/null
done

res=`${tools_dir}/grib_get -l 41,2,1 ${my_data}/alad24.grib1`
[ "$res" = "3.18945  " ]
res=`${tools_dir}/grib_get -l 34.840,355.484,1 ${my_data}/alad24.grib1`
[ "$res" = "2.34766  " ]


###############################################
# Iterator
###############################################

${tools_dir}/grib_get_data $my_data/lambert_harmonie_example.grib1 > $temp
# diff $my_ref/lambert_harmonie_example.grib1.ggdata $temp > /dev/null

${tools_dir}/grib_get_data $my_data/fc2012022300+006.grib1 > $temp
#diff $my_ref/fc2012022300+006.ggdata $temp  > /dev/null

${tools_dir}/grib_get_data $my_data/alad24.grib1 > $temp
#diff $my_ref/alad24.ggdata $temp > /dev/null

${tools_dir}/grib_get_data $my_data/lambert_arome_example.grib2 > $temp
#diff $my_ref/lambert_arome_example.grib2.ggdata $temp > /dev/null

${tools_dir}/grib_get_data $my_data/metie_lambert_example.grib1 > $temp
#zcat $my_ref/metie_lambert_example.grib.ggdata.gz > $tempRef
#diff $tempRef $temp > /dev/null


# Check other geoiterator keys
input=$my_data/alad24.grib1
echo 'print "[latLonValues] [distinctLatitudes] [distinctLongitudes]";' | ${tools_dir}/grib_filter - $input > $temp
input=$my_data/lambert_arome_example.grib2
echo 'print "[latLonValues] [distinctLatitudes] [distinctLongitudes]";' | ${tools_dir}/grib_filter - $input > $temp


# Oblate spheroid
# ---------------
input=$my_data/oblate.belgium.grib2
grib_check_key_equals $input 'earthIsOblate,earthMinorAxisInMetres,earthMajorAxisInMetres' '1 6356775 6378160'
${tools_dir}/grib_get_data $input > $temp
diff $my_ref/oblate.belgium.ggdata $temp



# Clean up
rm -f $temp $tempGrib $tempRef
