#!/bin/sh

# DESCRIPTION: ECC-751: Add new grib.efcl.[type].def for EFAS climatology

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-751
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

cd $my_data
for f in *.grib; do
    ${tools_dir}/grib_ls -m $f > $temp
    ref=$my_ref/$f.grib_ls.out
    diff $ref $temp > /dev/null
done


rm -f $temp
