#!/bin/sh

# DESCRIPTION: GRIB-497 Mars.step needs to be defined appropriately

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=497
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib1

#
# Check mars step (start or end step) for different classes
#
streams="wamo mnth edmm ewmm"
for s in $streams; do
   $tools_dir/grib_set -s stream=$s,type=fc,stepType=accum,P1=2,P2=5 $sample $temp
   $tools_dir/grib_set -s class=em $temp $temp.$s.fc.em
   $tools_dir/grib_set -s class=e2 $temp $temp.$s.fc.e2
   $tools_dir/grib_set -s class=er $temp $temp.$s.fc.er
   $tools_dir/grib_set -s class=uk $temp $temp.$s.fc.uk
   
   grib_check_key_equals $temp.$s.fc.em mars.step 5
   grib_check_key_equals $temp.$s.fc.e2 mars.step 5
   grib_check_key_equals $temp.$s.fc.er mars.step 2
   grib_check_key_equals $temp.$s.fc.uk mars.step 2
   
   rm -f $temp $temp.$s.fc.em $temp.$s.fc.e2 $temp.$s.fc.er $temp.$s.fc.uk

done

#############################################
