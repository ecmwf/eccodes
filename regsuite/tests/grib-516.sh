#!/bin/sh

# DESCRIPTION: GRIB-516: Mars.date needs to be defined appropriately

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=516
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib1
input=${my_data}/1843_acsf_moda_195608.msg01

# moda/fc
grib_check_key_equals $input mars.date 19560801

