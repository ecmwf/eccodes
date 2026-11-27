#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

# Define a common label for all the tmp files
label="bufr_dump_samples_test"

temp=${label}".temp"
tempBufr=${label}".temp.bufr"
rm -f $temp $tempBufr

# Test sample BUFR files
for file in $ECCODES_SAMPLES_PATH/BUFR*.tmpl; do
  ${tools_dir}/bufr_dump -O $file >/dev/null
  ${tools_dir}/bufr_dump -d $file >/dev/null
done

# Check one specific BUFR file dump output
input=$ECCODES_SAMPLES_PATH/BUFR3.tmpl
${tools_dir}/bufr_dump -p $input > $temp
diff ${data_dir}/BUFR3.tmpl.dump.plain.ref $temp

# Code generation
input=$ECCODES_SAMPLES_PATH/BUFR4.tmpl
for lang in C python fortran filter; do
  ${tools_dir}/bufr_dump -D $lang $input >/dev/null
  ${tools_dir}/bufr_dump -E $lang $input >/dev/null
done

# Code generation: key with many nested attributes
# Each reuse of the bitmap (237000) puts a relativeError under the previous one
tempFilt=${label}".filt"
tempBufr=${label}".bufr"
nested=""
for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18; do
  nested="$nested 237000, 33009,"
done
cat > $tempFilt <<EOF
  set masterTablesVersionNumber = 14;
  set inputDataPresentIndicator = {0};
  set unexpandedDescriptors = { 4001, 12001, 222000, 236000, 31031, 33009,
    $nested
    237000, 204007, 31021, 33009, 204000 };
  set pack = 1;
  write;
EOF
${tools_dir}/bufr_filter -o $tempBufr $tempFilt $input
for lang in C python fortran filter; do
  ${tools_dir}/bufr_dump -E $lang $tempBufr >/dev/null
done
rm -f $tempFilt $tempBufr

# Extra options
input=$ECCODES_SAMPLES_PATH/BUFR4.tmpl
${tools_dir}/bufr_dump -OHat $input >/dev/null


# Error cases
input=$ECCODES_SAMPLES_PATH/BUFR4.tmpl
set +e
${tools_dir}/bufr_dump -EXX $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid language specified" $temp

set +e
${tools_dir}/bufr_dump -DXX $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid language specified" $temp

set +e
${tools_dir}/bufr_dump -jX $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid JSON option" $temp

# Compressed data needs at least one subset
${tools_dir}/bufr_set -s numberOfSubsets=0 $ECCODES_SAMPLES_PATH/BUFR4_local_satellite.tmpl $tempBufr
set +e
${tools_dir}/bufr_dump -p $tempBufr > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid numberOfSubsets" $temp
# Length of section 4 extends beyond the end of the message.
# With -f the flat JSON dump should report the error and carry on with the next message
offset=`${tools_dir}/bufr_get -p offsetSection4 $input`
head -c $offset $input > $tempBufr
printf '\377\377\377' >> $tempBufr
tail -c +`expr $offset + 4` $input >> $tempBufr
set +e
${tools_dir}/bufr_dump -jf -f $tempBufr $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "unable to unpack data section" $temp
grep -q "subsetNumber" $temp

export ECCODES_BUFR_MULTI_ELEMENT_CONSTANT_ARRAYS=1
set +e
${tools_dir}/bufr_dump -EC $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "not implemented" $temp

# Damaged message: section 1 length beyond the end of the message
# ----------------------------------------------------------------
# bufr_dump -p -f must report the bad message and go on with the next one
sample=$ECCODES_SAMPLES_PATH/BUFR4.tmpl
tempBad=${label}".bad.bufr"
head -c 8 $sample > $tempBad
printf '\000\377\377' >> $tempBad
tail -c +12 $sample >> $tempBad
cat $sample $tempBad $sample > $tempBufr
set +e
${tools_dir}/bufr_dump -p -f $tempBufr > $temp 2>&1
status=$?
set -e
[ $status -ne 134 ]
count=$(grep -c '^edition=' $temp)
[ $count -ge 2 ]
rm -f $tempBad

# Clean up
rm -f $temp $tempBufr
