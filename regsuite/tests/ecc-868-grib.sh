#!/bin/sh

# DESCRIPTION: ECC-868: Provide key to control whether large constant fields are produced

# Always source the include script
. ./include
set +u

# Point to where the data is to be found and the reference files
my_ID=ECC-868
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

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

dotest()
{
    input_grib=$1

    # Default: no env var -> compressed field
    $tools_dir/grib_set -d4 $input_grib $temp
    grib_check_key_equals $temp "const,bitsPerValue" "1 0"

    # No env. var but transient key is set -> large
    $tools_dir/grib_set -d4 -s produceLargeConstantFields=1 $input_grib $temp
    grib_check_key_equals $temp "const,bitsPerValue" "1 16"

    # Env var present -> large
    env $LARGE_CONSTANT_FIELDS=1 $tools_dir/grib_set -d4 $input_grib $temp
    grib_check_key_equals $temp "const,bitsPerValue" "1 16"

    # GRIBEX mode set (only affects GRIB edition 1)
    env ECCODES_GRIBEX_MODE_ON=1 $tools_dir/grib_set -d4 $input_grib $temp
    edition=`$tools_dir/grib_get -p edition $input_grib`
    if [ $edition -eq 1 ]; then
        grib_check_key_equals $temp "const,bitsPerValue" "1 16"
    else
        grib_check_key_equals $temp "const,bitsPerValue" "1 0"
    fi

    # Env var present but transient is off
    env $LARGE_CONSTANT_FIELDS=1 $tools_dir/grib_set -s produceLargeConstantFields=0 -d4 $input_grib $temp
    grib_check_key_equals $temp "const,bitsPerValue" "1 16"

}

dotest $samples_dir/GRIB1.tmpl
dotest $samples_dir/GRIB2.tmpl

rm -f $temp
