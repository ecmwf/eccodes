#!/bin/sh

# DESCRIPTION: ECC-369: Differentiate exception types in Python interface
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-369
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test.grib
input=$samples_dir/GRIB2.tmpl

export ECCODES_DIR=$WORK
$PYTHON_EXEC --version

$PYTHON_EXEC ecc-369.py test_KeyValueNotFoundError $samples_dir/GRIB2.tmpl    2>/dev/null
$PYTHON_EXEC ecc-369.py test_WrongLengthError      $my_data/wrongLength.grib1 2>/dev/null

# With Python 3 and CFFI a non-existent file is an IO problem
$PYTHON_EXEC ecc-369.py test_IOProblemError  nonExistentFile            2>/dev/null

rm -f $temp
