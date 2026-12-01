#!/bin/sh

# DESCRIPTION: ECC-1288: Implement a mechanism to erase cached definitions/tables
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_ecc-1288
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

$PYTHON_EXEC --version


label="bufr_ecc_1288_test_p"
temp=$TMPDIR/${label}".tmp.txt"
output=$TMPDIR/${label}".tmp.bufr"
bufrFile=${data_dir}/py_examples/data/bufr/vos308014_v3_26.bufr

# Temporary directory
tempDir=$TMPDIR/temp.test.${my_ID}.dir
rm -rf "$tempDir"
mkdir  "$tempDir"
mkdir -p "$tempDir/definitions/bufr/tables/0/wmo/26"
destdir="$tempDir/definitions/bufr/tables/0/wmo/26"
cp $my_data/element.table $my_data/sequence.def  $destdir

$PYTHON_EXEC py_bufr_ecc-1288.py $bufrFile "$tempDir/definitions" >/dev/null 2>&1


# Clean up
rm -f $temp $output
rm -rf $tempDir
