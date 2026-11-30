#!/bin/sh

# DESCRIPTION: GRIB Local tables for DWD (See ECC-759)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=grib_DWD_local
this_test=GRIB-$my_ID
my_data=${data_dir}/DWD_Data  ## note changed name
my_ref=${ref_dir}/DWD_Data
temp=$TMPDIR/temp.test.${my_ID}

# Note: This data set was retrieved from MARS using the
#       request files in the my_data directory:
#          req_tiggelam.mars, req_uerra.mars etc
#       Thanks to Richard Mladek
#
# The data was then made smaller as we are only interested in the meta-data
#   grib_set -d0 -s bitmapPresent=0  INPUT OUTPUT
# 

cd $my_data
for f in output*; do
    ${tools_dir}/grib_ls $f > $temp
    ref_ls=$my_ref/ls.$f.txt
    diff -w $ref_ls $temp
    
    ${tools_dir}/grib_ls -n parameter $f > $temp
    ref_lsp=$my_ref/ls.parameter.$f.txt
    diff -w $ref_lsp $temp
done

rm -f $temp
