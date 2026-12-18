#!/bin/sh

# DESCRIPTION: ECC-487: Add parameter for '2 metre relative humidity with respect to water'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-487
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p "shortName,units,name" $temp`
   [ "$paramId" = "$expected" ]
}

g2_wmo()
{
   paramID=$1
   shortName=$2
   units=$3
   name=$4

   # Ensure we do not use the ECMWF local codes. Change centre
   $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp 2>/dev/null
   result=`$tools_dir/grib_get -p "discipline,shortName,units,name" $temp`
   # Also check discipline is not 192 (local coding)
   [ "$result" = "0 $shortName $units $name" ]
}

# GRIB1
g1_local 228037 "2rhw % 2 metre relative humidity with respect to water"
# GRIB2
g2_wmo   228037 '2rhw' '%' '2 metre relative humidity with respect to water'

###########
$tools_dir/grib_set -s table2Version=228,indicatorOfParameter=37 $sample1 $temp
grib_check_key_equals $temp paramId 228037
$tools_dir/grib_set -s paramId=228037 $sample1 $temp
grib_check_key_equals $temp table2Version,indicatorOfParameter '228 37'


rm -f $temp
