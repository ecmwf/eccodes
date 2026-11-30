#!/bin/sh

# DESCRIPTION: ECC-1028: Segmentation fault: bufr_dump -d on message with incorrect replication

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1028
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
bads="bad.bufr
      sn.0111.bin.56"

echo 'print "[expandedDescriptors%06d]";' > $temp

for bad in $bads; do
    input=$my_data/$bad
    set +e
    ${tools_dir}/bufr_filter $temp $input 1>/dev/null 2>&1
    status=$?
    set -e

    # Status 139 is Segmentation fault
    # 243 = 256 - 13 and 13 = GRIB_DECODING_ERROR
    [ $status -eq 243 ]
done

rm -f $temp
