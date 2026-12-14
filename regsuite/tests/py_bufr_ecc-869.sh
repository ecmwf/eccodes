#!/bin/sh

# DESCRIPTION: python/example py_bufr_ecc-869
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_ecc-869
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

$PYTHON_EXEC --version


label="bufr_ecc_869_test_p"
temp=$TMPDIR/${label}".tmp.txt"
output=$TMPDIR/${label}".tmp.bufr"
$PYTHON_EXEC py_bufr_ecc-869.py $output

# Check the output
${tools_dir}/bufr_dump -p $output > /dev/null

echo 'print "[expandedDescriptors%06d]";' | ${tools_dir}/bufr_filter - $output >/dev/null

# The bitmap should have been correctly applied to the 1st and last elements
${tools_dir}/bufr_filter - $output <<EOF
  set unpack=1;
  assert(marineObservingPlatformIdentifier->percentConfidence==44);
  assert(pressureReducedToMeanSeaLevel->percentConfidence==45);
EOF

# Clean up
rm -f $temp $output
