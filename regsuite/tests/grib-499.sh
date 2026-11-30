#!/bin/sh

# DESCRIPTION: GRIB-499: Incorrect units table 162

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=499
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

check()
{
   edition=$1
   what=$2
   paramID=$3
   expected=$4
   
   theSample=$sample1
   if [ "$edition" = "grib2" ]; then
      theSample=$sample2
   fi
   $tools_dir/grib_set -s paramId=$paramID $theSample $temp
   result=`$tools_dir/grib_get -p $what $temp`
   [ "$result" = "$expected" ]
}

############################################################
editions="1 2"
pids1=" 162069 162070"

for ed in $editions; do
  for pid1 in $pids1; do
     check grib$ed units $pid1 "W m**-1"
  done
done

# Clean up
rm -f $temp
