#!/bin/sh

# DESCRIPTION: ECC-398: untrapped error : No descriptors in section 3. Malformed message

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-398
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempFlt=$TMPDIR/temp.test.${my_ID}.filt
tempOut=$TMPDIR/temp.test.${my_ID}.out
input=$my_data/egrr.msg108.bufr

echo 'print "[unexpandedDescriptors]";' > $tempFlt

# This should fail but not crash! so check exit code is not 134 (assert)
set +e
${tools_dir}/bufr_filter $tempFlt $input > $tempOut 2>&1
stat=$?
set -e
[ $stat -eq 205 ]  #Message malformed=-51 so exit code must be 256 - 51

#cat $tempOut

rm -f $tempFlt $tempOut
