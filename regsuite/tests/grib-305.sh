#!/bin/sh

# DESCRIPTION: GRIB-305 grib_api tools abort on 'big' grib message

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-305
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test.grib_ls.out

cd ${data_dir}/py_examples/data/

count=`${tools_dir}/grib_count sst_globus0083.grib`
[ "$count" = "1" ]

${tools_dir}/grib_get -n ls sst_globus0083.grib > $temp
diff ${my_ref}/sst_globus0083.grib.grib_get $temp > /dev/null

${tools_dir}/grib_dump -O sst_globus0083.grib > $temp
diff ${my_ref}/sst_globus0083.grib.grib_dump $temp > /dev/null

rm -f $temp
