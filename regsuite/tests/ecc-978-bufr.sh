#!/bin/sh

# DESCRIPTION: ECC-978: BUFR key section1Padding: bufr_dump -O gives erroneous length=4 instead of 5

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-978
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=${my_data}/bufr.europro
pad1=`${tools_dir}/bufr_get -p section1Padding -w count=1 $input`
pad2=`${tools_dir}/bufr_get -p section1Padding -w count=2 $input`

# LFTRO
[ "$pad1" = "4c4654524f" ]

# LREWP_201907222100
[ "$pad2" = "4c524557505f32303139303732323231303000" ]

rm -f $temp
