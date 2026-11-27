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

label="grib_multi_from_message"
out1=${data_dir}/temp.$label.1.out
out2=${data_dir}/temp.$label.2.out

for infile in ${data_dir}/multi.grib2 ${data_dir}/reduced_gaussian_model_level.grib1
do
  $EXEC ${test_dir}/grib_multi_from_message -m $infile > $out1
  ${tools_dir}/grib_get -p count,shortName,level $infile > $out2
  diff $out1 $out2

  $EXEC ${test_dir}/grib_multi_from_message $infile > $out1
  ${tools_dir}/grib_get -M -p count,shortName,level $infile > $out2
  diff $out1 $out2

  rm -f $out1 $out2
done

# An unreadable message must not be kept as the pending multi-field message
# -------------------------------------------------------------------------
# This file is 179 bytes long. We replace the final 7777 to create an invalid GRIB message
input=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
badGrib=temp.$label.bad.grib
head -c 175 $input > $badGrib
printf '7776' >> $badGrib
$EXEC ${test_dir}/grib_multi_from_message -m $badGrib $input > $out1  # Bad followed by good
${tools_dir}/grib_get -p count,shortName,level $input > $out2
diff $out1 $out2

rm -f $badGrib $out1 $out2

# Truncated message
# ------------------
# Only the first 16 bytes (Section 0) of a 179 byte GRIB2 message.
# No handle should be created from it
tempGrib=${data_dir}/temp.$label.grib
head -c 16 $ECCODES_SAMPLES_PATH/GRIB2.tmpl > $tempGrib
$EXEC ${test_dir}/grib_multi_from_message -m $tempGrib > $out1
[ ! -s $out1 ]
$EXEC ${test_dir}/grib_multi_from_message $tempGrib > $out1
[ ! -s $out1 ]

rm -f $out1 $tempGrib
