#!/bin/sh

# DESCRIPTION: ECC-626: BUFR local tables for processing MWHS and IRAS of FY-3 VASS products

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-626
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

inputs="
   A_INIX01BAWX172323_C_BAWX_20180130033138-00000.b
   A_INIX01BAWX172324_C_BAWX_20180130033138-00001.b
   A_INKX01BAWX291428_C_BAWX_20180130033143-00000.b
"
for input in $inputs; do
  ${tools_dir}/bufr_dump $my_data/$input > /dev/null 2>&1
done

rm -f $temp
