#!/bin/sh

# DESCRIPTION: GRIB-802: Provide mechanism to produce compact constant fields
# DISABLED: disabled in the original regression suite

# Always source the include script
. ./include
set +u

# Point to where the data is to be found and the reference files
my_ID=802
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#####################################
#####################################

LARGE_CONSTANT_FIELDS=ECCODES_GRIB_LARGE_CONSTANT_FIELDS

### For this test we do want a clean environment!!
if test "x${GRIB_API_LARGE_CONSTANT_FIELDS}" != "x"
then
    echo "Why do you have GRIB_API_LARGE_CONSTANT_FIELDS on???" 2>&1
    echo "Aborting" 2>&1
    exit 1
fi
if test "x${ECCODES_GRIB_LARGE_CONSTANT_FIELDS}" != "x"
then
    echo "Why do you have ECCODES_GRIB_LARGE_CONSTANT_FIELDS on???" 2>&1
    echo "Aborting" 2>&1
    exit 1
fi

temp=$TMPDIR/temp.$this_test.grib
input=$samples_dir/GRIB1.tmpl

# Default: no env var -> compressed field
$tools_dir/grib_set -d4 $input $temp
grib_check_key_equals $temp "const,bitsPerValue" "1 0"

# Env var present -> large field
env $LARGE_CONSTANT_FIELDS=1 $tools_dir/grib_set -d4 $input $temp
grib_check_key_equals $temp "const,bitsPerValue" "1 16"

# Env var present with override key set -> compressed field
env $LARGE_CONSTANT_FIELDS=1 $tools_dir/grib_set -s override_large_constant_fields=1 -d4 $input $temp
grib_check_key_equals $temp "const,bitsPerValue" "1 0"

# Env var present and override key==0 -> large field (crazy case)
env $LARGE_CONSTANT_FIELDS=1 $tools_dir/grib_set -s override_large_constant_fields=0 -d4 $input $temp
grib_check_key_equals $temp "const,bitsPerValue" "1 16"

# No env var present but override key set -> No effect so compressed field
$tools_dir/grib_set -s override_large_constant_fields=1 -d4 $input $temp
grib_check_key_equals $temp "const,bitsPerValue" "1 0"


rm -f $temp
