#!/bin/sh

# DESCRIPTION: ECC-1071: Performance: GRIB1: Calculating number of points for Reduced Gaussian grids
# REQUIRES: mars

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1071
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# Temporary directory
tempDir=$TMPDIR/temp.test.${my_ID}.dir
rm -rf "$tempDir"
mkdir  "$tempDir"
cd     "$tempDir"
echo 'Doing MARS request...'
mars << EOF  ## >/dev/null
  retrieve,
  date=20200102/to/20200202,
  time=6/12,
  levtype=sfc,
  param=2t,
  target="2t.grib"
EOF

input=2t.grib
count=`${tools_dir}/grib_get -w count=1 -p numberOfDataPoints $input`
[ $count -eq 6599680 ]

tst=$(basename $0)

# timeout will fail if command takes longer than X seconds
duration=0.5
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/grib_get -p numberOfDataPoints $input >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/grib_get -p numberOfDataPoints $input >/dev/null

# Clean up
cd
rm -fr $tempDir
