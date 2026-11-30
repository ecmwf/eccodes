#!/bin/sh

# DESCRIPTION: ECC-1905: GRIB: Speed up getting shortName/paramId (with mars section)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1905
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempA=$TMPDIR/tempA.$this_test.grib
tempB=$TMPDIR/tempB.$this_test.grib
tempDir=$TMPDIR/temp.test.${this_test}.dir


# This sample has a mars local section
sample2=$samples_dir/gg_sfc_grib2.tmpl
grib_check_key_equals $sample2 section2Used,marsClass '1 od'


echo "Prepare an input with 40000 messages..."
rm -f $tempA $tempB
for i in $(seq 1000); do
    cat $sample2 $sample2 $sample2 $sample2 >> $tempA
done
# ${tools_dir}/grib_count $tempA
for i in $(seq 10); do
    cat $tempA >> $tempB
done

count=$(${tools_dir}/grib_count $tempB)
[ $count = 40000 ]

tst=$(basename $0)

duration=30s
echo "$tst: Running command ... (expected to take $duration)"
time               ${tools_dir}/grib_get -p shortName $tempB > /dev/null
echo "Doing timeout with $duration ..."
timeout $duration  ${tools_dir}/grib_get -p shortName $tempB > /dev/null


# Clean up
rm -f $tempA $tempB
