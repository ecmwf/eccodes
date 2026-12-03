#!/bin/sh

# Always source the include script
. ./include

this_test=albedo-params

temp=$TMPDIR/$this_test.temp.grib
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

short_names="aluvpi aluvpv aluvpg alnipi alnipv alnipg"
for sn in $short_names; do
    $tools_dir/grib_set -s shortName=$sn $sample2 $temp
    result=`$tools_dir/grib_get -p shortName $temp`
    [ "$result" = "$sn" ]
done

short_names="aluvpi aluvpv aluvpg alnipi alnipv alnipg aluvdi aluvdv aluvdg alnidi alnidv alnidg"
for sn in $short_names; do
    $tools_dir/grib_set -s shortName=$sn $sample1 $temp
    result=`$tools_dir/grib_get -p shortName $temp`
    [ "$result" = "$sn" ]
done


rm -f $temp
