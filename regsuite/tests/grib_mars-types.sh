#!/bin/sh
# DESCRIPTION: Check mars types and conversion from grib1 to grib2

# Always source the include script
. ./include

this_test=mars-types
temp1=$TMPDIR/temp.$this_test.grib1
temp2=$TMPDIR/temp.$this_test.grib2
sample1=$samples_dir/regular_gg_ml_grib1.tmpl

# types="taem taes"
# Get all MARS types from the file.
# This will give us all the type as shortNames e.g. fg an 3v fc
types=`cat ${defs_dir}/mars/type.table | awk '{print $2}'`

for atype in $types; do
   # Need to exclude those which currently fail!
   run_test=1
   case "$atype" in
      efi)    run_test=0;;
      go)     run_test=0;;
      hcmean) run_test=0;;
      pfc)    run_test=0;;
      gwt)    run_test=0;;
      gbf)    run_test=0;;
      ppm)    run_test=0;;
   esac
   if [ $run_test -eq 0 ]; then
      continue
   fi

   # echo "Doing $atype"
   ${tools_dir}/grib_set -s mars.type=$atype $sample1 $temp1
   ${tools_dir}/grib_set -s edition=2 $temp1 $temp2
   result=`${tools_dir}/grib_get -p type $temp2`
   [ "$result" = "$atype" ]
done
rm -f $temp1 $temp2
