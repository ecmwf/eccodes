#!/bin/sh

# DESCRIPTION: ECC-710: BUFR decode performance: JSON bufr_dump much slower than plain mode

# Always source the include script
. ./include

my_ID=ECC-710
this_test=$my_ID
my_data=${data_dir}/ECC-668  ## data from another issue
my_ref=${ref_dir}/${this_test}


check_definitions_in_install_dir $workspace

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempBufr=temp.test.${my_ID}.bufr

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir
cp $my_data/ras08-tscpcp02_HymecPol_0-20130629043003-OFT-10629--buf .

input=ras08-tscpcp02_HymecPol_0-20130629043003-OFT-10629--buf
tst=$(basename $0)

# Test JSON dump
# ----------------
duration=5.3s
echo "$tst: Running command ... (expected to take $duration)"
time  ${tools_dir}/bufr_dump $input > /dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/bufr_dump $input > /dev/null

# Test bufr_compare
# ------------------
duration=8.0s
${tools_dir}/bufr_set -s masterTablesVersionNumber=30 $input $tempBufr
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/bufr_compare -b masterTablesVersionNumber $input $tempBufr

echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/bufr_compare -b masterTablesVersionNumber $input $tempBufr

### Clean up
cd
rm -rf "$tempDir"
