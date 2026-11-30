#!/bin/sh

# DESCRIPTION: Valgrind Leak checks: definitions path settings
# REQUIRES: valgrind installed

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=LeakChecksDefsPath
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempLog=temp.test.${my_ID}.log

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir
input=$samples_dir/GRIB2.tmpl
OPTIONS="--error-exitcode=1 --leak-check=full --log-file=$tempLog"
defdp=`${tools_dir}/codes_info -d`

# Test 1: plain case. No env. variables
# -------------------------------------
valgrind $OPTIONS ${tools_dir}/grib_ls -p edition $input >/dev/null

# Test 2: ECCODES_DEFINITION_PATH defined
# ----------------------------------------
export ECCODES_DEFINITION_PATH=$defdp
valgrind $OPTIONS ${tools_dir}/grib_ls -p edition $input >/dev/null
unset ECCODES_DEFINITION_PATH


# Test 3: ECCODES_EXTRA_DEFINITION_PATH defined
# ---------------------------------------------
export ECCODES_EXTRA_DEFINITION_PATH=aa
valgrind $OPTIONS ${tools_dir}/grib_ls -p edition $input >/dev/null
unset ECCODES_EXTRA_DEFINITION_PATH


# Test 4: ECCODES_DEFINITION_PATH and ECCODES_EXTRA_DEFINITION_PATH defined
# --------------------------------------------------------------------------
export ECCODES_DEFINITION_PATH=$defdp
export ECCODES_EXTRA_DEFINITION_PATH=bb
valgrind $OPTIONS ${tools_dir}/grib_ls -p edition $input >/dev/null
unset ECCODES_DEFINITION_PATH
unset ECCODES_EXTRA_DEFINITION_PATH


# Test 5: _ECCODES_ECMWF_TEST_DEFINITION_PATH and others
# --------------------------------------------------------------------------
export _ECCODES_ECMWF_TEST_DEFINITION_PATH=cc
valgrind $OPTIONS ${tools_dir}/grib_ls -p edition $input >/dev/null
unset _ECCODES_ECMWF_TEST_DEFINITION_PATH

export _ECCODES_ECMWF_TEST_DEFINITION_PATH=aa
export ECCODES_DEFINITION_PATH=$defdp
export ECCODES_EXTRA_DEFINITION_PATH=cc
valgrind $OPTIONS ${tools_dir}/grib_ls -p edition $input >/dev/null


# Clean up
cd
rm -fr $tempDir
