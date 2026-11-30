#!/bin/sh

# DESCRIPTION: ECC-1659: GRIB2: Update encodings with 192 discipline

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1659
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"
g2_wmo()
{
    paramID=$1
    expected=$2
    
    # may need stepType=accum
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]
}

g2_wmo 53 "mont m**2 s**-2 Montgomery potential"
# g2_wmo 26 "fldfrc (0 - 1) Water fraction"
g2_wmo 161 "isor Numeric Anisotropy of sub-gridscale orography"
g2_wmo 162 "anor radians Angle of sub-gridscale orography"
g2_wmo 163 "slor Numeric Slope of sub-gridscale orography"
g2_wmo 140215 "ust m s**-1 U-component surface stokes drift"
g2_wmo 140216 "vst m s**-1 V-component surface stokes drift"

# Cleanup
rm -f $temp
