#!/bin/sh

# DESCRIPTION: ECC-1246: UnicodeDecodeError when parsing BUFR file
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1246
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}


export ECCODES_DIR=$WORK

print_python3_info

# Array data
# ----------
input=$my_data/missing_stations.bufr
$PYTHON_EXEC py_bufr_ecc-1246.py array $input > $temp
ref=$my_ref/output.ref
diff $ref $temp


input="$my_data/Z__C_EDZW_20210518110802_bda01,synop_bufr_999999_999999__MW_480.bin"
$PYTHON_EXEC py_bufr_ecc-1246.py array $input > $temp

input="$my_data/Z__C_EDZW_latest_bda01,synop_bufr_999999_999999__MW_XXX.bin"
$PYTHON_EXEC py_bufr_ecc-1246.py array $input > $temp

# Scalar
# --------
input="$my_data/scalar_missing.bufr"
$PYTHON_EXEC py_bufr_ecc-1246.py scalar $input > $temp

input="$my_data/scalar_nonascii.bufr"
$PYTHON_EXEC py_bufr_ecc-1246.py scalar $input > $temp



rm -f $temp
