#!/bin/sh

# DESCRIPTION: ECC-1271: NCEP local grid: Arakawa Non-E Staggered grid

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1271
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/msg01.rap.t00z.wrfprsf00.grib2

${tools_dir}/grib_dump -O -p section_3 $input > $temp
grep -q "Arakawa Non-E Staggered grid" $temp

# Make sure we can decode the values which comes after the Grid section
grib_check_key_equals $input "min,max" "98359 103144"

# Now decode some keys from the Grid section itself
grib_check_key_equals $input Ni,Nj   "953 834"
grib_check_key_equals $input La1,Lo1 "-10590603 220914154"
grib_check_key_equals $input centreLatitudeInDegrees,centreLongitudeInDegrees "54 254"
grib_check_key_equals $input Di,Dj   "121813000 121813000"

rm -f $temp
