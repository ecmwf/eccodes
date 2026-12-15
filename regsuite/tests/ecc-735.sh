#!/bin/sh

# DESCRIPTION: ECC-735: gts_ls memory fault
#
# The message counts are the real numbers of bulletins in the files (their 10-byte
# GTS envelopes tile each file exactly). The old counts of 144, 140 and 11 were what
# the faulty reader printed: after rejecting one start sequence it dropped every
# later bulletin in that read (fixed for ANT-2026-HHO6TFAM, same root cause).

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-735
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/in.gts

${tools_dir}/gts_ls $input >/dev/null
${tools_dir}/gts_ls $input > $temp
grep -q "146 of 146 total messages in 1 files" $temp

input=$my_data/EGRR20190626063230_02446381.DAT
${tools_dir}/gts_ls "$input" >/dev/null
${tools_dir}/gts_ls "$input" > $temp
grep -q "300 of 300 total messages in 1 files" $temp

input=$my_data/EGRR20230701140740_07045042.DAT.gts_ls_segfault
${tools_dir}/gts_ls "$input" >/dev/null
${tools_dir}/gts_ls "$input" > $temp
grep -q "300 of 300 total messages in 1 files" $temp


rm -f $temp
