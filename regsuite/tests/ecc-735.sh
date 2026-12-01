#!/bin/sh

# DESCRIPTION: ECC-735: gts_ls memory fault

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
grep -q "144 of 144 total messages in 1 files" $temp

input=$my_data/EGRR20190626063230_02446381.DAT
${tools_dir}/gts_ls "$input" >/dev/null
${tools_dir}/gts_ls "$input" > $temp
grep -q "140 of 140 total messages in 1 files" $temp

input=$my_data/EGRR20230701140740_07045042.DAT.gts_ls_segfault
${tools_dir}/gts_ls "$input" >/dev/null
${tools_dir}/gts_ls "$input" > $temp
grep -q "11 of 11 total messages in 1 files" $temp


rm -f $temp
