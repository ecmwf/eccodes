#!/bin/sh

# DESCRIPTION: DGOV-30: New 'unbalanced' GRIB parameters (also GRIB-994)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=DGOV-30
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib

KEYS="discipline,shortName,units,name"

g2_wmo()
{
   paramID=$1
   shortName=$2
   units=$3
   name=$4

   # Ensure we do not use the ECMWF local codes. Change centre
   $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp 2>/dev/null
   result=`$tools_dir/grib_get -p $KEYS $temp`
   # Also check discipline is not 192 (local coding)
   [ "$result" = "0 $shortName $units $name" ]
}

###### paramId shortName units        name #############
g2_wmo 228054  "ucq"     "kg kg**-1"  "Unbalanced component of specific humidity"
g2_wmo 228055  "ucclwc"  "kg kg**-1"  "Unbalanced component of specific cloud liquid water content"
g2_wmo 228056  "ucciwc"  "kg kg**-1"  "Unbalanced component of specific cloud ice water content"

rm -f $temp
