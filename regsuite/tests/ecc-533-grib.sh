#!/bin/sh

# DESCRIPTION: ECC-533: Implement grib_find_nearest() for Polar Stereographic grid_type

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-533
this_test=$my_ID
my_data=${data_dir}/GRIB-574  # Use other issue's data
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# Nearest value results verified by Panoply v4.7.0 and wgrib2 v0.1.9.9 9/2013
input=$my_data/CMC_hrdps_east_TMP_TGL_2_ps2.5km_2014081512_P000-00.grib2

# Data: input_lat, input_lon, expected_value
data_llv="
  39.549,-72.391,295.889
  50.434,-69.617,287.764
  49.855,-94.862,289.974
  38.835,-91.225,289.789
  43.869,-87.557,291.944
"
for llv in $data_llv; do
  lat=`echo $llv | awk -F, '{print $1}'`
  lon=`echo $llv | awk -F, '{print $2}'`
  val=`echo $llv | awk -F, '{print $3}'`
  # grib_get output has spaces at the end which we must strip
  v=`${tools_dir}/grib_get -l $lat,$lon,1 $input | tr -d ' '`
  [ "$v" = "$val" ]
done

# Check latitudes and longitudes keys
echo 'print "[latitudes]";'    | ${tools_dir}/grib_filter - $input >/dev/null
echo 'print "[longitudes]";'   | ${tools_dir}/grib_filter - $input >/dev/null
echo 'print "[latLonValues]";' | ${tools_dir}/grib_filter - $input >/dev/null


rm -f $temp
