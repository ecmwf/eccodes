#!/bin/sh

# DESCRIPTION: ECC-383: Implement iterator for 'space view'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-383
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# h03_20161023_1445_fdk excluded for now.. too big
names="h03_20161023_1445_rom
       h03_20161107_1330_rom"

for n in $names; do
  input=$my_data/$n.grb
  grib_check_key_equals $input gridType "space_view"
  ref=$my_ref/$n.ref
  ${tools_dir}/grib_get_data $input > $temp
  diff $ref $temp >/dev/null
done


# Check other geoiterator keys
input=$my_data/h03_20161107_1330_rom.grb
echo 'print "[latLonValues] [distinctLatitudes] [distinctLongitudes]";' |\
      ${tools_dir}/grib_filter - $input > $temp


rm -f $temp
