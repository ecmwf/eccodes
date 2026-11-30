#!/bin/sh

# DESCRIPTION: ECC-1449 GRIB2: New urban and wetland/vegetation parameters

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1449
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

    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "2 6" -o "$result" = "2 0" ]
}

g2_wmo 229001 "cur (0 - 1) Urban cover"
g2_wmo 229002 "cro (0 - 1) Road Cover"
g2_wmo 229003 "cbu (0 - 1) Building cover"
g2_wmo 229004 "bldh m Building height"
g2_wmo 229005 "hwr m**2 m**-2 Vertical-to-horizontal area ratio"
g2_wmo 229006 "bhstd m Standard deviation of building height"
g2_wmo 229007 "cwe (0 - 1) Wetland cover"
g2_wmo 229008 "twe (Code table 4.239) Wetland type"
g2_wmo 229010 "c4cr (0 - 1) C4 crop cover"
g2_wmo 229011 "c4gr (0 - 1) C4 grass cover"

rm -f $temp
