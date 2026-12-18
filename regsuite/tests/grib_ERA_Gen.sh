#!/bin/sh

# DESCRIPTION: Test GRIB_API on pre-defined files ERA_Gen
# Paul Berrisford - NCAS-Climate/ECMWF


# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ERA_Gen
this_test=$my_ID
my_data=${data_dir}/ERA_TEST/${this_test}
my_ref=${ref_dir}/ERA_TEST/${this_test}
temp=$TMPDIR/temp.ERA.$$.txt

subdir=david_e20c_2
cd ${my_data}/${subdir}
GLS="${tools_dir}/grib_ls -B 'mars.time:l,mars.step:l asc' -P mars.date,mars.time,mars.step -n time"

for f in * ;do
  ref=${my_ref}/${subdir}/${f}.gls
  eval $GLS $f > $temp 2>/dev/null
  diff $ref $temp
done

rm -f $temp
