#!/bin/sh

# DESCRIPTION: ECC-668: BUFR decode performance: high replication counts

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-668
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempFilter=$TMPDIR/temp.test.${my_ID}


check_definitions_in_install_dir $workspace
tst=$(basename $0)

# The BUFR file is attached to issue ECC-266
input="$my_data/ras08-tscpcp02_HymecPol_0-20130629043003-OFT-10629--buf"
duration=4.5s
echo "set unpack=1;" > $tempFilter

echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/codes_bufr_filter $tempFilter $input

echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/codes_bufr_filter $tempFilter $input

rm -f $tempFilter
