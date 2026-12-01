#!/bin/sh

# DESCRIPTION: ECC-915: Support for type=ssd under stream=scda

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-915
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.out
ref=$TMPDIR/temp.test.${my_ID}.ref

cd $my_data
input=data.scda.ssd.grib2
${tools_dir}/grib_ls -m $input > $temp

cat > $ref << EOF
data.scda.ssd.grib2
domain      date        time        expver      class       type        stream      channel     step        ident       instrument  param       
g           20190321    0600        0001        od          ssd         scda        5           0           57          207         260510     
1 of 1 messages in data.scda.ssd.grib2

1 of 1 total messages in 1 files
EOF

diff $ref $temp

rm -f $temp $ref
