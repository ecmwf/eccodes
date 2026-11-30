#!/bin/sh

# DESCRIPTION: ECC-1724: Implement changes for CARRA monthly/daily products

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1724
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.txt
sample2=$samples_dir/GRIB2.tmpl

for ref in $my_ref/*.txt; do
    base=$(basename $ref)
    base=$(echo $base | sed -e 's/\.txt//')
    # echo Doing $base
    grib=$my_data/$base.grib
    ${tools_dir}/grib_ls -j -m $grib > $temp
    diff $ref $temp
    rm -f $temp
done

# echo "Num errs = $errs"

#${tools_dir}/grib_compare 
#${tools_dir}/grib_get
#${tools_dir}/grib_set
#grib_check_key_equals $temp k1,k2 "v1 v2"
#...

rm -f $temp
