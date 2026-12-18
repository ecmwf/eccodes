#!/bin/sh

# DESCRIPTION: ECCODES: bufr_dump -d output

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=BUFR_descriptors_dump
this_test=$my_ID

# Take data from another dir with all BUFR files
my_data=${data_dir}/BUFR_json_flat_dump

my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$my_ID.dump

cd $my_data
for f in *.bufr; do
    # Every BUFR file in the DATA dir must have its
    # reference dump in the REF dir
    ref=$my_ref/$f.descriptors
    $tools_dir/bufr_dump -d $f > $temp
    diff $ref $temp >/dev/null
done

rm -f $temp
