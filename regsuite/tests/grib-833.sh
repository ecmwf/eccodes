#!/bin/sh

# DESCRIPTION: GRIB-833: For class=ep, stream=edmm/ewmm, mars.step should equal endStep

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=833
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib2
KEYS="class,type,startStep,endStep,mars.step"

input=$my_data/ep_fc.grib1
grib_check_key_equals $input $KEYS "ep fc 18 24 24"

streams="edmm ewmm mnth"
for str in $streams; do
  $tools_dir/grib_set -s stream=$str $input $temp
  grib_check_key_equals $temp mars.stream $str
  grib_check_key_equals $temp $KEYS "ep fc 18 24 24"
done

# Clean up
rm -f $temp
