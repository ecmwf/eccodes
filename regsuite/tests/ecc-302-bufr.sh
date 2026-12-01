#!/bin/sh

# DESCRIPTION: ECC-302: bufr_compare does not compare attributes

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-302
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}
input1=$my_data/syno_1.1.bufr
input2=$my_data/syno_1.2.bufr

# ----------------------------------------------------------------
# Test 1: simple attribute
# ----------------------------------------------------------------
# The two BUFR files are different. We expect compare to fail
set +e
${tools_dir}/bufr_compare $input1 $input2 > $temp 2>&1
status=$?
set -e
[ $status -eq 1 ]

grep -q "DIFFERENCE == long .*blockNumber->percentConfidence.* \[70\] != \[78\]" $temp

# ----------------------------------------------------------------
# Test 2: attribute of attribute
# ----------------------------------------------------------------
input1=$my_data/modi_87.1.bufr
input2=$my_data/modi_87.2.bufr
set +e
${tools_dir}/bufr_compare $input1 $input2 > $temp 2>&1
status=$?
set -e
[ $status -eq 1 ]
grep -q "DIFFERENCE == long \[#1#windDirection->percentConfidence->percentConfidence\] 1 out of 128 different" $temp

# ----------------------------------------------------------------
# Test 2: different ranks, 2nd and 3rd windSpeed
# ----------------------------------------------------------------
input1=$my_data/modi_87.1.bufr
input2=$my_data/modi_87.3.bufr
set +e
${tools_dir}/bufr_compare $input1 $input2 > $temp 2>&1
status=$?
set -e
[ $status -eq 1 ]
grep -q "DIFFERENCE == double \[#2#windSpeed\]: 1 out of 128 different" $temp
grep -q "max diff. element 127: 2.0.* 2.2" $temp
grep -q "DIFFERENCE == double \[#3#windSpeed\]: 2 out of 128 different" $temp
grep -q "max diff. element 126: 2.0.* 2.3" $temp


##########
rm -f $temp
