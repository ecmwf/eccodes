#!/bin/sh

# DESCRIPTION: ECC-983: BUFR decoding: Crash in case of invalid delayed replication

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-983
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

${tools_dir}/bufr_ls -s unpack=1 $my_data/msg01.bufr $my_data/msg3179.bufr >/dev/null  2>$temp
grep -q 'Delayed replication: 101000: expected 1 but only found 0 element' $temp

${tools_dir}/bufr_ls -s unpack=1 $my_data/msg3179.bufr $my_data/msg01.bufr >/dev/null  2>$temp
grep -q 'Delayed replication: 101000: expected 1 but only found 0 element' $temp

rm -f $temp
