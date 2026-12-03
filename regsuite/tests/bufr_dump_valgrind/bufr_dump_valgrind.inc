#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: BUFR dump with valgrind
# REQUIRES: valgrind

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=BUFR_dump_valgrind
this_test=$my_ID

# Take data from common dir with all BUFR files
my_data=${data_dir}/BUFR_json_flat_dump

temp=$TMPDIR/temp.test.${my_ID}

for bf in $(regsuite_part $my_data/*.bufr); do
    base=$(basename $bf)
    if [ "$base" = "vos308014_v3_26.bufr" ]; then continue; fi
    valgrind -q $tools_dir/bufr_dump -p $bf > /dev/null
done

rm -f $temp
