#!/bin/sh

# DESCRIPTION: ECC-778: Valgrind GRIB_IEEE_PACKING
# REQUIRES: valgrind

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-778
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.test.${my_ID}.grib
tempLog=$TMPDIR/temp.test.${my_ID}.log
tempFilter=$TMPDIR/temp.test.${my_ID}.filt

infile=${my_data}/regular_latlon_surface.grib1
cat > $tempFilter <<EOF
  set Nj = 2;
  set latitudeOfFirstGridPointInDegrees = 60;
  set latitudeOfLastGridPointInDegrees = 59;
  set Ni = 3;
  set longitudeOfFirstGridPointInDegrees = 0;
  set longitudeOfLastGridPointInDegrees = 2;
  set DjInDegrees = 1;
  set DiInDegrees = 1;
  set values={1.234567e-36,2.34567e-36,1.234567e-36,2.34567e-36,1.234567e-36,2.34567e-36};
  write;
EOF


export GRIB_IEEE_PACKING=32
valgrind --error-exitcode=1 --log-file=$tempLog ${tools_dir}/grib_filter -o $tempGrib $tempFilter $infile
grib_check_key_equals $tempGrib packingType grid_ieee

export GRIB_IEEE_PACKING=64
valgrind --error-exitcode=1 --log-file=$tempLog ${tools_dir}/grib_filter -o $tempGrib $tempFilter $infile 
grib_check_key_equals $tempGrib packingType grid_ieee


rm -f $tempGrib $tempFilter $tempLog
