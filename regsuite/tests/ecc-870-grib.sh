#!/bin/sh

# DESCRIPTION: ECC-870: Clear air turbulence and mountain wave turbulence

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-870
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

g2_wmo()
{
   paramID=$1
   shortName=$2
   units=$3
   name=$4

   # Ensure we do not use the ECMWF local codes. Change centre
   $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
   result=`$tools_dir/grib_get -p "discipline,shortName,units,name" $temp`
   # Also check discipline is not 192 (local coding)
   [ "$result" = "0 $shortName $units $name" ]
}

g2_wmo 260165 'rcat' '%'            'Relative clear air turbulence (RCAT)'
g2_wmo 260290 'cat'  'm**2/3 s**-1' 'Clear air turbulence (CAT)'
g2_wmo 260291 'mwt'  'm**2/3 s**-1' 'Mountain wave turbulence (eddy dissipation rate)'

##
$tools_dir/grib_set -s discipline=0,parameterCategory=19,parameterNumber=22 $sample2 $temp
grib_check_key_equals $temp paramId,shortName '260165 rcat'

$tools_dir/grib_set -s discipline=0,parameterCategory=19,parameterNumber=28 $sample2 $temp
grib_check_key_equals $temp paramId,shortName '260291 mwt'

$tools_dir/grib_set -s discipline=0,parameterCategory=19,parameterNumber=29 $sample2 $temp
grib_check_key_equals $temp paramId,shortName '260290 cat'


rm -f $temp
