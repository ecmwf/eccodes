#!/bin/sh

# DESCRIPTION: ECC-1371: GRIB2: Fix definitions for CERRA dataset

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1371
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/ecc-1371.msg063.grib2
grib_check_key_equals $input 'class,paramId,shortName' 'rr 49 10fg'

input=$my_data/ecc-1371.msg180.grib2
grib_check_key_equals $input 'class,paramId,shortName' 'rr 201 mx2t'

input=$my_data/ecc-1371.msg181.grib2
grib_check_key_equals $input 'class,paramId,shortName' 'rr 202 mn2t'



rm -f $temp
