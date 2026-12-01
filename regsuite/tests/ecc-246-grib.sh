#!/bin/sh

# DESCRIPTION: ECC-246: Floating-point exception: setting bitsPerValue=64 on spectral_complex

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-246
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$this_test.grib
input=${samples_dir}/sh_ml_grib1.tmpl
duration=3

# This should fail but not hang/crash! so check exit code
# The timeout will die after $duration seconds
set +e
timeout $duration ${tools_dir}/grib_set -r -s bitsPerValue=64 $input $temp >/dev/null 2>&1
status=$?
set -e
# Exit status should be "Value out of coding range"
[ $status -eq 191 ]

# Clean up
rm -f $temp
