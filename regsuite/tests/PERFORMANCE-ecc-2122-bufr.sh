#!/bin/sh

# DESCRIPTION: ECC-2122: BUFR: Performance regression when extracting subsets

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-2122
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempFilt=$TMPDIR/temp.test.${my_ID}.filt


input=$my_data/cnow.bufr
tst=$(basename $0)

# Generate a filter to do repeated subset extraction
echo "set unpack=1;" > $tempFilt
for i in $(seq 1 50); do
    echo "set extractSubset=$i; set doExtractSubsets=1;" >> $tempFilt
done
# echo "write;" >> $tempFilt

duration=15s
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/codes_bufr_filter $tempFilt $input

echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/codes_bufr_filter $tempFilt $input


# Clean up
rm -f $tempFilt $temp
