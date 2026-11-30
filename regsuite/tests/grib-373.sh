#!/bin/sh


# DESCRIPTION: GRIB-373 Rename some surface stress related parameters to improve usability

# Always source the include script
. ./include

temp=$TMPDIR/temp.373.grib
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# Test instantaneous product
testi()
{
    pid=$1
    name=$2
    
    $tools_dir/grib_set -s paramId=$pid $sample1 $temp
    result=`$tools_dir/grib_get -p name $temp`
    [ "$result" = "$name" ]

    $tools_dir/grib_set -s paramId=$pid $sample2 $temp
    result=`$tools_dir/grib_get -p name $temp`
    [ "$result" = "$name" ]
}
# Test accumulated product
testa()
{
    pid=$1
    name=$2
    
    $tools_dir/grib_set -s stepType=accum,paramId=$pid $sample1 $temp
    result=`$tools_dir/grib_get -p name $temp`
    [ "$result" = "$name" ]

    $tools_dir/grib_set -s stepType=accum,paramId=$pid $sample2 $temp
    result=`$tools_dir/grib_get -p name $temp`
    [ "$result" = "$name" ]
}

#       paramID  name
testa   180      "Time-integrated eastward turbulent surface stress"
testa   181      "Time-integrated northward turbulent surface stress"
testi   229      "Instantaneous eastward turbulent surface stress"
testi   230      "Instantaneous northward turbulent surface stress"
testa   195      "Eastward gravity wave surface stress"
testa   196      "Northward gravity wave surface stress"

rm -f $temp

