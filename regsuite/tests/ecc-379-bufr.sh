#!/bin/sh

# DESCRIPTION: ECC-379 BUFR encoding failing when value out of range
# REQUIRES: network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-379
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempRules=temp.${my_ID}.filter
tempOut=temp.${my_ID}.bufr
tempText=temp.${my_ID}.text
tempRef=temp.${my_ID}.ref

# Create temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir


# Test 1
# --------------------------------------------------------
BufrFile=airs_57.bufr
bufr_download $BufrFile

cat > $tempRules <<EOF
 set unpack=1;
 # Two of the longitude values are out-of-range (1st and 3rd)
 set longitude={500, -172, -400, -170, -169, -168, -168, -167, -167, -166, -166, -165, -164, -164, -164};
 set pack=1;
 write;
EOF

# Expect this to fail as two values are out-of-range
set +e
${tools_dir}/bufr_filter -o $tempOut $tempRules $BufrFile 2>/dev/null 1>/dev/null
status=$?
set -e
[ $status -ne 0 ]

# Now set environment variable to turn out-of-range values into 'missing'
export ECCODES_BUFR_SET_TO_MISSING_IF_OUT_OF_RANGE=1
${tools_dir}/bufr_filter -o $tempOut $tempRules $BufrFile 1>/dev/null 2>&1

#echo 'set unpack=1;print "[longitude]";' | ${tools_dir}/bufr_filter - $BufrFile
echo 'set unpack=1;print "[longitude]";' | ${tools_dir}/bufr_filter - $tempOut > $tempText
cat > $tempRef << EOF
-1e+100 -172 -1e+100 -170 -169 -168 -168 -167 
-167 -166 -166 -165 -164 -164 -164
EOF
diff $tempText $tempRef
unset ECCODES_BUFR_SET_TO_MISSING_IF_OUT_OF_RANGE

# Test 2
# --------------------------------------------------------
BufrFile=airc_144.bufr
# URL=https://get.ecmwf.int/repository/test-data/grib_api/data/bufr/$BufrFile #deprecated
URL=https://sites.ecmwf.int/repository/eccodes/test-data/data/bufr/$BufrFile

wget --tries=1 --timeout=10 -nv -q -O $BufrFile $URL

cat > $tempRules <<EOF
 set unpack=1;
 set latitude=9999;
 set pack=1;
 write;
EOF

# The latitude is out of range. So we expect this to fail
set +e
${tools_dir}/bufr_filter -o $tempOut $tempRules $BufrFile 1>/dev/null 2>&1
status=$?
set -e
[ $status -ne 0 ]

export ECCODES_BUFR_SET_TO_MISSING_IF_OUT_OF_RANGE=1
${tools_dir}/bufr_filter -o $tempOut $tempRules $BufrFile 2>/dev/null
unset ECCODES_BUFR_SET_TO_MISSING_IF_OUT_OF_RANGE

${tools_dir}/bufr_dump $BufrFile > dump.orig
${tools_dir}/bufr_dump $tempOut  > dump.new
set +e
diff dump.orig dump.new > diff.result
set -e
cat > diff.ref <<EOF
271c271
<                         "value" : 51.06,
---
>                         "value" : null,
EOF

# Ignore the actual line number in the first diff
# What we care about is the change in the value: before it was 51.06 now it's null
diff -I'^[0-9].*c[0-9]*$' diff.ref diff.result

# Clean up ------------------------
cd
rm -rf "$tempDir"
