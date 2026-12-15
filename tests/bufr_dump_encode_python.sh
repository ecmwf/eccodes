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
label="bufr_dump_encode_python_test"

if [ $ECCODES_ON_WINDOWS -eq 1 ]; then
    echo "$0: This test is currently disabled on Windows"
    exit 0
fi

# Create log file
fLog=temp.${label}".log"
rm -f $fLog

tempBufr=outfile.bufr
tempDir=temp.${label}.dir
mkdir -p $tempDir
cd $tempDir

bufr_files=`cat ${data_dir}/bufr/bufr_data_files.txt`

for file in ${bufr_files}
do
  inputBufr=${data_dir}/bufr/$file
  tempSrc=temp.$label.$file.py

  # Too large for this test
  if [ "$file" = "ias1_240.bufr" ]; then
    continue
  fi

  # Generate Python code from BUFR file
  ${tools_dir}/bufr_dump -Epython $inputBufr > $tempSrc

  #pylint --disable=E0602,R,C,W $tempSrc

  # if test "x$PYTHON" != "x"; then
  #   # The python code always creates an output file called outfile.bufr
  #   $PYTHON $tempSrc

  #   # Check original BUFR file against one we generated from sample
  #   ${tools_dir}/bufr_compare $inputBufr $tempBufr

  #   TEMP_OUT1=${label}.$file.dump.out
  #   TEMP_OUT2=${label}.$tempBufr.dump.out
  #   ${tools_dir}/bufr_dump -p $inputBufr > $TEMP_OUT1
  #   ${tools_dir}/bufr_dump -p $tempBufr  > $TEMP_OUT2
  #   diff $TEMP_OUT1 $TEMP_OUT2
  #   rm -f $TEMP_OUT1 $TEMP_OUT2
  # fi

  rm -f $tempSrc $tempBufr
done

# Special cases
# BUFR with non-ECMWF local section (bufrHeaderCentre = 78)
file=uegabe.bufr
tempSrc=temp.$label.$file.py
${tools_dir}/bufr_dump -Epython ${data_dir}/bufr/$file > $tempSrc 2>$fLog
grep -q "Cannot generate code for section 2" $fLog

# String values with characters which would end or alter the Python string literal
tempRules=temp.$label.filter
tempSrc=temp.$label.strings.py
cat > $tempRules <<EOF
    set numberOfSubsets = 2;
    set compressedData = 1;
    set unexpandedDescriptors = { 1015 };
    set stationOrSiteName = { 'Has "quotes"', 'Has \\\\ and ??/' };
    set pack = 1;
    write;
EOF
${tools_dir}/codes_bufr_filter -o $tempBufr $tempRules $samp_dir/BUFR4.tmpl
${tools_dir}/bufr_dump -Epython $tempBufr > $tempSrc
grep -q -F '"Has \"quotes\"",' $tempSrc
grep -q -F '"Has \\ and ??/",' $tempSrc

# Clean up
cd $test_dir
rm -fr $tempDir
