#!/bin/sh

# DESCRIPTION: ECC-971: BUFR: Replicated descriptors not properly decoded

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-971
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.txt

input=$my_data/rab02-tt_10832-20190727191033-tur---buf
${tools_dir}/bufr_dump -p $input > $temp
count=$(grep -c rowNumber $temp)
[ $count -eq 1200 ]

grep -q "#1200#rowNumber=1199" $temp


# Clean up
rm -f $temp
