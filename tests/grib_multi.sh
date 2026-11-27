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

label="grib_multi_test"
tmpdata=temp.$label.grib
rm -f $tmpdata

parameterNumber=`${tools_dir}/grib_get -p parameterNumber -w parameterCategory=2,parameterNumber=3 ${data_dir}/multi.grib2`
if [ -z "$parameterNumber"  ]; then
  echo 'ERROR: grib_get parameterNumber failed'
  exit 1
fi

${tools_dir}/grib_copy -w parameterCategory=2,parameterNumber=3 ${data_dir}/multi.grib2  $tmpdata.1
${tools_dir}/grib_compare ${data_dir}/v.grib2 $tmpdata.1

cat > $tmpdata.rules <<EOF
 if ( parameterCategory==2 && parameterNumber==3) {
   print "[parameterNumber]";
 }
EOF

parameterNumber=`${tools_dir}/grib_filter $tmpdata.rules ${data_dir}/multi.grib2`
if [ -z "$parameterNumber"  ]; then
  echo 'ERROR: grib_filter failed'
  exit 1
fi

# Convert to single-field
# -----------------------
infile=${data_dir}/multi.grib2
${tools_dir}/grib_copy $infile $tmpdata
c1=$(${tools_dir}/grib_count $infile)
c2=$(${tools_dir}/grib_count $tmpdata)
[ $c1 -eq 30 ]
[ $c2 -eq 56 ]


# Section lengths which do not fit in the message
# -----------------------------------------------
# The GRIB2 sample is 179 bytes long: section 6 is at offset 164 (6 bytes)
# and section 7 at offset 170 (5 bytes)
input=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
tmplog=temp.$label.log

# Section 7 claims to be 4005 bytes long
head -c 170 $input         > $tmpdata
printf '\000\000\017\245' >> $tmpdata
tail -c 5 $input          >> $tmpdata
set +e
${tools_dir}/grib_ls $tmpdata > $tmplog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Wrong message length" $tmplog

# Bad message followed by a good one
cat $input >> $tmpdata
set +e
${tools_dir}/grib_ls $tmpdata > $tmplog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "1 of 2 messages" $tmplog

# Bitmap inherited (bitMapIndicator=254) from an earlier and longer message.
# First message has a section 6 of 4006 bytes so totalLength=4179
head -c 8 $input                                  > $tmpdata
printf '\000\000\000\000\000\000\020\123'        >> $tmpdata
head -c 164 $input | tail -c 148                 >> $tmpdata
printf '\000\000\017\246\006\377'                >> $tmpdata
head -c 4000 /dev/zero                           >> $tmpdata
tail -c 9 $input                                 >> $tmpdata
head -c 169 $input                               >> $tmpdata
printf '\376'                                    >> $tmpdata
tail -c 9 $input                                 >> $tmpdata
result=$(${tools_dir}/grib_get -p totalLength -w count=2 $tmpdata)
[ "$result" = "4179" ]


# Clean up
rm -f $tmpdata $tmplog
rm -f $tmpdata.1 $tmpdata.rules
