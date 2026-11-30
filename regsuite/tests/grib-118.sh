#!/bin/sh

# DESCRIPTION: GRIB-118 SMOS CDF parameters in grib

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-118.grib

testg()
{
    parid=$1
    sname=$2
    lname=$3
    units=$4
    editn=$5
    
    sample=$samples_dir/GRIB${editn}.tmpl
    $tools_dir/grib_set -s paramId=$parid $sample $temp
    result=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
    [ "$result" = "$parid $sname $units $lname" ]
    
    $tools_dir/grib_set -s shortName=$sname $sample $temp
    result=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
    [ "$result" = "$parid $sname $units $lname" ]

}

# GRIB 1 and 2: params 228229, 229230 and 228254
##########################################################################
editions="1 2"
# GRIB editions 1 and 2: Changed param units for 228254
for ed in $editions;do
    sample=$samples_dir/GRIB${ed}.tmpl
    $tools_dir/grib_set -s paramId=228254 $sample $temp
    result=`$tools_dir/grib_get -p units $temp`
    [ "$result" = "dimensionless" ]
done

# GRIB edition 1: New param 228229
testg 228229 smos_tb_cdfa "SMOS first Brightness Temperature Bias Correction parameter" K 1
testg 228230 smos_tb_cdfb "SMOS second Brightness Temperature Bias Correction parameter" dimensionless 1

rm -f $temp
